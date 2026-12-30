#include "dui/Core/ClickThrough.h"
#include "dui/Core/Window.h"

#if defined (DUI_BUILD_FOR_LINUX_LIKE) && !defined (DUI_BUILD_FOR_WAYLAND)

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h> 
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <sys/types.h>
#include <iostream>

#include "dui/Utils/LogUtil.h"
#include "dui/Core/VideoDriverUtil_SDL.h"

namespace ui
{
ClickThrough::ClickThrough()
{
}

ClickThrough::~ClickThrough()
{
}

// Get the process ID of a window (used only for debugging)
[[maybe_unused]] static pid_t GetWindowPID(Display* display, ::Window window)
{
    if (!display) {
        return 0;
    }

    // Get the _NET_WM_PID atom
    Atom netWmPid = XInternAtom(display, "_NET_WM_PID", False);
    if (netWmPid == None) {
        return -1;
    }
        
    // Query the window properties
    Atom actualType;
    int format;
    unsigned long numItems, bytesAfter;
    unsigned char* prop = nullptr;
    
    // Request the PID property
    Status status = XGetWindowProperty(
        display, window, netWmPid, 0, 1, False, XA_CARDINAL,
        &actualType, &format, &numItems, &bytesAfter, &prop
    );
    
    if (status != Success || prop == nullptr || numItems == 0) {
        if (prop) {
            XFree(prop);
        }
        return -1;
    }
    
    // Get the PID value
    pid_t pid = static_cast<pid_t>(*reinterpret_cast<unsigned long*>(prop));
    XFree(prop);
    
    return pid;
}

// Get the window title (debug helper, currently used only for debugging)
[[maybe_unused]] static std::string GetWindowTitle(Display* display, ::Window window)
{
    if (!display) {
        return "";
    }
    
    std::string title;
    
    // Try to get the UTF-8 encoded window title (_NET_WM_NAME)
    Atom utf8Atom = XInternAtom(display, "_NET_WM_NAME", False);
    Atom actualType;
    int format;
    unsigned long numItems, bytesAfter;
    unsigned char* prop = nullptr;
    
    if (XGetWindowProperty(display, window, utf8Atom, 0, 1024, False, 
                          XA_STRING, &actualType, &format, &numItems, 
                          &bytesAfter, &prop) == Success && prop) {
        title = reinterpret_cast<char*>(prop);
        XFree(prop);
        prop = nullptr;
    }
    
    // If the UTF-8 title was not obtained, try to get the traditional WM_NAME
    if (title.empty()) {
        Atom wmNameAtom = XInternAtom(display, "WM_NAME", False);
        if (XGetWindowProperty(display, window, wmNameAtom, 0, 1024, False, 
                              AnyPropertyType, &actualType, &format, &numItems, 
                              &bytesAfter, &prop) == Success && prop) {
            // Check whether the type is a string or UTF8_STRING
            if (actualType == XA_STRING || actualType == utf8Atom) {
                title = reinterpret_cast<char*>(prop);
            }
            XFree(prop);
            prop = nullptr;
        }
    }

    if (title.empty()) {
        char *name = NULL;
        XFetchName(display, window, &name);  // Get the window title
        if (name != nullptr) {
            title = name;
        }        
        XFree(name);
    }
    return title;
}

// Get the parent/owner (WM_TRANSIENT_FOR) chain of a window, ordered from nearest to farthest
static void GetTransientForChain(Display* display, ::Window window, std::vector<::Window>& parentChain)
{
    parentChain.clear();
    if ((display == nullptr) || (window == None)) {
        return;
    }
    Atom transientFor = XInternAtom(display, "WM_TRANSIENT_FOR", False);
    if (transientFor == None) {
        return;
    }
    ::Window current = window;
    // Limit the maximum depth and detect duplicates to avoid infinite loops in abnormal cases
    const int32_t kMaxParentCount = 32;
    while (parentChain.size() < (size_t)kMaxParentCount) {
        Atom actualType = None;
        int format = 0;
        unsigned long numItems = 0;
        unsigned long bytesAfter = 0;
        unsigned char* prop = nullptr;
        if (XGetWindowProperty(display, current, transientFor, 0, 1, False, XA_WINDOW,
                               &actualType, &format, &numItems, &bytesAfter, &prop) != Success) {
            break;
        }
        if ((prop == nullptr) || (numItems == 0) || (actualType != XA_WINDOW)) {
            if (prop != nullptr) {
                XFree(prop);
            }
            break;
        }
        ::Window parent = *reinterpret_cast<::Window*>(prop);
        XFree(prop);
        if ((parent == None) || (parent == current) ||
            (std::find(parentChain.begin(), parentChain.end(), parent) != parentChain.end())) {
            break;
        }
        parentChain.push_back(parent);
        current = parent;
    }
}

// Recursively collect a window and all its child windows
static void GetAllChildWindows(Display* display, ::Window window, std::vector<::Window>& windows) 
{
    if ((display == nullptr) || (window == None)) {
        return;
    }
    ::Window root = None;
    ::Window parent = None;
    ::Window* children = nullptr;
    unsigned int nchildren =0 ;    
    if (XQueryTree(display, window, &root, &parent, &children, &nchildren)) {
        for (unsigned int i = 0; i < nchildren; i++) {
            windows.push_back(children[i]);
            GetAllChildWindows(display, children[i], windows);
        }
        XFree(children);
    }
}

// Get all windows on the desktop, sorted by Z order
static void GetDisplayOrderedWindows(Display* display, std::vector<::Window>& windows)
{
    windows.clear();
    if (display == nullptr) {
        return;
    }
    ::Window root = DefaultRootWindow(display);
    
    // Get the Z-order window list (EWMH method)
    Atom stack_atom = XInternAtom(display, "_NET_CLIENT_LIST_STACKING", False);
    Atom type;
    int format = 0;
    unsigned long nitems = 0;
    unsigned long bytes_after = 0;
    ::Window* stack_windows = nullptr;    
    if(::XGetWindowProperty(display, root, stack_atom, 0, ~0L, False,
                            XA_WINDOW, &type, &format, &nitems, &bytes_after,
                            (unsigned char**)&stack_windows) == Success) {
        
        // The window Z order from top to bottom
        if (stack_windows != nullptr) {
            for(int i = (int)nitems-1; i >=0; i--) {
                windows.push_back(stack_windows[i]);
            }
            XFree(stack_windows);
        }
        if (!windows.empty()) {
            std::reverse(windows.begin(), windows.end());
        }
    }
    else {
        // Fall back to the XQueryTree method
        ::Window root_return = None;
        ::Window parent_return = None;
        ::Window* children = nullptr;
        unsigned int nchildren = 0;
        if (XQueryTree(display, root, &root_return, &parent_return, &children, &nchildren)) {
            // The window Z order from bottom to top
            if (children != nullptr) {
                for(int i = (int)nchildren-1; i >=0; i--) {
                    windows.push_back(children[i]);
                }
                XFree(children);
            }
            // Keep consistent with the EWMH branch: results are ordered "bottom to top"
            if (!windows.empty()) {
                std::reverse(windows.begin(), windows.end());
            }
        }
    }
}

static ::Window FindWindowBelow(Display* display, ::Window window, int rootX, int rootY) 
{
    // Get the current window and all its child windows
    std::vector<::Window> allWindows;
    allWindows.push_back(window);
    GetAllChildWindows(display, window, allWindows);

    // Get the child window list of the root window (already sorted by Z order)
    std::vector<::Window> allDisplayWindows;
    GetDisplayOrderedWindows(display, allDisplayWindows);

    // Find the position of the target window in the Z order
    int targetIndex = -1;
    for (size_t i = 0; i < allDisplayWindows.size(); ++i) {
        for (const auto& w : allWindows) {
            if (allDisplayWindows[i] == w) {
                targetIndex = (int)i;
                break;
            }
        }
        if (targetIndex != -1) {
            break;
        }
    }

    ::Window result = None;
    if (targetIndex == -1) {
        // _NET_CLIENT_LIST_STACKING does not include override-redirect windows (e.g. menu popups),
        // fall back to XQueryTree to get the Z-order of root window children (bottom to top) and re-locate the target window
        std::vector<::Window> rootChildren;
        ::Window rootReturn = None;
        ::Window parentReturn = None;
        ::Window* children = nullptr;
        unsigned int nchildren = 0;
        if (::XQueryTree(display, DefaultRootWindow(display), &rootReturn, &parentReturn, &children, &nchildren) && (children != nullptr)) {
            for (unsigned int i = 0; i < nchildren; i++) {
                rootChildren.push_back(children[i]);
            }
            ::XFree(children);
        }
        allDisplayWindows.swap(rootChildren);
        for (size_t i = 0; i < allDisplayWindows.size(); ++i) {
            for (const auto& w : allWindows) {
                if (allDisplayWindows[i] == w) {
                    targetIndex = (int)i;
                    break;
                }
            }
            if (targetIndex != -1) {
                break;
            }
        }
    }
    if (targetIndex != -1) {
        // Check the windows below the target window in the Z order
        ::Window root = DefaultRootWindow(display);
        for (int i = targetIndex - 1; i >= 0; i--) {
            ::Window candidate = allDisplayWindows[i];
            XWindowAttributes attrs;
            if (XGetWindowAttributes(display, candidate, &attrs) && (attrs.map_state == IsViewable)) {                
                // Coordinate conversion and hit test
                int x = 0;
                int y = 0;
                ::Window dummy = None;
                if (XTranslateCoordinates(display, candidate, root, 0, 0, &x, &y, &dummy)) {                
                    if (rootX >= (x - attrs.border_width) && 
                        rootX < (x + attrs.width + attrs.border_width) &&
                        rootY >= (y - attrs.border_width) && 
                        rootY < (y + attrs.height + attrs.border_width)) {
                        result = candidate;
                        break;
                    }
                }
            }
        }
    }
    return result;
}

/** Activate the specified window (raise to front and acquire focus)
 * @param display An already opened X11 connection
 * @param window  Target window ID
 * @param force   Whether to force activation (ignore focus policy)
 * @return        Returns 1 on success, 0 on failure
 */
static int ActivateX11Window(Display* display, ::Window window, int force) 
{
    if ((display == nullptr) || (window == None)) {
        return 0;
    }

    // Get current window attributes
    ::XWindowAttributes currentAttrs;
    if (!::XGetWindowAttributes(display, window, &currentAttrs)) {
        return 0;
    }

    // Get the root window and the necessary atoms
    ::Window root = RootWindow(display, DefaultScreen(display));
    Atom wm_active = XInternAtom(display, "_NET_ACTIVE_WINDOW", False);
    Atom wm_supported = XInternAtom(display, "_NET_SUPPORTED", False);
    Atom wm_protocols = XInternAtom(display, "WM_PROTOCOLS", False);
    Atom wm_take_focus = XInternAtom(display, "WM_TAKE_FOCUS", False);
    
    // Check whether the window manager supports the _NET_ACTIVE_WINDOW protocol
    Atom actual_type = None;
    int format = 0;
    unsigned long num_items = 0;
    unsigned long bytes_after = 0;
    unsigned char *prop = nullptr;
    int supports_netwm = 0;
    
    if (wm_active && (::XGetWindowProperty(display, root, wm_supported, 0, 1024, False,
                                           XA_ATOM, &actual_type, &format, &num_items, &bytes_after, &prop) == Success) &&
        (actual_type == XA_ATOM) && (format == 32) && (prop != nullptr)) {
        Atom *supported = (Atom*)prop;
        for (unsigned long i = 0; i < num_items; i++) {
            if (supported[i] == wm_active) {
                supports_netwm = 1;
                break;
            }
        }
    }
    if (prop != nullptr) {
        XFree(prop);
        prop = nullptr;
    }
    
    // 1. Use the _NET_ACTIVE_WINDOW protocol to request the window manager to activate the window (preferred method)
    if (supports_netwm) {
        XClientMessageEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.type = ClientMessage;
        ev.window = window;         // Window to activate
        ev.message_type = wm_active;
        ev.format = 32;
        ev.data.l[0] = 1;           //source indication: application
        ev.data.l[1] = CurrentTime; // Timestamp
        ev.data.l[2] = None;        // Currently active window (unknown)
        ev.data.l[3] = 0;
        ev.data.l[4] = 0;
        
        ::XSendEvent(display, root, False, 
                     SubstructureRedirectMask | SubstructureNotifyMask,
                     (XEvent*)&ev);
        ::XFlush(display);
        return 1;
    }
    
    // 2. If the window manager does not support EWMH, fall back to Xlib
    if (wm_protocols && wm_take_focus) {
        XClientMessageEvent ev;
        memset(&ev, 0, sizeof(ev));
        ev.type = ClientMessage;
        ev.window = window;
        ev.message_type = wm_protocols;
        ev.format = 32;
        ev.data.l[0] = wm_take_focus;
        ev.data.l[1] = CurrentTime;
        
        ::XSendEvent(display, window, False, 0, (XEvent*)&ev);
    }
    if (currentAttrs.map_state != IsViewable) {
        ::XMapRaised(display, window);
    }
    ::XRaiseWindow(display, window);
    if (force) {
        ::XSetInputFocus(display, window, RevertToParent, CurrentTime);
    }
    else {
        ::XSetInputFocus(display, window, RevertToPointerRoot, CurrentTime);
    }
    ::XSync(display, False);
    return 1;
}

bool ClickThrough::ClickThroughWindow(Window* pWindow, const UiPoint& ptMouse)
{
    // Parameter validation
    if (!pWindow || !pWindow->NativeWnd()) {
        return false;
    }

    // Only X11 desktop environments are supported
    if (!VideoDriverUtil::IsX11Session()) {
        // Non-X11 environments such as Wayland do not support window activation; log only once to avoid repeated output
        static bool bLoggedOnce = false;
        if (!bLoggedOnce) {
            bLoggedOnce = true;
            LogUtil::OutputLine("ClickThroughWindow: Current session is Wayland; click-through of the shadow area is implemented by the window input region, so the window is not activated here", false);
        }
        return false;
    }

    Display* display = ::XOpenDisplay(nullptr);
    if (!display) {
        return false;
    }

    // RAII resource management
    struct DisplayCloser {
        Display* d;
        ~DisplayCloser() { if(d) ::XCloseDisplay(d); }
    } closer{display};

    // Get the current window properties
    ::Window x11Window = pWindow->NativeWnd()->GetX11WindowNumber();
    ::XWindowAttributes currentAttrs;
    if (!::XGetWindowAttributes(display, x11Window, &currentAttrs)) {
        return false;
    }

    // Temporarily disable the events of the current window
    ::XSetWindowAttributes newAttrs;
    newAttrs.event_mask = currentAttrs.all_event_masks & ~(ButtonPressMask|ButtonReleaseMask);
    ::XChangeWindowAttributes(display, x11Window, CWEventMask, &newAttrs);
    
    // ptMouse is in screen coordinates, which in X11 are root window coordinates
    const int rootX = ptMouse.x;
    const int rootY = ptMouse.y;

    // Recursively find the visible window under the mouse position
    ::Window targetWindow = FindWindowBelow(display, x11Window, rootX, rootY);

    // Restore the window events
    ::XSetWindowAttributes restoreAttrs;
    restoreAttrs.event_mask = currentAttrs.all_event_masks;
    ::XChangeWindowAttributes(display, x11Window, CWEventMask, &restoreAttrs);

    // Activate the target window
    if ((targetWindow != None) && (targetWindow != x11Window)) {
        // When the window under the mouse is the current window's parent/owner window (WM_TRANSIENT_FOR, typically the main window behind a child window),
        // keep the current state and do not switch the foreground window.
        // Note: do not decide by process, because one process may have multiple independent top-level windows (e.g. a multi-tab browser)
        std::vector<::Window> parentChain;
        GetTransientForChain(display, x11Window, parentChain);
        if (std::find(parentChain.begin(), parentChain.end(), targetWindow) != parentChain.end()) {
            return false;
        }
        int nRet = ActivateX11Window(display, targetWindow, 1);
        if (nRet == 0) {
            LogUtil::OutputLine("ClickThroughWindow: Failed to activate window (_NET_ACTIVE_WINDOW)", false);
        }
        return nRet != 0;
    }
    return false;
}

}//namespace ui

#endif //(DUI_BUILD_FOR_LINUX || DUI_BUILD_FOR_FREEBSD) && !DUI_BUILD_FOR_WAYLAND

// Wayland stubs (no X11 available)
#if defined(DUI_BUILD_FOR_WAYLAND)
namespace ui {

ClickThrough::ClickThrough() {}
ClickThrough::~ClickThrough() {}
bool ClickThrough::ClickThroughWindow(Window* pWindow, const UiPoint& ptMouse) {
    (void)pWindow; (void)ptMouse;
    return false;
}

} // namespace ui
#endif

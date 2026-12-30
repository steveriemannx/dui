#include "dui/Core/ClickThrough.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Utils/LogUtil.h"

#include <dwmapi.h>
#include <algorithm>
#include <vector>

namespace ui
{
ClickThrough::ClickThrough()
{
}

ClickThrough::~ClickThrough()
{
}

/** Checks whether a window is cloaked by DWM (for example, on another virtual desktop, or a suspended UWP application)
*/
static bool IsWindowCloaked(HWND hWnd)
{
    typedef HRESULT (WINAPI *DwmGetWindowAttributeFunc)(HWND, DWORD, PVOID, DWORD);
    static DwmGetWindowAttributeFunc pDwmGetWindowAttribute = nullptr;
    static bool bInited = false;
    if (!bInited) {
        bInited = true;
        HMODULE hDwm = ::GetModuleHandleW(L"dwmapi.dll");
        if (hDwm == nullptr) {
            hDwm = ::LoadLibraryW(L"dwmapi.dll");
        }
        if (hDwm != nullptr) {
            pDwmGetWindowAttribute = (DwmGetWindowAttributeFunc)::GetProcAddress(hDwm, "DwmGetWindowAttribute");
        }
    }
    if (pDwmGetWindowAttribute == nullptr) {
        return false;
    }
    BOOL bCloaked = FALSE;
    if (FAILED(pDwmGetWindowAttribute(hWnd, DWMWA_CLOAKED, &bCloaked, sizeof(bCloaked)))) {
        return false;
    }
    return bCloaked != FALSE;
}

/** Hit-test result */
enum class HitTestResult
{
    kNotHit,        //Did not hit this window; continue searching downward
    kHit,           //Hit this window; search ends
    kOwnerWindow    //Hit the current window's parent/owner window; search ends and there is no need to switch the foreground window
};

/** Gets the parent/owner window chain of the specified window (ordered from nearest to farthest)
* @param [in] hWnd Starting window
* @param [out] ownerChain Parent/owner window chain, excluding the starting window itself
*/
static void GetOwnerWindowChain(HWND hWnd, std::vector<HWND>& ownerChain)
{
    ownerChain.clear();
    if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
        return;
    }
    //Window parent/owner: returns the parent for a child window, or the owner for a top-level window
    HWND hWndOwner = ::GetParent(hWnd);
    //Limit the maximum depth and detect cycles to avoid infinite loops in abnormal cases
    const int32_t kMaxOwnerCount = 32;
    while ((hWndOwner != nullptr) && ::IsWindow(hWndOwner) &&
           (ownerChain.size() < (size_t)kMaxOwnerCount)) {
        if ((hWndOwner == hWnd) ||
            (std::find(ownerChain.begin(), ownerChain.end(), hWndOwner) != ownerChain.end())) {
            break;
        }
        ownerChain.push_back(hWndOwner);
        hWndOwner = ::GetParent(hWndOwner);
    }
}

/** Adds the parent window chain recorded by dui to the parent/owner window chain
* Note: SDL backend popup windows (with the SDL_WINDOW_UTILITY property) use an internal SDL helper window as their owner at the system level,
*       and do not establish a system-level parent/owner relationship with the SDL parent window, so the parent relationship recorded by dui must be added
* @param [in] pWindow Current window
* @param [in,out] ownerChain Parent/owner window chain
*/
static void AddParentWindowChain(const Window* pWindow, std::vector<HWND>& ownerChain)
{
    if (pWindow == nullptr) {
        return;
    }
    HWND hWndParent = nullptr;
    const Window* pParentWindow = pWindow->GetParentWindow();
    //Limit the maximum depth and detect cycles to avoid infinite loops in abnormal cases
    const int32_t kMaxParentCount = 32;
    while ((pParentWindow != nullptr) && (ownerChain.size() < (size_t)kMaxParentCount)) {
        hWndParent = (pParentWindow->NativeWnd() != nullptr) ? pParentWindow->NativeWnd()->GetHWND() : nullptr;
        if ((hWndParent != nullptr) && ::IsWindow(hWndParent) &&
            (std::find(ownerChain.begin(), ownerChain.end(), hWndParent) == ownerChain.end())) {
            ownerChain.push_back(hWndParent);
        }
        pParentWindow = pParentWindow->GetParentWindow();
    }
}

/** Checks whether a window belongs to the current window's parent/owner window chain
*/
static bool IsOwnerWindow(const std::vector<HWND>& ownerChain, HWND hWnd)
{
    return !ownerChain.empty() &&
           (std::find(ownerChain.begin(), ownerChain.end(), hWnd) != ownerChain.end());
}

/** Determines the hit-test result for the specified top-level window at the given screen coordinate
* @param [in] hWnd Top-level window being tested
* @param [in] ownerChain Current window's parent/owner window chain
* @param [in] ptScreen Screen coordinates
*/
static HitTestResult HitTestWindowAtPoint(HWND hWnd, const std::vector<HWND>& ownerChain, const POINT& ptScreen)
{
    if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
        return HitTestResult::kNotHit;
    }
    if (!::IsWindowVisible(hWnd) || ::IsIconic(hWnd)) {
        return HitTestResult::kNotHit;
    }
    if (IsWindowCloaked(hWnd)) {
        //Windows cloaked by DWM (not on the current desktop) do not participate in hit testing
        return HitTestResult::kNotHit;
    }

    RECT rcWindow;
    if (!::GetWindowRect(hWnd, &rcWindow)) {
        return HitTestResult::kNotHit;
    }
    if (!::PtInRect(&rcWindow, ptScreen)) {
        return HitTestResult::kNotHit;
    }

    //When a window region is set, hit testing must use the region
    HRGN hRgn = ::CreateRectRgn(0, 0, 0, 0);
    if (hRgn != nullptr) {
        bool bInWindow = true;
        if (::GetWindowRgn(hWnd, hRgn) != ERROR) {
            //Window region coordinates are relative to the window's top-left corner
            POINT ptWindow;
            ptWindow.x = ptScreen.x - rcWindow.left;
            ptWindow.y = ptScreen.y - rcWindow.top;
            bInWindow = ::PtInRegion(hRgn, ptWindow.x, ptWindow.y) != FALSE;
        }
        ::DeleteObject(hRgn);
        if (!bInWindow) {
            return HitTestResult::kNotHit;
        }
    }

    //Parent/owner window of the current window: typically the main window behind a child window.
    //In this case, keep things as they are without switching the foreground window; also stop searching downward
    //to avoid activating windows of other processes behind it.
    //Note: do not compare by process, because the same process may have multiple independent top-level windows (for example, a tabbed browser)
    if (IsOwnerWindow(ownerChain, hWnd)) {
        //A modal window disables its parent, so this check must come before IsWindowEnabled
        return HitTestResult::kOwnerWindow;
    }

    if (!::IsWindowEnabled(hWnd)) {
        //WindowFromPoint does not hit disabled windows
        return HitTestResult::kNotHit;
    }
    LONG_PTR dwExStyle = ::GetWindowLongPtr(hWnd, GWL_EXSTYLE);
    if ((dwExStyle & WS_EX_TRANSPARENT) != 0) {
        //Windows with mouse click-through enabled do not participate in hit testing
        return HitTestResult::kNotHit;
    }
    if ((dwExStyle & WS_EX_LAYERED) != 0) {
        //Fully transparent layered windows do not participate in hit testing
        BYTE nAlpha = 255;
        DWORD dwFlags = 0;
        COLORREF colorKey = 0;
        if (::GetLayeredWindowAttributes(hWnd, &colorKey, &nAlpha, &dwFlags) &&
            ((dwFlags & LWA_ALPHA) != 0) && (nAlpha == 0)) {
            return HitTestResult::kNotHit;
        }
    }
    return HitTestResult::kHit;
}

/** At the specified screen coordinate, finds the first top-level window that hits directly below the specified top-level window
* @param [in] hWndTop Starting top-level window (search starts from the next Z-order window below it)
* @param [in] ownerChain Current window's parent/owner window chain
* @param [in] ptScreen Screen coordinates
* @param [out] bOwnerWindowBelow Whether the current window's parent/owner window was hit (no need to switch the foreground window when hit)
* @return The other window found, or nullptr if none was found
*/
static HWND FindWindowBelow(HWND hWndTop, const std::vector<HWND>& ownerChain, const POINT& ptScreen,
                            bool& bOwnerWindowBelow)
{
    bOwnerWindowBelow = false;
    if ((hWndTop == nullptr) || !::IsWindow(hWndTop)) {
        return nullptr;
    }
    HWND hWnd = ::GetWindow(hWndTop, GW_HWNDNEXT);
    while ((hWnd != nullptr) && ::IsWindow(hWnd)) {
        HitTestResult result = HitTestWindowAtPoint(hWnd, ownerChain, ptScreen);
        if (result == HitTestResult::kOwnerWindow) {
            bOwnerWindowBelow = true;
            return nullptr;
        }
        if (result == HitTestResult::kHit) {
            return hWnd;
        }
        hWnd = ::GetWindow(hWnd, GW_HWNDNEXT);
    }
    return nullptr;
}

bool ClickThrough::ClickThroughWindow(Window* pWindow, const UiPoint& ptMouse)
{
    if ((pWindow == nullptr) || (pWindow->NativeWnd() == nullptr)) {
        return false;
    }
    HWND hWnd = pWindow->NativeWnd()->GetHWND();
    if ((hWnd == nullptr) || !::IsWindow(hWnd)) {
        return false;
    }

    //ptMouse is in screen coordinates
    POINT ptScreen;
    ptScreen.x = ptMouse.x;
    ptScreen.y = ptMouse.y;

    //Start searching from the clicked window: do not use GetAncestor(hWnd, GA_ROOT),
    //because the window may be a child window; in that case GA_ROOT returns the host window, which would start the downward search from the host window and give an incorrect result
    HWND hWndSelf = hWnd;

    //Current window's parent/owner window chain (includes parent windows recorded by dui; an SDL popup's system-level owner is not its parent window)
    std::vector<HWND> ownerChain;
    GetOwnerWindowChain(hWndSelf, ownerChain);
    AddParentWindowChain(pWindow, ownerChain);

    HWND hWndUnder = ::WindowFromPoint(ptScreen);
    bool bOwnerWindowBelow = false;
    if ((hWndUnder != nullptr) &&
        ((hWndUnder == hWndSelf) || ::IsChild(hWndSelf, hWndUnder) ||
         (::GetAncestor(hWndUnder, GA_ROOT) == hWndSelf))) {
        //On Windows 10/11, setting only WS_EX_TRANSPARENT (without WS_EX_LAYERED) does not make WindowFromPoint
        //skip the window; in that case WindowFromPoint still returns the current window.
        //In this situation, search in Z-order for the first window directly below the current window that hits at that point
        hWndUnder = FindWindowBelow(hWndSelf, ownerChain, ptScreen, bOwnerWindowBelow);
    }
    else if (hWndUnder != nullptr) {
        //If WindowFromPoint hits the current window's parent/owner window (for example, the main window behind a child window),
        //there is also no need to switch the foreground window
        HWND hWndUnderRoot = ::GetAncestor(hWndUnder, GA_ROOT);
        if ((hWndUnderRoot != nullptr) && IsOwnerWindow(ownerChain, hWndUnderRoot)) {
            bOwnerWindowBelow = true;
        }
    }

    if (bOwnerWindowBelow) {
        //Below the mouse is the current window's parent/owner window: keep things as they are without switching the foreground window
        return false;
    }
    if ((hWndUnder == nullptr) || !::IsWindow(hWndUnder)) {
        return false;
    }

    //Get the top-level window that owns the window under the mouse:
    //do not walk upward with GetParent, because for top-level windows with an Owner (for example, popups and dialogs) it returns the Owner, activating the wrong window
    HWND hWndTarget = ::GetAncestor(hWndUnder, GA_ROOT);
    if ((hWndTarget == nullptr) || !::IsWindow(hWndTarget)) {
        hWndTarget = hWndUnder;
    }
    if (hWndTarget == hWndSelf) {
        return false;
    }
    if (::IsHungAppWindow(hWndTarget)) {
        //When the target window is not responding, attaching thread input may block the current thread too
        return false;
    }

    //When activating a window across threads, thread input must be attached first, otherwise activation fails
    DWORD dwThreadId = ::GetWindowThreadProcessId(hWnd, nullptr);
    DWORD dwUnderThreadId = ::GetWindowThreadProcessId(hWndTarget, nullptr);
    bool bAttached = (dwThreadId != 0) && (dwUnderThreadId != 0) && (dwThreadId != dwUnderThreadId);
    if (bAttached) {
        ::AttachThreadInput(dwThreadId, dwUnderThreadId, TRUE);
    }
    BOOL bRet = ::SetForegroundWindow(hWndTarget);
    if (bAttached) {
        ::AttachThreadInput(dwThreadId, dwUnderThreadId, FALSE);
    }
    if (bRet == FALSE) {
        LogUtil::OutputLine("ClickThroughWindow: failed to activate window (SetForegroundWindow)");
    }
    return bRet != FALSE;
}

}//namespace ui

#endif //DUI_BUILD_FOR_WIN

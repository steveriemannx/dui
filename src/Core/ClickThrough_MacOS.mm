#include "dui/Core/ClickThrough.h"
#include "dui/Core/Window.h"

#ifdef DUI_BUILD_FOR_MACOS
#import <Cocoa/Cocoa.h>
#import <CoreGraphics/CoreGraphics.h>
#include <ApplicationServices/ApplicationServices.h>
#include <AppKit/AppKit.h>
#include <CoreFoundation/CoreFoundation.h>
#include "dui/Utils/LogUtil.h"

namespace ui
{
ClickThrough::ClickThrough()
{
}

ClickThrough::~ClickThrough()
{
}

/** Activate the specified application
* Note: NSRunningApplication has no activate method (macOS 14 added NSApplication.activate),
*      so activateWithOptions must be used here; it is available on all versions (from 14 onward the option is ignored but the API is still valid)
*/
static void MacOS_ActivateApplication(NSRunningApplication* app)
{
    if (app == nil) {
        return;
    }
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    [app activateWithOptions:NSApplicationActivateIgnoringOtherApps];
#pragma clang diagnostic pop
}

/** Activate the window with the specified window number
* Other windows of the same process are raised directly; windows of other processes are brought to the front by activating their owning application
* @return Returns true on success
*/
static bool MacOS_ActivateWindowByNumber(NSInteger windowNumber) 
{
    if (windowNumber == 0) {
        return false;
    }
    
    CFArrayRef windowList = CGWindowListCopyWindowInfo(kCGWindowListOptionOnScreenOnly | kCGWindowListExcludeDesktopElements, kCGNullWindowID);    
    if (!windowList) {
        return false;
    }
    
    BOOL found = NO;
    pid_t targetPID = 0;
    CFIndex count = CFArrayGetCount(windowList);
    
    for (CFIndex i = 0; i < count; i++) {
        CFDictionaryRef info = (CFDictionaryRef)CFArrayGetValueAtIndex(windowList, i);
        CFNumberRef idRef = (CFNumberRef)CFDictionaryGetValue(info, kCGWindowNumber);
        
        NSInteger currentID;
        if (idRef && CFNumberGetValue(idRef, kCFNumberNSIntegerType, &currentID) && (currentID == windowNumber)) {
            
            CFNumberRef pidRef = (CFNumberRef)CFDictionaryGetValue(info, kCGWindowOwnerPID);
            if (pidRef) {
                CFNumberGetValue(pidRef, kCFNumberIntType, &targetPID);
            }            
            found = YES;
            break;
        }
    }
    CFRelease(windowList);
    
    if (!found || (targetPID == 0)) {
        return false;
    }

    if (targetPID == [[NSProcessInfo processInfo] processIdentifier]) {
        // Other windows of the current process: activating the application will not raise the specified window, so raise it directly
        for (NSWindow* window in [NSApp windows]) {
            if ([window windowNumber] == windowNumber) {
                [window makeKeyAndOrderFront:nil];
                return true;
            }
        }
        return false;
    }

    NSRunningApplication *app = [NSRunningApplication runningApplicationWithProcessIdentifier:targetPID];
    if (app == nil) {
        return false;
    }
    MacOS_ActivateApplication(app);
    return true;
}

bool ClickThrough::ClickThroughWindow(Window* pWindow, const UiPoint& /*ptMouse*/)
{
    if (pWindow == nullptr) {
        return false;
    }
    
    // Get the native window handle
    NSWindow* pNSWindow = (NSWindow*)pWindow->NativeWnd()->GetNSWindow();
    if (pNSWindow == nullptr) {
        return false;
    }
    
    // The window being processed
    NSWindow* currentWindow = pNSWindow;

    // Calling AppKit APIs may throw exceptions (e.g. an API is unavailable on a particular OS version),
    // so catch them uniformly here to avoid exceptions propagating into C++ code and terminating the process
    @try {
        // Use the current mouse position as screen coordinates: windowNumberAtPoint: expects Cocoa screen coordinates
        // (origin at the bottom-left of the main screen); these coordinates are independent of dui window coordinate units and DPI scaling, avoiding conversion errors
        NSPoint screenPoint = [NSEvent mouseLocation];

        // Limited by the current window, query only windows below the current window (the current window is excluded from hit-testing)
        NSInteger currentWindowNumber = [currentWindow windowNumber];
        NSInteger windowNumber = 0;
        if (currentWindowNumber != 0) {
            windowNumber = [NSWindow windowNumberAtPoint:screenPoint
                               belowWindowWithWindowNumber:currentWindowNumber];
        }
        if (windowNumber == 0) {
            // Fallback: temporarily make the current window ignore mouse events and query again (e.g. when the current window is not in the window server's Z-order)
            BOOL originalIgnoresMouseEvents = [currentWindow ignoresMouseEvents];
            [currentWindow setIgnoresMouseEvents:YES];
            windowNumber = [NSWindow windowNumberAtPoint:screenPoint
                               belowWindowWithWindowNumber:0];
            [currentWindow setIgnoresMouseEvents:originalIgnoresMouseEvents];
        }
        if (windowNumber == currentWindowNumber) {
            // No other window below the current window was found
            windowNumber = 0;
        }

        // If another window was clicked, activate that window
        if (windowNumber != 0) {
            bool bActivated = MacOS_ActivateWindowByNumber(windowNumber);
            if (!bActivated) {
                LogUtil::OutputLine("ClickThroughWindow: Failed to activate window (NSRunningApplication)");
            }
            return bActivated;
        }
    }
    @catch (NSException* exception) {
        (void)exception;
        LogUtil::OutputLine("ClickThroughWindow: Exception occurred (NSException)");
    }
    return false;
}

}//namespace ui

#endif //DUI_BUILD_FOR_MACOS

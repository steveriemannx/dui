#ifndef UI_CORE_NATIVE_WINDOW_WINDOWS_H_
#define UI_CORE_NATIVE_WINDOW_WINDOWS_H_

#include "dui/Core/NativeWindowShadow.h"
#include "dui/Core/INativeWindow.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Utils/FilePath.h"

#if defined (DUI_BUILD_FOR_WIN)

#include "dui/dui_config_windows.h"
#include <memory>
#include <oleidl.h>

namespace ui {

class WindowDropTarget;
class Control;

/** Windows platform implementation of the window functionality
*/
class DUI_API NativeWindow_Windows
{
public:
    explicit NativeWindow_Windows(INativeWindow* pOwner);
    NativeWindow_Windows(const NativeWindow_Windows& r) = delete;
    NativeWindow_Windows& operator=(const NativeWindow_Windows& r) = delete;
    ~NativeWindow_Windows();

public:
    /** Create the window
    * @param [in] pParentWindow The parent window
    * @param [in] createParam The parameters required to create the window
    * @param [in] createAttributes The relevant Window attributes in the XML file
    */
    bool CreateWnd(NativeWindow_Windows* pParentWindow,
                  const WindowCreateParam& createParam,
                  const WindowCreateAttributes& createAttributes);

    /** Shows the modal window
    * @param [in] pParentWindow Parent window
    * @param [in] createParam Parameters required to create the window
    * @param [in] createAttributes Relevant Window attributes in the XML file
    * @param [in] bCloseByEsc Whether to close the window when ESC is pressed
    * @param [in] bCloseByEnter Whether to close the window when Enter is pressed
    * @return Return value when the window exits; returns -1 on failure
    */
    int32_t DoModal(NativeWindow_Windows* pParentWindow,
                    const WindowCreateParam& createParam,
                    const WindowCreateAttributes& createAttributes,
                    bool bCloseByEsc = true,
                    bool bCloseByEnter = false);

    /** Set whether a modal window passes the Enter key through to its window procedure
    *   (only for windows whose focused button must respond to Enter, such as MessageBoxWnd).
    *   By default IsDialogMessage converts Enter into WM_COMMAND IDOK, so the window procedure
    *   never receives WM_KEYDOWN. After the window is registered through this interface,
    *   IsDialogMessageDui passes VK_RETURN through for it and the window procedure handles it.
    * @param [in] hWnd The window handle, which must be valid
    * @param [in] bPassthrough true = pass the Enter key through, false = restore the default
    *             behaviour (the window is removed from the set)
    */
    static void SetEnterKeyPassthrough(HWND hWnd, bool bPassthrough);

    /** Create a child window (a non-popup child window)
    * @param [in] pParentWindow The parent window
    * @param [in] nX The X coordinate of the child window (relative to the parent window)
    * @param [in] nY The Y coordinate of the child window (relative to the parent window)
    * @param [in] nWidth The width of the child window
    * @param [in] nHeight The height of the child window
    */
    bool CreateChildWnd(NativeWindow_Windows* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight);

    /** Get the Windows handle to which the window belongs
    */
    HWND GetHWND() const;

    /** Get the window handle of the native implementation
    */
    void* GetWindowHandle() const;

    /** Whether it has a valid window handle
    */
    bool IsWindow() const;

    /** Re-apply the current OS shadow state (e.g. after the window style or
     *  state was restored)
    */
    void RefreshSystemShadow();

    /** Clear the window region so the DWM shadow/rounding is visible (a window
     *  region disables the DWM shadow)
    */
    void ClearWindowRgnForSystemShadow();

    /** Whether the current window is a child window (a child window that is not a popup window type; for the Windows system, it is a window with only the WS_CHILD style)
    */
    bool IsChildWindow() const;

    /** Set or modify the parent window
    */
    bool SetParentWindow(NativeWindow_Windows* pParentWindow);

    /** Get the handle of the resource
    * @return By default, returns the handle of the current process exe
    */
    HMODULE GetResModuleHandle() const;

    /** Get the drawing area DC
    */
    HDC GetPaintDC() const;

public:
    /** Close the window asynchronously; after the function returns, the IsClosing() state is true
    * @param [in] nRet The close parameter; see: enum WindowCloseParam
    */
    void CloseWnd(int32_t nRet = kWindowCloseNormal);

    /** Close the window synchronously
    */
    void Close();

    /** Whether it is about to close
    */
    bool IsClosingWnd() const;

    /** Get the window close parameter
    * @return See enum WindowCloseParam; it may also be a custom value
    */
    int32_t GetCloseParam() const;

public:
    /** Sets whether this is a layered window (WS_EX_LAYERED)
    *   When called before window creation, this setting is written into the window creation parameters and takes precedence over the XML configuration during creation;
    *   When called after window creation, internal state is updated only after the system window style is set successfully.
    * @param [in] bIsLayeredWindow true to set as a layered window, otherwise set as a non-layered window
    * @param [in] bRedraw Whether to redraw the window (after an attribute change, the UI may display incorrectly if not redrawn)
    */
    bool SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw);

    /** Whether this is a layered window
    * @note After window creation, this value stays consistent with WS_EX_LAYERED in the window's actual extended style
    */
    bool IsLayeredWindow() const;

    /** Set the window transparency (only valid when IsLayeredWindow() is true)
    * @param [in] nAlpha The transparency value [0, 255]; when nAlpha is 0, the window is fully transparent. When nAlpha is 255, the window is opaque.
    *             This parameter is used as a parameter in the UpdateLayeredWindow function.
    */
    void SetLayeredWindowAlpha(int32_t nAlpha);

    /** Gets the window transparency (valid only when IsLayeredWindow() is true)
    * @return Returns the transparency value [0, 255]; 0 means fully transparent, 255 means opaque
    */
    uint8_t GetLayeredWindowAlpha() const;

    /** Sets the window opacity (valid only when IsLayeredWindow() is true; this function does not automatically set the layered window attribute, which is the caller's responsibility)
    * @param [in] nAlpha Opacity value [0, 255]; when nAlpha is 0, the window is fully transparent. When nAlpha is 255, the window is opaque.
    *             This parameter is used as the bAlpha parameter in SetLayeredWindowAttributes.
    */
    void SetLayeredWindowOpacity(int32_t nAlpha);

    /** Gets the window opacity (valid only when IsLayeredWindow() is true)
    * @return Returns the opacity value [0, 255]; 0 means fully transparent, 255 means opaque
    */
    uint8_t GetLayeredWindowOpacity() const;

    /** Sets whether to use the system title bar (whether the setting succeeded can be queried via IsUseSystemCaption; the system title bar is unsupported in some cases and the setting will fail)
     * @param [in] bUseSystemCaption true to use the system title bar, false not to use it
     * @param [in] bTrigerChangedCallback true to trigger the callback function, false not to trigger it
     */
    void SetUseSystemCaption(bool bUseSystemCaption, bool bTrigerChangedCallback);

    /** Get whether the system title bar is used
    */
    bool IsUseSystemCaption() const;

public:
    /** Operations to show, hide, maximize, restore, and minimize the window
     * @param [in] nCmdShow The command to show or hide the window
    */
    bool ShowWindow(ShowWindowCommands nCmdShow);

    /** Show the modal dialog (the parent window is specified at creation time)
    */
    void ShowModalFake(NativeWindow_Windows* pParentWindow);

    /** The modal dialog is closed; synchronize the state
    */
    void OnCloseModalFake(NativeWindow_Windows* pParentWindow);

    /** Whether it is a simulated modal display window (a window shown via the ShowModalFake function)
    */
    bool IsFakeModal() const;

    /** Whether it is modal dialog mode (a dialog window shown via the DoModal function)
    */
    bool IsDoModal() const;

    /** Center the window, supporting extended screens
    */
    void CenterWindow();

    /** Whether to set the window as a topmost window
    * @param [in] bOnTop true means set as a topmost window, false means cancel the topmost window
    */
    void SetWindowAlwaysOnTop(bool bOnTop);

    /** Determine whether the current window is a topmost window
    * @return true means the current window is topmost, false means it is not topmost
    */
    bool IsWindowAlwaysOnTop() const;

    /** Set the window as the foreground window
    */
    bool SetWindowForeground();

    /** Whether the current window is the foreground window
    */
    bool IsWindowForeground() const;

    /** Set the window as the focus window
    */
    bool SetWindowFocus();

    /** Make the window lose focus
    */
    bool KillWindowFocus();

    /** Whether the current window is the input focus window
    */
    bool IsWindowFocused() const;

    /** Whether the current window is active (foreground active window)
    * @note This interface only queries the active window of the current thread, for diagnostics/fallback use
    */
    bool IsWindowActive() const;

    /** Checks and ensures the current window is the focus window
    */
    void CheckSetWindowFocus();

    /** Whether the window is a "no-activate" window (created with WS_EX_NOACTIVATE)
    */
    bool IsWindowNoActivate() const;

    /** Posts a message to the message queue
    * @param [in] uMsg Message type
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @return Returns the window's processing result for the message
    */
    LRESULT PostMsg(UINT uMsg, WPARAM wParam = 0, LPARAM lParam = 0L);

    /** Send a quit message to the message queue
    * @param [in] nExitCode The exit code
    */
    static void PostQuitMsg(int32_t nExitCode);

public:
    /** Make the window enter fullscreen state
    */
    bool EnterFullscreen();

    /** Make the window exit fullscreen state (by default, exiting fullscreen when the ESC key is pressed)
    */
    bool ExitFullscreen();

    /** Whether the window is in the maximized state
    */
    bool IsWindowMaximized() const;

    /** Whether the window supports maximizing
    *  Criteria: the window has the WS_MAXIMIZEBOX style (and is not a child window);
    *  fixed-size windows (non-resizable) lack WS_MAXIMIZEBOX, and the maximize button in the system title bar is also grayed out.
    *  Note: this check is static (no side effects); windows already in fullscreen state do not participate in this check
    *        (when entering fullscreen, WS_MAXIMIZEBOX is retained in the window style).
    *        Fullscreen capability differs from maximizing; see IsWindowFullscreenSupported().
    *  Note: the Windows backend does not block ShowWindow(kSW_SHOW_MAXIMIZED/kSW_RESTORE) based on capability:
    *        SW_MAXIMIZE does not depend on WS_MAXIMIZEBOX, and the maximized state matches the actual state,
    *        so this interface is mainly for querying capability and upper-layer (button state) decisions,
    *        additionally, dui adds WS_MAXIMIZEBOX according to "whether a maximize button exists",
    *        so windows with a maximize button usually return true.
    */
    bool IsWindowMaximizable() const;

    /** Whether the window supports fullscreen
    *  Criteria: any non-embedded child window can go fullscreen (fullscreen changes window style and position, does not depend on WS_MAXIMIZEBOX;
    *  fixed-size windows and popup windows can all go fullscreen normally).
    *  Note: this check is static (no side effects); windows already in fullscreen state return true directly.
    */
    bool IsWindowFullscreenSupported() const;

    /** Whether the window is minimized
    */
    bool IsWindowMinimized() const;

    /** Whether the window is in the fullscreen state
    */
    bool IsWindowFullscreen() const;

    /** Opt in to the platform-native fullscreen transition (macOS Spaces
    * fullscreen with the auto-hiding title bar and traffic lights).
    */
    void SetNativeFullscreenEnabled(bool bEnabled);

    /** Whether the platform-native fullscreen transition is enabled
    */
    bool IsNativeFullscreenEnabled() const;

    /** Set the Enable state of the window
    * @param [in] bEnable true means set to the Enable state, false means set to the disable state
    */
    bool EnableWindow(bool bEnable);

    /** Get the Enable state of the window
    */
    bool IsWindowEnabled() const;

    /** Whether the window is visible
    */
    bool IsWindowVisible() const;

public:
    /** Sets the window position (a thin wrapper around the ::SetWindowPos API, with no internal DPI scaling)
    * @param [in] pInsertAfterWindow Reference window for the insertion position, corresponding to the hWndInsertAfter option of SetWindowPos
    * @param [in] insertAfterFlag Insertion position flag used when the reference window is empty; see the InsertAfterFlag enum
    * @param [in] X X coordinate of the window
    * @param [in] Y Y coordinate of the window
    * @param [in] cx Width of the window
    * @param [in] cy Height of the window
    * @param [in] uFlags See the enum WindowPosFlags options
    */
    bool SetWindowPos(const NativeWindow_Windows* pInsertAfterWindow,
                      InsertAfterFlag insertAfterFlag,
                      int32_t X, int32_t Y, int32_t cx, int32_t cy, uint32_t uFlags);

    /** Set the position and size of the window
    * @param [in] X The X coordinate of the window
    * @param [in] Y The Y coordinate of the window
    * @param [in] nWidth The width of the window
    * @param [in] nHeight The height of the window
    * @param [in] bRepaint Whether to repaint the window
    */
    bool MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint);

    /** Set the window icon (supports the *.ico format; other formats are also supported, but the ICO format is recommended)
    *  @param [in] iconFilePath The path of the ico file (absolute path)
    */
    bool SetWindowIcon(const FilePath& iconFilePath);

    /** Set the window icon (supports the *.ico format; other formats are also supported, but the ICO format is recommended)
    *  @param [in] iconFileData The data of the icon file
    *  @param [in] iconFileName The file name with the extension, used to identify the image type
    */
    bool SetWindowIcon(const std::vector<uint8_t>& iconFileData, const std::string& iconFileName);

    /** Set the window title bar text
    * @param [in] strText The window title bar text
    */
    void SetText(const std::string& strText);

    /** Get the window title bar text
    */
    std::string GetText() const;

    /** Sets the maximum window size (width and height; not DPI-adjusted internally, DPI adaptation is the caller's responsibility)
    * @param [in] szMaxWindow Maximum width and height of the window; a value of 0 means no limit
    */
    void SetWindowMaximumSize(const UiSize& szMaxWindow);

    /** Gets the maximum window size (width and height)
    */
    const UiSize& GetWindowMaximumSize() const;

    /** Sets the minimum window size (width and height; not DPI-adjusted internally, DPI adaptation is the caller's responsibility)
    * @param [in] szMinWindow Minimum width and height of the window; a value of 0 means no limit
    */
    void SetWindowMinimumSize(const UiSize& szMinWindow);

    /** Gets the minimum window size (width and height)
    */
    const UiSize& GetWindowMinimumSize() const;

public:
    /** Sets capturing so that the mouse capture target is the current drawing window
    */
    void SetCapture();

    /** Release the capture when the window no longer needs mouse input
    */
    void ReleaseCapture();

    /** Determine whether the mouse input is currently captured
    */
    bool IsCaptured() const;

    /** Set the shape of the window to a rounded rectangle
    * @param [in] rcWnd The region to set as the RGN, in screen coordinates
    * @param [in] rx The width of the rounded corner; its value cannot be 0
    * @param [in] ry The height of the rounded corner; its value cannot be 0
    * @param [in] bRedraw Whether to repaint
    */
    bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw);

    /** Sets the window shape to a rectangle
    * @param [in] rcWnd The region to set as the RGN, in screen coordinates
    * @param [in] bRedraw Whether to repaint
    */
    bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw);

    /** Clears the window shape setting and restores the system default shape
    * @param [in] bRedraw Whether to repaint
    */
    void ClearWindowRgn(bool bRedraw);

    /** Sends a repaint message
    * @param [in] rcItem The repaint range, in client coordinates
    */
    void Invalidate(const UiRect& rcItem);

    /** Updates the window and repaints
    */
    bool UpdateWindow() const;

    /** Keeps the parent window active
    */
    void KeepParentActive();

    /** Gets the client area rectangle of the current window
    * @param [out] rcClient Returns the client area coordinates of the window
    */
    void GetClientRect(UiRect& rcClient) const;

    /** Gets the window rect of the current window
    * @param [out] rcWindow Returns the screen coordinates of the window top-left and bottom-right corners
    */
    void GetWindowRect(UiRect& rcWindow) const;

    /** Converts screen coordinates to the client coordinates of the current window
    * @param [out] pt Returns the client coordinates
    */
    void ScreenToClient(UiPoint& pt) const;

    /** Converts the client coordinates of the current window to screen coordinates
    * @param [out] pt Returns the screen coordinates
    */
    void ClientToScreen(UiPoint& pt) const;

    /** Gets the current mouse coordinates
    * @param [out] pt Returns the screen coordinates
    */
    void GetCursorPos(UiPoint& pt) const;

    /** Gets the monitor rectangle of the monitor containing the specified window
    * @param [out] rcMonitor The monitor rectangle
    */
    bool GetMonitorRect(UiRect& rcMonitor) const;

    /** Gets the work area rectangle of the current primary monitor
    * @param [out] rcWork Returns the primary screen coordinates
    */
    static bool GetPrimaryMonitorWorkRect(UiRect& rcWork);

    /** Gets the work area rectangle of the monitor containing the current window, in virtual screen coordinates.
        Note that if the monitor is not the primary monitor, some rectangle coordinates may be negative.
    * @param [out] rcWork Returns the screen coordinates
    */
    bool GetMonitorWorkRect(UiRect& rcWork) const;

    /** Gets the work area rectangle of the monitor containing the given point, in virtual screen coordinates.
        Note that if the monitor is not the primary monitor, some rectangle coordinates may be negative.
    * @param [out] pt The input is in screen coordinates
    * @param [out] rcWork Returns the screen coordinates
    */
    bool GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const;

    /** Gets the last mouse coordinates
    */
    const UiPoint& GetLastMousePos() const;

    /** Sets the last mouse coordinates
    */
    void SetLastMousePos(const UiPoint& pt);

    /** Gets the window interface at a point
    * @param [in] pt A point in screen coordinates
    * @param [in] bIgnoreChildWindow true to ignore child windows, false to not ignore them
    */
    INativeWindow* WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow = false);

    /** Sets whether the snap layout menu is supported (a Windows 11 feature: hover over the maximize button or press Win + Z to access snap layouts easily).
    *   This feature is enabled by default.
    * @param [in] bEnable true to enable, false to disable
    */
    void SetEnableSnapLayoutMenu(bool bEnable);

    /** Determines whether the snap layout menu is supported (only Windows 11 and later)
    */
    bool IsEnableSnapLayoutMenu() const;

    /** Sets whether the system window menu is shown when right-clicking the title bar (allows resizing the window, closing it, etc.)
    * @param [in] bEnable true to enable, false to disable
    */
    void SetEnableSysMenu(bool bEnable);

    /** Gets whether the system window menu is shown when right-clicking the title bar
    */
    bool IsEnableSysMenu() const;

public:
    /** Sets the system window activation hotkey; after registration, pressing it automatically activates this window
    * @param [in] wVirtualKeyCode Virtual key code, e.g. kVK_DOWN etc. See: https://learn.microsoft.com/windows/win32/inputdev/virtual-key-codes
    *             If wVirtualKeyCode is 0, the managed window activation hotkey is cancelled
    * @param [in] wModifiers Hotkey modifier flags, see the HotKeyModifiers enum
    * @return Return value description:
       -1: The function was unsuccessful; the hotkey is invalid.
        0: The function was unsuccessful; the window is invalid.
        1: The function succeeded, and no other window has the same hotkey.
        2: The function succeeded, but another window already has the same hotkey.
    */
    int32_t SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers);

    /** Gets the system window activation hotkey
    * @param [out] wVirtualKeyCode Virtual key code, e.g. kVK_DOWN etc.
    * @param [out] wModifiers Hotkey modifier flags, see the HotKeyModifiers enum
    * @return false means no window activation hotkey was registered; otherwise one was registered
    */
    bool GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const;

    /** Registers a system global hotkey; after successful registration, pressing it sends the window a WM_HOTKEY message
    * @param [in] wVirtualKeyCode Virtual key code, e.g. kVK_DOWN etc.
    * @param [in] wModifiers Hotkey modifier flags, see the HotKeyModifiers enum
    * @param [in] id Command ID; the application must specify an ID in the range 0x0000 to 0xBFFF.
                  To avoid conflicts with hotkey identifiers defined by other shared DLLs, a DLL should use the GlobalAddAtom function to obtain hotkey identifiers.
    */
    bool RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id);

    /** Unregisters the system global hotkey
    * @param [in] id The command ID, i.e. the ID used when registering
    */
    bool UnregisterHotKey(int32_t id);

    /** Cleans up the window resources
    */
    void ClearNativeWindow();

public:
    /** Calls the system default window procedure; a wrapper around the CallWindowProc API
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @return Returns the message processing result
    */
    LRESULT CallDefaultWindowProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** Sets the input method on/off state (turning it off and on preserves the previous input method state)
    * @param [in] bOpen true to enable the input method, false to disable it
    */
    void SetImeOpenStatus(bool bOpen);

    /** Sets the input region
    * @param [in] rect The text input rectangle
    * @param [in] nCursor The text input position (offset relative to rect.left)
    */
    void SetTextInputArea(const UiRect* rect, int32_t nCursor);

    /** Sets whether drag-and-drop is allowed
    * @param [in] bEnable true to allow drag-and-drop, false to disallow it
    */
    void SetEnableDragDrop(bool bEnable);

    /** Checks whether drag-and-drop operations are allowed
    */
    bool IsEnableDragDrop() const;

    /** Gets the control interface at the specified coordinates
    * @param [in] pt A point in client coordinates
    */
    Control* FindControl(const UiPoint& pt) const;

    /** Whether the window needs to be centered when creating the window
    */
    bool NeedCenterWindowAfterCreated() const;

public:
    /** Whether the system supports system-level window shadows (checks only system capability: whether DWM composition is enabled)
    * @note This function does not check whether a specific window can show a system shadow; use IsSystemShadowSupported() for window-level checks
    */
    static bool IsSystemShadowSupportedBySystem();

    /** Whether the current window supports system-level window shadows
    *   Criteria: the system supports it (DWM composition enabled), it is not a child window,
    *             and the window style contains WS_THICKFRAME or a full WS_CAPTION (DWM only draws shadows for windows with a non-client frame).
    *   If the window has not been created yet, this is judged by system capability (after creation, the window attribute application flow re-derives it from the actual style).
    */
    bool IsSystemShadowSupported() const;

    /** Whether system-level window shadows are currently in use (supported and enabled)
    */
    bool IsSystemShadowEnabled() const;

    /** Sets the system-level window shadow
    */
    bool SetSystemShadowType(NativeWindowShadowType nativeShadowType);

    /** Gets the system-level window shadow
    */
    NativeWindowShadowType GetSystemShadowType() const;

    /** Gets the border line width of the system shadow (visual border line)
    */
    int32_t GetSystemShadowFrameBorderSize() const;

private:
    /** The window procedure
    * @param [in] hWnd The window handle
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @return Returns the message processing result
    */
    static LRESULT CALLBACK __WndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** The window procedure (the entry function of the modal dialog)
    * @param [in] hWnd The window handle
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @return Returns the message processing result
    */
    static INT_PTR CALLBACK __DialogProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** The window procedure (modal dialog)
    * @param [in] hWnd The window handle
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @return Returns the message processing result
    */
    static LRESULT CALLBACK __DialogWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** The window message handler; the first handler entered after a message is received from the system
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @return Returns the result of processing the message
    */
    LRESULT WindowMessageProc(UINT uMsg, WPARAM wParam, LPARAM lParam);

    /** The internal handler of window messages
     * @param [in] uMsg The message
     * @param [in] wParam The additional parameter of the message
     * @param [in] lParam The additional parameter of the message
     * @param[out] bHandled Whether the message has been handled. Returning true means the message has been successfully handled and does not need to be passed to the window procedure; returning false means the message continues to be passed to the window procedure
     * @return Returns the result of processing the message
    */
    LRESULT ProcessInternalMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    //Partial NC message handlers, to implement basic functionality
    LRESULT OnActivateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnNcActivateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnNcCalcSizeMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnNcHitTestMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    //Some message handlers, to implement basic functionality
    LRESULT OnGetMinMaxInfoMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnEraseBkGndMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnDisplayChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnDpiChangedMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnWindowPosChangingMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    // Control notification, command, and control color message handlers
    LRESULT OnNotifyMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnCommandMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnCtlColorMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    // Pointer and touch message handlers
    LRESULT OnPointerMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnTouchMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    // Window creation and initialization message handlers
    LRESULT OnCreateMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnInitDialogMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    /** The window message dispatcher; converts window messages to the internal format and dispatches them
    * @param [in] uMsg The message
    * @param [in] wParam The additional parameter of the message
    * @param [in] lParam The additional parameter of the message
    * @param[out] bHandled Whether the message has been handled. Returning true means the message has been successfully handled and does not need to be passed to the window procedure; returning false means the message continues to be passed to the window procedure
    * @return Returns the result of processing the message
    */
    LRESULT ProcessWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

private:
    /** Initializes the window resources
    */
    void InitNativeWindow();

    /** Called when the window is being destroyed; this is the last message for the window (the default implementation cleans up resources and calls OnDeleteSelf to destroy the window object)
    */
    void OnFinalMessage();

    /** Sets the Owner window as the focus window
    */
    bool SetOwnerWindowFocus();

    /** Gets the Owner window handle of the current window
    */
    HWND GetWindowOwner() const;

    /** Determines whether the specified window is owned by this window (walks up the Owner chain)
    *   Popup windows such as menus, drop-downs, flyouts, and Toasts use the parent window as Owner;
    *   when they become the foreground window, the parent window has merely yielded the foreground to its own child window, which is not true deactivation
    * @param [in] hWnd Window handle to check
    * @return true if hWnd's Owner chain contains this window
    */
    bool IsOwnedWindow(HWND hWnd) const;

    /** When the window is truly deactivated, propagates the deactivated state to dui windows along the Owner chain
    *   Popup windows (menus, drop-downs, flyouts, Toasts, etc.) may be the currently active window of the system,
    *   and the main window was previously kept active because it "yielded the foreground to its child window"; if not propagated at this point,
    *   the main window will retain an active appearance after switching to another application
    */
    void NotifyOwnerChainDeactivated();

    /** Gets the monitor rectangle and work area rectangle of the monitor containing the specified window
    * @param [in] hWnd Window handle
    * @param [out] rcMonitor Monitor rectangle area
    * @param [out] rcWork Monitor work area rectangle
    */
    bool GetMonitorRect(HWND hWnd, UiRect& rcMonitor, UiRect& rcWork) const;

    /** Gets the window rect of the specified window
    * @param [in] hWnd Window handle
    * @param [out] rcWindow Returns the screen coordinates of the window top-left and bottom-right corners
    */
    void GetWindowRect(HWND hWnd, UiRect& rcWindow) const;

    /** Gets the key modifier flags of a message
    * @param [in] message Message type
    * @param [in] wParam wParam parameter of the message
    * @param [in] lParam lParam parameter of the message
    * @param [out] modifierKey Returns the flags; see type definition: ModifierKey
    * @return Returns true if key modifier flags were obtained successfully, otherwise false
    */
    bool GetModifiers(UINT message, WPARAM wParam, LPARAM lParam, uint32_t& modifierKey) const;

    /** Sets whether this is a layered window (modifies only the window style, does not update m_bIsLayeredWindow)
    */
    bool SetLayeredWindowStyle(bool bIsLayeredWindow, bool& bChanged);

    /** Updates the window style of the maximize/minimize buttons to match the program logic
    */
    void UpdateMinMaxBoxStyle() const;

    /** Shows the system window menu
    */
    bool ShowWindowSysMenu(HWND hWnd, const POINT& pt) const;

    /** Stops the system window menu timer
    */
    void StopSysMenuTimer();

    /** Performs the drawing operation
    */
    LRESULT OnPaintMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    /** Synchronizes the window creation attributes
    */
    void SyncCreateWindowAttributes(const WindowCreateAttributes& createAttributes);

    /** Calculates the centered window position
    */
    bool CalculateCenterWindowPos(HWND hCenterWindow, int32_t& xPos, int32_t& yPos) const;

    /** Enables/disables the input method
    */
    void EnableIME(HWND hwnd, bool bEnable);

    /** Checks the window edge-snap operation and calls back to the application layer
    */
    void CheckWindowSnap(HWND hWnd);

    /** Sets the window icon (only *.ico format is supported)
    *  @param [in] iconFilePath The path of the ico file (absolute path)
    */
    bool SetWindowIconByIcoFile(const FilePath& iconFilePath);

private:
    /** @name Drag-related interfaces
    * @{ */
    friend class WindowDropTarget;

    /** Methods of the drag-related interface (basically the same as the IDropTarget interface)
    * @param [out] bHandled If true is returned, the event has been handled and will not be forwarded to other UI controls
    */
    HRESULT OnDragEnter(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled);
    HRESULT OnDragOver(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled);
    HRESULT OnDragLeave();
    HRESULT OnDrop(IDataObject* pDataObj, DWORD grfKeyState, POINTL pt, DWORD* pdwEffect, bool& bHandled);

    /** @} */
private:
    /** The interface receiving window events (non-owning observer; lifetime governed by INativeWindow)
    */
    INativeWindow* m_pOwner;

    /** The window handle
    */
    HWND m_hWnd;

    /** The parent window specified at creation
    */
    HWND m_hParentWnd;

    /** The initialization parameters when creating the window
    */
    WindowCreateParam m_createParam;

    /** The original window procedure (only used by modal dialogs)
    */
    WNDPROC m_pfnOldWndProc;

    /** Whether drag-and-drop is supported
    */
    bool m_bEnableDragDrop;

    /** Whether the current window is displayed as a modal dialog
    */
    bool m_bDoModal;

    /** Whether to close the window when ESC is pressed (only valid for modal dialogs)
    */
    bool m_bCloseByEsc;

    /** Whether to close the window when Enter is pressed (only valid for modal dialogs)
    */
    bool m_bCloseByEnter;

    /** Whether this is a layered window (WS_EX_LAYERED)
    *   Invariant: after window creation, this value must stay consistent with WS_EX_LAYERED in the window's actual extended style
    */
    bool m_bIsLayeredWindow;

    /** Whether the user explicitly called SetLayeredWindow before window creation
    *   Used to determine priority during window creation:
    *   pre-creation API setting > window XML configuration > window creation parameters (m_createParam.m_dwExStyle)
    */
    bool m_bLayeredWindowSetBeforeCreate;

    //Window transparency; this value is used as a parameter (BLENDFUNCTION.SourceConstantAlpha) in UpdateLayeredWindow
    uint8_t m_nLayeredWindowAlpha;

    //Window opacity; this value is used as a parameter (bAlpha) in SetLayeredWindowAttributes
    uint8_t m_nLayeredWindowOpacity;

    //Whether to use the system title bar
    bool m_bUseSystemCaption;

    //The window has been scheduled for delayed close
    bool m_bCloseing;

    //The window close parameter
    int32_t m_closeParam;

    //Whether the current window is displayed as a modal dialog
    bool m_bFakeModal;

    //Whether the snap layout menu is supported (a Windows 11 feature: hover over the maximize button or press Win + Z to access snap layouts easily)
    //Reference: https://learn.microsoft.com/windows/apps/desktop/modernize/apply-snap-layout-menu
    bool m_bSnapLayoutMenu;

    //Whether the system window menu is shown when right-clicking the title bar (allows resizing the window, closing it, etc.)
    bool m_bEnableSysMenu;

    //Whether the mouse clicked on the maximize button
    bool m_bNCLButtonDownOnMaxButton;

    //The timer ID for the delayed display of the system menu
    UINT_PTR m_nSysMenuTimerId;

    //The mouse position
    UiPoint m_ptLastMousePos;

    //The drawing DC
    HDC m_hDcPaint;

private:
    /**@name Fullscreen related state
    * @{ */

    /** Whether the window is in the fullscreen state
    */
    bool m_bFullscreen;

    /** Opt in to the platform-native fullscreen transition (macOS Spaces
    * fullscreen with the auto-hiding title bar and traffic lights).
    */
    bool m_bNativeFullscreenEnabled = false;

    /** Whether the window is exiting fullscreen
    */
    bool m_bFullscreenExiting;

    /** The window style before fullscreen
    */
    DWORD m_dwLastStyle;

    /** The window position/size and other info before fullscreen
    */
    WINDOWPLACEMENT m_rcLastWindowPlacement;

    /** @} */

    /** The system global hotkey ID
    */
    std::vector<int32_t> m_hotKeyIds;

    /** The minimum window size (width and height)
    */
    UiSize m_szMinWindow;

    /** The maximum window size (width and height)
    */
    UiSize m_szMaxWindow;

    /** The input method context
    */
    HIMC m_hImc;

    /** Unregisters drag-and-drop and releases the owned COM reference. */
    struct WindowDropTargetDeleter
    {
        void operator()(WindowDropTarget* pDropTarget) const noexcept;
    };

    /** The drag-and-drop implementation interface (owns the initial COM reference) */
    std::unique_ptr<WindowDropTarget, WindowDropTargetDeleter> m_pWindowDropTarget;

    /** The UI scale of the window
    */
    uint32_t m_nWindowDpiScaleFactor;

    /** Whether it is a child window (has the WS_CHILD style)
    */
    bool m_bChildWindow;

    /** Whether the interface content has changed since the last draw
    *   (used to distinguish "content invalid and needs repaint" from "window merely exposed and needs buffer resubmission")
    */
    bool m_bContentDirty;

    /** Current OS shadow state
    */
    NativeWindowShadowType m_systemShadowType = NativeWindowShadowType::kShadowSystemDisabled;

    /** Whether the window was cloaked while its first frame is being presented
    */
    bool m_bDwmStartupCloaked = false;

private:
    /** The IDataObject associated with the drag operation (non-owning drag-session borrow;
    *   OLE and WindowDropTarget own the data object reference)
    */
    IDataObject* m_pDataObj;

    /** The text data associated with the drag
    */
    std::vector<std::string> m_textList;

    /** The file data associated with the drag
    */
    std::vector<std::string> m_fileList;
};

/** Defines an alias
*/
typedef NativeWindow_Windows NativeWindow;

} // namespace ui

#endif //DUI_BUILD_FOR_WIN

#endif // UI_CORE_NATIVE_WINDOW_WINDOWS_H_

#ifndef UI_CORE_WINDOW_BASE_H_
#define UI_CORE_WINDOW_BASE_H_

#include "dui/Core/INativeWindow.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Utils/FilePath.h"
#include "dui/Core/EventArgs.h"
#include <memory>

#if defined (DUI_BUILD_FOR_WAYLAND)
    #include "dui/Core/NativeWindow_Wayland.h"
#elif defined (DUI_BUILD_FOR_X11)
    #include "dui/Core/NativeWindow_X11.h"
#elif defined (DUI_BUILD_FOR_WIN)
    #include "dui/Core/NativeWindow_Windows.h"
#elif defined (DUI_BUILD_FOR_MACOS)
    #include "dui/Core/NativeWindow_MacOS.h"
#else
    class NativeWindow;
#endif

namespace ui
{
class IRender;
class WindowCreateParam;
class WindowCreateAttributes;

/** Basic window functionality wrapper (platform-specific window functionality wrapper)
*/
class DUI_API WindowBase: public INativeWindow
{
public:
    void SetShowCaptionTitle(bool bShowCaptionTitle);
    bool IsShowCaptionTitle() const;
    void SetCaptionTitleStyle(const std::string& strCaptionTitleStyle);
    const std::string& GetCaptionTitleStyle() const;

    WindowBase();
    WindowBase(const WindowBase& r) = delete;
    WindowBase& operator=(const WindowBase& r) = delete;
    virtual ~WindowBase() override;

public:
    /** Create a window; OnInitWindow can be used to customize behavior after window creation completes
    *   Note: after a subclass Window object is created successfully, Window::OnFinalMessage is called to delete itself when the window is destroyed.
    * @param [in] pParentWindow Parent window
    * @param [in] createParam Parameters required to create the window
    */
    bool CreateWnd(WindowBase* pParentWindow, const WindowCreateParam& createParam);

    /** Show a modal window; OnInitWindow can be used to customize behavior after window creation completes
    *   Notes:
    *       (1) DoModal is blocking; after the window is shown, the function does not return until the window is destroyed
    *       (2) A DoModal window does not destroy itself (including the Window subclass object) when destroyed; the caller must manage the object's lifetime
    * @param [in] pParentWindow Parent window
    * @param [in] createParam Parameters required to create the window
    * @param [in] bCloseByEsc Whether pressing ESC closes the window
    * @param [in] bCloseByEnter Whether pressing Enter closes the window
    * @return The window's exit return value; returns -1 on failure
    */
    int32_t DoModal(WindowBase* pParentWindow, const WindowCreateParam& createParam,
                    bool bCloseByEsc = true, bool bCloseByEnter = false);

    /** Create a child window (non-popup child window)
    * @param [in] pParentWindow Parent window
    * @param [in] nX X coordinate of the child window (relative to the parent window)
    * @param [in] nY Y coordinate of the child window (relative to the parent window)
    * @param [in] nWidth Width of the child window
    * @param [in] nHeight Height of the child window
    */
    bool CreateChildWnd(WindowBase* pParentWindow, int32_t nX, int32_t nY, int32_t nWidth, int32_t nHeight);

    /** Whether the window has a valid handle
    */
    bool IsWindow() const;

    /** Whether the current window is a child window (a non-popup child window; on Windows, a window with the WS_CHILD style only)
    */
    bool IsChildWindow() const;

    /** Get the parent window
    */
    WindowBase* GetParentWindow() const;

    /** Set or change the parent window
    */
    bool SetParentWindow(WindowBase* pParentWindow);

    /** Get the window implementation interface
    */
    NativeWindow* NativeWnd() const;

    /** Set whether to use the system title bar
    */
    void SetUseSystemCaption(bool bUseSystemCaption);

    /** Get whether the system title bar is used
    */
    bool IsUseSystemCaption() const;

    /** Whether system-level window shadows are supported
    */
    bool IsSystemShadowSupported() const;

    /** Get whether the system window shadow is used
    */
    bool IsUseSystemShadow() const;

    /** Set whether this is a layered window
    * @param [in] bIsLayeredWindow true to make it a layered window, otherwise a non-layered window
    * @param [in] bRedraw Whether to redraw the window (if not redrawn after an attribute change, the UI may display incorrectly)
    */
    bool SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw);

    /** Set whether this is a layered window (used when applying window configuration)
    *   Difference from SetLayeredWindow: this does not mark the property as an "external application-layer setting",
    *   so after window configuration is applied, internals can still automatically adjust the layered-window property based on shadows, system title bar, and other needs
    * @param [in] bIsLayeredWindow true to make it a layered window, otherwise a non-layered window
    * @param [in] bRedraw Whether to redraw the window (if not redrawn after an attribute change, the UI may display incorrectly)
    */
    bool SetLayeredWindowForConfig(bool bIsLayeredWindow, bool bRedraw);

    /** Whether this is a layered window
    */
    bool IsLayeredWindow() const;

    /** Whether the layered-window property was explicitly set externally
    * @return Returns true after an external SetLayeredWindow call succeeds; automatic internal settings do not change this value
    */
    bool IsLayeredWindowSetByUser() const;

    /** Clear the "external explicit layered-window property setting" flag
    *   When the application layer explicitly toggles shadows or changes the shadow type, the shadow's dependency on the layered window takes precedence over the previously set layered-window property;
    *   calling this function then clears the flag so internals can adjust the layered-window property automatically according to the new shadow requirements
    */
    void ResetLayeredWindowSetByUser();

    /** Set window transparency (effective only when IsLayeredWindow() is true)
    * @param [in] nAlpha Transparency value [0, 255]; when nAlpha is 0 the window is fully transparent, when nAlpha is 255 the window is opaque.
    *             This parameter is used in UpdateLayeredWindow (BLENDFUNCTION.SourceConstantAlpha).
    */
    bool SetLayeredWindowAlpha(int32_t nAlpha);

    /** Get window transparency (effective only when IsLayeredWindow() is true)
    * @return Returns the transparency value [0, 255]; 0 means fully transparent, 255 means opaque
    */
    uint8_t GetLayeredWindowAlpha() const;

    /** Set window opacity (effective only when IsLayeredWindow() is true; this function does not automatically set the layered-window property; the caller is responsible for that)
    * @param [in] nAlpha Transparency value [0, 255]; when nAlpha is 0 the window is fully transparent, when nAlpha is 255 the window is opaque.
    *             This parameter is used in SetLayeredWindowAttributes (bAlpha).
    */
    bool SetLayeredWindowOpacity(int32_t nAlpha);

    /** Get window opacity (effective only when IsLayeredWindow() is true)
    * @return Returns the opacity value [0, 255]; 0 means fully transparent, 255 means opaque
    */
    uint8_t GetLayeredWindowOpacity() const;

    /** Close the window asynchronously; after the function returns, IsClosing() is true
    * @param [in] nRet Close parameter; see enum WindowCloseParam
    */
    void CloseWnd(int32_t nRet = kWindowCloseNormal);

    /** Close the window synchronously
    */
    void Close();

    /** Whether the window is about to close
    */
    bool IsClosingWnd() const;

    /** Get the window close parameter
    * @return See enum WindowCloseParam; may also be a custom value
    */
    int32_t GetCloseParam() const;

public:
    /** @name Interfaces for window display, hiding, size, position, and related states
    * @{
    */
    /** Show, hide, maximize, restore, or minimize the window
     * @param [in] nCmdShow Command to show or hide the window
    */
    bool ShowWindow(ShowWindowCommands nCmdShow);

    /** Show a modal dialog (the parent window is specified at creation and is set to Disabled)
    */
    void ShowModalFake();

    /** Whether this is a simulated modal window (shown via ShowModalFake)
    */
    bool IsFakeModal() const;

    /** Whether this is in modal dialog mode (a dialog window shown via DoModal)
    */
    bool IsDoModal() const;

    /** Center the window on screen, supporting extended displays
    */
    void CenterWindow();

    /** Set whether the window is topmost
    * @param [in] bOnTop true to make it topmost, false to cancel topmost
    */
    void SetWindowAlwaysOnTop(bool bOnTop);

    /** Determine whether the current window is topmost
    * @return true if currently topmost, false otherwise
    */
    bool IsWindowAlwaysOnTop() const;

    /** Bring the window to the foreground
    */
    bool SetWindowForeground();

    /** Whether the current window is in the foreground
    */
    bool IsWindowForeground() const;

    /** Give the window focus
    */
    bool SetWindowFocus();

    /** Remove focus from the window
    */
    bool KillWindowFocus();

    /** Whether the current window has input focus
    */
    bool IsWindowFocused() const;

    /** Whether the window is active (foreground active window)
    * @note Returns true before the window is created or before an activation message is received, to avoid appearance flicker at creation/show time
    */
    virtual bool IsWindowActive() const override { return m_bWindowActive; }

    /** Check and ensure the current window is focused
    */
    void CheckSetWindowFocus();

    /** Put the window into fullscreen state
    */
    bool EnterFullscreen();

    /** Take the window out of fullscreen state (by default, pressing ESC exits fullscreen)
    */
    bool ExitFullscreen();

    /** Whether the window is maximized
    */
    bool IsWindowMaximized() const;

    /** Whether the window supports maximizing
    *  Statically determines window attributes and type without changing any window state;
    *  See NativeWindow_SDL::IsWindowMaximizable / NativeWindow_Windows::IsWindowMaximizable for the exact rules
    *  Note: fullscreen and maximization do not share this determination — fixed-size windows on macOS/Wayland can still go fullscreen; on X11 the two are consistent
    */
    bool IsWindowMaximizable() const;

    /** Whether the window supports fullscreen
    *  Statically determines window attributes and type without changing any window state;
    *  See NativeWindow_SDL::IsWindowFullscreenSupported / NativeWindow_Windows::IsWindowFullscreenSupported for the exact rules
    *  Note: fullscreen and maximization do not share this determination — fixed-size windows on macOS/Wayland/Windows can still go fullscreen, but not on X11
    */
    bool IsWindowFullscreenSupported() const;

    /** Whether the window is minimized
    */
    bool IsWindowMinimized() const;

    /** Whether the window is fullscreen
    */
    bool IsWindowFullscreen() const;

     /** Set the window's Enable state
    * @param [in] bEnable true to set the Enable state, false to set the disabled state
    */
    bool EnableWindow(bool bEnable);

    /** Get the window's Enable state
    */
    bool IsWindowEnabled() const;

    /** Whether the window is visible
    */
    bool IsWindowVisible() const;

    /** Set the window position (a thin wrapper over ::SetWindowPos, with no internal DPI scaling)
    * @param [in] insertAfter Corresponds to the SetWindowPos hWndInsertAfter option
    * @param [in] X Window X coordinate
    * @param [in] Y Window Y coordinate
    * @param [in] cx Window width
    * @param [in] cy Window height
    * @param [in] uFlags See enum WindowPosFlags options
    */
    bool SetWindowPos(const InsertAfterWnd& insertAfter, int32_t X, int32_t Y, int32_t cx, int32_t cy, uint32_t uFlags);

    /** Set the window position and size
    * @param [in] X Window X coordinate
    * @param [in] Y Window Y coordinate
    * @param [in] nWidth Window width
    * @param [in] nHeight Window height
    * @param [in] bRepaint Whether to redraw the window
    */
    bool MoveWindow(int32_t X, int32_t Y, int32_t nWidth, int32_t nHeight, bool bRepaint);

    /** Set the position and size of a popup window (Popup window)
    *   Non-Wayland platforms: equivalent to calling SetWindowPos to adjust position and size;
    *   Wayland platforms: popup windows (xdg_popup) lock their size while shown, so resizing after showing has no effect
    *   (see the note in ToolTip_SDL.cpp). Therefore, when the window is already shown and the target size differs from the current client size,
    *   hide the window first (SDL destroys xdg_popup on hide), update position and size, then show it again,
    *   so the compositor recreates the popup at the new size.
    * @param [in] rcWindow Target position and size (window coordinates, including the shadow area)
    * @param [in] nShowCmd Command used when showing the window again (must match the command used when it was first shown)
    * @return Returns true if adjusted successfully; false if the window is not created or the target position/size is invalid
    */
    bool SetPopupWindowPos(const UiRect& rcWindow, ShowWindowCommands nShowCmd);

    /** Get window position information
     * @param [in] bContainShadow Whether to include the shadow; true includes it, default false does not
     */
    UiRect GetWindowPos(bool bContainShadow /*= false*/) const;

    /** Reset the window size
    * @param [in] cx Width
    * @param [in] cy Height
    * @param [in] bContainShadow false means cx and cy do not include the shadow
    * @param [in] bNeedDpiScale false means do not adjust according to DPI
    */
    void Resize(int cx, int cy, bool bContainShadow /*= false*/, bool bNeedDpiScale);

    /** @} */

    /** Set the window icon (*.ico format is supported; other formats are also supported, but ICO is recommended)
    *  @param [in] iconFilePath Path to the icon file (absolute path)
    */
    bool SetWindowIcon(const FilePath& iconFilePath);

    /** Set the window icon (*.ico format is supported; other formats are also supported, but ICO is recommended)
    *  @param [in] iconFileData Icon file data
    *  @param [in] iconFileName File name including the extension, used to identify the image type
    */
    bool SetWindowIcon(const std::vector<uint8_t>& iconFileData, const std::string& iconFileName);

    /** Set the window title bar text
    * @param [in] strText Window title bar text
    */
    void SetText(const std::string& strText);

    /** Get the window title bar text
    */
    std::string GetText() const;

    /** Set the window title bar text from a text ID in the language list
    * @param [in] strTextId Language ID; this ID must exist in the language file
    */
    void SetTextId(const std::string& strTextId);

    /** Get the text ID of the window title bar text
    */
    const std::string& GetTextId() const;

    /** Get the window ID
    */
    const std::string& GetWindowId() const;

    /** Set the window ID
    */
    void SetWindowId(const std::string& windowId);

    /** Get the window's Class name
    */
    const std::string& GetWindowClassName() const;

    /** Get the DPI manager for this window
    */
    const DpiManager& Dpi() const;

    /** Proactively adjust the window's UI display scale
    *   Note: this function can change the window display scale, thereby changing the UI percentage of the window and controls.
    * @param [in] nNewDisplayScaleFactor New UI display scale value; for example, 100 means a UI DPI scale of 100%
    * @param [in] bDisableDpiAware true disables DPI awareness, so the window's DPI no longer follows monitor DPI changes
                                   false keeps DPI awareness, so it still follows monitor DPI changes
    */
    bool ChangeDisplayScale(uint32_t nNewDisplayScaleFactor, bool bDisableDpiAware = true);

    /** Post a redraw message
    * @param [in] rcItem Redraw region in client coordinates
    */
    void Invalidate(const UiRect& rcItem);

    /** Update the window and perform redraw
    */
    bool UpdateWindow() const;

    /** Keep the parent window active
    */
    void KeepParentActive();

public:
    /** @name Window size, title bar, and related interfaces
    * @{
    */

    /** Get the sizes of the resizable borders of the window
    */
    const UiRect& GetSizeBox() const;

    /** Set the sizes of the resizable borders of the window
    * @param [in] rcSizeBox Sizes to set
    * @param [in] bNeedDpiScale Whether to apply DPI scaling
    */
    void SetSizeBox(const UiRect& rcSizeBox, bool bNeedDpiScale);

    /** Get the window title bar area (draggable area), corresponding to the XML caption attribute
    */
    const UiRect& GetCaptionRect() const;

    /** Set the window title bar area, corresponding to the XML caption attribute
    * @param [in] rcCaption Rectangle of the title bar area to set (rcClient is the window client rectangle):
    *              Title bar left  : rcClient.left + rcCaption.left
    *              Title bar top   : rcClient.top + rcCaption.top
    *              Title bar right : rcClient.right - rcCaption.right
    *              Title bar bottom: rcClient.top + rcCaption.bottom
    * @param [in] bNeedDpiScale false means do not adjust according to DPI
    */
    void SetCaptionRect(const UiRect& rcCaption, bool bNeedDpiScale);

    /** Get the window menu area (double-click to close the window, click to show the system window menu)
    */
    const UiRect& GetSysMenuRect() const;

    /** Set or get the window menu area (double-click to close the window, click to show the system window menu)
    * @param [in] rcSysMenuRect Area range to set
    * @param [in] bNeedDpiScale false means do not adjust according to DPI
    */
    void SetSysMenuRect(const UiRect& rcSysMenuRect, bool bNeedDpiScale);

    /** Set whether to show the snap layouts menu (a Windows 11 feature: hover over the window's maximize button or press Win + Z to access snap layouts)
    *   Enabled by default.
    * @param [in] bEnable true to enable, false to disable
    */
    void SetEnableSnapLayoutMenu(bool bEnable);

    /** Determine whether the snap layouts menu is supported (Windows 11 and later only)
    */
    bool IsEnableSnapLayoutMenu() const;

    /** Set whether right-clicking the title bar shows the system window menu (for changing window state, closing the window, etc.)
    * @param [in] bEnable true to enable, false to disable
    */
    void SetEnableSysMenu(bool bEnable);

    /** Get whether right-clicking the title bar shows the system window menu
    */
    bool IsEnableSysMenu() const;

    /** Get the window corner radius, corresponding to the XML round_corner attribute, unscaled by DPI
    */
    const UiSize& GetRoundCorner() const;

    /** Set the window corner radius (unscaled by DPI)
    * @param [in] cx Corner radius width
    * @param [in] cy Corner radius height
    */
    void SetRoundCorner(int32_t cx, int32_t cy);

    /** Compatibility: set window size through Resize(). */
    void SetWindowSize(int cx, int cy);

    /** Compatibility overload with DPI scaling flag. */
    void SetRoundCorner(int cx, int cy, bool bNeedDpiScale);

    /** Called after the window text changed (old fork hook). */
    virtual void OnWindowTextChanged(const std::string& strText);

    /** Set the maximum window size (width and height)
    * @param [in] szMinWindow Maximum window width and height; a value of 0 means no limit
    * @param [in] bNeedDpiScale false means no automatic DPI adjustment
    */
    void SetWindowMaximumSize(const UiSize& szMinWindow, bool bNeedDpiScale);

    /** Get the maximum window size (width and height)
    */
    const UiSize& GetWindowMaximumSize() const;

    /** Set the minimum window size (width and height)
    * @param [in] szMaxWindow Minimum window width and height; a value of 0 means no limit
    * @param [in] bNeedDpiScale false means no automatic DPI adjustment
    */
    void SetWindowMinimumSize(const UiSize& szMaxWindow, bool bNeedDpiScale);

    /** Get the minimum window size (width and height)
    */
    const UiSize& GetWindowMinimumSize() const;

    /** @}*/

public:
    /** @name Interfaces related to window messages
    * @{ */

    /** Add a message filter; messages are already dispatched at this point, and this interface's message handling has higher priority than the Window class's message handler
    * @param [in] pFilter An object instance inheriting IUIMessageFilter; the interface methods must be implemented
    */
    bool AddMessageFilter(IUIMessageFilter* pFilter);

    /** Remove a message filter
    * @param [in] pFilter An object instance inheriting IUIMessageFilter
    */
    bool RemoveMessageFilter(IUIMessageFilter* pFilter);

    /** Post a message to the message queue
    * @param [in] uMsg Message type
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @return Returns the window's message handling result
    */
    LRESULT PostMsg(UINT uMsg, WPARAM wParam = 0, LPARAM lParam = 0L);

    /** Send an exit message to the message queue
    * @param [in] nExitCode Exit code
    */
    static void PostQuitMsg(int32_t nExitCode);

    /** @}*/

public:
    /** Get the client rectangle of the current window
    * @param [out] rcClient Returns the window's client coordinates
    */
    void GetClientRect(UiRect& rcClient) const;

    /** Get the window rectangle of the current window
    * @param [out] rcWindow Returns the screen coordinates of the window's top-left and bottom-right corners
    */
    void GetWindowRect(UiRect& rcWindow) const;

    /** Convert screen coordinates to client coordinates of the current window
    * @param [out] pt Returns client coordinates
    */
    void ScreenToClient(UiPoint& pt) const;

    /** Convert client coordinates of the current window to screen coordinates
    * @param [out] pt Returns screen coordinates
    */
    void ClientToScreen(UiPoint& pt) const;

    /** Convert rc coordinates from client coordinates to screen coordinates
    * @param [out] rc Returns screen coordinates
    */
    void ClientToScreen(UiRect& rc) const;

    /** Convert rc coordinates from screen coordinates to client coordinates
    * @param [out] rc Returns client coordinates
    */
    void ScreenToClient(UiRect& rc) const;

    /** Get the current mouse position
    * @param [out] pt Returns screen coordinates
    */
    void GetCursorPos(UiPoint& pt) const;

    /** Get the monitor rectangle of the display containing the specified window
    * @param [out] rcMonitor Monitor rectangle area
    */
    bool GetMonitorRect(UiRect& rcMonitor) const;

    /** Get the work area rectangle of the current primary monitor
    * @param [out] rcWork Returns primary screen coordinates
    */
    static bool GetPrimaryMonitorWorkRect(UiRect& rcWork);

    /** Get the work area rectangle of the monitor containing the current window, in virtual screen coordinates.
        Please note that if the monitor is not the primary monitor, some rectangle coordinates may be negative.
    * @param [out] rcWork Returns screen coordinates
    */
    bool GetMonitorWorkRect(UiRect& rcWork) const;

    /** Get the work area rectangle of the monitor containing the specified point, in virtual screen coordinates.
        Please note that if the monitor is not the primary monitor, some rectangle coordinates may be negative.
    * @param [out] pt Input screen coordinates
    * @param [out] rcWork Returns screen coordinates
    */
    bool GetMonitorWorkRect(const UiPoint& pt, UiRect& rcWork) const;

    /** Set the current drawing window as the mouse capture window
    */
    void SetCapture();

    /** Release resources when the window no longer needs mouse input
    */
    void ReleaseCapture();

    /** Determine whether mouse input is currently captured
    */
    bool IsCaptured() const;

public:
    /** Set the system activate-window hotkey; after registration, pressing this hotkey lets the system automatically activate this window
    * @param [in] wVirtualKeyCode Virtual key code, such as kVK_DOWN; see https://learn.microsoft.com/zh-cn/windows/win32/inputdev/virtual-key-codes
    *             If wVirtualKeyCode is 0, cancel the managed window activation hotkey
    * @param [in] wModifiers Hotkey modifier flags; see the HotKeyModifiers enum values
    * @return Return value description:
       -1: Function failed; hotkey invalid.
        0: Function failed; window invalid.
        1: Function succeeded, and no other window has the same hotkey.
        2: Function succeeded, but another window already has the same hotkey.
    */
    int32_t SetWindowHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers);

    /** Get the system activate-window hotkey
    * @param [out] wVirtualKeyCode Virtual key code, such as kVK_DOWN
    * @param [out] wModifiers Hotkey modifier flags; see the HotKeyModifiers enum values
    * @return false means no window activation hotkey is registered; otherwise a window activation hotkey is registered
    */
    bool GetWindowHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const;

    /** Register a system global hotkey; once registered, pressing the hotkey sends WM_HOTKEY to this window
    * @param [in] wVirtualKeyCode Virtual key code, such as kVK_DOWN
    * @param [in] wModifiers Hotkey modifier flags; see the HotKeyModifiers enum values
    * @param [in] id Command ID; the application must specify an ID in the range 0x0000 to 0xBFFF.
                  To avoid conflicts with hotkey identifiers defined by other shared DLLs, DLLs should use the GlobalAddAtom function to obtain a hotkey identifier.
    */
    bool RegisterHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers, int32_t id);

    /** Unregister a system global hotkey
    * @param [in] id Command ID, i.e. the command ID used during registration
    */
    bool UnregisterHotKey(int32_t id);

    /** Get the last mouse coordinates
    */
    const UiPoint& GetLastMousePos() const;

    /** Set the last mouse coordinates
    */
    void SetLastMousePos(const UiPoint& pt);

    /** Get the window handle (on Windows this is HWND; with SDL it is SDL_Window*)
    */
    void* GetWindowHandle() const;

#ifdef DUI_BUILD_FOR_SDL
    /** Get the driver name of the current window implementation
    */
    std::string GetVideoDriverName() const;

    /** Get the name of the current Render drawing engine
    */
    std::string GetWindowRenderName() const;
#endif

    /** Whether the UI has completed its first display
    */
    bool IsWindowFirstShown() const;

public:
    /** Listen for the window initialization event (corresponds to OnInitWindow, triggered before the window is shown)
    * @param [in] callback Specified callback function, no parameters
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowOnInitMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window creation event
    * @param [in] callback Specified callback function; wParam is 1 for a modal dialog shown via DoModal, and 0 for a normal window
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowCreateMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window close event
    * @param [in] callback Specified callback function; wParam is the exit code when the window closes
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowCloseMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window's first show event (UI layout setup is complete)
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowFirstShown(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for window show/hide state events
    * @param [in] callback Specified callback function; wParam is 1 for show, 0 for hide
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowShowWindowMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window paint event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowPaintMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window entering fullscreen event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowEnterFullscreenMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window exiting fullscreen event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowExitFullscreenMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window maximize event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMaximizedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window minimize event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMinimizedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window restore event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowRestoredMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window position/size change event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowPosChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window size change event
    * @param [in] callback Specified callback function; wParam is a WindowSizeType value
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowSizeMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window position change event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMoveMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window focus gained event
    * @param [in] callback Specified callback function; wParam is the pointer to the window that lost focus (WindowBase*)
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowSetFocusMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window focus lost event
    * @param [in] callback Specified callback function; wParam is the pointer to the window that gained focus (WindowBase*)
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowKillFocusMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window cursor set event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowSetCursorMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window key down event
    * @param [in] callback Specified callback function: vkCode is the virtual key code, modifierKey is the key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowKeyDownMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window key up event
    * @param [in] callback Specified callback function: vkCode is the virtual key code, modifierKey is the key modifier flags; valid values: ModifierKey::kAlt
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowKeyUpMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window mouse wheel event
    * @param [in] callback Specified callback function: ptMouse is the mouse position
    *                                    modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    *                                    eventData  Wheel rotation distance; positive means scrolling forward (away from the user), negative means scrolling backward (toward the user)
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMouseWheelMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window mouse move event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMouseMoveMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window mouse hover event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMouseHoverMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window mouse leave event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMouseLeaveMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window left mouse button down event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowLButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window left mouse button up event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowLButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window left mouse button double-click event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowLButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window right mouse button down event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowRButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window right mouse button up event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowRButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window right mouse button double-click event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowRButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window middle mouse button down event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMButtonDownMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window middle mouse button up event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMButtonUpMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window middle mouse button double-click event
    * @param [in] callback Specified callback function: ptMouse is the mouse position, modifierKey is the key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowMButtonDbClickMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window mouse capture lost event
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowCaptureChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for window drag-and-drop operation events
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowDropEnterMsg(const EventCallback& callback, EventCallbackID callbackID = 0);
    void AttachWindowDropOverMsg(const EventCallback& callback, EventCallbackID callbackID = 0);
    void AttachWindowDropMsg(const EventCallback& callback, EventCallbackID callbackID = 0);
    void AttachWindowDropLeaveMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window DPI change event
    * @param [in] callback Specified callback function; wParam is a pointer of type WindowDisplayScaleData*, containing DPI data
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowDisplayScaleChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the screen resolution change event of the window's display
    * @param [in] callback Specified callback function; wParam is a pointer of type WindowDisplayResolutionData*, containing screen resolution data
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowDisplayResolutionChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for DWM composition state change events
    * @param [in] callback Specified callback function; wParam is 1 when DWM composition is enabled, 0 when disabled
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowDwmCompositionChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window's language change event (multilingual support)
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowLanguageChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

    /** Listen for the window's theme change event (supports dark, light, and other themes)
    * @param [in] callback Specified callback function
    * @param [in] callbackID ID associated with this callback (used to remove the callback)
    */
    void AttachWindowThemeChangedMsg(const EventCallback& callback, EventCallbackID callbackID = 0);

public:
    /** Whether this window has a callback (by callback event type)
    * @param [in] eventType Callback event type
    */
    bool HasWindowEventCallback(EventType eventType) const;

    /** Whether this window has a callback (by callback ID)
    * @param [in] callbackID ID associated with this callback
    */
    bool HasWindowEventCallbackByID(EventCallbackID callbackID) const;

    /** Remove a callback (by callback event type)
    * @param [in] eventType Callback event type
    */
    void DetachWindowEventCallback(EventType eventType);

    /** Remove a callback (by callback ID)
    * @param [in] callbackID ID associated with this callback
    */
    void DetachWindowEventCallbackByID(EventCallbackID callbackID);

protected:
    /** Window data is initializing
    */
    virtual void PreInitWindow() = 0;

    /** Initialize window data (called after window creation completes), allowing subclasses to perform initialization work
    */
    virtual void OnInitWindow() = 0;

    /** Window data initialization complete
    */
    virtual void PostInitWindow() = 0;

    /** UI layout initialization complete; layout information such as control positions and sizes has been initialized
    */
    virtual void OnInitLayout() = 0;

    /** Window is closing; handle internal state
    */
    virtual void PreCloseWindow() = 0;

    /** Window has closed; handle internal state
    */
    virtual void PostCloseWindow() = 0;

    /** Called when the window is destroyed; this is the last message for the window
    */
    virtual void FinalMessage() = 0;

protected:
    /** Enter fullscreen state
    */
    virtual void NotifyWindowEnterFullscreen() = 0;

    /** Exit fullscreen state
    */
    virtual void NotifyWindowExitFullscreen() = 0;

protected:
    /** Switch between the system title bar and custom-drawn title bar
    */
    virtual void OnUseSystemCaptionBarChanged() = 0;

    /** Prepare for painting
    * @return Returns true to continue painting, false to stop painting
    */
    virtual bool OnPreparePaint() = 0;

    /** The window's layered-window property changed
    */
    virtual void OnLayeredWindowChanged() = 0;

    /** The window's transparency changed
    */
    virtual void OnWindowAlphaChanged() = 0;

    /** Window active state changed (called only when the state actually changes, for subclasses to override)
    * @param [in] bActive true means the window became active, false means the window lost activation
    */
    virtual void OnWindowActiveChanged(bool /*bActive*/) {}

    /** Enter fullscreen state
    */
    virtual void OnWindowEnterFullscreen() = 0;

    /** Exit fullscreen state
    */
    virtual void OnWindowExitFullscreen() = 0;

    /** Window DPI scale changed; update control sizes and layout (for subclass use)
    * @param [in] nOldScaleFactor Old DPI scale percentage
    * @param [in] nNewScaleFactor New DPI scale percentage, consistent with Dpi().GetDisplayScaleFactor(); this value may equal nOldScaleFactor
    */
    virtual void OnWindowDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor) = 0;

    /** Get the configured window shadow size
    * @param [out] rcShadow Returns the configured window shadow size, unscaled by DPI
    */
    virtual void GetShadowCorner(UiPadding& rcShadow) const = 0;

    /** Get the current window shadow size
    * @param [out] rcShadow Returns the current window shadow size, already DPI-scaled
    */
    virtual void GetCurrentShadowCorner(UiPadding& rcShadow) const = 0;

    /** Determine whether a point is on a control placed on the title bar
    */
    virtual bool IsPtInCaptionBarControl(const UiPoint& pt) const = 0;

    /** Mouse hit test: whether mouse messages at the specified client point pass through to the window below
    *   Returns false by default (mouse messages are received normally); popup/overlay windows can override this so their shadow area does not receive mouse messages
    * @param [in] pt Client coordinate point
    * @return Returns true if the point does not receive mouse messages (passes through to the window below), false if it receives them normally
    */
    virtual bool IsHitTestTransparent(const UiPoint& /*pt*/) const { return false; }

    /** Determine whether a client coordinate is within the window's custom-drawn shadow area (the portion between visible content and window edge)
    * @param [in] pt Client coordinate point
    * @return Returns true if the point is in the custom-drawn shadow area
    */
    bool IsPtInShadowArea(const UiPoint& pt) const;

    /** Called when the mouse is pressed in the window's custom-drawn shadow area
    *   Popup windows can override this to treat clicks in the shadow area as "outside the content" (for example, closing the popup),
    *   and consume the mouse message to avoid the click passing to a window behind and switching the foreground window.
    * @param [in] pt Client coordinate point
    * @return Returns true if handled; the mouse message is no longer treated as a normal in-window click
    */
    virtual bool OnShadowAreaMouseDown(const UiPoint& /*pt*/) { return false; }

    /** Determine whether a client coordinate belongs to the window's "blank area" (hits no control and is not part of the window's visible content)
    *   The default implementation matches IsPtInShadowArea (based only on custom shadow margins);
    *   popup windows can override this to treat other blank areas as "outside the content" (for example, blank space in a menu).
    * @param [in] pt Client coordinate point
    * @return Returns true if the point belongs to a blank area
    */
    virtual bool IsPtInBlankArea(const UiPoint& pt) const;

    /** Determine whether the maximize and minimize buttons are present
    * @param [out] bMinimizeBox Returns true if a minimize button is present
    * @param [out] bMaximizeBox Returns true if a maximize button is present
    */
    virtual bool HasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const = 0;

    /** Determine whether a point is on the maximize or restore button
    */
    virtual bool IsPtInMaximizeRestoreButton(const UiPoint& pt) const = 0;

    /** Get the window creation attributes (attribute values read from the Window tag in the XML file)
    * @param [out] createAttributes Returns the window creation attributes read from the Window tag in the XML file
    */
    virtual void GetCreateWindowAttributes(WindowCreateAttributes& createAttributes) = 0;

    /** Window DPI scale changed; update control sizes and layout
    * @param [in] nOldScaleFactor Old DPI scale percentage
    * @param [in] nNewScaleFactor New DPI scale percentage, consistent with Dpi().GetDisplayScaleFactor()
    */
    virtual void OnDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor);

    /** Determine whether the drawing engine object has been created
    */
    virtual bool IsRenderCreated() const { return false; }

    /** Get the drawing engine object
    */
    virtual IRender* GetRender() const = 0;

    /** Get the control interface at the specified coordinate point
    * @param [in] pt Client coordinate point
    */
    virtual Control* OnFindControl(const UiPoint& pt) const = 0;

    /** Request to set the window's layered-window property (enabling transparency)
    * @param [in] bIsLayeredWindow true to make it a layered window, otherwise a non-layered window
    * @param [in] bRedraw Whether to redraw the window (if not redrawn after an attribute change, the UI may display incorrectly)
    * @return Returns true if set successfully, otherwise false
    */
    virtual bool OnRequestSetLayeredWindow(bool bIsLayeredWindow, bool bRedraw);

    /** Notification after explicitly setting the system title bar at runtime (for subclasses to save the requested value; no action by default)
    */
    virtual void OnRequestedUseSystemCaptionChanged(bool /*bUseSystemCaption*/) {}

    /** Notification after explicitly setting the layered window at runtime (for subclasses to save the requested value; no action by default)
    */
    virtual void OnRequestedLayeredWindowChanged(bool /*bIsLayeredWindow*/) {}

    /** Notification after explicitly setting window transparency at runtime (for subclasses to save the requested value; no action by default)
    */
    virtual void OnRequestedLayeredWindowAlphaChanged(int32_t /*nAlpha*/) {}

    /** Notification after explicitly setting window opacity at runtime (for subclasses to save the requested value; no action by default)
    */
    virtual void OnRequestedLayeredWindowOpacityChanged(int32_t /*nOpacity*/) {}

protected:
    /** Whether to set the window shape automatically (on Windows this means setting the window RGN)
    *   By default, child windows do not set it automatically; top-level windows do
    */
    virtual bool NeedSetWindowRgn();

    /** Set the window RGN based on the current window shadow support
    * @param [in] bRedraw Whether to redraw
    */
    virtual void UpdateWindowRGN(bool bRedraw);

    /** Set the window shape to a rounded rectangle
    * @param [in] rcWnd Region to set the RGN for, in screen coordinates
    * @param [in] rx Corner radius width; must not be 0
    * @param [in] ry Corner radius height; must not be 0
    * @param [in] bRedraw Whether to redraw
    */
    virtual bool SetWindowRoundRectRgn(const UiRect& rcWnd, float rx, float ry, bool bRedraw);

    /** Set the window shape to a sharp rectangle
    * @param [in] rcWnd Region to set the RGN for, in screen coordinates
    * @param [in] bRedraw Whether to redraw
    */
    virtual bool SetWindowRectRgn(const UiRect& rcWnd, bool bRedraw);

    /** Clear the window shape setting and restore the system default shape
    * @param [in] bRedraw Whether to redraw
    */
    virtual void ClearWindowRgn(bool bRedraw);

    /** Get the corner radius value for setting the window RGN; defaults to the window corner radius, or the shadow corner radius if the window has no corner radius set
    * @return Returns the corner radius value (unscaled by DPI)
    */
    virtual UiSize GetWindowRgnRoundCorner() const;

protected:
    /** @name Window message handling
     * @{
     */
    /** Window message dispatch function
    * @param [in] uMsg Message object
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result
    */
    virtual LRESULT OnWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) = 0;

    /** Window creation succeeded event (WM_CREATE/WM_INITDIALOG)
     * @param [in] bDoModal Whether this is currently a modal dialog shown via DoModal
     * @param [in] nativeMsg Raw message content received from the system
     * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
     * @return Returns the message handling result; if the application handles this message, it should return zero
     */
    virtual void OnWindowCreateMsg(bool bDoModal, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window close message (WM_CLOSE)
    * @param [in] wParam Message wParam parameter
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window show or hide (WM_SHOWWINDOW)
    * @param [in] bShow true means the window is being shown, false means it is being hidden
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnShowWindowMsg(bool bShow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window paint (WM_PAINT)
    * @param [in] rcPaint Rectangle region that needs updating in this paint
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnPaintMsg(const UiRect& rcPaint, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window position/size changed (WM_WINDOWPOSCHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnWindowPosChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window size changed (WM_SIZE)
    * @param [in] sizeType Type of window size change that was triggered
    * @param [in] newWindowSize New window size (width and height)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window move (WM_MOVE)
    * @param [in] ptTopLeft X and Y coordinates of the top-left corner of the window's client area (screen coordinates)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window gains focus (WM_SETFOCUS)
    * @param [in] pLostFocusWindow Window that lost keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnSetFocusMsg(WindowBase* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window loses focus (WM_KILLFOCUS)
    * @param [in] pSetFocusWindow Window receiving keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Notify the application of input focus changes (WM_IME_SETCONTEXT)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Input method starts composing a string (WM_IME_STARTCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Change key composition state (WM_IME_COMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Input method ends composition (WM_IME_ENDCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnImeEndCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Set cursor (WM_SETCURSOR)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return If the application handles this message, it should return TRUE to stop further processing or FALSE to continue
    */
    virtual LRESULT OnSetCursorMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Notify the window that the user wants to display the context menu (WM_CONTEXTMENU); the user may have right-clicked the mouse (in the window), pressed Shift+F10, or pressed the application key (context menu key), available on some keyboards.
    * @param [in] pt Mouse position in client coordinates; if (-1,-1), the user pressed SHIFT+F10
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key down (WM_KEYDOWN or WM_SYSKEYDOWN)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key up (WM_KEYUP or WM_SYSKEYUP)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key down (WM_CHAR)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Hotkey message (WM_HOTKEY)
    * @param [in] hotkeyId Hotkey ID
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt, ModifierKey::kControl, ModifierKey::kShift, ModifierKey::kWin
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnHotKeyMsg(int32_t hotkeyId, VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse wheel rotation (WM_MOUSEWHEEL)
    * @param [in] wheelDelta Wheel rotation distance, expressed as a multiple or division of WHEEL_DELTA (120). A positive value means the wheel rotates forward (away from the user); a negative value means it rotates backward (toward the user)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse move message (WM_MOUSEMOVE)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] bFromNC true means this is a non-client message (WM_NCMOUSEMOVE), false means WM_MOUSEMOVE
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse hover message (WM_MOUSEHOVER)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse leave message (WM_MOUSELEAVE)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button down message (WM_LBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button up message (WM_LBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button double-click message (WM_LBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button down message (WM_RBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button up message (WM_RBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button double-click message (WM_RBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button down message (WM_MBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button up message (WM_MBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button double-click message (WM_MBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window lost mouse capture (WM_CAPTURECHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; returning true indicates it was handled successfully and need not be passed on to the window procedure; returning false indicates it should continue to be passed to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnCaptureChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window position snap operations
    * @param [in] bLeftSnap Snap to the left side of the window
    * @param [in] bRightSnap Snap to the right side of the window
    * @param [in] bTopSnap Snap to the top side of the window
    * @param [in] bBottomSnap Snap to the bottom side of the window
    */
    virtual void OnWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap) = 0;

    /** Interfaces related to window drag-and-drop operations (parameters are implementation-dependent)
    * @param [in] dropType Source type of the drag-and-drop operation
    * @param [in,out] pDropData Concrete type depends on dropType:
    *                 When dropType is kControlDropTypeWindows (Windows platform SDK implementation), pDropData is ControlDropData_Windows*
    *                 When dropType is kControlDropTypeSDL (SDL implementation), pDropData is ControlDropData_SDL*
    *                 pDropData->m_bHandled is the message handling flag; if true, the event has been handled and is not forwarded to other UI controls in the interface, effectively intercepting the message
    *                 pDropData->m_hResult is the return value after handling, ultimately returned to the operating system; on Windows success returns S_OK
    */
    virtual void OnDropEnterMsg(ui::ControlDropType dropType, void* pDropData) = 0;
    virtual void OnDropOverMsg(ui::ControlDropType dropType, void* pDropData) = 0;
    virtual void OnDropMsg(ui::ControlDropType dropType, void* pDropData) = 0;
    virtual void OnDropLeaveMsg() = 0;

    /** Handle the system notification message for screen resolution changes (WM_DISPLAYCHANGE)
    * @param [in] nColorDepth New display color depth, in bits per pixel
    * @param [in] nScreenWidth Horizontal screen resolution
    * @param [in] nScreenHeight Vertical screen resolution
    */
    virtual void OnDisplayResolutionChangedMsg(int32_t nColorDepth, int32_t nScreenWidth, int32_t nScreenHeight) = 0;

    /** Handle the system notification message for DPI changes (WM_DPICHANGED)
    * @param [in] fNewDisplayScale New window UI display scale value; 1.0f means no scaling
    * @param [in] fNewPixelDensity New window pixel density value (used only by the SDL implementation)
    */
    virtual void OnDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) = 0;

    /** Handle the system notification message for DWM composition changes (WM_DWMCOMPOSITIONCHANGED)
    * @param [in] bDwmCompositionEnabled true means DWM composition is enabled, false means disabled
    */
    virtual void OnDwmCompositionChangedMsg(bool /*bDwmCompositionEnabled*/) {}

    /** @}*/

protected:
    /** Get the window interface corresponding to a point
    * @param [in] pt Screen coordinate point
    * @param [in] bIgnoreChildWindow true ignores child windows, false does not ignore child windows
    */
    WindowBase* WindowBaseFromPoint(const UiPoint& pt, bool bIgnoreChildWindow = false);

    /** Handle the system notification message for DPI changes
    * @param [in] fNewDisplayScale New window UI display scale value; 1.0f means no scaling
    * @param [in] fNewPixelDensity New window pixel density value (used only by the SDL implementation)
    */
    void OnProcessDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity);

    /** Clean up window resources
    */
    void ClearWindowBase();

    /** Actively dispatch a message (kWindowMsgBegin - kWindowMsgEnd) to message handlers registered in the window's event callback manager
    * @param [in] eventType Converted message body
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @param [in] pt Coordinate point corresponding to the mouse event
    * @param [in] modifierKey Keyboard modifier state corresponding to the mouse event (valid values: ModifierKey::kControl, ModifierKey::kShift)
    * @param [in] msg Message content
    */
    bool SendWindowEvent(EventType eventType, WPARAM wParam = 0, LPARAM lParam = 0);
    bool SendWindowMouseEvent(EventType eventType, const UiPoint& pt, uint32_t modifierKey);
    bool SendWindowEvent(const EventArgs& msg);

    /** Get the shadow state at window initialization (from shadow_attached parsed from the window configuration XML)
    */
    bool IsInitShadowAttached() const { return m_bInitShadowAttached; }

private:
    /** Initialize window data (internal function; subclasses overriding it must call the base class function, otherwise functionality is affected)
    */
    void InitWindowBase();

private:
    /// Override parent class method; see parent declaration (window state queries and requests such as DPI, shadow, size, title bar, fullscreen, painting)
    virtual const DpiManager& OnNativeGetDpi() const override final;
    virtual void OnNativeGetShadowCorner(UiPadding& rcShadow) const override final;
    virtual void OnNativeUpdateShadowInputRegion(bool bEnableClickThrough) override final;
    virtual UiRect OnNativeGetSizeBox() const override final;
    virtual void OnNativeUseSystemCaptionBarChanged() override final;
    virtual void OnNativeGetCaptionRect(UiRect& captionRect) const override final;
    virtual void OnNativeGetSysMenuRect(UiRect& sysMenuRect) const override final;
    virtual bool OnNativeIsPtInCaptionBarControl(const UiPoint& pt) const override final;
    virtual bool OnNativeIsHitTestTransparent(const UiPoint& pt) const override final;
    virtual bool OnNativeHasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const override final;
    virtual bool OnNativeIsPtInMaximizeRestoreButton(const UiPoint& pt) const override final;
    virtual void OnNativeWindowEnterFullscreen() override final;
    virtual void OnNativeWindowExitFullscreen() override final;
    virtual void OnNativePreCloseWindow() override final;
    virtual void OnNativePostCloseWindow() override final;
    virtual bool OnNativePreparePaint() override final;
    virtual IRenderWindow* OnNativeGetRender() const override final;
    virtual Control* OnNativeFindControl(const UiPoint& pt) const override final;
    virtual bool OnNativeRequestSetLayeredWindow(bool bIsLayeredWindow, bool bRedraw) override final;

    /// Override parent class method; see parent declaration (window messages)
    virtual void    OnNativeFinalMessage() override final;
    virtual LRESULT OnNativeWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (display and DPI change messages)
    virtual void    OnNativeDisplayResolutionChangedMsg(int32_t nColorDepth, int32_t nScreenWidth, int32_t nScreenHeight) override final;
    virtual void    OnNativeProcessDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) override final;
    virtual void    OnNativeDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) override final;
    virtual void    OnNativeDwmCompositionChangedMsg(bool bDwmCompositionEnabled) override final;

    /// Override parent class method; see parent declaration (window creation, position/size, show and paint messages)
    virtual void    OnNativeCreateWndMsg(bool bDoModal, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeWindowPosChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeShowWindowMsg(bool bShow, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativePaintMsg(const UiRect& rcPaint, const NativeMsg& nativeMsg, bool& bHandled) override;

    /// Override parent class method; see parent declaration (focus messages)
    virtual LRESULT OnNativeSetFocusMsg(INativeWindow* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeKillFocusMsg(INativeWindow* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (window activation messages)
    virtual LRESULT OnNativeActivateMsg(bool bActive, const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (input method messages)
    virtual LRESULT OnNativeImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeImeEndCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (mouse messages: cursor and context menu)
    virtual LRESULT OnNativeSetCursorMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (keyboard messages)
    virtual LRESULT OnNativeKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeHotKeyMsg(int32_t hotkeyId, VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (mouse messages)
    virtual LRESULT OnNativeMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual LRESULT OnNativeCaptureChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) override final;

    /// Override parent class method; see parent declaration (window close and snap messages)
    virtual LRESULT OnNativeWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) override final;
    virtual void OnNativeWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap) override final;

    /// Override parent class method; see parent declaration (drag-and-drop messages)
    virtual void OnNativeDropEnterMsg(ControlDropType dropType, void* pDropData) override final;
    virtual void OnNativeDropOverMsg(ControlDropType dropType, void* pDropData) override final;
    virtual void OnNativeDropMsg(ControlDropType dropType, void* pDropData) override final;
    virtual void OnNativeDropLeaveMsg() override final;

private:
    /** Type of window size change (internal value)
    */
    enum class WindowSizeState: uint8_t
    {
        kUnknown    = 0,
        kMinimized  = 1,  //Window is minimized
        kRestored   = 2,  //Window is in restored state
        kMaximized  = 3,  //Window is maximized
        kFullscreen = 4   //Window is fullscreen
    };

private:
    //Parent window
    ControlPtrT<WindowBase> m_pParentWindow;

    //Message filter list for this window
    std::vector<IUIMessageFilter*> m_aMessageFilters;

    //The window's own DPI manager
    std::unique_ptr<DpiManager> m_dpi;

private:
    //Text ID of the window title bar text
    std::string m_textId;

    //Window ID
    std::string m_windowId;

    //Class name of the window
    std::string m_windowClassName;

    //Resizable border range information for the window
    UiRect m_rcSizeBox;

    //Window corner radius information (unscaled by DPI)
    UiSize m_szRoundCorner;

    //Title bar area information
    UiRect m_rcCaption;

    //Window menu area (double-click this area to close the window; clicking shows the system window menu)
    UiRect m_rcSysMenuRect;

private:
    /** Window implementation class
    */
    std::unique_ptr<NativeWindow> m_pNativeWindow;

    /** Window events
    */
    EventMap m_windowEventMap;

    //Whether the UI has completed its first display
    bool m_bWindowFirstShown;

    //Whether the window is active (foreground active window); true by default
    bool m_bWindowActive;

    //Whether the window RGN has been updated (the window must have it set once after first creation, otherwise display may be abnormal)
    bool m_bWindowRgnUpdated;

    //Whether the window RGN is currently set: true means set, false means not set
    bool m_bWindowRgnSetFlag;

    //Window state
    WindowSizeState m_windowSizeState;

    //Whether a DragEnter message was sent, ensuring DragLeave messages match
    bool m_bSendDragEnterMsg;

    //Whether the application layer explicitly set the layered-window property (window configuration XML does not count; not restricted by this flag when the system title bar is mutually exclusive)
    bool m_bLayeredWindowSetFlag;

    //Shadow state at window initialization (from shadow_attached parsed from the window configuration XML)
    bool m_bInitShadowAttached;
    bool m_bShowCaptionTitle = true;
    std::string m_strCaptionTitleStyle;

};

} // namespace ui

#endif // UI_CORE_WINDOW_BASE_H_

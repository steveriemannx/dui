#ifndef UI_CORE_NATIVE_WINDOW_WINDOWS_H_
#define UI_CORE_NATIVE_WINDOW_WINDOWS_H_

#include "dui/Core/NativeWindowShadow.h"
#include "dui/Core/INativeWindow.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Core/WindowCreateAttributes.h"
#include "dui/Utils/FilePath.h"

#if defined (DUI_BUILD_FOR_WIN)

#include "dui/dui_config_windows.h"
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

    /** 显示模态窗口
    * @param [in] pParentWindow 父窗口
    * @param [in] createParam 创建窗口所需的参数
    * @param [in] createAttributes XML文件中Window的相关属性
    * @param [in] bCloseByEsc 按ESC键的时候，是否关闭窗口
    * @param [in] bCloseByEnter 按Enter键的时候，是否关闭窗口
    * @return 窗口退出时的返回值, 如果失败则返回-1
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

    /** True when the platform provides OS shadows (Windows: DWM composition on)
    */
    bool IsSystemShadowSupported() const;

    /** Enable/disable the OS-provided shadow; returns false when unsupported
     *  or the native call failed
    */
    bool SetSystemShadowType(NativeWindowShadowType nativeShadowType);

    /** Current OS shadow state
    */
    NativeWindowShadowType GetSystemShadowType() const;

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
    /** 设置是否为层窗口（WS_EX_LAYERED）
    *   窗口创建前调用时，该设置会写入窗口创建参数，并在创建窗口时优先于XML配置；
    *   窗口创建后调用时，只有在系统窗口样式设置成功后才会更新内部状态。
    * @param [in] bIsLayeredWindow true表示设置为层窗口，否则设置为非层窗口
    * @param [in] bRedraw 是否重绘窗口（属性更改后，如果不重绘，则界面可能显示异常）
    */
    bool SetLayeredWindow(bool bIsLayeredWindow, bool bRedraw);

    /** 是否为层窗口
    * @note 窗口创建后，该值与窗口实际扩展样式中的 WS_EX_LAYERED 保持一致
    */
    bool IsLayeredWindow() const;

    /** Set the window transparency (only valid when IsLayeredWindow() is true)
    * @param [in] nAlpha The transparency value [0, 255]; when nAlpha is 0, the window is fully transparent. When nAlpha is 255, the window is opaque.
    *             This parameter is used as a parameter in the UpdateLayeredWindow function.
    */
    void SetLayeredWindowAlpha(int32_t nAlpha);

    /** 获取窗口透明度(仅当IsLayeredWindow()为true的时候有效)
    * @return 返回透明度数值[0, 255]，0表示完全透明，255表示不透明
    */
    uint8_t GetLayeredWindowAlpha() const;

    /** 设置窗口不透明度(仅当IsLayeredWindow()为true的时候有效；该函数不会自动设置分层窗口属性，设置分层窗口的工作由调用方负责)
    * @param [in] nAlpha 透明度数值[0, 255]，当 nAlpha 为 0 时，窗口是完全透明的。 当 nAlpha 为 255 时，窗口是不透明的。
    *             该参数在SetLayeredWindowAttributes函数中作为参数使用(bAlpha)。
    */
    void SetLayeredWindowOpacity(int32_t nAlpha);

    /** 获取窗口不透明度(仅当IsLayeredWindow()为true的时候有效)
    * @return 返回不透明度数值[0, 255]，0表示完全透明，255表示不透明
    */
    uint8_t GetLayeredWindowOpacity() const;

    /** 设置是否使用系统标题栏（设置结果是否成功，需要通过IsUseSystemCaption查询，某些情况下不支持系统标题栏，会设置不成功）
     * @param [in] bUseSystemCaption true表示使用系统标题栏，false表示不使用系统标题栏
     * @param [in] bTrigerChangedCallback true表示触发回调函数，false表示不触发回调函数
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

    /** 当前窗口是否为激活状态（前台活动窗口）
    * @note 该接口仅查询当前线程的活动窗口，供诊断/兜底使用
    */
    bool IsWindowActive() const;

    /** 检查并确保当前窗口为焦点窗口
    */
    void CheckSetWindowFocus();

    /** 窗口是否为"不抢焦点"窗口（创建时带 WS_EX_NOACTIVATE 属性）
    */
    bool IsWindowNoActivate() const;

    /** 投递一个消息到消息队列
    * @param [in] uMsg 消息类型
    * @param [in] wParam 消息附加参数
    * @param [in] lParam 消息附加参数
    * @return 返回窗口对消息的处理结果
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

    /** 窗口是否支持最大化
    *  判定依据：窗口含 WS_MAXIMIZEBOX 风格(且不是子窗口)；
    *  固定尺寸的窗口(不可调整大小)没有 WS_MAXIMIZEBOX，系统标题栏的最大化按钮也是灰的。
    *  说明：该判定是静态的(无副作用)；已处于全屏状态的窗口不参与本判定
    *        (进入全屏时窗口风格中保留了 WS_MAXIMIZEBOX)。
    *        全屏能力与最大化不同，参见 IsWindowFullscreenSupported()。
    *  注意：Windows 后端不对 ShowWindow(kSW_SHOW_MAXIMIZED/kSW_RESTORE) 做能力拦截：
    *        SW_MAXIMIZE 不依赖 WS_MAXIMIZEBOX，且最大化后的状态与实际状态一致，
    *        因此本接口主要用于查询能力与上层(按钮状态)决策，与 SDL 后端的行为不同；
    *        另外 dui 会按"是否存在最大化按钮"补充 WS_MAXIMIZEBOX，
    *        因此带最大化按钮的窗口通常返回 true。
    */
    bool IsWindowMaximizable() const;

    /** 窗口是否支持全屏
    *  判定依据：非嵌入的子窗口即可全屏(全屏是改变窗口风格与位置，不依赖 WS_MAXIMIZEBOX，
    *  固定尺寸的窗口、弹出式窗口都可以正常全屏)。
    *  说明：该判定是静态的(无副作用)；已处于全屏状态的窗口直接返回true。
    */
    bool IsWindowFullscreenSupported() const;

    /** 窗口是否为最小化状态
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
    /** 设置窗口位置（对 ::SetWindowPos API 的一层封装，内部无DPI缩放）
    * @param [in] pInsertAfterWindow 插入位置的参照窗口，对应 SetWindowPos 的 hWndInsertAfter 选项
    * @param [in] insertAfterFlag 参照窗口为空时使用的插入位置标志, 参考 InsertAfterFlag 枚举
    * @param [in] X 窗口的X坐标
    * @param [in] Y 窗口的Y坐标
    * @param [in] cx 窗口的宽度
    * @param [in] cy 窗口的高度
    * @param [in] uFlags 参考 enum WindowPosFlags 选项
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

    /** 设置窗口大小的最大值（宽度和高度，内部不按DPI调整大小，DPI自适应需要调用方来做）
    * @param [in] szMaxWindow 窗口的最大宽度和最大高度，如果值为0，表示不做限制
    */
    void SetWindowMaximumSize(const UiSize& szMaxWindow);

    /** 获取窗口大小的最大值（宽度和高度）
    */
    const UiSize& GetWindowMaximumSize() const;

    /** 设置窗口大小的最小值（宽度和高度，内部不按DPI调整大小，DPI自适应需要调用方来做）
    * @param [in] szMinWindow 窗口的最小宽度和最小高度，如果值为0，表示不做限制
    */
    void SetWindowMinimumSize(const UiSize& szMinWindow);

    /** 获取窗口大小的最小值（宽度和高度）
    */
    const UiSize& GetWindowMinimumSize() const;

public:
    /** 设置当要捕获的鼠标窗口句柄为当前绘制窗口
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

    /** 判断是否允许拖放操作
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
    /** 系统是否支持系统级别的窗口阴影（仅判断系统能力：DWM合成是否已开启）
    * @note 该函数不判断具体窗口是否能够显示系统阴影，窗口级判断请使用 IsSystemShadowSupported()
    */
    static bool IsSystemShadowSupportedBySystem();

    /** 当前窗口是否支持系统级别的窗口阴影
    *   判断条件：系统支持（DWM合成已开启）、不是子窗口，
    *             且窗口样式包含 WS_THICKFRAME 或完整的 WS_CAPTION（DWM 只为含有非客户区边框的窗口绘制阴影）。
    *   窗口尚未创建时，按系统能力判断（创建后由窗口属性应用流程按实际样式重新推导）。
    */
    bool IsSystemShadowSupported() const;

    /** 当前是否正在使用系统级别的窗口阴影（支持，并且已经开启）
    */
    bool IsSystemShadowEnabled() const;

    /** 设置系统级别的窗口阴影
    */
    bool SetSystemShadowType(NativeWindowShadowType nativeShadowType);

    /** 获取系统级别的窗口阴影
    */
    NativeWindowShadowType GetSystemShadowType() const;

    /** 获取系统阴影的边框线条宽度（视觉边线）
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

    //部分NC消息处理函数，以实现基本功能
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

    // 控件通知、命令、控件颜色消息处理函数
    LRESULT OnNotifyMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnCommandMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnCtlColorMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    // 指针与触摸消息处理函数
    LRESULT OnPointerMsgs(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);
    LRESULT OnTouchMsg(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled);

    // 窗口创建与初始化消息处理函数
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

    /** 判断指定窗口是否为本窗口所拥有的窗口（沿Owner链向上查找）
    *   菜单、下拉框、浮层、Toast等弹出窗口以父窗口为Owner，
    *   它们成为前台窗口时，父窗口只是把前台让给了自己的子窗口，不属于真正的失活
    * @param [in] hWnd 待判断的窗口句柄
    * @return true表示hWnd的Owner链中包含本窗口
    */
    bool IsOwnedWindow(HWND hWnd) const;

    /** 窗口真正失活时，把失活状态同步给Owner链上的dui窗口
    *   弹出窗口(菜单、下拉框、浮层、Toast等)可能是系统当前激活的窗口，
    *   主窗口此前因"把前台让给子窗口"而保持激活；若此时不传播，
    *   切换到其它应用后主窗口会残留激活外观
    */
    void NotifyOwnerChainDeactivated();

    /** 获取指定窗口所在显示器的显示器矩形和工作区矩形
    * @param [in] hWnd 窗口句柄
    * @param [out] rcMonitor 显示器的矩形区域
    * @param [out] rcWork 显示器的工作区矩形
    */
    bool GetMonitorRect(HWND hWnd, UiRect& rcMonitor, UiRect& rcWork) const;

    /** 获取指定窗口的窗口区矩形
    * @param [in] hWnd 窗口句柄
    * @param [out] rcWindow 返回窗口左上角和右下角的屏幕坐标
    */
    void GetWindowRect(HWND hWnd, UiRect& rcWindow) const;

    /** 获取一个消息的按键标志位
    * @param [in] message 消息类型
    * @param [in] wParam 消息的wParam参数
    * @param [in] lParam 消息的lParam参数
    * @param [out] modifierKey 返回标志位，参见类型定义：ModifierKey
    * @return 返回true表示成功获取按键标志位，否则返回false
    */
    bool GetModifiers(UINT message, WPARAM wParam, LPARAM lParam, uint32_t& modifierKey) const;

    /** 设置是否为层窗口（仅修改窗口样式，不更新m_bIsLayeredWindow）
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
    /** The interface receiving window events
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

    /** 是否为层窗口（WS_EX_LAYERED）
    *   不变量：窗口创建后，该值必须与窗口实际扩展样式中的 WS_EX_LAYERED 保持一致
    */
    bool m_bIsLayeredWindow;

    /** 创建窗口前，用户是否显式调用过SetLayeredWindow
    *   用于确定创建窗口时的优先级：
    *   创建前API设置 > 窗口XML配置 > 窗口创建参数（m_createParam.m_dwExStyle）
    */
    bool m_bLayeredWindowSetBeforeCreate;

    //窗口透明度，该值在UpdateLayeredWindow函数中作为参数使用(BLENDFUNCTION.SourceConstantAlpha)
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

    /** The drag-and-drop implementation interface
    */
    WindowDropTarget* m_pWindowDropTarget;

    /** The UI scale of the window
    */
    uint32_t m_nWindowDpiScaleFactor;

    /** Whether it is a child window (has the WS_CHILD style)
    */
    bool m_bChildWindow;

    /** 自上次绘制以来，界面内容是否发生了变化
    *   （用于区分"内容失效需要重绘"与"仅窗口暴露需要重新提交缓冲"）
    */
    bool m_bContentDirty;

    /** 自上次绘制以来，界面内容是否发生了变化
    *   （用于区分"内容失效需要重绘"与"仅窗口暴露需要重新提交缓冲"）
    */
    bool m_bContentDirty;

    /** 自上次绘制以来，界面内容是否发生了变化
    *   （用于区分"内容失效需要重绘"与"仅窗口暴露需要重新提交缓冲"）
    */
    bool m_bContentDirty;

private:
    /** The IDataObject associated with the drag operation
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

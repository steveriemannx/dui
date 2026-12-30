#ifndef UI_CORE_INATIVE_WINDOW_H_
#define UI_CORE_INATIVE_WINDOW_H_

#include "dui/Core/Keyboard.h"
#include "dui/Core/Callback.h"
#include "dui/Core/UiTypes.h"
#include "dui/Core/WindowMessage.h"
#include "dui/Core/DpiManager.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Window message filter interface, used to intercept window procedure messages before the Window class handles them
*/
class DUI_API IUIMessageFilter
{
public:
    virtual ~IUIMessageFilter() = default;

    /**  Message handler with higher priority than the Window class message handler
    * @param [in] uMsg Message content
    * @param [in] wParam Additional message parameter
    * @param [in] lParam Additional message parameter
    * @param [out] bHandled Return false to continue dispatching the message; return true to stop dispatching it
    * @return Returns the message handling result
    */
    virtual LRESULT FilterMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) = 0;
};

class Control;

class DUI_API INativeWindow: public SupportWeakCallback
{
public:
    virtual ~INativeWindow() = default;

    /** Get the DPI manager corresponding to this window
    */
    virtual const DpiManager& OnNativeGetDpi() const = 0;

    /** Get the window shadow size
    * @param [out] rcShadow Get the corner radius size
    */
    virtual void OnNativeGetShadowCorner(UiPadding& rcShadow) const = 0;

    /** Update the mouse input region for the custom-drawn shadow area (only needs implementation on Wayland; other platforms need not handle it)
    *  Under Wayland, other windows cannot be queried and activated, so the custom-drawn shadow area is excluded from the window input region,
    *  and the window manager delivers clicks directly to the underlying window.
    * @param [in] bEnableClickThrough true means the shadow area does not receive mouse events (clicks pass through to the underlying window);
    *                                 false means the entire window receives mouse events
    */
    virtual void OnNativeUpdateShadowInputRegion(bool /*bEnableClickThrough*/) {}

    /** Get the size of the resizable border on all four sides of the window
    */
    virtual UiRect OnNativeGetSizeBox() const = 0;

    /** Switch between the system title bar and the custom-drawn title bar
    */
    virtual void OnNativeUseSystemCaptionBarChanged() = 0;

    /** Get the window title bar area (draggable region), corresponding to the caption attribute in XML
    * @param [out] captionRect Returns the rectangle of the title bar area (rcClient represents the window client area rectangle):
    *              Title bar left  : rcClient.left + rcCaption.left
    *              Title bar top   : rcClient.top + rcCaption.top
    *              Title bar right : rcClient.right - rcCaption.right
    *              Title bar bottom: rcClient.top + rcCaption.bottom
    */
    virtual void OnNativeGetCaptionRect(UiRect& captionRect) const = 0;

    /** Get the rectangle occupied by the system menu in the window title bar area; double-clicking this area closes the window; corresponds to the sys_menu_rect attribute in XML,
    *@param [out] sysMenuRect Returns the rectangle; it must be a subregion of the client area corresponding to caption
    */
    virtual void OnNativeGetSysMenuRect(UiRect& sysMenuRect) const = 0;

    /** Check whether a point is on a control placed in the title bar
    */
    virtual bool OnNativeIsPtInCaptionBarControl(const UiPoint& pt) const = 0;

    /** Mouse hit test: whether mouse messages at the specified client-area point pass through to the underlying window
    *   Used when part of a window does not receive mouse messages (e.g., the shadow area of a floating window)
    * @param [in] pt Client-area coordinate point
    * @return Returns true if the point does not receive mouse messages (passes through to the underlying window), false for normal reception
    */
    virtual bool OnNativeIsHitTestTransparent(const UiPoint& /*pt*/) const { return false; }

    /** Check whether there are maximize and minimize buttons
    * @param [out] bMinimizeBox Returns true if there is a minimize button
    * @param [out] bMaximizeBox Returns true if there is a maximize button
    */
    virtual bool OnNativeHasMinMaxBox(bool& bMinimizeBox, bool& bMaximizeBox) const = 0;

    /** Check whether a point is on the maximize or restore button
    */
    virtual bool OnNativeIsPtInMaximizeRestoreButton(const UiPoint& pt) const = 0;

    /** Enter fullscreen mode
    */
    virtual void OnNativeWindowEnterFullscreen() = 0;

    /** Exit fullscreen mode
    */
    virtual void OnNativeWindowExitFullscreen() = 0;

    /** Called when the window is about to close, allowing subclasses to perform cleanup work
    */
    virtual void OnNativePreCloseWindow() = 0;

    /** Called after the window has closed, allowing subclasses to perform cleanup work
    */
    virtual void OnNativePostCloseWindow() = 0;

    /** Prepare for drawing
    * @return Returns true to continue drawing, false to skip drawing
    */
    virtual bool OnNativePreparePaint() = 0;

    /** Get the window drawing engine object
    */
    virtual IRenderWindow* OnNativeGetRender() const = 0;

    /** Get the control interface at the specified coordinate point
    * @param [in] pt Client-area coordinate point
    */
    virtual Control* OnNativeFindControl(const UiPoint& pt) const = 0;

    /** Request to set the window's layered window attribute (to support transparency)
    * @param [in] bIsLayeredWindow true means set as a layered window, otherwise set as a non-layered window
    * @param [in] bRedraw Whether to redraw the window (after the attribute changes, the display may be abnormal if not redrawn)
    * @return Returns true on success, otherwise false
    */
    virtual bool OnNativeRequestSetLayeredWindow(bool bIsLayeredWindow, bool bRedraw) = 0;

public:
    /** @name Window message handling
     * @{
     */
     /** Called when the window is destroyed; this is the last message of the window (the default implementation cleans up resources and calls OnDeleteSelf to destroy the window object)
     */
    virtual void OnNativeFinalMessage() = 0;

    /** Window message dispatch function
    */
    virtual LRESULT OnNativeWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam, bool& bHandled) = 0;

    /** Handle the system notification message for screen resolution changes (WM_DISPLAYCHANGE)
    * @param [in] nColorDepth New display color depth in bits per pixel
    * @param [in] nScreenWidth Horizontal screen resolution
    * @param [in] nScreenHeight Vertical screen resolution
    */
    virtual void OnNativeDisplayResolutionChangedMsg(int32_t nColorDepth, int32_t nScreenWidth, int32_t nScreenHeight) = 0;

    /** Handle the system notification message for DPI changes (WM_DPICHANGED) for internal processing
    * @param [in] fNewDisplayScale New window display scale value; 1.0f means no scaling
    * @param [in] fNewPixelDensity New window pixel density value (used only in the SDL implementation)
    */
    virtual void OnNativeProcessDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) = 0;

    /** Handle the system notification message for DPI changes (WM_DPICHANGED) to notify the application layer
    * @param [in] fNewDisplayScale New window display scale value; 1.0f means no scaling
    * @param [in] fNewPixelDensity New window pixel density value (used only in the SDL implementation)
    */
    virtual void OnNativeDisplayScaleChangedMsg(float fNewDisplayScale, float fNewPixelDensity) = 0;

    /** Handle the system notification message for DWM composition changes (WM_DWMCOMPOSITIONCHANGED)
    * @param [in] bDwmCompositionEnabled true means DWM composition is enabled, false means DWM composition is disabled
    */
    virtual void OnNativeDwmCompositionChangedMsg(bool bDwmCompositionEnabled) = 0;

    /** Window creation succeeded event (WM_CREATE/WM_INITDIALOG)
    * @param [in] bDoModal Whether this is a modal dialog shown via the DoModal function
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual void OnNativeCreateWndMsg(bool bDoModal, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window position or size changed (WM_WINDOWPOSCHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeWindowPosChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window size changed (WM_SIZE)
    * @param [in] sizeType Type of the window size change trigger
    * @param [in] newWindowSize New window size (width and height)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window moved (WM_MOVE)
    * @param [in] ptTopLeft x and y coordinates of the top-left corner of the window client area (in screen coordinates)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMoveMsg(const UiPoint& ptTopLeft, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window shown or hidden (WM_SHOWWINDOW)
    * @param [in] bShow true means the window is being shown, false means it is being hidden
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeShowWindowMsg(bool bShow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window drawing (SDL_EVENT_WINDOW_EXPOSED/WM_PAINT)
    * @param [in] rcPaint Rectangle region that needs to be updated for this drawing
    * @param [in] nativeMsg Raw message content received from the system
    *             SDL implementation: nativeMsg.uMsg is SDL_EVENT_WINDOW_EXPOSED, and nativeMsg.wParam is an SDL_Window* pointer
    *             Windows implementation: nativeMsg.uMsg is WM_PAINT, and nativeMsg.wParam is the window's HWND handle
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */    
    virtual LRESULT OnNativePaintMsg(const UiRect& rcPaint, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window gained focus (WM_SETFOCUS)
    * @param [in] pLostFocusWindow Window that lost keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeSetFocusMsg(INativeWindow* pLostFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window lost focus (WM_KILLFOCUS)
    * @param [in] pSetFocusWindow Window receiving keyboard focus (may be nullptr)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeKillFocusMsg(INativeWindow* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Whether the window is active (foreground active window)
    * @return Returns true if the window is active
    * @note This interface is only for diagnostics/fallback; UI-layer state decisions use the cached active state in WindowBase
    */
    virtual bool IsWindowActive() const = 0;

    /** Window active state changed (WM_ACTIVATE / SDL focus event)
    * @param [in] bActive true means the window became active, false means it lost activation
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeActivateMsg(bool bActive, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Notify the application of input focus changes (WM_IME_SETCONTEXT)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeImeSetContextMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** IME started generating a composition string (WM_IME_STARTCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeImeStartCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Change key composition state (WM_IME_COMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeImeCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** IME ended composition (WM_IME_ENDCOMPOSITION)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeImeEndCompositionMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Set cursor (WM_SETCURSOR)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return If the application handles this message, it should return TRUE to stop further processing or FALSE to continue
    */
    virtual LRESULT OnNativeSetCursorMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Notifies the window that the user wants to display a context menu (WM_CONTEXTMENU); the user may have right-clicked the mouse (right-clicked in the window), pressed Shift+F10, or pressed the application key (context menu key) available on some keyboards.
    * @param [in] pt Mouse position in client coordinates; (-1,-1) means the user pressed SHIFT+F10
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeContextMenuMsg(const UiPoint& pt, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key down (WM_KEYDOWN or WM_SYSKEYDOWN)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key up (WM_KEYUP or WM_SYSKEYUP)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeKeyUpMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Key press (WM_CHAR)
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kFirstPress, ModifierKey::kAlt
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeCharMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Hotkey message (WM_HOTKEY)
    * @param [in] hotkeyId Hotkey ID
    * @param [in] vkCode Virtual key code
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kAlt, ModifierKey::kControl, ModifierKey::kShift, ModifierKey::kWin
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeHotKeyMsg(int32_t hotkeyId, VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse wheel rotated (WM_MOUSEWHEEL)
    * @param [in] wheelDelta Wheel rotation distance, expressed as a multiple or fraction of WHEEL_DELTA (120). A positive value means the wheel rotates forward (away from the user); a negative value means it rotates backward (toward the user)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseWheelMsg(int32_t wheelDelta, const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse move message (WM_MOUSEMOVE)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] bFromNC true means this is an NC message (WM_NCMOUSEMOVE), false means it is a WM_MOUSEMOVE message
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseMoveMsg(const UiPoint& pt, uint32_t modifierKey, bool bFromNC, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse hover message (WM_MOUSEHOVER)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseHoverMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Mouse leave message (WM_MOUSELEAVE)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button down message (WM_LBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseLButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button up message (WM_LBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseLButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Left mouse button double-click message (WM_LBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseLButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button down message (WM_RBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseRButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button up message (WM_RBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseRButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Right mouse button double-click message (WM_RBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseRButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button down message (WM_MBUTTONDOWN)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseMButtonDownMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button up message (WM_MBUTTONUP)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseMButtonUpMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Middle mouse button double-click message (WM_MBUTTONDBLCLK)
    * @param [in] pt Mouse position in client coordinates
    * @param [in] modifierKey Key modifier flags; valid values: ModifierKey::kControl, ModifierKey::kShift
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeMouseMButtonDbClickMsg(const UiPoint& pt, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window lost mouse capture (WM_CAPTURECHANGED)
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeCaptureChangedMsg(const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window close message (WM_CLOSE)
    * @param [in] wParam The message's wParam parameter
    * @param [in] nativeMsg Raw message content received from the system
    * @param [out] bHandled Whether the message has been handled; return true to indicate it was handled successfully and should not be passed to the window procedure; return false to continue passing it to the window procedure
    * @return Returns the message handling result; if the application handles this message, it should return zero
    */
    virtual LRESULT OnNativeWindowCloseMsg(uint32_t wParam, const NativeMsg& nativeMsg, bool& bHandled) = 0;

    /** Window position snap operations
    * @param [in] bLeftSnap Snap to the left edge
    * @param [in] bRightSnap Snap to the right edge
    * @param [in] bTopSnap Snap to the top edge
    * @param [in] bBottomSnap Snap to the bottom edge
    */
    virtual void OnNativeWindowPosSnapped(bool bLeftSnap, bool bRightSnap, bool bTopSnap, bool bBottomSnap) = 0;

    /** Window drag-and-drop operation interface (parameters depend on the implementation)
    * @param [in] dropType Source type of the drag-and-drop operation
    * @param [in,out] pDropData The concrete type depends on dropType:
    *                 When dropType is kControlDropTypeWindows (Windows platform SDK implementation), pDropData is of type ControlDropData_Windows*
    *                 When dropType is kControlDropTypeSDL (SDL implementation), pDropData is of type ControlDropData_SDL*
    *                 pDropData->m_bHandled is the message-handled flag; if true, the event has been handled and is no longer forwarded to other UI controls, effectively intercepting the message
    *                 pDropData->m_hResult is the return value after handling the message, ultimately returned to the OS; on Windows, success returns S_OK
    */
    virtual void OnNativeDropEnterMsg(ControlDropType dropType, void* pDropData) = 0;
    virtual void OnNativeDropOverMsg(ControlDropType dropType, void* pDropData) = 0;
    virtual void OnNativeDropMsg(ControlDropType dropType, void* pDropData) = 0;
    virtual void OnNativeDropLeaveMsg() = 0;

    /** @}*/

};

} // namespace ui

#endif // UI_CORE_INATIVE_WINDOW_H_

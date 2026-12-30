#ifndef UI_CONTROL_FLYOUT_H_
#define UI_CONTROL_FLYOUT_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Core/INativeWindow.h"
#include <functional>
#include <memory>
#include <vector>

namespace ui
{

class AnimationPlayer;

/** General-purpose flyout/popup window (Flyout/Popup)
*   Features:
*   1. Pops up anchored around the host control with support for 8 placements; when there is insufficient space in the primary placement it automatically flips to the opposite side and is clamped within the monitor work area
*   2. Does not steal focus by default (WS_EX_NOACTIVATE); the parent window stays active while the flyout is shown so interaction can continue
*   3. Automatically closes by default when clicking outside the flyout or pressing Esc (controlled separately by SetAutoDismiss / SetClickOutsideDismiss)
*   4. Can host arbitrary Box content (described by XML), draws itself using theme colors, and supports window shadows
*   5. Non-modal window: the framework automatically deletes the object after the window closes; callers do not need to release it manually
*   6. The window shadow does not intercept the mouse: mouse operations on the shadow area pass through to the window beneath the flyout (Windows platform),
*      and the shadow is not included in the "is the mouse inside the flyout" test either (see GetVisualRect)
*
*   Usage:
*   @code
*       ui::Flyout* pFlyout = new ui::Flyout(this);
*       pFlyout->SetSkinFolder(GetResourcePath().ToString());
*       pFlyout->ShowAt(pAnchorButton, "my_flyout.xml", ui::Flyout::Placement::Bottom);
*       ui::Button* pBtn = dynamic_cast<ui::Button*>(pFlyout->FindControl("action"));
*   @endcode
*/
class DUI_API Flyout : public WindowImplBase
{
    typedef WindowImplBase BaseClass;

public:
    /** Popup placement of the flyout relative to the anchor control
    */
    enum class Placement : uint32_t
    {
        Bottom      = 0,    //Below the anchor, left edges aligned
        BottomEnd   = 1,    //Below the anchor, right edges aligned
        Top         = 2,    //Above the anchor, left edges aligned
        TopEnd      = 3,    //Above the anchor, right edges aligned
        Right       = 4,    //Right of the anchor, top edges aligned
        RightEnd    = 5,    //Right of the anchor, bottom edges aligned
        Left        = 6,    //Left of the anchor, top edges aligned
        LeftEnd     = 7,    //Left of the anchor, bottom edges aligned
        BottomCenter= 8,    //Below the anchor, horizontally centered
        TopCenter   = 9,    //Above the anchor, horizontally centered
        RightCenter = 10,   //Right of the anchor, vertically centered
        LeftCenter  = 11    //Left of the anchor, vertically centered
    };

    /** Reason the flyout was closed
    */
    enum class CloseReason : uint32_t
    {
        kManual         = 0,    //Actively closed by calling Dismiss
        kClickOutside   = 1,    //Clicked outside the flyout/anchor, or the flyout lost focus
        kEscape         = 2,    //The Esc key was pressed
        kAnchorLost     = 3     //The anchor control or parent window became invalid (destroyed/minimized/hidden/DPI changed)
    };

    /** Callback prototype for flyout open/close events
    * @param [in] reason Close reason (the open callback always passes CloseReason::kManual)
    */
    typedef std::function<void(CloseReason reason)> FlyoutEvent;

    /** Callback prototype after flyout layout completes (triggered before the first paint, when each control's actual layout rectangle is determined)
    */
    typedef std::function<void()> FlyoutLayoutEvent;

public:
    /** Constructor
    * @param [in] pParentWindow Parent window (the anchor control must belong to this window); the flyout is an owned window of it and is destroyed with it
    */
    explicit Flyout(Window* pParentWindow);
    virtual ~Flyout() override;

    /** Set the content XML resource loading folder (path relative to the resource root directory)
    *   Defaults to the parent window's resource path when not set
    */
    void SetSkinFolder(const std::string& skinFolder);

    /** Show the flyout around the anchor control
    * @param [in] pAnchor Anchor control
    * @param [in] xmlFile Content XML file name (resolved relative to SkinFolder); also supports XML text starting with the '<' character
    * @param [in] placement Desired popup placement; automatically flips to the opposite side when there is insufficient space
    * @return Returns true on success; if creation fails, the flyout object is automatically destroyed and false is returned, after which the object must not be accessed again
    */
    bool ShowAt(Control* pAnchor, const std::string& xmlFile, Placement placement = Placement::Bottom);

    /** Close the flyout (records the close reason as kManual)
    */
    void Dismiss();

    /** Set whether clicking outside/pressing Esc closes the flyout automatically; default is true
    * @note Non-Windows platforms: outside clicks cannot be detected in no-focus mode (SetNoFocus(true), the default),
    *       so outside-click auto-dismiss does not work in that case; to enable auto-dismiss, use SetNoFocus(false) to use focus mode
    *       (detecting outside clicks via loss of focus).
    */
    void SetAutoDismiss(bool bAutoDismiss);

    /** Whether auto-dismiss is enabled
    */
    bool IsAutoDismiss() const;

    /** Set whether clicking outside the flyout closes it automatically; default is true
    * @note Difference from SetAutoDismiss: this option controls only the "outside click" close method,
    *       while Esc-to-close is still controlled by SetAutoDismiss.
    *       Use it in controlled scenarios (for example, when an external button shows/hides the flyout) to avoid the flyout
    *       closing at the moment the mouse presses the external button, which would cause that button's Click logic to read the incorrect state "flyout already closed";
    *       when this option is disabled, outside clicks (including the shadow area) do not close the flyout, while Esc remains effective.
    */
    void SetClickOutsideDismiss(bool bDismiss);

    /** Whether clicking outside the flyout closes it
    */
    bool IsClickOutsideDismiss() const;

    /** Set whether mouse input over the window shadow area passes through to the window beneath the flyout (Windows platform only); default is true
    * @note The flyout window's shadow area displays no content but would intercept mouse messages, preventing controls beneath it from hovering
    *       or being clicked. When enabled, mouse messages over the shadow area are handled by the underlying window (consistent with the "click outside the flyout" determination).
    */
    void SetShadowClickThrough(bool bClickThrough);

    /** Whether the shadow area passes through mouse messages
    */
    bool IsShadowClickThrough() const;

    /** Get the flyout's visual area (screen coordinates, physical pixels; excludes edges occupied by the window shadow)
    * @param [out] rcVisual Returns the screen rectangle of the visual area; empty rectangle if the window is invalid
    */
    void GetVisualRect(UiRect& rcVisual) const;

    /** Determine whether a screen coordinate point (physical pixels) falls within the flyout's visual area (excluding the shadow)
    */
    bool IsPointInVisualArea(const UiPoint& ptScreen) const;

    /** Set whether the flyout follows the anchor when it moves (when the anchor is displaced by scrolling/layout changes, the flyout repositions automatically); default is true
    * @note When enabled, the flyout checks the anchor position at the outside-input detection interval (about 50 milliseconds) and repositions on displacement;
    *       repositioning keeps the placement from when it was opened without flipping (flyout content such as the pointer arrow and shadow is generated for that placement),
    *       and when that side has insufficient space the positioning logic clamps the window within the monitor work area;
    *       when the anchor is scrolled outside the window client area or the visible area of a scroll container (ScrollBox and derived classes),
    *       the flyout window is temporarily hidden (the flyout object and open state are retained, and no close callback is triggered), and when the anchor becomes visible again
    *       it automatically restores display at the new position; therefore the flyout is not lost after scrolling back and forth
    */
    void SetFollowAnchor(bool bFollow);

    /** Whether the flyout follows the anchor
    */
    bool IsFollowAnchor() const;

    /** Determine whether the anchor control is currently visible (not clipped out by the window client area or a scroll container)
    * @return Returns false when the anchor is no longer visible (for example, scrolled out of the scroll area)
    */
    bool IsAnchorVisible() const;

    /** Reposition the flyout based on the anchor's current position (call after the anchor moves; reuses the current window without rebuilding)
    *   Repositioning triggers the "layout complete" callback so subclasses can adjust content for the new window position (such as the pointer arrow)
    * @return Whether the actual placement changed after repositioning
    */
    bool UpdateAnchorPosition();

    /** Set whether the flyout avoids stealing focus when shown; default is true
    *   When set to false, the flyout acquires focus and detects outside clicks through loss of focus
    * @note Non-Windows platforms: outside-click detection is not yet supported in no-focus mode (true) (see StartDetectTimer),
    *       so the flyout cannot auto-dismiss on outside click; if that capability is needed, use false (focus mode) instead.
    */
    void SetNoFocus(bool bNoFocus);

    /** Whether focus is not stolen
    */
    bool IsNoFocus() const;

    /** Set the gap between the flyout and the anchor (logical value without DPI scaling); default is 6
    */
    void SetGap(int32_t nGap);

    /** Get the gap to the anchor (logical value without DPI scaling)
    */
    int32_t GetGap() const;

    /** Set whether automatic flipping to the opposite side is allowed when the primary placement lacks space; default is true
    */
    void SetAllowFlip(bool bAllowFlip);

    /** Whether automatic flipping to the opposite side is allowed
    */
    bool IsAllowFlip() const;

    /** Get the anchor control (may be nullptr after the flyout closes or the anchor is destroyed)
    */
    Control* GetAnchor() const;

    /** Get the desired popup placement
    */
    Placement GetPlacement() const;

    /** Get the actual popup placement (may differ from GetPlacement() after automatic flipping when the primary placement lacks space)
    * @note This value is updated when ShowAt positions the flyout; subclasses can use it to decide whether to adjust content (such as arrow orientation)
    */
    Placement GetActualPlacement() const;

    /** Whether the flyout is open
    */
    bool IsOpen() const;

    /** Register a callback invoked after the flyout opens
    */
    void AttachOpened(const FlyoutEvent& callback);

    /** Register a callback invoked when the flyout closes (triggered before the window actually closes)
    */
    void AttachClosed(const FlyoutEvent& callback);

    /** Register a callback invoked after the flyout layout completes (triggered before the first paint; also triggered after repositioning to follow the anchor and after window size changes)
    *   Used to adjust content positions based on controls' actual layout rectangles (for example, positioning the pointer arrow at the anchor center);
    *   floating controls set in the callback (float="true" keep_float_pos="true") retain their position in subsequent layouts
    */
    void AttachLayouted(const FlyoutLayoutEvent& callback);

    /** Get the currently active flyout (only one is kept at a time); returns nullptr if none
    */
    static Flyout* GetActiveFlyout();

    /** Close the currently active flyout (no-op if there is no active flyout)
    */
    static void DismissActive();

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    /** Parent window message filter callback (framework internal use; application code should not call it)
    *   Installed on the parent window while the flyout is open to synchronously detect outside clicks and focus changes
    *   Note: this mechanism relies on Win32 window messages and is not used by the SDL implementation (non-Windows platforms)
    */
    void OnParentWindowMessage(UINT uMsg, WPARAM wParam, LPARAM lParam);
#endif

public:
    //WindowImplBase interface
    virtual std::string GetSkinFolder() override;
    virtual std::string GetSkinFile() override;
    virtual void OnInitWindow() override;
    virtual void OnInitLayout() override;
    virtual void OnFinalMessage() override;

    /** In focus-stealing mode: close on loss of focus; close on Esc key
    */
    virtual LRESULT OnKillFocusMsg(WindowBase* pSetFocusWindow, const NativeMsg& nativeMsg, bool& bHandled) override;
    virtual LRESULT OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Layout is rearranged after the window size changes: re-notify the layout callback to avoid using a stale window position
    *   (on macOS, the flyout window may complete its first layout at the "creation position" before moving to the final position calculated from the anchor)
    */
    virtual LRESULT OnSizeMsg(WindowSizeType sizeType, const UiSize& newWindowSize, const NativeMsg& nativeMsg, bool& bHandled) override;

    /** Directly close the flyout when DPI changes, to avoid mismatched anchor coordinates and sizes after moving across screens
    */
    virtual void OnWindowDisplayScaleChanged(uint32_t nOldScaleFactor, uint32_t nNewScaleFactor) override;

protected:
    /** The window shadow area does not receive mouse messages: hits on the shadow area pass through to the underlying window
    *   Equivalent to the shadow hit-test filtering on the Windows platform (implemented on SDL platforms through mouse message forwarding)
    */
    virtual bool IsHitTestTransparent(const UiPoint& pt) const override;

    /** Recalculate the flyout window's size and position from the anchor and placement
    *   Subclasses call this after updating content size in place (for example, a height change caused by a change in the number of candidate rows),
    *   reusing the current window and avoiding destroy-and-recreate
    */
    void PositionAroundAnchor();

private:
    /** Calculate the flyout window's position from the anchor and placement (screen coordinates)
    * @param [in] rcAnchor Screen rectangle of the anchor (screen coordinates)
    * @param [in] szWindow Window size (including the shadow area, screen coordinates)
    * @param [in] rcShadow Window shadow insets (screen coordinates)
    * @param [in] placement Desired popup placement
    * @param [in] bAllowFlip Whether flipping to the opposite side is allowed when space is insufficient
    * @param [out] actualPlacement Actual placement used (differs from the desired placement when flipped)
    * @return Top-left corner coordinates of the window (screen coordinates)
    */
    UiPoint CalcWindowPos(const UiRect& rcAnchor, const UiSize& szWindow, const UiPadding& rcShadow,
                          Placement placement, bool bAllowFlip, Placement& actualPlacement) const;

    /** Before creating the window, estimate window size and shadow margins from the window XML attributes (screen coordinates) for initial positioning
    * @return false means the XML did not specify an initial size and estimation is not possible
    */
    bool GetPrefetchWindowSize(UiSize& szWindow, UiPadding& rcShadow);

    /** Start/stop outside-input detection (in no-focus mode, globally polls mouse and Esc state with a timer;
    *   following the anchor also relies on this timer to poll the anchor position)
    */
    void StartDetectTimer();
    void StopDetectTimer();
    void OnDetectTick();

    /** Install/remove the parent window message filter (used while the flyout is open to synchronously detect outside clicks and focus changes) */
    void InstallParentWindowFilter();
    void RemoveParentWindowFilter();

    /** When the mouse is pressed at screen coordinate ptScreen, determine whether the flyout should close
    * @return true means the flyout has been closed
    */
    bool CheckCloseOnOutsidePoint(const UiPoint& ptScreen);

    /** Trigger the "layout complete" callback (called after the first layout completes and after repositioning to follow the anchor)
    */
    void InvokeLayoutCallbacks();

    /** Execute the close flow (takes effect only once)
    */
    void DoClose(CloseReason reason);

    /** Calculate the anchor control's rectangle in screen coordinates
    *   The coordinate system matches SetWindowPos/GetMonitorWorkRect/GetCursorPos/GetWindowRect:
    *   obtained by a single ClientToScreen conversion of the control layout coordinates (physical pixels), with no additional pixel-density conversion
    */
    bool GetAnchorScreenRect(UiRect& rcAnchor) const;

    /** Determine whether a screen coordinate point falls on the anchor control
    */
    bool IsPointInAnchor(const UiPoint& ptScreen) const;

    /** Determine whether a screen coordinate point falls on the "scroll bar of the scroll container containing the anchor"
    *   Dragging/clicking a scroll bar is a scroll operation, so it should not close an anchor-following flyout as an "outside click"
    */
    bool IsPointOnAnchorScrollBar(const UiPoint& ptScreen) const;

private:
    //Parent window (non-owning reference, used only for positioning; when the parent window is destroyed, this window is destroyed with it as an owned window)
    ControlPtrT<Window> m_pParentWindow;

    //Anchor control (weak reference)
    ControlPtrT<Control> m_pAnchor;

    //Content XML file name or XML text
    UiString m_xml;

    //Resource loading folder
    UiString m_skinFolder;

    //Desired popup placement
    Placement m_placement;

    //Actual popup placement (may differ from desired after automatic flipping)
    Placement m_actualPlacement;

    //Whether auto-dismiss is enabled
    bool m_bAutoDismiss;

    //Whether to close when clicking outside the flyout (including the shadow area)
    bool m_bClickOutsideDismiss;

    //Whether mouse input over the window shadow area passes through to the window beneath the flyout
    bool m_bShadowClickThrough;

    //Whether to follow the anchor (reposition when the anchor moves; temporarily hide the window when scrolled out of the visible area)
    bool m_bFollowAnchor;

    //Whether the flyout window is temporarily hidden because the anchor is not visible (restored when the anchor becomes visible again)
    bool m_bAnchorSuspended;

    //Last recorded screen rectangle of the anchor (physical pixels), used to detect anchor displacement
    UiRect m_rcAnchorScreenLast;

    //Hit-test filter for the window shadow area (Windows platform: forwards mouse messages on the shadow to the underlying window)
    std::unique_ptr<IUIMessageFilter> m_pShadowHitTestFilter;

    //Parent window message filter (Windows platform; installed while the flyout is open to synchronously detect outside clicks and focus changes)
    std::unique_ptr<IUIMessageFilter> m_pParentWindowFilter;

    //Fade-in animation player used when showing the window (controlled by the PopupAnimation global switch)
    std::unique_ptr<AnimationPlayer> m_pFadeInPlayer;

    //Whether focus is not stolen
    bool m_bNoFocus;

    //Gap to the anchor (without DPI scaling)
    int32_t m_nGap;

    //Whether automatic flipping is allowed
    bool m_bAllowFlip;

    //Whether it is open / whether it is closing
    bool m_bOpen;
    bool m_bClosing;

    //Outside-input detection task ID (0 means no task)
    size_t m_nDetectTaskId;

    //Whether the mouse button/Esc was pressed on the previous poll (for edge detection)
    bool m_bPointerDownLast;
    bool m_bEscapeDownLast;

    //Open/close callbacks
    std::vector<FlyoutEvent> m_openedCallbacks;
    std::vector<FlyoutEvent> m_closedCallbacks;

    //Layout-complete callbacks
    std::vector<FlyoutLayoutEvent> m_layoutedCallbacks;

private:
    //Currently active flyout (only one is kept at a time)
    static ControlPtrT<Flyout> s_pActiveFlyout;

    //Outside-input detection polling interval (milliseconds)
    static const int32_t kDetectIntervalMs;
};

} // namespace ui

#endif // UI_CONTROL_FLYOUT_H_

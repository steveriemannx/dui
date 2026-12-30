#ifndef DUI_UTILS_TOAST_WND_H_
#define DUI_UTILS_TOAST_WND_H_

#include "dui/Utils/WinImplBase.h"
#include "dui/Control/Label.h"
#include "dui/Core/Callback.h"
#include <vector>
#include <memory>

namespace ui
{

class AnimationPlayer;

/** Toast action button (Win32 notification-style ActionButton, e.g. "Undo", "View details")
*   Clicking the button executes callback, then the notification closes automatically;
*   When callback is empty, clicking only closes the notification.
*/
struct ToastAction
{
    std::string     text;       //Button text (resolved by multilingual ID when bTextId=true)
    StdClosure  callback;   //Click callback (may be empty)
    bool        bTextId = false; //Whether text is a multilingual ID
};

/** Non-modal notification window with a custom-drawn skin (Toast)
*   Features:
*   1. Non-modal and does not steal focus from the parent window; the parent remains fully usable while displayed
*   2. Supports 4 types: info/success/warning/error (each with a different colored icon)
*   3. Auto-closes after a timeout (default 3000ms, customizable; 0 means no auto-close), with fade-in/out and upward-slide animations
*   4. Multiple notifications stack vertically from the anchor position; when one closes, the others smoothly fill the gap
*   5. Countdown pauses on mouse hover and resumes on mouse leave; clicking the notification closes it immediately
*   6. Message text supports multilingual IDs (bTextId=true), refreshing in real time when the language changes
*
*   Usage (static interface, fire-and-forget; the window object is destroyed automatically after closing):
*   @code
*       ui::ToastWnd::Show(this, "Saved successfully", ui::ToastWnd::kTypeSuccess);
*       ui::ToastWnd::Show(this, "STRID_NETWORK_ERROR", ui::ToastWnd::kTypeError,
*                          5000, ui::ToastWnd::kPosTop, true);
*   @endcode
*/
class DUI_API ToastWnd : public ui::WindowImplBase
{
    typedef ui::WindowImplBase BaseClass;

public:
    /** Notification type, determines the style of the left icon
    */
    enum ToastType : uint32_t
    {
        kTypeInfo    = 0,  //Info (blue i)
        kTypeSuccess = 1,  //Success (green check mark)
        kTypeWarning = 2,  //Warning (yellow !)
        kTypeError   = 3   //Error (red X)
    };

    /** Position where the notification appears (relative to the parent window's "visible content area" -- automatically inset from the parent window shadow,
    *   so it does not cover the parent window shadow; when the parent window is null, relative to the working area of its monitor)
    */
    enum ToastPosition : uint32_t
    {
        kPosTop         = 0,  //Top center (default)
        kPosCenter      = 1,  //Vertically centered
        kPosBottom      = 2,  //Bottom center
        kPosTopRight    = 3,  //Top right corner
        kPosBottomRight = 4   //Bottom right corner (system-notification style)
    };

public:
    /** Display a Toast notification (non-modal; does not block the calling thread or parent window)
    * @param [in] pParentWindow Parent window; the notification is shown near its client area; may be nullptr (positioned by the monitor working area)
    * @param [in] text Notification content; supports '\n' line breaks; long text wraps automatically
    * @param [in] type Notification type, see enum ToastType
    * @param [in] nDurationMs Auto-close duration in milliseconds, default 3000; pass 0 for no auto-close
    *                         (countdown pauses on mouse hover and resumes with the remaining time after mouse leave)
    * @param [in] position Display position, see enum ToastPosition
    * @param [in] bTextId When true, text is resolved as a multilingual ID and refreshes in real time when the language changes
    */
    static void Show(ui::Window* pParentWindow,
                     const std::string& text,
                     ToastType type = kTypeInfo,
                     int32_t nDurationMs = 3000,
                     ToastPosition position = kPosTop,
                     bool bTextId = false);

    /** Display a Toast notification with action buttons (same as above, additionally rendering a set of ActionButtons in the action area)
    * @param [in] actions Action button list (e.g. {Got it, View details}); when empty, equivalent to the 6-parameter version above
    * @note Other parameters have the same meaning as in Show above
    */
    static void Show(ui::Window* pParentWindow,
                     const std::string& text,
                     ToastType type,
                     const std::vector<ToastAction>& actions,
                     int32_t nDurationMs = 3000,
                     ToastPosition position = kPosTop,
                     bool bTextId = false);

private:
    ToastWnd();
    virtual ~ToastWnd() override;

    /** Get the window skin directory
    * @return Returns the window skin directory (relative path; currently public/toast)
    */
    virtual std::string GetSkinFolder() override;

    /** Get the window skin XML descriptor file
    * @return Returns the skin XML file name (relative to the GetSkinFolder() directory; currently toast.xml)
    */
    virtual std::string GetSkinFile() override;

    /** After window creation: populate content, bind interactions, calculate position and play the entrance animation, start the auto-close timer
    */
    virtual void OnInitWindow() override;

    /** After the window message loop ends: unregister from the active list (the non-modal window base class will then delete this)
    */
    virtual void OnFinalMessage() override;

    /** Mouse leaves the window client area (WM_MOUSELEAVE): the framework does not dispatch this message to controls,
    *   used here to resume the auto-close countdown when the mouse leaves the notification window directly
    */
    virtual LRESULT OnMouseLeaveMsg(const NativeMsg& nativeMsg, bool& bHandled) override;

private:
    /** Populate text and icon
    */
    void InitContent();

    /** Dynamically create and lay out action buttons (returns directly when there are no action buttons, without affecting the existing layout)
    */
    void InitActions();

    /** Measure the window size (including shadow) and calculate the final display position
    */
    void MeasureAndPosition();

    /** Bind click-to-close and hover pause/resume events on the root container
    */
    void InitInteraction();

    /** Start the auto-close timer
    * @param [in] nDelayMs Delay duration (milliseconds); less than or equal to 0 means no auto-close
    */
    void StartAutoCloseTimer(int32_t nDelayMs);

    /** Pause the auto-close timer and record the remaining duration (called when the mouse hovers over the notification)
    */
    void PauseAutoCloseTimer();

    /** Resume the auto-close timer (called after mouse leaves); if the remaining duration has expired, close the notification directly
    */
    void ResumeAutoCloseTimer();

    /** Cancel the auto-close timer (called before restarting the timer or closing the window)
    */
    void CancelAutoCloseTimer();

    /** Play the entrance animation (fade in + slight upward slide)
    */
    void PlayEnterAnimation();

    /** Play the exit animation (fade out); close the window after the animation ends
    */
    void PlayExitAnimation();

    /** Play the position-move animation (when other notifications close, this notification smoothly moves up to fill the gap)
    * @param [in] nFromY Starting window Y (client-area coordinates)
    * @param [in] nToY Target window Y (client-area coordinates)
    */
    void PlayMoveAnimation(int32_t nFromY, int32_t nToY);

    /** Request close: remove from the active list and let remaining notifications fill the gap, then play the exit animation
    */
    void RequestClose();

    /** Rearrange all notifications according to the current active list
    * @param [in] bAnimate true = smooth animation when position changes; false = move directly (when a new notification is first positioned)
    */
    static void LayoutAllToasts(bool bAnimate);

    /** Calculate the target window position for the specified notification (window coordinates, including shadow offset)
    * @param [in] pToast Notification to position (must have completed size measurement in MeasureAndPosition)
    * @param [out] nX Window top-left X (client-area coordinates)
    * @param [out] nY Window top-left Y (client-area coordinates)
    */
    static void CalcTargetWindowPos(const ToastWnd* pToast, int32_t& nX, int32_t& nY);

    /** Move the window to the target position (DPI conversion handled internally)
    */
    void MoveToWindowPos(int32_t nX, int32_t nY);

private:
    //Parent window (non-owning reference, used only for positioning; when the parent window is destroyed, this window is destroyed as its owned window)
    ui::WindowPtr m_pParentWindow;

    // Notification content
    std::string m_text;

    // Notification type
    ToastType m_type;

    //Auto-close duration (milliseconds); 0 means no auto-close
    int32_t m_durationMs;

    //Remaining duration (milliseconds), used when paused by hover
    int32_t m_remainingMs;

    // Display position
    ToastPosition m_position;

    //Whether the text is a multilingual ID
    bool m_bTextId;

    //Action button list (empty means no action buttons)
    std::vector<ToastAction> m_actions;

    //Action button container (toast_actions in XML)
    ControlPtrT<Box> m_pActionBox;

    //ID of the auto-close delay task (0 means no task)
    size_t m_nAutoCloseTaskId;

    //Countdown expiry time point (steady_clock millisecond timestamp); 0 means the timer is not running
    int64_t m_nExpireTick;

    //Whether the exit animation is playing (prevents duplicate close triggers from clicks/timer)
    bool m_bClosing;

private:
    //Root container (used to bind click and hover events)
    ControlPtrT<Control> m_pRootBox;

    // Text control
    ControlPtrT<Label> m_pTextLabel;

    // Icon control
    ControlPtrT<Control> m_pIconControl;

    //Target window size and position (window coordinates, including shadow)
    int32_t m_nWindowX;
    int32_t m_nWindowY;
    int32_t m_nWindowWidth;
    int32_t m_nWindowHeight;

    //Visible effective area size (client-area coordinates, excluding shadow)
    int32_t m_nClientWidth;
    int32_t m_nClientHeight;

    //Entrance/exit/position-fill animation players (stop when the window object is destroyed)
    std::unique_ptr<AnimationPlayer> m_pEnterPlayer;
    std::unique_ptr<AnimationPlayer> m_pExitPlayer;
    std::unique_ptr<AnimationPlayer> m_pMovePlayer;

private:
    //All currently active notifications (in creation order, accessed only on the UI thread)
    typedef ControlPtrT<ToastWnd> ToastWndPtr;
    static std::vector<ControlPtrT<ToastWnd>> s_toasts;

    //Vertical spacing between notifications and margin from the anchor edge (client-area coordinates)
    static const int32_t kToastGap;
    static const int32_t kAnchorMargin;
    static const int32_t kRightMargin;

    //Entrance/exit animation duration (milliseconds), and upward slide distance on entrance (client-area coordinates)
    static const int32_t kEnterAnimMs;
    static const int32_t kExitAnimMs;
    static const int32_t kEnterSlideOffset;

    //Maximum number of notifications allowed at once; the earliest notification exits first when exceeded
    static const size_t kMaxToastCount;
};

} //namespace ui

#endif //DUI_UTILS_TOAST_WND_H_

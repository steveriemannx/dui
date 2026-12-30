#ifndef UI_CONTROL_POPOVER_H_
#define UI_CONTROL_POPOVER_H_

#include "dui/Control/Label.h"

namespace ui
{
class Flyout;

/** Popover trigger modes
 */
enum class PopoverTrigger : uint8_t
{
    kClick  = 0,    // Left-click the anchor to open; click again or outside to close (default)
    kHover  = 1,    // Hover over the anchor to open; hover out of both anchor and card to close
    kFocus  = 2,    // Anchor gains focus to open; loses focus to close
    kManual = 3     // Controlled only by Show() / Hide() / Toggle()
};

/** Popover placement (semantics match the 12 placements of Ant Design Popover)
 */
enum class PopoverPlacement : uint8_t
{
    kTop         = 0,   // Above, horizontally centered
    kTopLeft     = 1,   // Above, left edge aligned
    kTopRight    = 2,   // Above, right edge aligned
    kBottom      = 3,   // Below, horizontally centered
    kBottomLeft  = 4,   // Below, left edge aligned
    kBottomRight = 5,   // Below, right edge aligned
    kLeft        = 6,   // Left side, vertically centered
    kLeftTop     = 7,   // Left side, top edge aligned
    kLeftBottom  = 8,   // Left side, bottom edge aligned
    kRight       = 9,   // Right side, vertically centered
    kRightTop    = 10,  // Right side, top edge aligned
    kRightBottom = 11   // Right side, bottom edge aligned
};

/** Popover card close reasons (the first 4 values match Flyout::CloseReason)
 */
enum class PopoverCloseReason : uint32_t
{
    kManual        = 0,    // Programmatic close (Hide(), clicking anchor again, hover out)
    kClickOutside  = 1,    // Clicked outside the card and anchor
    kEscape        = 2,    // Esc key pressed
    kAnchorLost    = 3,    // Anchor control or its window became invalid (destroyed/hidden/minimized/DPI changed)
    kConfirm       = 4,    // Clicked the "OK" button in the card (used by Popconfirm; see HideWithReason)
    kCancel        = 5     // Clicked the "Cancel" button in the card (used by Popconfirm; see HideWithReason)
};

/** Popover bubble card (inherits Label; the anchor itself displays text and the card is shown in a separate overlay window)
 *
 *  Implements the semantics of "click/hover an element to show a titled explanation card": the card consists of a title + body,
 *  shown at one of 12 positions around the anchor; when space is insufficient it automatically flips to the opposite side and is clamped to the monitor work area.
 *
 *  Difference from Flyout: Flyout is a generic overlay "created by the caller, who supplies the full window XML";
 *  Popover is an encapsulated control where "the control itself is the anchor, the card content is described by properties/API, and the lifetime is managed automatically by the control".
 *  Difference from Tooltip: Tooltip is plain text only and follows the mouse; Popover is an interactive structured card with a title.
 *
 *  Interaction:
 *  - trigger="click" (default): click the anchor to open; click the anchor again or click outside to close;
 *  - trigger="hover": open on hover enter the anchor, close after a delay on hover leave of both anchor and card;
 *  - trigger="focus": open when the anchor gains focus, close when it loses focus;
 *  - trigger="manual": controlled only by Show()/Hide()/Toggle().
 *  The card does not steal focus while shown (WS_EX_NOACTIVATE); the anchor's window remains interactive.
 *  When the anchor is inside a scroll container, the card follows the anchor; when the anchor scrolls out of view the card window is temporarily hidden
 *  (keeping the open state) and shown again automatically once the anchor is visible again.
 *
 *  XML attributes (in addition to common Label attributes):
 *    title          Card title (literal text, optional)
 *    title_id       Multilingual ID of the card title (mutually exclusive with title; takes precedence)
 *    content        Card body (literal text, separate lines with \\n, optional)
 *    content_id     Multilingual ID of the card body (mutually exclusive with content; takes precedence)
 *    content_xml    Rich-content XML fragment (such as "<Label .../>", inserted as a child control of the card; mutually exclusive with content)
 *    trigger        Trigger mode: click (default) / hover / focus / manual
 *    placement      Popup placement: top (default) / top_left / top_right / bottom / bottom_left /
 *                   bottom_right / left / left_top / left_bottom / right / right_top / right_bottom
 *    gap            Gap between card and anchor (pixels, DPI-scaled), default 6;
 *                   when the arrow is shown, this is the distance from the arrow tip to the anchor
 *    card_width     Card width (pixels, DPI-scaled), default 240; body text wraps automatically
 *    arrow          Whether to show the arrow pointing to the anchor, default true
 *                   (when lack of space flips the card to the other side of the anchor, the arrow orientation changes accordingly)
 *    auto_dismiss   Whether to close automatically, default true:
 *                   close on click outside the card and anchor (disabled by default when trigger="manual",
 *                   to avoid the card closing first when pressing an external controlled button and breaking the button logic;
 *                   explicitly setting auto_dismiss="true" restores it);
 *                   closing on Esc is always controlled by this attribute
 *    hover_delay    Delay after hover enter before opening when trigger="hover" (milliseconds), default 100
 *    close_delay    Delay after hover leave before closing when trigger="hover" (milliseconds), default 200
 *
 *  Events:
 *  - kEventPopoverOpenChanged: fired when the open state changes; wParam is 1 (open) / 0 (closed),
 *    lParam is the close reason (PopoverCloseReason; 0 when opening)
 *
 *  Skin classes (defined in global.xml): popover_trigger / popover_card / popover_arrow_up /
 *  popover_arrow_down / popover_arrow_left / popover_arrow_right / popover_title / popover_content
 *
 *  Note: the arrow is enabled by default (arrow="true"); its color uses the semantic colors of the card background and border and follows theme changes;
 *        when the language changes while the card is shown, it closes automatically.
 */
class DUI_API Popover : public Label
{
    typedef Label BaseClass;

public:
    explicit Popover(Window* pWindow);
    Popover(const Popover& r) = delete;
    Popover& operator=(const Popover& r) = delete;
    ~Popover() override;

    /** Get control type (DUI_CTR_POPOVER)
     */
    std::string GetType() const override;

    /** Set XML attributes
     */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Language change: close the currently shown card (card content is generated on open)
     */
    using Control::OnLanguageChanged;
    void OnLanguageChanged(bool bRedraw) override;

public:
    /** Set card title (literal text)
     */
    void SetTitle(const std::string& strTitle);

    /** Get card title (multilingual ID preferred, otherwise literal text) */
    std::string GetTitle() const;

    /** Set card title (multilingual ID) */
    void SetTitleId(const std::string& strTitleId);
    /** Get multilingual ID of the card title */
    const std::string& GetTitleId() const { return m_strTitleId; }

    /** Set card body (literal text, separate lines with \\n) */
    void SetContent(const std::string& strContent);

    /** Get card body (multilingual ID preferred, otherwise literal text) */
    std::string GetContent() const;

    /** Set card body (multilingual ID) */
    void SetContentId(const std::string& strContentId);
    /** Get multilingual ID of the card body */
    const std::string& GetContentId() const { return m_strContentId; }

    /** Set rich-content XML fragment (such as "<Label .../>"; empty string disables rich content)
     * @note The fragment is inserted as a child control of the card root container (class="popover_card"); use semantic color names for colors/fonts
     */
    void SetContentXml(const std::string& strContentXml);
    /** Get rich-content XML fragment */
    const std::string& GetContentXml() const { return m_strContentXml; }

    /** Set trigger mode */
    void SetTrigger(PopoverTrigger trigger);
    /** Get trigger mode */
    PopoverTrigger GetTrigger() const { return m_trigger; }

    /** Set popup placement */
    void SetPlacement(PopoverPlacement placement);
    /** Get popup placement */
    PopoverPlacement GetPlacement() const { return m_placement; }

    /** Set gap between card and anchor (pixels, DPI-scaled) */
    void SetGap(int32_t nGap);
    /** Get gap between card and anchor (unscaled raw value) */
    int32_t GetGap() const { return m_nGap; }

    /** Set card width (pixels, DPI-scaled; values below 120 are treated as 120) */
    void SetCardWidth(int32_t nWidth);
    /** Get card width (unscaled raw value) */
    int32_t GetCardWidth() const { return m_nCardWidth; }

    /** Set whether to show the arrow pointing to the anchor, default true
     * @note Arrow orientation adjusts automatically with placement; when the card flips to the other side due to lack of space, the arrow turns accordingly
     */
    void SetArrow(bool bArrow);
    /** Whether the arrow is shown */
    bool IsArrow() const { return m_bArrow; }

    /** Set whether to close automatically on outside click / Esc, default true
     * @note With trigger="manual", "close on outside click" is disabled by default (Esc is still controlled by this attribute),
     *       and after calling this function (or explicitly setting auto_dismiss in XML) the explicit value takes effect
     */
    void SetAutoDismiss(bool bAutoDismiss);
    /** Whether it closes automatically */
    bool IsAutoDismiss() const { return m_bAutoDismiss; }

    /** Set delay after hover enter before opening when triggered by hover (milliseconds), default 100 */
    void SetHoverDelay(int32_t nDelayMs);
    /** Get hover open delay (milliseconds) */
    int32_t GetHoverDelay() const { return m_nHoverDelayMs; }

    /** Set delay after hover leave before closing when triggered by hover (milliseconds), default 200 */
    void SetCloseDelay(int32_t nDelayMs);
    /** Get hover close delay (milliseconds) */
    int32_t GetCloseDelay() const { return m_nCloseDelayMs; }

    /** Show the card (no effect when disabled, invisible, or the window is not created; no-op when already shown)
     */
    void Show();

    /** Close the card (no-op when not shown)
     */
    void Hide();

    /** Toggle the card's shown/hidden state
     */
    void Toggle();

    /** Whether the card is currently shown
     */
    bool IsOpen() const { return m_bOpen; }

    /** Get the currently shown card window (returns nullptr when the card is not shown)
     * @note The card is rebuilt on each open; controls inside are valid only for the current display;
     *       to bind controls inside the card (e.g. buttons/links in the card), in the kEventPopoverOpenChanged callback
     *       check wParam == 1, then get the window and find the control
     */
    Window* GetCardWindow() const;

    /** Find a control by name in the currently shown card (returns nullptr if the card is not shown or not found)
     * @param [in] strName Control name (corresponds to the name attribute in the card XML)
     */
    Control* FindCardControl(const std::string& strName) const;

    /** Listen for card open-state change events
     * @param [in] callback Callback invoked after the state changes
     * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
     * Parameter notes:
     *   wParam: 1 = opened, 0 = closed
     *   lParam: Close reason (PopoverCloseReason; 0 when opening)
     * @note Closes triggered by buttons inside the card also fire this event, with reasons kConfirm / kCancel
     */
    void AttachOpenChanged(const EventCallback& callback, EventCallbackID callbackID = 0)
    {
        AttachEvent(kEventPopoverOpenChanged, callback, callbackID);
    }

public:
    // Label interface
    bool MouseEnter(const EventArgs& msg) override;
    bool MouseLeave(const EventArgs& msg) override;
    bool ButtonDown(const EventArgs& msg) override;
    bool ButtonUp(const EventArgs& msg) override;

protected:
    // Control interface
    bool OnSetFocus(const EventArgs& msg) override;
    bool OnKillFocus(const EventArgs& msg) override;
    void OnSetVisible(bool bChanged) override;

    /** Build the card content XML (inserted as a child control of the card root container class="popover_card")
     * @return Returns the card content XML fragment
     * @note The base implementation is "title + body/rich content"; derived classes may override to provide custom card content
     */
    virtual std::string BuildCardBodyXml() const;

    /** Initialize after the card is created (called before the overlay is first shown)
     * @param [in] pFlyout Card overlay; bind events of controls inside the card here
     * @note The base class binds the card's own mouse enter/leave events here (for hover-triggered close checks);
     *       derived classes overriding this should bind their own controls first, then call the base implementation
     */
    virtual void InitializeCard(Flyout* pFlyout);

    /** Overlay close callback (update state and dispatch event)
     * @param [in] nCloseReason Overlay close reason (a Flyout::CloseReason value)
     * @note Derived classes overriding this should call the base implementation to keep the open state and event dispatch correct
     */
    virtual void OnFlyoutClosed(int32_t nCloseReason);

    /** Close the card with a specified close reason
     * @param [in] reason Close reason, passed to the outside via lParam of kEventPopoverOpenChanged
     * @note Closes triggered by buttons inside the card should use this function so the outside can distinguish "button-triggered close"
     */
    void HideWithReason(PopoverCloseReason reason);

    /** Escape XML special characters in text (used when dynamically generating card XML)
     */
    static std::string EscapeXmlText(const std::string& strText);

private:
    /** Get the overlay currently shown whose anchor is this control (returns nullptr if none)
     */
    Flyout* GetOpenFlyout() const;

    /** Build the XML text for the card overlay
     * @param [in] placement Actual popup placement used by the card (may differ from m_placement after flipping; determines arrow orientation and position)
     */
    std::string BuildCardXml(PopoverPlacement placement) const;

    /** Position the arrow according to the card's actual layout rectangle (called after overlay layout completes)
     *   The arrow moves along the card edge to the position matching the anchor center and is inset toward the card edge to cover the card border
     */
    void PositionCardArrow(Flyout* pFlyout);

    /** Dispatch the open-state change event */
    void EmitOpenChanged(bool bOpen, PopoverCloseReason reason);

    /** Determine whether the mouse is currently inside this control or the card window (screen coordinates)
     */
    bool IsMouseOverAnchorOrCard() const;

    /** Get this control's rectangle in screen coordinates (same coordinate system as GetCursorPos/GetWindowRect)
     */
    UiRect GetScreenRect() const;

    /** Hover trigger: delayed open */
    void ScheduleOpen();

    /** Hover trigger: delayed check for whether to close */
    void ScheduleCloseCheck();

    /** Cancel delayed open/close tasks */
    void CancelOpenTask();
    void CancelCloseTask();
    void CancelAllTasks();

private:
    /** Card title (literal text / multilingual ID) */
    std::string m_strTitle;
    std::string m_strTitleId;

    /** Card body (literal text / multilingual ID / rich-content XML) */
    std::string m_strContent;
    std::string m_strContentId;
    std::string m_strContentXml;

    /** Trigger mode and popup placement */
    PopoverTrigger m_trigger = PopoverTrigger::kClick;
    PopoverPlacement m_placement = PopoverPlacement::kTop;

    /** Gap to the anchor (not DPI-scaled) */
    int32_t m_nGap = 6;

    /** Card width (not DPI-scaled) */
    int32_t m_nCardWidth = 240;

    /** Whether to show the arrow pointing to the anchor */
    bool m_bArrow = true;

    /** Whether to close automatically on outside click / Esc */
    bool m_bAutoDismiss = true;

    /** Whether auto_dismiss was explicitly set (attribute or API), used for default-value logic with manual trigger */
    bool m_bAutoDismissDefined = false;

    /** Hover open/close delays (milliseconds) */
    int32_t m_nHoverDelayMs = 100;
    int32_t m_nCloseDelayMs = 200;

    /** Whether the card is shown */
    bool m_bOpen = false;

    /** Whether the mouse is over the anchor */
    bool m_bHoverInside = false;

    /** Whether destructing (ignore overlay close callbacks during destruction) */
    bool m_bDestroying = false;

    /** Whether rebuilding the card due to "placement flip" (ignore close callbacks from the old overlay during rebuild) */
    bool m_bRebuilding = false;

    /** Whether a reason was specified for this close (see HideWithReason): the overlay close callback prefers this reason,
     *   so lParam of kEventPopoverOpenChanged can return custom reasons such as kConfirm / kCancel
     */
    bool m_bCloseReasonPending = false;
    PopoverCloseReason m_pendingCloseReason = PopoverCloseReason::kManual;

    /** Delayed task ID */
    size_t m_nOpenTaskId = 0;
    size_t m_nCloseTaskId = 0;
};

} // namespace ui

#endif // UI_CONTROL_POPOVER_H_

#ifndef UI_CONTROL_TABCTRL_H_
#define UI_CONTROL_TABCTRL_H_

#include "dui/Box/ListBox.h"
#include "dui/Core/ControlDragable.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Core/Callback.h"
#include "dui/Control/IconControl.h"
#include "dui/Control/Badge.h"
#include <memory>
#include <cstdint>

namespace ui
{
/** Layout orientation of TabCtrl
*/
enum class TabCtrlOrientation
{
    kHorizontal = 0,  //Horizontal orientation (default)
    kVertical        //Vertical orientation
};

/** Break mode of the TabCtrl bottom edge line
*/
enum class TabCtrlBottomLineMode
{
    kAuto = 0,   //Automatic: breaks where the selected item draws its background color (default)
    kBreak,      //Always breaks in the selected item area
    kFull        //Always draws a continuous full bottom line
};

/** Display mode of the TabCtrlItem close button
*/
enum class TabCtrlCloseButtonShowMode
{
    kAuto = 0,   //Automatic: follows the original auto_hide_close_button logic (default)
    kHover,      //Shown only on mouse hover (not always visible even when selected)
    kAlways      //Always shown
};

class TabBox;
class TabCtrlItem;
class IBrush;
class IPath;
class IPen;

/** Multi-tab control (similar to browser tabs); key features:
*  1. Manages multiple child controls as tab pages, showing only the currently selected page at a time
*  2. Supports adding, removing, drag-reordering tabs and close buttons
*  3. Supports switching tab selection state with corresponding event notifications
*/
class DUI_API TabCtrl: public ListBox
{
    typedef ListBox BaseClass;
    friend class TabCtrlItem;
    friend class TabBox;
public:
    explicit TabCtrl(Window* pWindow);
    virtual ~TabCtrl() override;

    /** Gets the control type
    */
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

public:
    /** Sets the name of the bound TabBox control
    */
    void SetTabBoxName(const std::string& tabBoxName);

    /** Gets the name of the bound TabBox control
    */
    std::string GetTabBoxName() const;

    /** Sets the bound TabBox interface
    */
    void SetTabBox(TabBox* pTabBox);

    /** Gets the bound TabBox interface
    */
    TabBox* GetTabBox() const;

    /** Sets whether dragging to reorder controls is supported
    */
    void SetEnableDragOrder(bool bEnable);

    /** Checks whether dragging to reorder controls is supported
    */
    bool IsEnableDragOrder() const;

    /** Handles showing or hiding separator lines
    */
    void AdjustItemLineStatus();

    /** Sets the layout orientation of the tab strip (horizontal / vertical)
    * @param [in] orientation Layout orientation, horizontal by default
    */
    void SetTabCtrlOrientation(TabCtrlOrientation orientation);

    /** Gets the layout orientation of the tab strip
    */
    TabCtrlOrientation GetTabCtrlOrientation() const;

    /** Sets whether overflow scrolling is enabled (shows scroll arrows when tabs exceed the visible area)
    * @param [in] bEnable true to enable; enabled by default
    */
    void SetEnableOverflowScroll(bool bEnable);

    /** Checks whether overflow scrolling is enabled
    */
    bool IsEnableOverflowScroll() const;

    /** Gets the number of fixed tabs (fixed tabs are always at the front of the tab strip, forming a contiguous fixed block)
    * @return Returns the number of fixed tabs
    */
    size_t GetFixedItemCount() const;

public:
    /** Listens for tab close request events (triggered by clicking the close button or middle-clicking a tab)
    * Note: TabCtrl does not automatically remove the tab; remove it in the event handler
    * @param [in] callback Event handler callback; wParam is the tab index
    * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
    */
    void AttachTabClose(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTabClose, callback, callbackID); }

    /** Listens for clicks on the "New Tab" button
    * @param [in] callback Event handler callback
    * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
    */
    void AttachTabNew(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTabNew, callback, callbackID); }

    /** Sets whether the mouse wheel switches tabs
    * @param [in] bEnable true: wheel switches tabs; false: wheel still scrolls the tab strip (default)
    */
    void SetEnableWheelSwitch(bool bEnable);

    /** Checks whether the mouse wheel switches tabs
    */
    bool IsEnableWheelSwitch() const;

    /** Sets whether middle-clicking closes a tab (only sends kEventTabClose; does not remove the tab)
    * @param [in] bEnable true to enable (default), false to disable
    */
    void SetEnableMiddleClickClose(bool bEnable);

    /** Checks whether middle-clicking closes a tab
    */
    bool IsEnableMiddleClickClose() const;

    /** Sets the color of the insertion indicator line during drag reordering
    * @param [in] insertColor Indicator line color; not drawn if empty
    */
    void SetDragInsertColor(const std::string& insertColor);

    /** Gets the color of the insertion indicator line during drag reordering
    */
    const std::string& GetDragInsertColor() const;

    /** Sets whether left/right (or up/down) scroll arrow buttons are shown when tabs overflow
    * When enabled, the hover scroll bar is hidden (the two are mutually exclusive); clicking an arrow scrolls by one visible page
    * @param [in] bEnable true to show (default), false to hide
    */
    void SetEnableOverflowButtons(bool bEnable);

    /** Checks whether scroll arrow buttons are shown when tabs overflow
    */
    bool IsEnableOverflowButtons() const;

    /** Sets whether tabs fill available space equally (divided by tab strip width horizontally, or height vertically)
    * @param [in] bJustify true for equal-width fill; false for content-adaptive width (default)
    */
    void SetTabItemJustify(bool bJustify);

    /** Checks whether tabs fill available space equally
    */
    bool IsTabItemJustify() const;

    /** Sets whether to show a "New Tab" button at the end of the tab strip
    * @param [in] bEnable true to show, false to hide (default)
    */
    void SetEnableNewTabButton(bool bEnable);

    /** Checks whether the "New Tab" button is shown
    */
    bool IsEnableNewTabButton() const;

public:
    /** Gets the currently selected tab item
    * @return Returns the selected tab item pointer; returns nullptr if none is selected
    */
    TabCtrlItem* GetSelectedTabItem() const;

    /** Sets the currently selected tab item
    * @param [in] pItem Pointer to the tab item to select
    * @param [in] bTriggerEvent Whether to trigger the selection event; triggered by default
    * @return Returns true on success, otherwise false
    */
    bool SetSelectedTabItem(TabCtrlItem* pItem, bool bTriggerEvent = true);

    /** Gets the tab item at the specified index
    * @param [in] iIndex Tab item index, range: [0, GetItemCount())
    * @return Returns the tab item pointer; returns nullptr if the index is invalid or the item is not a tab item
    */
    TabCtrlItem* GetTabItemAt(size_t iIndex) const;

    /** Appends a tab item to the end (fixed tabs are still placed in the fixed tab area)
    * @param [in] pItem Tab item pointer
    * @return Returns true on success, otherwise false
    */
    bool AddTabItemToEnd(Control* pItem);

    /** Selects the next tab (cyclic selection)
    * @param [in] bTakeFocus Whether to give focus to the control; enabled by default
    * @param [in] bTriggerEvent Whether to trigger the selection event; triggered by default
    * @return Returns true if selection succeeded
    */
    bool SelectNextTab(bool bTakeFocus = true, bool bTriggerEvent = true);

    /** Selects the previous tab (cyclic selection)
    * @param [in] bTakeFocus Whether to give focus to the control; enabled by default
    * @param [in] bTriggerEvent Whether to trigger the selection event; triggered by default
    * @return Returns true if selection succeeded
    */
    bool SelectPrevTab(bool bTakeFocus = true, bool bTriggerEvent = true);

public:
    /** Sets the outline line width of the selected tab item
    * @param [in] fOutlineWidth Width of the outline line; the value is not DPI-scaled
    */
    void SetSelectedTabItemOutlineWidth(float fOutlineWidth);

    /** Gets the outline line width of the selected tab item
    * @return Returns the outline line width; the value is not DPI-scaled
    */
    float GetSelectedTabItemOutlineWidth() const;

    /** Sets the outline line color of the selected tab item
    * @param [in] outlineColor Outline line color
    */
    void SetSelectedTabItemOutlineColor(const std::string& outlineColor);

    /** Gets the outline line color of the selected tab item
    */
    const std::string& GetSelectedTabItemOutlineColor() const;

    /** Sets the height of the bottom line of the tab strip (not drawn in the selected tab area, drawn elsewhere)
    * @param [in] fLineHeight Height of the bottom line of the tab strip; the value is not DPI-scaled
    */
    void SetTabCtrlBottomLineHeight(float fLineHeight);

    /** Gets the height of the bottom line of the tab strip
    * @return Height of the bottom line of the tab strip; the value is not DPI-scaled
    */
    float GetTabCtrlBottomLineHeight() const;

    /** Sets the bottom line color of the tab strip (excluding the selected tab item area)
    * @param [in] lineColor Bottom line color of the tab strip
    */
    void SetTabCtrlBottomLineColor(const std::string& lineColor);

    /** Sets the bottom line color of the tab strip
    */
    const std::string& GetTabCtrlBottomLineColor() const;

    /** Sets the indicator bar width of the selected tab (used for "bottom indicator bar" selection styles)
    * @param [in] fIndicatorWidth Indicator bar width; not DPI-scaled; values <= 0 mean no indicator bar is drawn (default)
    */
    void SetSelectedTabItemIndicatorWidth(float fIndicatorWidth);

    /** Gets the indicator bar width of the selected tab
    * @return Returns the indicator bar width; the value is not DPI-scaled
    */
    float GetSelectedTabItemIndicatorWidth() const;

    /** Sets whether the selected tab indicator bar width automatically follows the tab title text width
    * @param [in] bAuto true: automatically follow the title text width (indicator width value is ignored); false by default
    */
    void SetSelectedTabItemIndicatorAutoWidth(bool bAuto);

    /** Whether the selected tab indicator bar width automatically follows the tab title text width
    */
    bool IsSelectedTabItemIndicatorAutoWidth() const;

    /** Sets the indicator bar height of the selected tab
    * @param [in] fIndicatorHeight Indicator bar height; the value is not DPI-scaled
    */
    void SetSelectedTabItemIndicatorHeight(float fIndicatorHeight);

    /** Gets the indicator bar height of the selected tab
    * @return Returns the indicator bar height; the value is not DPI-scaled
    */
    float GetSelectedTabItemIndicatorHeight() const;

    /** Sets the indicator bar color of the selected tab (no indicator bar is drawn if empty)
    * @param [in] indicatorColor Indicator bar color
    */
    void SetSelectedTabItemIndicatorColor(const std::string& indicatorColor);

    /** Gets the indicator bar color of the selected tab
    */
    const std::string& GetSelectedTabItemIndicatorColor() const;

    /** Sets whether to draw the background color of the selected tab
    * @param [in] bShow true to draw the selected tab background (default); false to omit it (can be used with the indicator bar)
    */
    void SetSelectedTabItemShowBg(bool bShow);

    /** Whether to draw the background color of the selected tab
    */
    bool IsSelectedTabItemShowBg() const;

    /** Sets whether the selected tab indicator bar uses position/width interpolation animation
    * @param [in] bEnable true to enable animation (default), false for instant switching
    */
    void SetEnableIndicatorAnimation(bool bEnable);

    /** Checks whether the selected tab indicator bar uses interpolation animation
    */
    bool IsEnableIndicatorAnimation() const;

    /** Sets the duration of the indicator bar animation
    * @param [in] nDurationMs Animation duration (ms); values <= 0 disable animation
    */
    void SetIndicatorAnimationDuration(uint32_t nDurationMs);

    /** Gets the duration of the indicator bar animation (ms)
    */
    uint32_t GetIndicatorAnimationDuration() const;

    /** Sets the break mode of the tab strip bottom line
    * @param [in] mode kAuto: breaks where the selected item draws its background (default); kBreak: always breaks; kFull: always continuous
    */
    void SetTabCtrlBottomLineMode(TabCtrlBottomLineMode mode);

    /** Gets the break mode of the tab strip bottom line
    */
    TabCtrlBottomLineMode GetTabCtrlBottomLineMode() const;

public:
    /** Sets the index of a child item
     * @param [in] pControl Child item pointer
     * @param [in] iIndex Index, range: [0, GetItemCount())
     */
    virtual bool SetItemIndex(Control* pControl, size_t iIndex) override;

    /** Appends a child item to the end
     * @param [in] pControl Child item pointer
     */
    virtual bool AddItem(Control* pControl) override;

    /** Inserts a child item after the specified position
     * @param [in] pControl Child item pointer
     * @param[in] iIndex Position index to insert at, range: [0, GetItemCount())
     */
    virtual bool AddItemAt(Control* pControl, size_t  iIndex) override;

    /** Removes a child item by pointer
     * @param [in] pControl Child item pointer
     */
    virtual bool RemoveItem(Control* pControl) override;

    /** Removes a child item by index
     * @param [in] iIndex Child item index, range: [0, GetItemCount())
     */
    virtual bool RemoveItemAt(size_t iIndex) override;

    /** Sets the control position (in justified mode, redistributes the size of each tab item after base class layout completes)
    */
    virtual void SetPos(UiRect rc) override;

protected:
    /** Initialization interface
    */
    virtual void OnInit() override;

    /** Message handling function
    * @param [in] msg Message content
    */
    virtual void HandleEvent(const EventArgs& msg) override;

    /** Left mouse button down (handles only the blank tab strip area and overflow arrow buttons)
    */
    virtual bool ButtonDown(const EventArgs& msg) override;

    /** Mouse enter (keeps the scroll bar hidden in overflow arrow mode to avoid fading in)
    */
    virtual bool MouseEnter(const EventArgs& msg) override;

    /** Keyboard message handling: supports Ctrl+Tab / Ctrl+Shift+Tab / Ctrl+1..9
    */
    virtual bool OnListBoxKeyDown(const EventArgs& msg) override;

    /** Function for drawing control state colors
    */
    virtual void PaintStateColors(IRender* pRender) override;

    /** Draws foreground colors (called after child controls are drawn, used to draw the selected tab indicator bar)
    */
    virtual void PaintForeColor(IRender* pRender) override;

    /** Child item selection state change event (used to start indicator bar animation)
    */
    virtual void OnItemSelectedChanged(size_t iIndex, IListBoxItem* pListBoxItem) override;

    /** Theme changed; clears cached drawing resources
    */
    virtual void OnThemeChanged(bool bRedraw) override;

    /** DPI changed; clears cached text measurement results
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

private:
    /** Clears cached drawing resources (color parse results, pens, text measurement results, etc.)
    */
    void ClearPaintCache();

    /** Ensures the layout object is correct for the current layout orientation (not rebuilt when already matching)
    */
    void EnsureLayout();

    /** Enables/disables the scroll bar according to the current configuration (scroll position depends on the scroll bar object, so it is still kept in arrow mode)
    */
    void UpdateScrollBarConfig();

    /** Updates scroll bar visibility and mouse response (hides the scroll bar in overflow arrow mode to avoid overlapping the arrows)
    */
    void UpdateScrollBarVisibility();

    /** Draws the selected tab indicator bar (only when indicator width, height and color are configured)
    */
    void PaintSelectedTabIndicator(IRender* pRender);

    /** Calculates the indicator bar length in automatic width mode
    * @param [in] pRender Render interface
    * @param [in] pSelectedItem Currently selected tab item
    * @param [in] rcItem Rectangle of the tab item (or title text)
    * @return Returns the indicator bar length (pixels)
    */
    int32_t CalcAutoIndicatorLength(IRender* pRender, Control* pSelectedItem, const UiRect& rcItem);

    /** Calculates the target rectangle of the selected tab indicator bar (without animation interpolation)
    * @param [in] pRender Render interface
    * @param [out] rcIndicator Returns the indicator bar rectangle
    * @return Returns true when the indicator bar can be drawn
    */
    bool CalcSelectedIndicatorRect(IRender* pRender, UiRect& rcIndicator);

    /** Starts the indicator bar animation (transitioning from the current drawn position to the target position)
    */
    void StartIndicatorAnimation(const UiRectF& rcFrom, const UiRectF& rcTo);

    /** Resets the indicator bar animation state (stops the timer and clears the cache)
    */
    void ResetIndicatorAnimation();

    /** Timer callback for indicator bar animation (only triggers redraw)
    */
    void OnIndicatorAnimationTimer();

    /** Checks whether focus is currently within this control or its child controls
    */
    bool IsFocusWithin() const;

    /** Draws the focus rectangle on the selected tab
    */
    void PaintTabFocusRect(IRender* pRender);

    /** Normalizes fixed tabs: stably moves fixed tabs to the front of the tab strip (preserving their relative order)
    */
    void NormalizeFixedItems();

    /** Synchronizes the currently selected tab to the bound TabBox
    */
    void SyncTabBoxSelection();

    /** When the TabBox selection changes, synchronize it to TabCtrl (to avoid mutual triggering with SyncTabBoxSelection)
    * @param [in] nTabBoxIndex Index of the child item currently selected by TabBox
    */
    void OnBoundTabBoxSelectChanged(size_t nTabBoxIndex);

    /** Finds the corresponding tab item by TabBox child item index
    * @param [in] nTabBoxIndex TabBox child item index
    * @return Returns the tab item pointer; returns nullptr if not found
    */
    TabCtrlItem* FindTabItemByTabBoxIndex(size_t nTabBoxIndex) const;

    /** Sends a tab close request event (does not remove the tab)
    * @param [in] pItem Tab item requesting to close
    */
    void NotifyTabCloseRequest(TabCtrlItem* pItem);

    /** Handles clicks on the tab strip (overflow arrow buttons, new tab button)
    * @param [in] pt Mouse coordinates (window coordinates)
    * @return Returns true if handled
    */
    bool HandleTabStripClick(const UiPoint& pt);

    /** Updates the layout of all tab items (fills the full width vertically and updates separator orientation)
    */
    void UpdateItemsLayoutForOrientation();

    /** Layout in equal-width fill mode
    */
    void LayoutJustify();

    /** Draws overflow scroll arrow buttons (shown only when tabs overflow)
    */
    void PaintOverflowButtons(IRender* pRender);

    /** Draws the "New Tab" button
    */
    void PaintNewTabButton(IRender* pRender);

    /** Draws the insertion indicator line during drag reordering
    */
    void PaintDragInsertIndicator(IRender* pRender);

    /** Calculates the rectangles of the overflow scroll arrow buttons
    * @param [out] rcPrev Returns the rectangle of the "previous" button
    * @param [out] rcNext Returns the rectangle of the "next" button
    * @return Returns true when arrow buttons need to be shown
    */
    bool CalcOverflowButtonRects(UiRect& rcPrev, UiRect& rcNext) const;

    /** Calculates the rectangle of the "New Tab" button
    * @param [out] rcButton Returns the button rectangle
    * @return Returns true when the "New Tab" button needs to be shown
    */
    bool CalcNewTabButtonRect(UiRect& rcButton) const;

    /** Checks whether tabs are in an overflow state
    */
    bool IsTabOverflow() const;

    /** Default selected child item index (effective only during initialization)
    */
    size_t m_nDefaultSelectedIndex;

    /** Name of the bound TabBox
    */
    UiString m_tabBoxName;

    /** Bound TabBox interface (weak reference; automatically invalidated if TabBox is destroyed first)
    */
    ControlPtrT<TabBox> m_pTabBox;

    /** Whether dragging to reorder is supported (feature switch)
    */
    bool m_bEnableDragOrder;

    /** Layout orientation of the tab strip (horizontal/vertical)
    */
    TabCtrlOrientation m_orientation;

    /** Whether overflow scrolling is enabled (shows scroll bar when tabs exceed the visible area)
    */
    bool m_bEnableOverflowScroll;

    /** Whether selection synchronization between TabBox and TabCtrl is in progress (prevents mutual triggering infinite loops)
    */
    bool m_bSyncingTabBox;

    /** Whether the mouse wheel switches tabs
    */
    bool m_bEnableWheelSwitch;

    /** Whether middle-click closes a tab
    */
    bool m_bEnableMiddleClickClose;

    /** Whether scroll arrow buttons are shown when tabs overflow
    */
    bool m_bEnableOverflowButtons;

    /** Whether tabs fill available space equally
    */
    bool m_bTabItemJustify;

    /** Whether to show the "New Tab" button
    */
    bool m_bEnableNewTabButton;

    /** Color of the insertion indicator line during drag reordering
    */
    std::string m_dragInsertColor;

    /** Outline line width of the selected tab item; not DPI-scaled
    */
    float m_fSelectedTabItemOutlineWidth;

    /** Outline line color of the selected tab item
    */
    std::string m_selectedTabItemOutlineColor;

    /** Height of the tab strip bottom line; not DPI-scaled (not drawn in the selected tab area, drawn elsewhere)
    */
    float m_fTabCtrlBottomLineHeight;

    /** Sets the bottom line color of the tab strip
    */
    std::string m_tabCtrlBottomLineColor;

    /** Indicator bar width of the selected tab; not DPI-scaled (not drawn if <= 0)
    */
    float m_fSelectedTabItemIndicatorWidth;

    /** Whether the selected tab indicator bar width automatically follows the tab title text width
    */
    bool m_bSelectedTabItemIndicatorAutoWidth;

    /** Indicator bar height of the selected tab; not DPI-scaled
    */
    float m_fSelectedTabItemIndicatorHeight;

    /** Indicator bar color of the selected tab (not drawn if empty)
    */
    std::string m_selectedTabItemIndicatorColor;

    /** Whether to draw the background color of the selected tab
    */
    bool m_bSelectedTabItemShowBg;

    /** Whether the sliding animation of the selected tab indicator bar is enabled
    */
    bool m_bEnableIndicatorAnimation;

    /** Indicator bar animation duration (ms)
    */
    uint32_t m_nIndicatorAnimationDuration;

    /** Break mode of the tab strip bottom line
    */
    TabCtrlBottomLineMode m_bottomLineMode;

    /** Whether the indicator bar animation is currently playing
    */
    bool m_bIndicatorAnimating;

    /** Whether the next draw should start the indicator bar animation (set on selection change)
    */
    bool m_bIndicatorAnimateNext;

    /** Whether the indicator bar rectangle from the previous draw is valid
    */
    bool m_bIndicatorLastValid;

    /** Indicator bar rectangle from the previous draw (animation start/retarget reference)
    */
    UiRectF m_rcIndicatorLast;

    /** Indicator bar rectangle at animation start
    */
    UiRectF m_rcIndicatorFrom;

    /** Target indicator bar rectangle for the animation
    */
    UiRectF m_rcIndicatorTo;

    /** Animation start time (steady_clock milliseconds)
    */
    uint64_t m_nIndicatorAnimStartMs;

    /** Timer ID of the indicator bar animation (0 means not started)
    */
    size_t m_nIndicatorTimerId;

    /** Lifetime flag of the indicator bar animation timer
    */
    WeakCallbackFlag m_indicatorTimerFlag;

    /** Pen cache for the tab strip bottom line (rebuilt when color or height changes)
    */
    std::unique_ptr<IPen> m_spBottomLinePen;

    /** Color string corresponding to the bottom line pen cache
    */
    UiString m_bottomLinePenColor;

    /** Line height corresponding to the bottom line pen cache
    */
    float m_fBottomLinePenHeight;

    /** Color string and color value corresponding to the indicator color cache
    */
    UiString m_indicatorColorKey;
    UiColor m_indicatorColorValue;

    /** Cache of indicator text measurement results (invalidated when text or font changes)
    */
    UiString m_indicatorTextCache;
    UiString m_indicatorFontIdCache;
    int32_t m_indicatorTextLength;
    bool m_bIndicatorTextLengthValid;
};

/** A tab page of the multi-tab control
*/
class DUI_API TabCtrlItem : public ControlDragableT<ListBoxItemH>
{
    typedef ControlDragableT<ListBoxItemH> BaseClass;
public:
    explicit TabCtrlItem(Window* pWindow);
    virtual ~TabCtrlItem() override;

    /** Gets the control type
    */
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual std::string GetToolTipText() const override;

    /** Gets the control flags (only the currently selected tab item participates in TAB focus switching)
    */
    virtual uint32_t GetControlFlags() const override;

public:
    /** Sets the icon
    * @param [in] iconImageString Icon resource string
    */
    void SetIcon(const std::string& iconImageString);

    /** Gets the icon
    * @return Returns the icon resource string
    */
    std::string GetIcon() const;

    /** Sets the bitmap data of the icon (data format: ARGB, Alpha type is premultiplied (AlphaType::kPremul))
    * @param [in] nWidth Width
    * @param [in] nHeight Height
    * @param [in] pPixelBits Bitmap data
    * @param [in] nPixelBitsSize Length of the bitmap data (in bytes)
    */
    bool SetIconData(int32_t nWidth, int32_t nHeight, const uint8_t* pPixelBits, int32_t nPixelBitsSize);

    /** Clears the icon data
    */
    void ClearIconData();

    /** Sets the text content
    */
    void SetTitle(const std::string& title);

    /** Gets the text content
    */
    std::string GetTitle() const;

    /** Sets the text content ID (supports multiple languages)
    */
    void SetTitleId(const std::string& titleId);

    /** Gets the text content (supports multiple languages)
    */
    std::string GetTitleId() const;

public:
    /** Sets the bound TabBox child item index
    */
    void SetTabBoxItemIndex(size_t nTabBoxItemIndex);

    /** Gets the bound TabBox child item ID index
    */
    size_t GetTabBoxItemIndex() const;

public:
    /** Gets the icon control
    */
    IconControl* GetIconControl() const { return m_pIcon.get(); }

    /** Gets the text control
    */
    Label* GetTextLabel() const { return m_pLabel.get(); }

    /** Gets the close button
    */
    Button* GetCloseButton() const { return m_pCloseBtn.get(); }

    /** Gets the separator line control between tabs
    */
    Control* GetLineControl() const { return m_pLine.get(); }

    /** Gets the badge control (unread count / red dot; returns nullptr when no badge Class is set)
    */
    Badge* GetBadgeControl() const { return m_pBadge.get(); }

public:
    /** Sets the badge count: shows the badge when > 0, automatically hides when <= 0
    */
    void SetBadgeCount(int64_t nCount);

    /** Gets the badge count
    */
    int64_t GetBadgeCount() const;

    /** Sets the badge count upper limit: shows "max+" (e.g. "99+") when exceeded; default is 99
    */
    void SetBadgeMaxCount(int64_t nMaxCount);

    /** Gets the badge count upper limit
    */
    int64_t GetBadgeMaxCount() const;

    /** Sets whether the badge is in dot mode: true shows a small solid dot without a number
    */
    void SetBadgeDot(bool bDot);

    /** Whether the badge is in dot mode
    */
    bool IsBadgeDot() const;

    /** Class of the badge control
    */
    void SetBadgeClass(const std::string& badgeClass);
    std::string GetBadgeClass() const;

    /** Sets whether the badge uses top-right floating mode (does not occupy title layout width)
    * @param [in] bFloat true: floats to the top-right corner; false: arranged in flow layout (default)
    */
    void SetBadgeFloat(bool bFloat);

    /** Checks whether the badge uses top-right floating mode
    */
    bool IsBadgeFloat() const;

public:
    /** Class of the icon control
    */
    void SetIconClass(const std::string& iconClass);
    std::string GetIconClass() const;

    /** Class of the text control
    */
    void SetTitleClass(const std::string& titleClass);
    std::string GetTitleClass() const;

    /** Sets the color of the tab title text in normal state (empty keeps the original color without intervention)
    */
    void SetTitleColor(const std::string& titleColor);
    std::string GetTitleColor() const;

    /** Sets the color of the tab title text in hover/pressed state (empty uses normal state color)
    */
    void SetHoveredTitleColor(const std::string& hoveredTitleColor);
    std::string GetHoveredTitleColor() const;

    /** Sets the color of the tab title text in selected state (empty uses normal state color)
    */
    void SetSelectedTitleColor(const std::string& selectedTitleColor);
    std::string GetSelectedTitleColor() const;

    /** Sets the color of the tab title text in selected+hovered state (empty uses selected state color)
    */
    void SetSelectedHoveredTitleColor(const std::string& selectedHoveredTitleColor);
    std::string GetSelectedHoveredTitleColor() const;

    /** Sets the color of the tab title text in disabled state (empty keeps the original color)
    */
    void SetDisabledTitleColor(const std::string& disabledTitleColor);
    std::string GetDisabledTitleColor() const;

    /** Sets the title font ID for the tab in selected state (empty keeps the original font)
    */
    void SetSelectedTitleFont(const std::string& selectedTitleFont);
    std::string GetSelectedTitleFont() const;

    /** Class of the close button control
    */
    void SetCloseButtonClass(const std::string& closeButtonClass);
    std::string GetCloseButtonClass() const;

    /** Class of the separator line control
    */
    void SetLineClass(const std::string& lineClass);
    std::string GetLineClass() const;

public:
    /** Sets whether the tab is closable (when false, hides the close button and middle-click does not trigger a close request)
    * @param [in] bClosable true: closable (default); false: not closable
    */
    void SetClosable(bool bClosable);

    /** Checks whether the tab is closable
    */
    bool IsClosable() const;

    /** Updates the separator layout according to the tab strip orientation
    * @param [in] bVertical true: vertical tab strip (separator is a bottom horizontal line); false: horizontal tab strip (separator is a right vertical line)
    */
    void UpdateLineOrientation(bool bVertical);

public:
    /** Sets the corner radius of the tab in selected state
    * @param [in] szCorner Width and height of the corner radius
    * @param [in] bNeedDpiScale Whether to adapt to DPI; true by default
    */
    void SetSelectedRoundCorner(UiSize szCorner, bool bNeedDpiScale);

    /** Gets the corner radius of the tab in selected state
    */
    UiSize GetSelectedRoundCorner() const;

    /** Sets the corner radius of the tab in hovered state
    * @param [in] szCorner Width and height of the corner radius
    * @param [in] bNeedDpiScale Whether to adapt to DPI; true by default
    */
    void SetHoveredRoundCorner(UiSize szCorner, bool bNeedDpiScale);

    /** Gets the corner radius of the tab in hovered state
    */
    UiSize GetHoveredRoundCorner() const;

    /** Sets the padding of the background color in hovered state
    * @param [in] rcPadding Padding data
    * @param [in] bNeedDpiScale Whether to adapt to DPI; true by default
    */
    void SetHoveredPadding(UiPadding rcPadding, bool bNeedDpiScale);

    /** Gets the padding of the background color in hovered state
    */
    UiPadding GetHoveredPadding() const;

    /** Sets whether the close button is hidden automatically
    * @param [in] bAutoHideCloseBtn true: auto-hide the close button; false: always show the close button
    */
    void SetAutoHideCloseButton(bool bAutoHideCloseBtn);

    /** Gets whether the close button is hidden automatically
    */
    bool IsAutoHideCloseButton() const;

    /** Sets the display mode of the close button
    * @param [in] mode kAuto: follows the auto_hide_close_button logic (default); kHover: show only on hover; kAlways: always show
    */
    void SetCloseButtonShowMode(TabCtrlCloseButtonShowMode mode);

    /** Gets the display mode of the close button
    */
    TabCtrlCloseButtonShowMode GetCloseButtonShowMode() const;

    /** Handles showing or hiding the separator line
    */
    void AdjustItemLineStatus();

    /** Whether the separator line of the current tab is visible
    */
    bool IsItemLineVisible() const;

    /** Sets whether the tab separator line is visible
    */
    void SetItemLineVisible(bool bVisible);

public:
    /** Checks whether dragging to reorder controls is supported
    */
    virtual bool IsEnableDragOrder() const override;

    /** Sets whether the tab is a fixed tab (fixed tabs cannot be dragged or used as drop targets, and do not show the close button)
    * @param [in] bFixed true indicates a fixed tab
    */
    void SetFixed(bool bFixed);

    /** Checks whether the tab is a fixed tab
    */
    bool IsFixed() const;

protected:
    /** Initialization interface
    */
    virtual void OnInit() override;

    /** Message handling function
    * @param [in] msg Message content
    */
    virtual void HandleEvent(const EventArgs& msg) override;

    /** Handles mouse enter messages
    */
    virtual bool MouseEnter(const EventArgs& msg) override;

    /** Handles mouse leave messages
    */
    virtual bool MouseLeave(const EventArgs& msg) override;

    /** Left mouse button down message
    */
    virtual bool ButtonDown(const EventArgs& msg) override;

    /** Middle mouse button down message (used for middle-click tab closing)
    */
    virtual bool MButtonDown(const EventArgs& msg) override;

    /** Mouse wheel message (forwarded to TabCtrl for wheel tab switching or tab strip scrolling)
    */
    virtual bool MouseWheel(const EventArgs& msg) override;

    /** Function for drawing control state colors
    */
    virtual void PaintStateColors(IRender* pRender) override;

    /** Selection state change event (m_bSelected variable changes)
    */
    virtual void OnPrivateSetSelected() override;

    /** Gains focus (notifies the parent control to refresh the focus rectangle)
    */
    virtual bool OnSetFocus(const EventArgs& msg) override;

    /** Loses focus (notifies the parent control to refresh the focus rectangle)
    */
    virtual bool OnKillFocus(const EventArgs& msg) override;

    /** Draws the tab page (selected state)
    */
    virtual void PaintTabItemSelected(IRender* pRender) ;

    /** Draws the tab page (hovered state)
    */
    virtual void PaintTabItemHovered(IRender* pRender);

    /** Visibility state change event
    * @param [in] bChanged true indicates the state changed, false indicates no change
    */
    virtual void OnSetVisible(bool bChanged) override;

    /** Theme changed; clears cached drawing resources
    */
    virtual void OnThemeChanged(bool bRedraw) override;

protected:
    /** Fills the path to form a rounded rectangle
    */
    void AddTabItemPath(IPath* path, const UiRect& rect, UiSize roundSize) const;

    /** Adjusts the order of child controls
    */
    void AdjustSubItemIndex();

    /** Gets the TabCtrl interface
    */
    TabCtrl* GetTabCtrl() const;

    /** Clears cached drawing resources (brushes, pens, paths, color parse results, etc.)
    */
    void ClearPaintCache();

    /** Updates close button visibility (combining auto-hide and fixed-tab factors)
    */
    void UpdateCloseButtonVisible();

    /** Updates title text color (applies configured colors based on selected/hovered state)
    */
    void UpdateTitleTextColor();

    /** Updates title text font (applies configured font based on selected state)
    */
    void UpdateTitleFont();

    /** Updates badge layout mode (flow / top-right floating)
    */
    void UpdateBadgeLayoutMode();

    /** Checks and sets icon visibility
    */
    void CheckIconVisible();

private:
    /** Corner radius of the selected tab
    */
    struct RoundCorner
    {
        int32_t cx; //Corner radius width; < 0 means not configured (uses default)
        int32_t cy; //Corner radius height; < 0 means not configured (uses default)
    };

    /** Padding values for the hovered tab state
    */
    struct HoveredPadding
    {
        int32_t left;   //Left padding; < 0 means not configured (uses default)
        int32_t top;
        int32_t right;
        int32_t bottom;
    };

    /** Corner radius of the tab in selected state
    */
    RoundCorner m_rcSelected;

    /** Corner radius of the tab in hovered state
    */
    RoundCorner m_rcHovered;

    /** Padding values for the hovered tab state
    */
    HoveredPadding m_hoveredPadding;

    /** Whether the close button is hidden automatically
    */
    bool m_bAutoHideCloseBtn;

    /** Display mode of the close button
    */
    TabCtrlCloseButtonShowMode m_closeBtnShowMode;

    /** Whether the tab is closable (hides close button when false)
    */
    bool m_bClosable;

    /** Whether the separator layout has been adjusted for vertical orientation (avoids setting the attribute repeatedly)
    */
    bool m_bLineVertical;

    /** Whether the separator orientation layout has taken effect
    */
    bool m_bLineOrientationValid;

    /** User-configured support for drag reordering (temporarily disabled while fixed; restored to this value when unfixed)
    */
    bool m_bUserDragOrder;

    /** Whether this is a fixed tab (fixed tabs cannot be dragged and show no close button)
    */
    bool m_bFixed;

    /** Whether the separator is visible (cached; avoids repeatedly setting control Alpha when state is unchanged)
    */
    bool m_bLineVisible;

    /** Icon control
    */
    ControlPtrT<IconControl> m_pIcon;

    /** Text control
    */
    ControlPtrT<Label> m_pLabel;

    /** Close button
    */
    ControlPtrT<Button> m_pCloseBtn;

    /** Separator line between tabs
    */
    ControlPtrT<Control> m_pLine;

    /** Badge control (unread count / red dot)
    */
    ControlPtrT<Badge> m_pBadge;

    /** Class of the icon control
    */
    UiString m_iconClass;

    /** Class of the text control
    */
    UiString m_titleClass;

    /** Color of the tab title text in normal state
    */
    UiString m_titleColor;

    /** Color of the tab title text in hover/pressed state
    */
    UiString m_hoveredTitleColor;

    /** Color of the tab title text in selected state
    */
    UiString m_selectedTitleColor;

    /** Original color of the tab title text (used to restore when no state color is configured)
    */
    UiString m_defaultTitleColor;

    /** Original font ID of the tab title text (used to restore when no selected font is configured)
    */
    UiString m_defaultTitleFontId;

    /** Color of the tab title text in selected+hovered state
    */
    UiString m_selectedHoveredTitleColor;

    /** Color of the tab title text in disabled state
    */
    UiString m_disabledTitleColor;

    /** Title font ID of the tab in selected state
    */
    UiString m_selectedTitleFont;

    /** Whether the badge uses top-right floating mode
    */
    bool m_bBadgeFloat;

    /** Class of the close button control
    */
    UiString m_closeBtnClass;

    /** Class of the separator line
    */
    UiString m_lineClass;

    /** Class of the badge control
    */
    UiString m_badgeClass;

    /** Badge count (automatically hidden when <= 0)
    */
    int64_t m_nBadgeCount;

    /** Badge count upper limit; shows "max+" (e.g. "99+") when exceeded
    */
    int64_t m_nBadgeMaxCount;

    /** Whether the badge is in dot mode (small solid dot without numbers)
    */
    bool m_bBadgeDot;

    /** Text content
    */
    UiString m_title;

    /** Text content ID
    */
    UiString m_titleId;

    /** Icon resource string
    */
    UiString m_iconImageString;

    /** Selected-state background brush cache (rebuilt when color changes)
    */
    std::unique_ptr<IBrush> m_spSelectedBgBrush;

    /** Color string corresponding to the selected background brush cache
    */
    UiString m_selectedBgBrushColor;

    /** Selected-state outline pen cache (rebuilt when color or width changes)
    */
    std::unique_ptr<IPen> m_spSelectedOutlinePen;
    UiString m_selectedOutlinePenColor;
    float m_fSelectedOutlinePenWidth;

    /** Selected-state background path cache (rebuilt when rectangle or corner radius changes)
    */
    std::unique_ptr<IPath> m_spSelectedPath;
    UiRect m_rcSelectedPath;
    UiSize m_szSelectedPathRound;
    bool m_bSelectedPathValid;

    /** Hovered-state background color cache (reparsed when color string changes)
    */
    UiString m_hoveredColorKey;
    UiColor m_hoveredColorValue;

private:
    /** Bound TabBox child item index
    */
    size_t m_nTabBoxItemIndex;
};

}//namespace ui

#endif //UI_CONTROL_TABCTRL_H_

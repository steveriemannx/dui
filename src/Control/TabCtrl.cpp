#include "dui/Control/TabCtrl.h"
#include "dui/Box/TabBox.h"
#include "dui/Layout/VLayout.h"
#include "dui/Layout/HLayout.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/TimerManager.h"
#include "dui/Render/IRender.h"
#include "dui/Animation/EasingFunctions.h"
#include <algorithm>
#include <vector>
#include <cmath>
#include <chrono>
#include <memory>

namespace ui
{

namespace
{
/** Get the millisecond timestamp of steady_clock (used for animation progress calculation)
*/
uint64_t GetSteadyTimeMs()
{
    return (uint64_t)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

/** Trigger interval of the indicator animation timer (milliseconds)
*/
const uint32_t kIndicatorAnimationTimerIntervalMs = 15;

/** Determine whether two floating-point rectangles are approximately equal (used to detect whether the animation target changed)
*/
bool IsRectFAlmostEqual(const UiRectF& rc1, const UiRectF& rc2)
{
    const float fEpsilon = 0.5f;
    return (std::fabs(rc1.left - rc2.left) < fEpsilon) &&
           (std::fabs(rc1.top - rc2.top) < fEpsilon) &&
           (std::fabs(rc1.right - rc2.right) < fEpsilon) &&
           (std::fabs(rc1.bottom - rc2.bottom) < fEpsilon);
}

/** Interpolate proportionally between two floating-point rectangles
*/
UiRectF LerpRectF(const UiRectF& rcFrom, const UiRectF& rcTo, double fProgress)
{
    const float f = (float)fProgress;
    return UiRectF(rcFrom.left + (rcTo.left - rcFrom.left) * f,
                   rcFrom.top + (rcTo.top - rcFrom.top) * f,
                   rcFrom.right + (rcTo.right - rcFrom.right) * f,
                   rcFrom.bottom + (rcTo.bottom - rcFrom.bottom) * f);
}
}

TabCtrl::TabCtrl(Window* pWindow):
    ListBox(pWindow, new HLayout),
    m_nDefaultSelectedIndex(Box::InvalidIndex),
    m_pTabBox(nullptr),
    m_bEnableDragOrder(true),
    m_orientation(TabCtrlOrientation::kHorizontal),
    m_bEnableOverflowScroll(true),
    m_bSyncingTabBox(false),
    m_bEnableWheelSwitch(false),
    m_bEnableMiddleClickClose(true),
    m_bEnableOverflowButtons(true),
    m_bTabItemJustify(false),
    m_bEnableNewTabButton(false),
    m_fSelectedTabItemOutlineWidth(0.0f),
    m_fTabCtrlBottomLineHeight(0.0f),
    m_fSelectedTabItemIndicatorWidth(0.0f),
    m_bSelectedTabItemIndicatorAutoWidth(false),
    m_fSelectedTabItemIndicatorHeight(3.0f),
    m_bSelectedTabItemShowBg(true),
    m_bEnableIndicatorAnimation(true),
    m_nIndicatorAnimationDuration(200),
    m_bottomLineMode(TabCtrlBottomLineMode::kAuto),
    m_bIndicatorAnimating(false),
    m_bIndicatorAnimateNext(false),
    m_bIndicatorLastValid(false),
    m_nIndicatorAnimStartMs(0),
    m_nIndicatorTimerId(0),
    m_fBottomLinePenHeight(0.0f),
    m_indicatorTextLength(0),
    m_bIndicatorTextLengthValid(false)
{
    //The focus rectangle is hidden by default; enable it with show_focused_rect="true" when needed,
    //when enabled the focus rectangle is painted on the selected tab (see PaintTabFocusRect)
    SetShowFocusedRect(false);
}

TabCtrl::~TabCtrl()
{
    ResetIndicatorAnimation();
    if (m_pTabBox != nullptr) {
        m_pTabBox->RemoveTabSelectListener(this);
    }
}

void TabCtrl::ClearPaintCache()
{
    ResetIndicatorAnimation();
    m_spBottomLinePen.reset();
    m_bottomLinePenColor.clear();
    m_fBottomLinePenHeight = 0.0f;
    m_indicatorColorKey.clear();
    m_indicatorColorValue = UiColor();
    m_bIndicatorTextLengthValid = false;
}

void TabCtrl::OnThemeChanged(bool bRedraw)
{
    //After a theme change, color string parsing results, brushes and pens must be regenerated
    ClearPaintCache();
    BaseClass::OnThemeChanged(bRedraw);
}

void TabCtrl::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    //DPI change alters font size, invalidating cached text measurement results
    m_bIndicatorTextLengthValid = false;
    //DPI change alters the indicator target position; snap directly to the new position
    ResetIndicatorAnimation();
}

void TabCtrl::EnsureLayout()
{
    const bool bVertical = (m_orientation == TabCtrlOrientation::kVertical);
    Layout* pLayout = GetLayout();
    const bool bLayoutMatched = bVertical ? (dynamic_cast<VLayout*>(pLayout) != nullptr)
                                          : (dynamic_cast<HLayout*>(pLayout) != nullptr);
    if (bLayoutMatched) {
        return;
    }
    //Rebuild when the layout direction does not match: HLayout for horizontal, VLayout for vertical
    std::unique_ptr<Layout> replacement;
    if (bVertical) {
        replacement = std::make_unique<VLayout>();
    }
    else {
        replacement = std::make_unique<HLayout>();
    }
    std::unique_ptr<Layout> previous = ResetLayoutOwned(std::move(replacement));
}

void TabCtrl::UpdateScrollBarConfig()
{
    //Note: the scroll position (SetScrollPos) depends on the scroll bar object, so even if overflow arrows are enabled,
    //the scroll bar object must still be kept, just not shown (see UpdateScrollBarVisibility)
    if (m_bEnableOverflowScroll && !m_bTabItemJustify) {
        if (m_orientation == TabCtrlOrientation::kVertical) {
            EnableScrollBar(true, false);
        }
        else {
            EnableScrollBar(false, true);
        }
        SetScrollBarFloat(true);
    }
    else {
        EnableScrollBar(false, false);
    }
    UpdateScrollBarVisibility();
}

void TabCtrl::UpdateScrollBarVisibility()
{
    //Overflow arrows and scroll bar are mutually exclusive: hide the scroll bar in arrow mode to avoid both showing at once
    ScrollBar* pScrollBar = nullptr;
    if (m_orientation == TabCtrlOrientation::kVertical) {
        pScrollBar = GetVScrollBar();
    }
    else {
        pScrollBar = GetHScrollBar();
    }
    if (pScrollBar == nullptr) {
        return;
    }
    if (m_bEnableOverflowButtons) {
        pScrollBar->SetVisible(false);
        pScrollBar->SetMouseEnabled(false);
    }
    else {
        pScrollBar->SetMouseEnabled(true);
    }
}

std::string TabCtrl::GetType() const { return DUI_CTR_TAB_CTRL; }

void TabCtrl::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "selected_id") {
        int32_t nValue = StringUtil::StringToInt32(strValue);
        if (nValue >= 0) {
            m_nDefaultSelectedIndex = nValue;
        }
    }
    else if (strName == "tab_box_name") {
        //Name of the bound TabBox control; once bound, the TabBox selection follows changes to the TabCtrl selection
        SetTabBoxName(strValue);
    }
    else if (strName == "drag_order") {
        //Whether drag reordering is supported (within the same tab bar); enabled by default
        SetEnableDragOrder(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "selected_tab_item_outline_width") {
        SetSelectedTabItemOutlineWidth(StringUtil::StringToFloat(strValue.c_str()));
    }
    else if (strName == "selected_tab_item_outline_color") {
        SetSelectedTabItemOutlineColor(strValue);
    }
    else if (strName == "tab_ctrl_bottom_line_height") {
        SetTabCtrlBottomLineHeight(StringUtil::StringToFloat(strValue.c_str()));
    }
    else if (strName == "tab_ctrl_bottom_line_color") {
        SetTabCtrlBottomLineColor(strValue);
    }
    else if (strName == "selected_tab_item_indicator_width") {
        if (strValue == "auto") {
            //Indicator width automatically follows the tab title text width
            SetSelectedTabItemIndicatorAutoWidth(true);
        }
        else {
            SetSelectedTabItemIndicatorAutoWidth(false);
            SetSelectedTabItemIndicatorWidth(StringUtil::StringToFloat(strValue.c_str()));
        }
    }
    else if (strName == "selected_tab_item_indicator_height") {
        SetSelectedTabItemIndicatorHeight(StringUtil::StringToFloat(strValue.c_str()));
    }
    else if (strName == "selected_tab_item_indicator_color") {
        SetSelectedTabItemIndicatorColor(strValue);
    }
    else if (strName == "selected_tab_item_show_bg") {
        SetSelectedTabItemShowBg(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "selected_tab_item_indicator_animation") {
        //Toggle for the sliding animation of the selected tab indicator
        SetEnableIndicatorAnimation(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "selected_tab_item_indicator_animation_duration") {
        //Duration of the indicator sliding animation (milliseconds)
        SetIndicatorAnimationDuration((uint32_t)StringUtil::StringToInt32(strValue));
    }
    else if (strName == "tab_ctrl_bottom_line_mode") {
        //Bottom line break strategy: auto (break when the selected item has a background) / break (always break) / full (always continuous)
        TabCtrlBottomLineMode mode = TabCtrlBottomLineMode::kAuto;
        if (strValue == "break") {
            mode = TabCtrlBottomLineMode::kBreak;
        }
        else if (strValue == "full") {
            mode = TabCtrlBottomLineMode::kFull;
        }
        SetTabCtrlBottomLineMode(mode);
    }
    else if (strName == "tab_ctrl_orientation") {
        //Layout direction of the tab bar: horz (horizontal) / vert (vertical), default horz
        TabCtrlOrientation orientation = TabCtrlOrientation::kHorizontal;
        if ((strValue == "vert") || (strValue == "vertical")) {
            orientation = TabCtrlOrientation::kVertical;
        }
        SetTabCtrlOrientation(orientation);
    }
    else if (strName == "overflow_scroll") {
        //Whether to enable overflow scrolling (show a scroll bar when there are too many tabs); enabled by default
        SetEnableOverflowScroll(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "wheel_switch") {
        //Whether to enable mouse wheel tab switching; disabled by default (the wheel is used to scroll the tab bar)
        SetEnableWheelSwitch(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "middle_click_close") {
        //Whether to enable middle-click tab closing; enabled by default
        SetEnableMiddleClickClose(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "drag_insert_color") {
        //Color of the insertion hint line when drag-reordering
        SetDragInsertColor(strValue);
    }
    else if (strName == "overflow_buttons") {
        //Whether to show scroll arrow buttons when tabs overflow; enabled by default
        SetEnableOverflowButtons(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "tab_item_justify") {
        //Whether tabs fill equally in width; disabled by default
        SetTabItemJustify(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "new_tab_button") {
        //Whether to show the "New Tab" button; hidden by default
        SetEnableNewTabButton(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void TabCtrl::SetEnableDragOrder(bool bEnable)
{
    m_bEnableDragOrder = bEnable;
}

bool TabCtrl::IsEnableDragOrder() const
{
    return m_bEnableDragOrder;
}

size_t TabCtrl::GetFixedItemCount() const
{
    size_t nFixed = 0;
    const size_t nCount = GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i));
        if ((pItem != nullptr) && pItem->IsFixed()) {
            ++nFixed;
        }
    }
    return nFixed;
}

void TabCtrl::NormalizeFixedItems()
{
    //Stable partitioning: pinned tabs first (preserving their original relative order), unpinned tabs after
    const size_t nCount = GetItemCount();
    std::vector<Control*> vecFixed;
    std::vector<Control*> vecNormal;
    vecFixed.reserve(nCount);
    vecNormal.reserve(nCount);
    for (size_t i = 0; i < nCount; ++i) {
        Control* pItem = GetItemAt(i);
        if (pItem == nullptr) {
            continue;
        }
        TabCtrlItem* pTabItem = dynamic_cast<TabCtrlItem*>(pItem);
        if ((pTabItem != nullptr) && pTabItem->IsFixed()) {
            vecFixed.push_back(pItem);
        }
        else {
            vecNormal.push_back(pItem);
        }
    }
    vecFixed.insert(vecFixed.end(), vecNormal.begin(), vecNormal.end());

    //Batch reordering: directly generate the new child list in target order, triggering layout only once
    std::vector<Control*> newItems;
    newItems.reserve(nCount);
    for (Control* pItem : vecFixed) {
        if (pItem != nullptr) {
            newItems.push_back(pItem);
        }
    }
    //Defensive: keep child controls that were not visited (should not normally happen) to avoid losing them
    for (Control* pItem : m_items) {
        if (std::find(newItems.begin(), newItems.end(), pItem) == newItems.end()) {
            newItems.push_back(pItem);
        }
    }
    if (newItems == m_items) {
        return;
    }

    //Record the currently selected item, restore by new index after reordering (without firing selection events)
    Control* pSelectedItem = nullptr;
    const size_t nOldSel = GetCurSel();
    if (nOldSel != Box::InvalidIndex) {
        pSelectedItem = GetItemAt(nOldSel);
    }
    m_items.swap(newItems);
    for (size_t i = 0; i < m_items.size(); ++i) {
        IListBoxItem* pListItem = dynamic_cast<IListBoxItem*>(m_items[i]);
        if (pListItem != nullptr) {
            pListItem->SetListBoxIndex(i);
        }
    }
    if (pSelectedItem != nullptr) {
        SetCurSel(GetItemIndex(pSelectedItem));
    }
    Arrange();
    AdjustItemLineStatus();
}

void TabCtrl::SetTabCtrlOrientation(TabCtrlOrientation orientation)
{
    if (m_orientation == orientation) {
        return;
    }
    m_orientation = orientation;
    //Switch layout direction: rebuild only when the current layout differs from the target direction
    EnsureLayout();
    //Adjust tab item width and separator direction for the new layout direction
    UpdateItemsLayoutForOrientation();
    //After a direction change the indicator geometry changes completely; snap directly to avoid cross-direction interpolation
    ResetIndicatorAnimation();
    if (IsInited()) {
        //Reconfigure the scroll bar and trigger relayout
        UpdateScrollBarConfig();
        if (GetWindow() != nullptr) {
            Invalidate();
        }
    }
}

TabCtrlOrientation TabCtrl::GetTabCtrlOrientation() const
{
    return m_orientation;
}

void TabCtrl::SetEnableOverflowScroll(bool bEnable)
{
    if (m_bEnableOverflowScroll == bEnable) {
        return;
    }
    m_bEnableOverflowScroll = bEnable;
    if (IsInited()) {
        UpdateScrollBarConfig();
        if (GetWindow() != nullptr) {
            Invalidate();
        }
    }
}

bool TabCtrl::IsEnableOverflowScroll() const
{
    return m_bEnableOverflowScroll;
}

void TabCtrl::SetEnableWheelSwitch(bool bEnable)
{
    m_bEnableWheelSwitch = bEnable;
}

bool TabCtrl::IsEnableWheelSwitch() const
{
    return m_bEnableWheelSwitch;
}

void TabCtrl::SetEnableMiddleClickClose(bool bEnable)
{
    m_bEnableMiddleClickClose = bEnable;
}

bool TabCtrl::IsEnableMiddleClickClose() const
{
    return m_bEnableMiddleClickClose;
}

void TabCtrl::SetDragInsertColor(const std::string& insertColor)
{
    m_dragInsertColor = insertColor;
}

const std::string& TabCtrl::GetDragInsertColor() const
{
    return m_dragInsertColor;
}

void TabCtrl::SetEnableOverflowButtons(bool bEnable)
{
    if (m_bEnableOverflowButtons == bEnable) {
        return;
    }
    m_bEnableOverflowButtons = bEnable;
    if (IsInited()) {
        UpdateScrollBarVisibility();
        Arrange();
    }
    if (GetWindow() != nullptr) {
        Invalidate();
    }
}

bool TabCtrl::IsEnableOverflowButtons() const
{
    return m_bEnableOverflowButtons;
}

void TabCtrl::SetTabItemJustify(bool bJustify)
{
    if (m_bTabItemJustify == bJustify) {
        return;
    }
    m_bTabItemJustify = bJustify;
    if (IsInited()) {
        //With equal-width filling, total width equals the visible width, so no scrolling is needed
        UpdateScrollBarConfig();
        Arrange();
        if (GetWindow() != nullptr) {
            Invalidate();
        }
    }
}

bool TabCtrl::IsTabItemJustify() const
{
    return m_bTabItemJustify;
}

void TabCtrl::SetEnableNewTabButton(bool bEnable)
{
    if (m_bEnableNewTabButton == bEnable) {
        return;
    }
    m_bEnableNewTabButton = bEnable;
    if (GetWindow() != nullptr) {
        Invalidate();
    }
}

bool TabCtrl::IsEnableNewTabButton() const
{
    return m_bEnableNewTabButton;
}

TabCtrlItem* TabCtrl::GetSelectedTabItem() const
{
    std::vector<size_t> selectedIndexs;
    GetSelectedItems(selectedIndexs);
    if (selectedIndexs.empty()) {
        return nullptr;
    }
    return dynamic_cast<TabCtrlItem*>(GetItemAt(selectedIndexs[0]));
}

bool TabCtrl::SetSelectedTabItem(TabCtrlItem* pItem, bool bTriggerEvent)
{
    if (pItem == nullptr) {
        return false;
    }
    const size_t nIndex = GetItemIndex(pItem);
    if (nIndex == Box::InvalidIndex) {
        return false;
    }
    return SelectItem(nIndex, false, bTriggerEvent);
}

TabCtrlItem* TabCtrl::GetTabItemAt(size_t iIndex) const
{
    if (iIndex == Box::InvalidIndex) {
        return nullptr;
    }
    return dynamic_cast<TabCtrlItem*>(GetItemAt(iIndex));
}

bool TabCtrl::AddTabItemToEnd(Control* pItem)
{
    if (pItem == nullptr) {
        return false;
    }
    return AddItem(pItem);
}

bool TabCtrl::SelectNextTab(bool bTakeFocus, bool bTriggerEvent)
{
    const size_t nCount = GetItemCount();
    if (nCount == 0) {
        return false;
    }
    size_t nIndex = 0;
    const size_t nCurSel = GetCurSel();
    if (nCurSel != Box::InvalidIndex) {
        nIndex = (nCurSel + 1) % nCount;
    }
    return SelectItem(nIndex, bTakeFocus, bTriggerEvent);
}

bool TabCtrl::SelectPrevTab(bool bTakeFocus, bool bTriggerEvent)
{
    const size_t nCount = GetItemCount();
    if (nCount == 0) {
        return false;
    }
    size_t nIndex = nCount - 1;
    const size_t nCurSel = GetCurSel();
    if (nCurSel != Box::InvalidIndex) {
        nIndex = (nCurSel == 0) ? (nCount - 1) : (nCurSel - 1);
    }
    return SelectItem(nIndex, bTakeFocus, bTriggerEvent);
}

void TabCtrl::SetPos(UiRect rc)
{
    BaseClass::SetPos(rc);
    if (m_bTabItemJustify) {
        LayoutJustify();
    }
    //The scroll bar may be shown again during reordering; hide it again here (not shown in arrow mode)
    UpdateScrollBarVisibility();
}

bool TabCtrl::MouseEnter(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseEnter(msg);
    //The base class fades in the hover scroll bar when the mouse enters; it must stay hidden in arrow mode
    UpdateScrollBarVisibility();
    return bRet;
}

void TabCtrl::LayoutJustify()
{
    //Collect tab items participating in equal-width layout (visible, non-floating)
    std::vector<TabCtrlItem*> items;
    const size_t nCount = GetItemCount();
    items.reserve(nCount);
    for (size_t i = 0; i < nCount; ++i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i));
        if ((pItem == nullptr) || !pItem->IsVisible() || pItem->IsFloat()) {
            continue;
        }
        items.push_back(pItem);
    }
    if (items.empty()) {
        return;
    }
    UiRect rcClient = GetRect();
    rcClient.Deflate(GetPadding());
    if (rcClient.IsEmpty()) {
        return;
    }
    const int32_t nItemCount = static_cast<int32_t>(items.size());
    if (m_orientation == TabCtrlOrientation::kVertical) {
        int32_t nEach = rcClient.Height() / nItemCount;
        if (nEach <= 0) {
            return;
        }
        int32_t nTop = rcClient.top;
        for (int32_t i = 0; i < nItemCount; ++i) {
            int32_t nBottom = (i + 1 == nItemCount) ? rcClient.bottom : (nTop + nEach);
            TabCtrlItem* pItem = items[(size_t)i];
            //Apply minimum/maximum height constraints
            const int32_t nMinHeight = pItem->GetMinHeight();
            if ((nMinHeight > 0) && ((nBottom - nTop) < nMinHeight)) {
                nBottom = std::min(rcClient.bottom, nTop + nMinHeight);
            }
            const int32_t nMaxHeight = pItem->GetMaxHeight();
            if ((nMaxHeight > 0) && ((nBottom - nTop) > nMaxHeight)) {
                nBottom = nTop + nMaxHeight;
            }
            pItem->SetPos(UiRect(rcClient.left, nTop, rcClient.right, nBottom));
            nTop = nBottom;
        }
    }
    else {
        int32_t nEach = rcClient.Width() / nItemCount;
        if (nEach <= 0) {
            return;
        }
        int32_t nLeft = rcClient.left;
        for (int32_t i = 0; i < nItemCount; ++i) {
            int32_t nRight = (i + 1 == nItemCount) ? rcClient.right : (nLeft + nEach);
            TabCtrlItem* pItem = items[(size_t)i];
            //Apply minimum/maximum width constraints
            const int32_t nMinWidth = pItem->GetMinWidth();
            if ((nMinWidth > 0) && ((nRight - nLeft) < nMinWidth)) {
                nRight = std::min(rcClient.right, nLeft + nMinWidth);
            }
            const int32_t nMaxWidth = pItem->GetMaxWidth();
            if ((nMaxWidth > 0) && ((nRight - nLeft) > nMaxWidth)) {
                nRight = nLeft + nMaxWidth;
            }
            pItem->SetPos(UiRect(nLeft, rcClient.top, nRight, rcClient.bottom));
            nLeft = nRight;
        }
    }
}

void TabCtrl::UpdateItemsLayoutForOrientation()
{
    const bool bVertical = (m_orientation == TabCtrlOrientation::kVertical);
    const size_t nCount = GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i));
        if (pItem == nullptr) {
            continue;
        }
        if (bVertical) {
            //Vertical tab bar: tabs fill the tab bar width
            if (pItem->GetFixedWidth().IsAuto()) {
                pItem->SetFixedWidth(UiFixedInt::MakeStretch(), false, false);
            }
        }
        else {
            //Horizontal tab bar: restore to content-adaptive width
            if (pItem->GetFixedWidth().IsStretch()) {
                pItem->SetFixedWidth(UiFixedInt::MakeAuto(), false, false);
            }
        }
        pItem->UpdateLineOrientation(bVertical);
    }
}

bool TabCtrl::ButtonDown(const EventArgs& msg)
{
    if ((msg.eventType == kEventMouseButtonDown) && HandleTabStripClick(msg.ptMouse)) {
        return true;
    }
    return BaseClass::ButtonDown(msg);
}

bool TabCtrl::OnListBoxKeyDown(const EventArgs& msg)
{
    if (msg.eventType != kEventKeyDown) {
        return BaseClass::OnListBoxKeyDown(msg);
    }
    if (IsKeyDown(msg, ModifierKey::kControl)) {
        if (msg.vkCode == kVK_TAB) {
            //Ctrl+Tab selects the next tab; Ctrl+Shift+Tab selects the previous tab
            if (IsKeyDown(msg, ModifierKey::kShift)) {
                return SelectPrevTab(true, true);
            }
            return SelectNextTab(true, true);
        }
        if ((msg.vkCode >= kVK_1) && (msg.vkCode <= kVK_9)) {
            //Ctrl+1..9 selects the tab at the corresponding index
            const size_t nIndex = static_cast<size_t>(msg.vkCode - kVK_1);
            if (nIndex < GetItemCount()) {
                return SelectItem(nIndex, true, true);
            }
            return false;
        }
    }
    return BaseClass::OnListBoxKeyDown(msg);
}

bool TabCtrl::IsTabOverflow() const
{
    const UiSize64 szRange = GetScrollRange();
    if (m_orientation == TabCtrlOrientation::kVertical) {
        return szRange.cy > 0;
    }
    return szRange.cx > 0;
}

bool TabCtrl::CalcOverflowButtonRects(UiRect& rcPrev, UiRect& rcNext) const
{
    rcPrev.Clear();
    rcNext.Clear();
    if (!m_bEnableOverflowButtons || !IsTabOverflow()) {
        return false;
    }
    const UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return false;
    }
    const int32_t nSize = Dpi().GetScaleInt(20);
    if (m_orientation == TabCtrlOrientation::kVertical) {
        const int32_t nHeight = std::min(nSize, rc.Height() / 2);
        if (nHeight <= 0) {
            return false;
        }
        rcPrev = UiRect(rc.left, rc.top, rc.right, rc.top + nHeight);
        rcNext = UiRect(rc.left, rc.bottom - nHeight, rc.right, rc.bottom);
    }
    else {
        const int32_t nWidth = std::min(nSize, rc.Width() / 2);
        if (nWidth <= 0) {
            return false;
        }
        rcPrev = UiRect(rc.left, rc.top, rc.left + nWidth, rc.bottom);
        rcNext = UiRect(rc.right - nWidth, rc.top, rc.right, rc.bottom);
    }
    return true;
}

bool TabCtrl::CalcNewTabButtonRect(UiRect& rcButton) const
{
    rcButton.Clear();
    if (!m_bEnableNewTabButton) {
        return false;
    }
    const UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return false;
    }
    const int32_t nSize = Dpi().GetScaleInt(24);
    const UiSize szScroll = GetScrollOffset();

    //Find the end position of the last visible tab item
    TabCtrlItem* pLastItem = nullptr;
    const size_t nCount = GetItemCount();
    for (size_t i = nCount; i > 0; --i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i - 1));
        if ((pItem != nullptr) && pItem->IsVisible()) {
            pLastItem = pItem;
            break;
        }
    }

    UiRect rcPrev;
    UiRect rcNext;
    const bool bOverflow = CalcOverflowButtonRects(rcPrev, rcNext);
    if (m_orientation == TabCtrlOrientation::kVertical) {
        int32_t nTop = rc.top + 2;
        if (pLastItem != nullptr) {
            nTop = pLastItem->GetRect().bottom - szScroll.cy;
        }
        if (bOverflow) {
            //Avoid overlapping the bottom "backward" arrow
            nTop = std::min(nTop, rcNext.top - nSize - 2);
        }
        if (nTop + nSize > rc.bottom) {
            return false;
        }
        rcButton = UiRect(rc.left + 2, nTop + 2, rc.right - 2, nTop + 2 + nSize);
    }
    else {
        int32_t nLeft = rc.left + 2;
        if (pLastItem != nullptr) {
            nLeft = pLastItem->GetRect().right - szScroll.cx;
        }
        if (bOverflow) {
            //Avoid overlapping the right "backward" arrow
            nLeft = std::min(nLeft, rcNext.left - nSize - 2);
        }
        if (nLeft + nSize > rc.right) {
            return false;
        }
        rcButton = UiRect(nLeft + 2, rc.top + 2, nLeft + 2 + nSize, rc.bottom - 2);
    }
    return true;
}

void TabCtrl::NotifyTabCloseRequest(TabCtrlItem* pItem)
{
    if (pItem == nullptr) {
        return;
    }
    const size_t nIndex = GetItemIndex(pItem);
    if (nIndex == Box::InvalidIndex) {
        return;
    }
    //Only send the request event; do not delete the tab (deletion is done by the business layer)
    SendEvent(kEventTabClose, static_cast<WPARAM>(nIndex));
}

bool TabCtrl::HandleTabStripClick(const UiPoint& pt)
{
    UiRect rcPrev;
    UiRect rcNext;
    if (CalcOverflowButtonRects(rcPrev, rcNext)) {
        if (rcPrev.ContainsPt(pt)) {
            //Page scroll by the visible range (ScrollBox's LineXxx default step is 0 and produces no scrolling)
            if (m_orientation == TabCtrlOrientation::kVertical) {
                PageUp();
            }
            else {
                PageLeft();
            }
            return true;
        }
        if (rcNext.ContainsPt(pt)) {
            if (m_orientation == TabCtrlOrientation::kVertical) {
                PageDown();
            }
            else {
                PageRight();
            }
            return true;
        }
    }
    UiRect rcNewTab;
    if (CalcNewTabButtonRect(rcNewTab) && rcNewTab.ContainsPt(pt)) {
        //Only send the event; do not create the tab automatically (handled by the business layer)
        SendEvent(kEventTabNew);
        return true;
    }
    return false;
}

void TabCtrl::PaintOverflowButtons(IRender* pRender)
{
    UiRect rcPrev;
    UiRect rcNext;
    if ((pRender == nullptr) || !CalcOverflowButtonRects(rcPrev, rcNext)) {
        return;
    }
    const UiColor bkColor = GetUiColor("#66000000");
    const UiColor lineColor = GetUiColor("#FFFFFFFF");
    const float fLineWidth = (float)Dpi().GetScaleInt(2);
    pRender->FillRoundRect(UiRectF::MakeFromRect(rcPrev), 3.0f, 3.0f, bkColor);
    pRender->FillRoundRect(UiRectF::MakeFromRect(rcNext), 3.0f, 3.0f, bkColor);

    const float fPrevX = (float)rcPrev.left + rcPrev.Width() / 2.0f;
    const float fPrevY = (float)rcPrev.top + rcPrev.Height() / 2.0f;
    const float fNextX = (float)rcNext.left + rcNext.Width() / 2.0f;
    const float fNextY = (float)rcNext.top + rcNext.Height() / 2.0f;
    const float fSize = (float)std::min(rcPrev.Width(), rcPrev.Height()) / 4.0f;
    if (m_orientation == TabCtrlOrientation::kVertical) {
        //Up and down arrow keys
        pRender->DrawLine(UiPointF(fPrevX - fSize, fPrevY + fSize / 2), UiPointF(fPrevX, fPrevY - fSize / 2), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fPrevX, fPrevY - fSize / 2), UiPointF(fPrevX + fSize, fPrevY + fSize / 2), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fNextX - fSize, fNextY - fSize / 2), UiPointF(fNextX, fNextY + fSize / 2), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fNextX, fNextY + fSize / 2), UiPointF(fNextX + fSize, fNextY - fSize / 2), lineColor, fLineWidth);
    }
    else {
        //Left and right arrow keys
        pRender->DrawLine(UiPointF(fPrevX + fSize / 2, fPrevY - fSize), UiPointF(fPrevX - fSize / 2, fPrevY), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fPrevX - fSize / 2, fPrevY), UiPointF(fPrevX + fSize / 2, fPrevY + fSize), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fNextX - fSize / 2, fNextY - fSize), UiPointF(fNextX + fSize / 2, fNextY), lineColor, fLineWidth);
        pRender->DrawLine(UiPointF(fNextX + fSize / 2, fNextY), UiPointF(fNextX - fSize / 2, fNextY + fSize), lineColor, fLineWidth);
    }
}

void TabCtrl::PaintNewTabButton(IRender* pRender)
{
    UiRect rcButton;
    if ((pRender == nullptr) || !CalcNewTabButtonRect(rcButton)) {
        return;
    }
    const UiColor bkColor = GetUiColor("#33000000");
    const UiColor lineColor = GetUiColor("#FF333333");
    const float fLineWidth = (float)Dpi().GetScaleInt(2);
    pRender->FillRoundRect(UiRectF::MakeFromRect(rcButton), 3.0f, 3.0f, bkColor);
    const float fCenterX = (float)rcButton.left + rcButton.Width() / 2.0f;
    const float fCenterY = (float)rcButton.top + rcButton.Height() / 2.0f;
    const float fSize = (float)std::min(rcButton.Width(), rcButton.Height()) / 4.0f;
    pRender->DrawLine(UiPointF(fCenterX - fSize, fCenterY), UiPointF(fCenterX + fSize, fCenterY), lineColor, fLineWidth);
    pRender->DrawLine(UiPointF(fCenterX, fCenterY - fSize), UiPointF(fCenterX, fCenterY + fSize), lineColor, fLineWidth);
}

void TabCtrl::PaintDragInsertIndicator(IRender* pRender)
{
    if ((pRender == nullptr) || m_dragInsertColor.empty()) {
        return;
    }
    const size_t nCount = GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i));
        if ((pItem == nullptr) || !pItem->IsInDraggingOrder() || !pItem->IsVisible()) {
            continue;
        }
        UiRect rcItem = pItem->GetRect();
        if (rcItem.IsEmpty()) {
            continue;
        }
        //Child controls are offset by the scroll amount when painted; convert to the current painting coordinate system here
        const UiSize szScroll = GetScrollOffset();
        rcItem.Offset(-szScroll.cx, -szScroll.cy);
        const UiColor color = GetUiColor(m_dragInsertColor);
        const float fLineWidth = (float)Dpi().GetScaleInt(2);
        if (m_orientation == TabCtrlOrientation::kVertical) {
            //Vertical layout: draw a horizontal line above the tabs
            pRender->DrawLine(UiPointF((float)rcItem.left, (float)rcItem.top),
                              UiPointF((float)rcItem.right, (float)rcItem.top),
                              color, fLineWidth);
        }
        else {
            //Horizontal layout: draw a vertical line to the left of the tabs
            pRender->DrawLine(UiPointF((float)rcItem.left, (float)rcItem.top),
                              UiPointF((float)rcItem.left, (float)rcItem.bottom),
                              color, fLineWidth);
        }
    }
}

void TabCtrl::SetSelectedTabItemOutlineWidth(float fOutlineWidth)
{
    if (fOutlineWidth < 0.0f) {
        fOutlineWidth = 0.0f;
    }
    m_fSelectedTabItemOutlineWidth = fOutlineWidth;
}

float TabCtrl::GetSelectedTabItemOutlineWidth() const
{
    return m_fSelectedTabItemOutlineWidth;
}

void TabCtrl::SetSelectedTabItemOutlineColor(const std::string& outlineColor)
{
    m_selectedTabItemOutlineColor = outlineColor;
}

const std::string& TabCtrl::GetSelectedTabItemOutlineColor() const
{
    return m_selectedTabItemOutlineColor;
}

void TabCtrl::SetTabCtrlBottomLineHeight(float fLineHeight)
{
    if (fLineHeight < 0.0f) {
        fLineHeight = 0.0f;
    }
    m_fTabCtrlBottomLineHeight = fLineHeight;
}

float TabCtrl::GetTabCtrlBottomLineHeight() const
{
    return m_fTabCtrlBottomLineHeight;
}

void TabCtrl::SetTabCtrlBottomLineColor(const std::string& lineColor)
{
    m_tabCtrlBottomLineColor = lineColor;
}

const std::string& TabCtrl::GetTabCtrlBottomLineColor() const
{
    return m_tabCtrlBottomLineColor;
}

void TabCtrl::SetSelectedTabItemIndicatorWidth(float fIndicatorWidth)
{
    if (fIndicatorWidth < 0.0f) {
        fIndicatorWidth = 0.0f;
    }
    m_fSelectedTabItemIndicatorWidth = fIndicatorWidth;
}

float TabCtrl::GetSelectedTabItemIndicatorWidth() const
{
    return m_fSelectedTabItemIndicatorWidth;
}

void TabCtrl::SetSelectedTabItemIndicatorAutoWidth(bool bAuto)
{
    m_bSelectedTabItemIndicatorAutoWidth = bAuto;
}

bool TabCtrl::IsSelectedTabItemIndicatorAutoWidth() const
{
    return m_bSelectedTabItemIndicatorAutoWidth;
}

void TabCtrl::SetSelectedTabItemIndicatorHeight(float fIndicatorHeight)
{
    if (fIndicatorHeight < 0.0f) {
        fIndicatorHeight = 0.0f;
    }
    m_fSelectedTabItemIndicatorHeight = fIndicatorHeight;
}

float TabCtrl::GetSelectedTabItemIndicatorHeight() const
{
    return m_fSelectedTabItemIndicatorHeight;
}

void TabCtrl::SetSelectedTabItemIndicatorColor(const std::string& indicatorColor)
{
    m_selectedTabItemIndicatorColor = indicatorColor;
}

const std::string& TabCtrl::GetSelectedTabItemIndicatorColor() const
{
    return m_selectedTabItemIndicatorColor;
}

void TabCtrl::SetSelectedTabItemShowBg(bool bShow)
{
    if (m_bSelectedTabItemShowBg == bShow) {
        return;
    }
    m_bSelectedTabItemShowBg = bShow;
    if (GetWindow() != nullptr) {
        Invalidate();
    }
}

bool TabCtrl::IsSelectedTabItemShowBg() const
{
    return m_bSelectedTabItemShowBg;
}

void TabCtrl::SetEnableIndicatorAnimation(bool bEnable)
{
    if (m_bEnableIndicatorAnimation == bEnable) {
        return;
    }
    m_bEnableIndicatorAnimation = bEnable;
    if (!bEnable) {
        ResetIndicatorAnimation();
    }
    if (GetWindow() != nullptr) {
        Invalidate();
    }
}

bool TabCtrl::IsEnableIndicatorAnimation() const
{
    return m_bEnableIndicatorAnimation;
}

void TabCtrl::SetIndicatorAnimationDuration(uint32_t nDurationMs)
{
    //Clamp to 0-2000ms to avoid animation anomalies from abnormal configuration
    if (nDurationMs > 2000) {
        nDurationMs = 2000;
    }
    if (m_nIndicatorAnimationDuration == nDurationMs) {
        return;
    }
    m_nIndicatorAnimationDuration = nDurationMs;
    if (nDurationMs == 0) {
        ResetIndicatorAnimation();
    }
}

uint32_t TabCtrl::GetIndicatorAnimationDuration() const
{
    return m_nIndicatorAnimationDuration;
}

void TabCtrl::SetTabCtrlBottomLineMode(TabCtrlBottomLineMode mode)
{
    if (m_bottomLineMode == mode) {
        return;
    }
    m_bottomLineMode = mode;
    if (GetWindow() != nullptr) {
        Invalidate();
    }
}

TabCtrlBottomLineMode TabCtrl::GetTabCtrlBottomLineMode() const
{
    return m_bottomLineMode;
}

void TabCtrl::OnInit()
{
    if (IsInited()) {
        return;
    }
    //Set layout direction (must be done before layout calculation): rebuild only when the current layout differs from the target direction
    EnsureLayout();

    BaseClass::OnInit();

    //Restore pinned tabs to position: ensure pinned tabs are always at the front of the tab bar (self-healing even if written out of order in XML)
    NormalizeFixedItems();

    //Adjust tab items and separators by layout direction (vertical orientation fills width; separator becomes a bottom horizontal line)
    UpdateItemsLayoutForOrientation();

    //Set to single selection
    SetMultiSelect(false);

    //Bind TabBox: during XML parsing TabBox may not yet exist, but by now the control tree is complete and binding is reliable
    if ((m_pTabBox == nullptr) && !m_tabBoxName.empty()) {
        SetTabBoxName(m_tabBoxName.c_str());
    }

    //Default selected child item
    if (m_nDefaultSelectedIndex != Box::InvalidIndex) {
        SelectItem(m_nDefaultSelectedIndex);
    }

    //Adjust the visibility of tab separators
    AdjustItemLineStatus();

    //Overflow scrolling: prepare the scroll bar according to the current configuration (floats above child controls and takes no layout space)
    UpdateScrollBarConfig();
}

void TabCtrl::HandleEvent(const EventArgs& msg)
{
    if ((msg.eventType == kEventMouseWheel) && m_bEnableWheelSwitch) {
        //Mouse wheel tab switching (can be disabled via wheel_switch; when disabled the wheel still scrolls the tab bar)
        const int32_t nDelta = msg.eventData;
        if ((nDelta != 0) && (GetItemCount() > 1)) {
            if (nDelta > 0) {
                SelectPrevTab(false, true);
            }
            else {
                SelectNextTab(false, true);
            }
            return;
        }
    }
    if ((msg.GetSender() == this) && (msg.eventType == kEventSelect)) {
        //Try to set the associated TabBox (may not yet be bound on the first selection)
        if ((m_pTabBox == nullptr) && !m_tabBoxName.empty()) {
            SetTabBoxName(m_tabBoxName.c_str());
        }
        //Synchronize the current selection to TabBox
        SyncTabBoxSelection();
    }
    BaseClass::HandleEvent(msg);

    if ((msg.GetSender() == this) && ((msg.eventType == kEventSelect) || (msg.eventType == kEventUnSelect))) {
        //Base class handling may trigger user callbacks (which may add/remove tabs); re-fetch tab items here
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(msg.wParam));
        if (pItem != nullptr) {
            pItem->AdjustItemLineStatus();
        }
        if (msg.eventType == kEventSelect) {
            //Scroll the selected item automatically into the visible area (ensures keyboard/programmatic selection is not outside the visible area)
            const size_t nCurSel = GetCurSel();
            if (nCurSel != Box::InvalidIndex) {
                SelectEnsureVisible(nCurSel, false);
            }
        }
    }
}

void TabCtrl::OnItemSelectedChanged(size_t /*iIndex*/, IListBoxItem* pListBoxItem)
{
    if ((pListBoxItem != nullptr) && pListBoxItem->IsSelected()) {
        //Selection changed: start the indicator sliding animation on the next paint (covers programmatic selection that does not fire events)
        m_bIndicatorAnimateNext = true;
        if (GetWindow() != nullptr) {
            Invalidate();
        }
    }
}

void TabCtrl::PaintStateColors(IRender* pRender)
{
    BaseClass::PaintStateColors(pRender);
    //Draw the line at the bottom of the tabs (excluding the currently selected tab's region so the selected tab is not covered)
    const float fBottomLineHeight = GetTabCtrlBottomLineHeight();
    const std::string& strBottomLineColor = GetTabCtrlBottomLineColor();
    //Pen cache: rebuild only when color or height changes
    IPen* pBottomLinePen = nullptr;
    if ((fBottomLineHeight > 0.01f) && !strBottomLineColor.empty()) {
        if ((m_spBottomLinePen == nullptr) ||
            (m_fBottomLinePenHeight != fBottomLineHeight) ||
            (m_bottomLinePenColor != strBottomLineColor)) {
            IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
            if (pRenderFactory != nullptr) {
                m_spBottomLinePen.reset(pRenderFactory->CreatePen(GetUiColor(strBottomLineColor), fBottomLineHeight));
                m_fBottomLinePenHeight = fBottomLineHeight;
                m_bottomLinePenColor = strBottomLineColor;
            }
        }
        pBottomLinePen = m_spBottomLinePen.get();
    }
    if (pBottomLinePen != nullptr) {
        UiRectF rcTabCtrl = UiRectF::MakeFromRect(GetRect());
        //Bottom line break strategy: kAuto breaks only when the selected item paints a background color
        bool bBreakLine = (m_bottomLineMode == TabCtrlBottomLineMode::kBreak);
        if (m_bottomLineMode == TabCtrlBottomLineMode::kAuto) {
            bBreakLine = m_bSelectedTabItemShowBg;
        }
        //Get the selected item's rectangle (used to compute the break interval)
        UiRect rcSelected;
        if (bBreakLine) {
            std::vector<size_t> selectedIndexs;
            GetSelectedItems(selectedIndexs);
            if (!selectedIndexs.empty()) {
                Control* pSelectedItem = GetItemAt(selectedIndexs[0]);
                if (pSelectedItem != nullptr) {
                    rcSelected = pSelectedItem->GetRect();
                    //Child controls are offset by the scroll amount when painted; convert to the current painting coordinate system here
                    const UiSize szScroll = GetScrollOffset();
                    rcSelected.Offset(-szScroll.cx, -szScroll.cy);
                }
            }
        }
        if (rcSelected.IsEmpty()) {
            //When no selected item region is available, paint a continuous bottom line
            bBreakLine = false;
        }

        if (m_orientation == TabCtrlOrientation::kVertical) {
            //Vertical tab bar: draw the line on the right side, separating the tab column from the content area
            rcTabCtrl.right -= (fBottomLineHeight / 2);
            if (!bBreakLine) {
                pRender->DrawLine(UiPointF(rcTabCtrl.right, rcTabCtrl.top),
                                  UiPointF(rcTabCtrl.right, rcTabCtrl.bottom),
                                  pBottomLinePen);
            }
            else {
                const float fSelTop = std::max(rcTabCtrl.top, (float)rcSelected.top);
                const float fSelBottom = std::min(rcTabCtrl.bottom, (float)rcSelected.bottom);
                if (fSelTop > rcTabCtrl.top) {
                    pRender->DrawLine(UiPointF(rcTabCtrl.right, rcTabCtrl.top),
                                      UiPointF(rcTabCtrl.right, fSelTop),
                                      pBottomLinePen);
                }
                if (fSelBottom < rcTabCtrl.bottom) {
                    pRender->DrawLine(UiPointF(rcTabCtrl.right, fSelBottom),
                                      UiPointF(rcTabCtrl.right, rcTabCtrl.bottom),
                                      pBottomLinePen);
                }
            }
        }
        else {
            //Horizontal tab bar: draw the line at the bottom
            rcTabCtrl.bottom -= (fBottomLineHeight / 2);
            if (!bBreakLine) {
                pRender->DrawLine(UiPointF(rcTabCtrl.left, rcTabCtrl.bottom),
                                  UiPointF(rcTabCtrl.right, rcTabCtrl.bottom),
                                  pBottomLinePen);
            }
            else {
                //Paint in segments by the left/right bounds of the selected tab; do not paint inside the selected tab's region
                if (rcSelected.left > rcTabCtrl.left) {
                    pRender->DrawLine(UiPointF(rcTabCtrl.left, rcTabCtrl.bottom),
                                      UiPointF(std::min(rcTabCtrl.right, (float)rcSelected.left), rcTabCtrl.bottom),
                                      pBottomLinePen);
                }
                if (rcSelected.right < rcTabCtrl.right) {
                    pRender->DrawLine(UiPointF(std::max(rcTabCtrl.left, (float)rcSelected.right), rcTabCtrl.bottom),
                                      UiPointF(rcTabCtrl.right, rcTabCtrl.bottom),
                                      pBottomLinePen);
                }
            }
        }
    }
}

void TabCtrl::SetTabBoxName(const std::string& tabBoxName)
{
    if (m_tabBoxName != tabBoxName) {
        m_tabBoxName = tabBoxName;
    }    
    if (!tabBoxName.empty() && (GetWindow() != nullptr) ) {
        TabBox* pTabBox = nullptr;
        Control* pSubControl = nullptr;
        Box* pRoot = GetWindow()->GetRoot();
        if (pRoot != nullptr) {
            pSubControl = pRoot->FindSubControl(tabBoxName);
        }
        if (pSubControl != nullptr) {
            pTabBox = dynamic_cast<TabBox*>(pSubControl);            
        }
        if (pTabBox != nullptr) {
            SetTabBox(pTabBox);
        }
    }
}

std::string TabCtrl::GetTabBoxName() const
{
    return m_tabBoxName.c_str();
}

void TabCtrl::SetTabBox(TabBox* pTabBox)
{
    if (m_pTabBox == pTabBox) {
        if ((pTabBox != nullptr) && IsInited()) {
            SyncTabBoxSelection();
        }
        return;
    }
    //Unbind the old TabBox first to avoid continuing to receive its selection events
    if (m_pTabBox != nullptr) {
        m_pTabBox->RemoveTabSelectListener(this);
    }
    m_pTabBox = pTabBox;
    if (m_pTabBox != nullptr) {
        //Register a listener to implement reverse synchronization TabBox -> TabCtrl (does not override user-registered selection events)
        m_pTabBox->AddTabSelectListener(this);
        if (IsInited()) {
            //Synchronize the current selection once after binding to avoid mismatch with TabBox selection state before binding
            SyncTabBoxSelection();
        }
    }
}

void TabCtrl::OnBoundTabBoxSelectChanged(size_t nTabBoxIndex)
{
    if (m_bSyncingTabBox) {
        //This change is triggered by TabCtrl -> TabBox synchronization; ignore it directly to avoid an infinite loop
        return;
    }
    TabCtrlItem* pItem = FindTabItemByTabBoxIndex(nTabBoxIndex);
    if (pItem == nullptr) {
        return;
    }
    const size_t nIndex = GetItemIndex(pItem);
    if (nIndex == Box::InvalidIndex) {
        return;
    }
    //SelectItem synchronously dispatches the user's selection event; listeners may destroy this control, so use a weak flag for protection
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    m_bSyncingTabBox = true;
    SelectItem(nIndex, false, true);
    if (weakFlag.expired()) {
        return;
    }
    m_bSyncingTabBox = false;
}

TabCtrlItem* TabCtrl::FindTabItemByTabBoxIndex(size_t nTabBoxIndex) const
{
    if (nTabBoxIndex == Box::InvalidIndex) {
        return nullptr;
    }
    //Prefer the explicitly configured binding index
    const size_t nCount = GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(i));
        if ((pItem != nullptr) && (pItem->GetTabBoxItemIndex() == nTabBoxIndex)) {
            return pItem;
        }
    }
    //When no binding index is configured, fall back to the tab item at the same position
    if (nTabBoxIndex < nCount) {
        return dynamic_cast<TabCtrlItem*>(GetItemAt(nTabBoxIndex));
    }
    return nullptr;
}

void TabCtrl::SyncTabBoxSelection()
{
    if (m_bSyncingTabBox || (m_pTabBox == nullptr)) {
        return;
    }
    std::vector<size_t> selectedIndexs;
    GetSelectedItems(selectedIndexs);
    if (selectedIndexs.empty()) {
        return;
    }
    TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(selectedIndexs[0]));
    if (pItem == nullptr) {
        return;
    }
    size_t nItemIndex = pItem->GetTabBoxItemIndex();
    if (nItemIndex == Box::InvalidIndex) {
        //When no binding index is configured, fall back to the tab index
        nItemIndex = GetItemIndex(pItem);
    }
    TabBox* pTabBox = m_pTabBox.get();
    if ((pTabBox != nullptr) && (nItemIndex != Box::InvalidIndex) && (nItemIndex < pTabBox->GetItemCount())) {
        //TabBox selection changes may synchronously trigger user events, causing this control to be destroyed
        std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
        m_bSyncingTabBox = true;
        pTabBox->SelectItem(nItemIndex);
        if (weakFlag.expired()) {
            return;
        }
        m_bSyncingTabBox = false;
    }
}

TabBox* TabCtrl::GetTabBox() const
{
    return m_pTabBox.get();
}

bool TabCtrl::SetItemIndex(Control* pControl, size_t iIndex)
{
    //Pinned tabs can move only within the pinned block ([0, nFixedCount)); unpinned tabs only within the unpinned block ([nFixedCount, count))
    TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(pControl);
    if (pItem != nullptr) {
        const size_t nFixedCount = GetFixedItemCount();
        const size_t nCount = GetItemCount();
        if (pItem->IsFixed()) {
            if (nFixedCount > 0) {
                if (iIndex >= nFixedCount) {
                    iIndex = nFixedCount - 1;
                }
            }
            else {
                iIndex = 0;
            }
        }
        else {
            if (iIndex < nFixedCount) {
                iIndex = nFixedCount;
            }
            if (iIndex >= nCount) {
                //When moving to the end, the index must not equal the element count (Box::SetItemIndex requires index < element count)
                iIndex = (nCount > 0) ? (nCount - 1) : 0;
            }
        }
    }
    bool bRet = BaseClass::SetItemIndex(pControl, iIndex);
    if (bRet) {
        AdjustItemLineStatus();
    }
    return bRet;
}

bool TabCtrl::AddItem(Control* pControl)
{
    //Pinned tabs are appended to the end of the pinned block; unpinned tabs are appended to the end
    size_t iIndex = GetItemCount();
    TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(pControl);
    if ((pItem != nullptr) && pItem->IsFixed()) {
        iIndex = GetFixedItemCount();
    }
    return AddItemAt(pControl, iIndex);
}

bool TabCtrl::AddItemAt(Control* pControl, size_t iIndex)
{
    //Pinned tabs can only be inserted within the pinned block ([0, nFixedCount]); unpinned tabs only after the pinned block
    TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(pControl);
    if (pItem != nullptr) {
        const size_t nFixedCount = GetFixedItemCount();
        const size_t nCount = GetItemCount();
        if (pItem->IsFixed()) {
            if (iIndex > nFixedCount) {
                iIndex = nFixedCount;
            }
        }
        else {
            if (iIndex < nFixedCount) {
                iIndex = nFixedCount;
            }
            if (iIndex > nCount) {
                iIndex = nCount;
            }
        }
    }
    bool bRet = BaseClass::AddItemAt(pControl, iIndex);
    if (bRet) {
        if (pItem != nullptr) {
            //Adjust the new tab item's width and separator direction for the current layout direction
            if (m_orientation == TabCtrlOrientation::kVertical) {
                if (pItem->GetFixedWidth().IsAuto()) {
                    pItem->SetFixedWidth(UiFixedInt::MakeStretch(), false, false);
                }
            }
            pItem->UpdateLineOrientation(m_orientation == TabCtrlOrientation::kVertical);
        }
        AdjustItemLineStatus();
    }
    return bRet;
}

bool TabCtrl::RemoveItem(Control* pControl)
{
    bool bRet = BaseClass::RemoveItem(pControl);
    if (bRet) {
        AdjustItemLineStatus();
    }
    return bRet;
}

bool TabCtrl::RemoveItemAt(size_t iIndex)
{
    bool bRet = BaseClass::RemoveItemAt(iIndex);
    if (bRet) {
        AdjustItemLineStatus();
    }
    return bRet;
}

void TabCtrl::AdjustItemLineStatus()
{
    TabCtrlItem* pLastItem = nullptr;
    TabCtrlItem* pLastVisibleItem = nullptr;
    const size_t nCount = GetItemCount();
    for (size_t nItem = 0; nItem < nCount; ++nItem) {
        TabCtrlItem* pItem = dynamic_cast<TabCtrlItem*>(GetItemAt(nItem));
        if ((pItem == nullptr) || !pItem->IsVisible()) {
            continue;
        }
        ControlStateType state = pItem->GetState();
        if ((state == kControlStateHovered) || (state == kControlStatePressed) || pItem->IsSelected()) {
            //Active tab: do not show a separator
            pItem->SetItemLineVisible(false);

            if (pLastItem != nullptr) {
                //The tab before the active tab: do not show a separator
                pLastItem->SetItemLineVisible(false);
            }
        }
        else {
            //Tabs in other states: show a separator
            pItem->SetItemLineVisible(true);
        }

        //Record the previous tab
        pLastItem = pItem;
        pLastVisibleItem = pItem;
    }
    if (pLastVisibleItem != nullptr) {
        //Last visible tab: do not show a separator
        pLastVisibleItem->SetItemLineVisible(false);
    }
}

///////////////////////////////////////////////////////////////////
////
TabCtrlItem::TabCtrlItem(Window* pWindow):
    ControlDragableT<ListBoxItemH>(pWindow),
    m_pIcon(nullptr),
    m_pLabel(nullptr),
    m_pCloseBtn(nullptr),
    m_pLine(nullptr),
    m_pBadge(nullptr),
    m_nBadgeCount(0),
    m_nBadgeMaxCount(99),
    m_bBadgeFloat(false),
    m_bBadgeDot(false),
    m_bAutoHideCloseBtn(false),
    m_closeBtnShowMode(TabCtrlCloseButtonShowMode::kAuto),
    m_bClosable(true),
    m_bLineVertical(false),
    m_bLineOrientationValid(false),
    m_bUserDragOrder(true),
    m_bFixed(false),
    m_bLineVisible(true),
    m_fSelectedOutlinePenWidth(0.0f),
    m_bSelectedPathValid(false),
    m_nTabBoxItemIndex(Box::InvalidIndex)
{
    m_rcSelected.cx = -1;
    m_rcSelected.cy = -1;

    m_rcHovered.cx = -1;
    m_rcHovered.cy = -1;

    m_hoveredPadding.top = 0;
    m_hoveredPadding.left = -1;
    m_hoveredPadding.right = 0;
    m_hoveredPadding.bottom = 0;

    //A tab item is a unit; by default it joins the Tab key focus cycle (actual participation also depends on whether it is selected, see GetControlFlags)
    SetTabStop(true);
}

TabCtrlItem::~TabCtrlItem() = default;

void TabCtrlItem::ClearPaintCache()
{
    m_spSelectedBgBrush.reset();
    m_selectedBgBrushColor.clear();
    m_spSelectedOutlinePen.reset();
    m_selectedOutlinePenColor.clear();
    m_fSelectedOutlinePenWidth = 0.0f;
    m_spSelectedPath.reset();
    m_bSelectedPathValid = false;
    m_hoveredColorKey.clear();
    m_hoveredColorValue = UiColor();
}

void TabCtrlItem::OnThemeChanged(bool bRedraw)
{
    //After a theme change, color string parsing results, brushes and pens must be regenerated
    ClearPaintCache();
    BaseClass::OnThemeChanged(bRedraw);
}

std::string TabCtrlItem::GetType() const { return DUI_CTR_TAB_CTRL_ITEM; }

uint32_t TabCtrlItem::GetControlFlags() const
{
    //All tab items act as one unit occupying a single Tab stop: only the currently selected tab item participates in Tab focus switching,
    //so pressing Tab to enter the tab bar puts focus on the selected tab rather than always on the first tab
    return (IsSelected() && IsEnabled() && IsKeyboardEnabled() && IsAllowTabStop()) ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
}

void TabCtrlItem::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "tab_box_item_index") {
        SetTabBoxItemIndex((size_t)StringUtil::StringToInt32(strValue));
    }
    else if (strName == "title") {
        SetTitle(strValue);
    }
    else if (strName == "title_id") {
        SetTitleId(strValue);
    }
    else if (strName == "icon") {
        SetIcon(strValue);
    }
    else if (strName == "icon_class") {
        SetIconClass(strValue);
    }
    else if (strName == "title_class") {
        SetTitleClass(strValue);
    }
    else if (strName == "title_color") {
        SetTitleColor(strValue);
    }
    else if (strName == "hovered_title_color") {
        SetHoveredTitleColor(strValue);
    }
    else if (strName == "selected_title_color") {
        SetSelectedTitleColor(strValue);
    }
    else if (strName == "selected_hovered_title_color") {
        SetSelectedHoveredTitleColor(strValue);
    }
    else if (strName == "disabled_title_color") {
        SetDisabledTitleColor(strValue);
    }
    else if (strName == "selected_title_font") {
        SetSelectedTitleFont(strValue);
    }
    else if (strName == "close_button_class") {
        SetCloseButtonClass(strValue);
    }
    else if (strName == "line_class") {
        SetLineClass(strValue);
    }
    else if (strName == "selected_round_corner") {
        UiSize sz;
        AttributeUtil::ParseSizeValue(strValue.c_str(), sz);
        SetSelectedRoundCorner(sz, true);
    }
    else if ((strName == "hovered_round_corner") || (strName == "hot_round_corner")) {
        UiSize sz;
        AttributeUtil::ParseSizeValue(strValue.c_str(), sz);
        SetHoveredRoundCorner(sz, true);
    }
    else if ((strName == "hovered_padding") || (strName == "hot_padding")) {
        UiPadding rcPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcPadding);
        SetHoveredPadding(rcPadding, true);
    }
    else if (strName == "auto_hide_close_button") {
        SetAutoHideCloseButton(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "close_button_show_mode") {
        //Close button display policy: auto (use the automatic hiding logic) / hover (show only on hover) / always (always show)
        TabCtrlCloseButtonShowMode mode = TabCtrlCloseButtonShowMode::kAuto;
        if (strValue == "hover") {
            mode = TabCtrlCloseButtonShowMode::kHover;
        }
        else if (strValue == "always") {
            mode = TabCtrlCloseButtonShowMode::kAlways;
        }
        SetCloseButtonShowMode(mode);
    }
    else if (strName == "closable") {
        //Whether the tab is closable; closable by default
        SetClosable(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "badge_count") {
        SetBadgeCount(StringUtil::StringToInt64(strValue));
    }
    else if (strName == "badge_max_count") {
        SetBadgeMaxCount(StringUtil::StringToInt64(strValue));
    }
    else if (strName == "badge_dot") {
        SetBadgeDot(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "badge_class") {
        SetBadgeClass(strValue);
    }
    else if (strName == "badge_float") {
        //Whether the badge floats to the top-right corner (does not take up title layout width)
        SetBadgeFloat(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "drag_order") {
        //Record the user-configured drag reorder toggle: temporarily disabled while the tab is pinned, restored to this value when unpinned
        m_bUserDragOrder = StringUtil::IsValueTrue(strValue);
        SetEnableDragOrder(m_bUserDragOrder && !m_bFixed);
    }
    else if (strName == "fixed") {
        //Whether this is a pinned tab (pinned tabs cannot be dragged or used as drop targets, and show no close button)
        SetFixed(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void TabCtrlItem::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    SetIconClass(GetIconClass());
    SetTitleClass(GetTitleClass());
    SetLineClass(GetLineClass());
    SetCloseButtonClass(GetCloseButtonClass());
    SetBadgeClass(GetBadgeClass());
    CheckIconVisible();
    UpdateCloseButtonVisible();
    AdjustItemLineStatus();
    //Initialize separator layout according to the tab bar direction
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        UpdateLineOrientation(pTabCtrl->GetTabCtrlOrientation() == TabCtrlOrientation::kVertical);
    }
}

void TabCtrlItem::HandleEvent(const EventArgs& msg)
{
    if ((msg.GetSender() == this) && (msg.eventType == kEventKeyDown) && IsEnabled() && IsKeyboardEnabled()) {
        if (msg.vkCode == kVK_RETURN) {
            //Enter key activates the tab item: switches to the current tab (same behavior as clicking the tab item with the mouse)
            if (!IsSelected() && IsActivatable()) {
                Selected(true, true, 0);
            }
            return;
        }
    }
    BaseClass::HandleEvent(msg);
    if ((msg.GetSender() == this) && (msg.eventType == kEventStateChanged)) {
        //Handle separator state (unchanged items are skipped internally, so they are not set repeatedly)
        AdjustItemLineStatus();
        //Update the title text color
        UpdateTitleTextColor();
    }
}

void TabCtrlItem::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    CheckIconVisible();
    UpdateCloseButtonVisible();
    AdjustItemLineStatus();
}

std::string TabCtrlItem::GetToolTipText() const
{
    std::string tooltip = BaseClass::GetToolTipText();
    if (tooltip.empty()) {
        if (m_pLabel != nullptr) {
            tooltip = m_pLabel->GetToolTipText();
        }
    }
    return tooltip;
}

void TabCtrlItem::SetIconClass(const std::string& iconClass)
{
    bool bChanged = m_iconClass != iconClass;
    if (bChanged) {
        m_iconClass = iconClass;
    }    
    if (!IsInited()) {
        return;
    }
    if (!iconClass.empty()) {
        if (m_pIcon == nullptr) {
            auto pIcon = std::make_unique<IconControl>(GetWindow());
            pIcon->SetClass(iconClass);
            IconControl* pIconRaw = pIcon.get();
            if (!AddOwnedItem(std::move(pIcon))) {
                return;
            }
            m_pIcon = pIconRaw;
            if (!m_iconImageString.empty()) {
                m_pIcon->SetBkImage(m_iconImageString.c_str());
            }
            AdjustSubItemIndex();
        }
        else if(bChanged) {
            m_pIcon->SetClass(iconClass);
        }
    }
    else {
        if (m_pIcon != nullptr) {
            //Keep the icon resource string; it can be restored after recreating the icon control
            if (m_iconImageString.empty()) {
                m_iconImageString = m_pIcon->GetBkImage();
            }
            RemoveItem(m_pIcon.get());
            m_pIcon = nullptr;
        }
    }
}

std::string TabCtrlItem::GetIconClass() const
{
    return m_iconClass.c_str();
}

void TabCtrlItem::SetTitleClass(const std::string& titleClass)
{
    bool bChanged = m_titleClass != titleClass;
    if (bChanged) {
        m_titleClass = titleClass;
    }    
    if (!IsInited()) {
        return;
    }
    if (!titleClass.empty()) {
        bool bCreatedOrChanged = false;
        if (m_pLabel == nullptr) {
            auto pLabel = std::make_unique<Label>(GetWindow());
            pLabel->SetClass(titleClass);
            Label* pLabelRaw = pLabel.get();
            if (!AddOwnedItem(std::move(pLabel))) {
                return;
            }
            m_pLabel = pLabelRaw;
            if (!m_title.empty()) {
                m_pLabel->SetText(m_title.c_str());
                m_title.clear();
            }
            if (!m_titleId.empty()) {
                m_pLabel->SetTextId(m_titleId.c_str());
                m_titleId.clear();
            }
            AdjustSubItemIndex();
            bCreatedOrChanged = true;
        }
        else if (bChanged) {
            m_pLabel->SetClass(titleClass);
            bCreatedOrChanged = true;
        }
        if (bCreatedOrChanged) {
            //Record the original text color and font (used to restore when no state style is configured), and apply the configured state style
            m_defaultTitleColor = m_pLabel->GetStateTextColor(kControlStateNormal).c_str();
            m_defaultTitleFontId = m_pLabel->GetFontId();
            UpdateTitleTextColor();
            UpdateTitleFont();
        }
    }
    else {
        if (m_pLabel != nullptr) {
            //Keep the text content and multilingual ID; they can be restored after recreating the text control
            if (m_title.empty()) {
                m_title = m_pLabel->GetText();
            }
            if (m_titleId.empty()) {
                m_titleId = m_pLabel->GetTextId();
            }
            RemoveItem(m_pLabel.get());
            m_pLabel = nullptr;
        }
        m_defaultTitleColor.clear();
        m_defaultTitleFontId.clear();
    }
}

std::string TabCtrlItem::GetTitleClass() const
{
    return m_titleClass.c_str();
}

void TabCtrlItem::SetTitleColor(const std::string& titleColor)
{
    if (m_titleColor != titleColor) {
        m_titleColor = titleColor;
        if (IsInited()) {
            UpdateTitleTextColor();
        }
    }
}

std::string TabCtrlItem::GetTitleColor() const
{
    return m_titleColor.c_str();
}

void TabCtrlItem::SetHoveredTitleColor(const std::string& hoveredTitleColor)
{
    if (m_hoveredTitleColor != hoveredTitleColor) {
        m_hoveredTitleColor = hoveredTitleColor;
        if (IsInited()) {
            UpdateTitleTextColor();
        }
    }
}

std::string TabCtrlItem::GetHoveredTitleColor() const
{
    return m_hoveredTitleColor.c_str();
}

void TabCtrlItem::SetSelectedTitleColor(const std::string& selectedTitleColor)
{
    if (m_selectedTitleColor != selectedTitleColor) {
        m_selectedTitleColor = selectedTitleColor;
        if (IsInited()) {
            UpdateTitleTextColor();
        }
    }
}

std::string TabCtrlItem::GetSelectedTitleColor() const
{
    return m_selectedTitleColor.c_str();
}

void TabCtrlItem::SetSelectedHoveredTitleColor(const std::string& selectedHoveredTitleColor)
{
    if (m_selectedHoveredTitleColor != selectedHoveredTitleColor) {
        m_selectedHoveredTitleColor = selectedHoveredTitleColor;
        if (IsInited()) {
            UpdateTitleTextColor();
        }
    }
}

std::string TabCtrlItem::GetSelectedHoveredTitleColor() const
{
    return m_selectedHoveredTitleColor.c_str();
}

void TabCtrlItem::SetDisabledTitleColor(const std::string& disabledTitleColor)
{
    if (m_disabledTitleColor != disabledTitleColor) {
        m_disabledTitleColor = disabledTitleColor;
        if (IsInited()) {
            UpdateTitleTextColor();
        }
    }
}

std::string TabCtrlItem::GetDisabledTitleColor() const
{
    return m_disabledTitleColor.c_str();
}

void TabCtrlItem::SetSelectedTitleFont(const std::string& selectedTitleFont)
{
    if (m_selectedTitleFont != selectedTitleFont) {
        m_selectedTitleFont = selectedTitleFont;
        if (IsInited()) {
            UpdateTitleFont();
        }
    }
}

std::string TabCtrlItem::GetSelectedTitleFont() const
{
    return m_selectedTitleFont.c_str();
}

void TabCtrlItem::UpdateTitleTextColor()
{
    if (m_pLabel == nullptr) {
        return;
    }
    if (m_titleColor.empty() && m_hoveredTitleColor.empty() && m_selectedTitleColor.empty() &&
        m_selectedHoveredTitleColor.empty() && m_disabledTitleColor.empty()) {
        //No title state color configured: do not interfere, keep the original color
        return;
    }
    std::string titleColor;
    if (!IsEnabled() && !m_disabledTitleColor.empty()) {
        //Use the specially configured color first in the disabled state
        titleColor = m_disabledTitleColor.c_str();
    }
    if (titleColor.empty() && IsSelected()) {
        //When selected and hovered, allow a separate feedback color (visible feedback in indicator style)
        const bool bHovered = (GetState() == kControlStateHovered) || (GetState() == kControlStatePressed);
        if (bHovered && !m_selectedHoveredTitleColor.empty()) {
            titleColor = m_selectedHoveredTitleColor.c_str();
        }
        else {
            titleColor = m_selectedTitleColor.c_str();
        }
    }
    if (titleColor.empty() &&
        ((GetState() == kControlStateHovered) || (GetState() == kControlStatePressed))) {
        titleColor = m_hoveredTitleColor.c_str();
    }
    if (titleColor.empty()) {
        titleColor = m_titleColor.c_str();
    }
    if (titleColor.empty()) {
        titleColor = m_defaultTitleColor.c_str();
    }
    if (titleColor.empty()) {
        return;
    }
    //The title control's state is always Normal; write the color that should currently be shown into the Normal state
    m_pLabel->SetStateTextColor(kControlStateNormal, titleColor);
}

void TabCtrlItem::UpdateTitleFont()
{
    if (m_pLabel == nullptr) {
        return;
    }
    if (IsSelected() && !m_selectedTitleFont.empty()) {
        //Use the configured font in the selected state (e.g. a bold font)
        m_pLabel->SetFontId(m_selectedTitleFont.c_str());
    }
    else if (!m_defaultTitleFontId.empty()) {
        //Restore the tab title's original font
        m_pLabel->SetFontId(m_defaultTitleFontId.c_str());
    }
}

void TabCtrlItem::SetCloseButtonClass(const std::string& closeButtonClass)
{
    bool bChanged = m_closeBtnClass != closeButtonClass;
    if (bChanged) {
        m_closeBtnClass = closeButtonClass;
    }
    if (!IsInited()) {
        return;
    }
    if (!closeButtonClass.empty()) {
        if (m_pCloseBtn == nullptr) {
            auto pCloseBtn = std::make_unique<Button>(GetWindow());
            pCloseBtn->SetClass(closeButtonClass);
            //The close button is an auxiliary button of the tab; it does not participate in Tab focus switching and does not take focus
            pCloseBtn->SetNoFocus();
            //Clicking the close button: only send the close request event; do not delete the tab (deletion is done by the business layer)
            pCloseBtn->AttachClick([this](const EventArgs&) -> bool {
                if (m_bClosable && !IsFixed()) {
                    TabCtrl* pTabCtrl = GetTabCtrl();
                    if (pTabCtrl != nullptr) {
                        pTabCtrl->NotifyTabCloseRequest(this);
                    }
                }
                return true;
            });
            Button* pCloseBtnRaw = pCloseBtn.get();
            if (!AddOwnedItem(std::move(pCloseBtn))) {
                return;
            }
            m_pCloseBtn = pCloseBtnRaw;
            AdjustSubItemIndex();
        }
        else if (bChanged) {
            m_pCloseBtn->SetClass(closeButtonClass);
        }
    }
    else {
        if (m_pCloseBtn != nullptr) {
            RemoveItem(m_pCloseBtn.get());
            m_pCloseBtn = nullptr;
        }
    }
}

std::string TabCtrlItem::GetCloseButtonClass() const
{
    return m_closeBtnClass.c_str();
}

void TabCtrlItem::SetLineClass(const std::string& lineClass)
{
    bool bChanged = m_lineClass != lineClass;
    if (bChanged) {
        m_lineClass = lineClass;
    }
    if (!IsInited()) {
        return;
    }
    if (!lineClass.empty()) {
        if (m_pLine == nullptr) {
            auto pLine = std::make_unique<Control>(GetWindow());
            pLine->SetClass(lineClass);
            //Apply the cached visibility state to avoid separator flicker after rebuilding
            pLine->SetAlpha(m_bLineVisible ? 255 : 0);
            Control* pLineRaw = pLine.get();
            if (!AddOwnedItem(std::move(pLine))) {
                return;
            }
            m_pLine = pLineRaw;
            AdjustSubItemIndex();
        }
        else if (bChanged) {
            m_pLine->SetClass(lineClass);
            //SetClass resets control properties; re-apply the cached visibility state here
            m_pLine->SetAlpha(m_bLineVisible ? 255 : 0);
        }
    }
    else {
        if (m_pLine != nullptr) {
            RemoveItem(m_pLine.get());
            m_pLine = nullptr;
        }
        //The separator control has been removed; visibility state restored to default
        m_bLineVisible = true;
    }
}

std::string TabCtrlItem::GetLineClass() const
{
    return m_lineClass.c_str();
}

void TabCtrlItem::SetBadgeClass(const std::string& badgeClass)
{
    bool bChanged = m_badgeClass != badgeClass;
    if (bChanged) {
        m_badgeClass = badgeClass;
    }
    if (!IsInited()) {
        return;
    }
    if (!badgeClass.empty()) {
        if (m_pBadge == nullptr) {
            auto pBadge = std::make_unique<Badge>(GetWindow());
            pBadge->SetClass(badgeClass);
            Badge* pBadgeRaw = pBadge.get();
            if (!AddOwnedItem(std::move(pBadge))) {
                return;
            }
            m_pBadge = pBadgeRaw;
            //Apply the saved badge data
            m_pBadge->SetMaxCount(m_nBadgeMaxCount);
            m_pBadge->SetDotMode(m_bBadgeDot);
            m_pBadge->SetCount(m_nBadgeCount);
            AdjustSubItemIndex();
        }
        else if (bChanged) {
            m_pBadge->SetClass(badgeClass);
        }
        UpdateBadgeLayoutMode();
    }
    else {
        if (m_pBadge != nullptr) {
            RemoveItem(m_pBadge.get());
            m_pBadge = nullptr;
        }
    }
}

std::string TabCtrlItem::GetBadgeClass() const
{
    return m_badgeClass.c_str();
}

void TabCtrlItem::SetBadgeFloat(bool bFloat)
{
    if (m_bBadgeFloat == bFloat) {
        return;
    }
    m_bBadgeFloat = bFloat;
    if (IsInited()) {
        UpdateBadgeLayoutMode();
    }
}

bool TabCtrlItem::IsBadgeFloat() const
{
    return m_bBadgeFloat;
}

void TabCtrlItem::UpdateBadgeLayoutMode()
{
    if (m_pBadge == nullptr) {
        return;
    }
    if (m_bBadgeFloat) {
        //Top-right floating mode: the badge leaves the title's flow layout and is not squeezed by long titles
        m_pBadge->SetAttribute("float", "true");
        m_pBadge->SetAttribute("halign", "right");
        m_pBadge->SetAttribute("valign", "top");
        m_pBadge->SetAttribute("margin", "0,2,6,0");
    }
    else {
        //float/halign are not cleared automatically by Class; restore to flow layout explicitly
        m_pBadge->SetAttribute("float", "false");
        m_pBadge->SetAttribute("halign", "left");
        //Restore the layout properties from the badge Class (including valign/margin, etc.)
        if (!m_badgeClass.empty()) {
            m_pBadge->SetClass(m_badgeClass.c_str());
        }
    }
    AdjustSubItemIndex();
}

void TabCtrlItem::SetBadgeCount(int64_t nCount)
{
    m_nBadgeCount = nCount;
    if (m_pBadge != nullptr) {
        m_pBadge->SetCount(nCount);
    }
}

int64_t TabCtrlItem::GetBadgeCount() const
{
    return (m_pBadge != nullptr) ? m_pBadge->GetCount() : m_nBadgeCount;
}

void TabCtrlItem::SetBadgeMaxCount(int64_t nMaxCount)
{
    m_nBadgeMaxCount = nMaxCount;
    if (m_pBadge != nullptr) {
        m_pBadge->SetMaxCount(nMaxCount);
    }
}

int64_t TabCtrlItem::GetBadgeMaxCount() const
{
    return (m_pBadge != nullptr) ? m_pBadge->GetMaxCount() : m_nBadgeMaxCount;
}

void TabCtrlItem::SetBadgeDot(bool bDot)
{
    m_bBadgeDot = bDot;
    if (m_pBadge != nullptr) {
        m_pBadge->SetDotMode(bDot);
    }
}

bool TabCtrlItem::IsBadgeDot() const
{
    return (m_pBadge != nullptr) ? m_pBadge->IsDotMode() : m_bBadgeDot;
}

void TabCtrlItem::AdjustSubItemIndex()
{
    std::vector<Control*> subItems;
    if (m_pIcon != nullptr) {
        subItems.push_back(m_pIcon.get());
    }
    if (m_pLabel != nullptr) {
        subItems.push_back(m_pLabel.get());
    }
    if ((m_pBadge != nullptr) && !m_pBadge->IsFloat()) {
        subItems.push_back(m_pBadge.get());
    }
    if ((m_pCloseBtn != nullptr) && !m_pCloseBtn->IsFloat()) {
        subItems.push_back(m_pCloseBtn.get());
    }
    if (m_pLine != nullptr) {
        subItems.push_back(m_pLine.get());
    }
    if ((m_pBadge != nullptr) && m_pBadge->IsFloat()) {
        subItems.push_back(m_pBadge.get());
    }
    if ((m_pCloseBtn != nullptr) && m_pCloseBtn->IsFloat()) {
        subItems.push_back(m_pCloseBtn.get());
    }
    //Batch reordering: directly generate the child control list in target order, triggering layout only once
    if (subItems.size() > m_items.size()) {
        return;
    }
    for (Control* pControl : subItems) {
        if (std::find(m_items.begin(), m_items.end(), pControl) == m_items.end()) {
            //A control does not belong to the current container; abort the adjustment
            return;
        }
    }
    std::vector<Control*> newItems;
    newItems.reserve(m_items.size());
    newItems.insert(newItems.end(), subItems.begin(), subItems.end());
    for (Control* pControl : m_items) {
        if (std::find(subItems.begin(), subItems.end(), pControl) == subItems.end()) {
            newItems.push_back(pControl);
        }
    }
    if (newItems.size() != m_items.size()) {
        return;
    }
    if (newItems == m_items) {
        return;
    }
    m_items.swap(newItems);
    Arrange();
}

void TabCtrlItem::AdjustItemLineStatus()
{
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        pTabCtrl->AdjustItemLineStatus();
    }
}

bool TabCtrlItem::IsItemLineVisible() const
{
    return (m_pLine != nullptr) && m_bLineVisible && m_pLine->IsVisible() && (m_pLine->GetAlpha() != 0);
}

void TabCtrlItem::SetItemLineVisible(bool bVisible)
{
    if (m_pLine == nullptr) {
        m_bLineVisible = bVisible;
        return;
    }
    if (m_bLineVisible == bVisible) {
        //State unchanged; avoid setting Alpha repeatedly
        return;
    }
    m_bLineVisible = bVisible;
    //Control show/hide via the control's Alpha without modifying the background color, so theme color variables are not resolved to fixed colors
    m_pLine->SetAlpha(bVisible ? 255 : 0);
}

TabCtrl* TabCtrlItem::GetTabCtrl() const
{
    TabCtrl* pTabCtrl = dynamic_cast<TabCtrl*>(GetParent());
    return pTabCtrl;
}

void TabCtrlItem::SetSelectedRoundCorner(UiSize szCorner, bool bNeedDpiScale)
{
    ASSERT((szCorner.cx >= 0) && (szCorner.cy >= 0));
    szCorner.Validate();
    if (bNeedDpiScale) {
        Dpi().ScaleSize(szCorner);
    }
    m_rcSelected.cx = szCorner.cx;
    m_rcSelected.cy = szCorner.cy;
}

UiSize TabCtrlItem::GetSelectedRoundCorner() const
{
    UiSize szCorner;
    szCorner.cx = m_rcSelected.cx;
    szCorner.cy = m_rcSelected.cy;
    if (szCorner.cx < 0) {
        szCorner.cx = Dpi().GetScaleInt(12);
    }
    if (szCorner.cy < 0) {
        szCorner.cy = Dpi().GetScaleInt(12);
    }
    return szCorner;
}

void TabCtrlItem::SetHoveredRoundCorner(UiSize szCorner, bool bNeedDpiScale)
{
    ASSERT((szCorner.cx >= 0) && (szCorner.cy >= 0));
    szCorner.Validate();
    if (bNeedDpiScale) {
        Dpi().ScaleSize(szCorner);
    }
    m_rcHovered.cx = szCorner.cx;
    m_rcHovered.cy = szCorner.cy;
}

UiSize TabCtrlItem::GetHoveredRoundCorner() const
{
    UiSize szCorner;
    szCorner.cx = m_rcHovered.cx;
    szCorner.cy = m_rcHovered.cy;
    if (szCorner.cx < 0) {
        szCorner.cx = Dpi().GetScaleInt(5);
    }
    if (szCorner.cy < 0) {
        szCorner.cy = Dpi().GetScaleInt(5);
    }
    return szCorner;
}

void TabCtrlItem::SetHoveredPadding(UiPadding rcPadding, bool bNeedDpiScale)
{
    ASSERT((rcPadding.left >= 0) && (rcPadding.top >= 0) && (rcPadding.right >= 0) && (rcPadding.bottom >= 0));
    rcPadding.Validate();
    if (bNeedDpiScale) {
        Dpi().ScalePadding(rcPadding);
    }
    m_hoveredPadding.left = rcPadding.left;
    m_hoveredPadding.top = rcPadding.top;
    m_hoveredPadding.right = rcPadding.right;
    m_hoveredPadding.bottom = rcPadding.bottom;
}

UiPadding TabCtrlItem::GetHoveredPadding() const
{
    UiPadding rcPadding;
    rcPadding.left = m_hoveredPadding.left;
    rcPadding.top = m_hoveredPadding.top;
    rcPadding.right = m_hoveredPadding.right;
    rcPadding.bottom = m_hoveredPadding.bottom;
    if (rcPadding.left < 0) {
        rcPadding.top = 0;
        rcPadding.left = Dpi().GetScaleInt(3);
        rcPadding.right = rcPadding.left;
        rcPadding.bottom = rcPadding.left;
    }
    return rcPadding;
}

void TabCtrlItem::SetAutoHideCloseButton(bool bAutoHideCloseBtn)
{
    if (m_bAutoHideCloseBtn != bAutoHideCloseBtn) {
        m_bAutoHideCloseBtn = bAutoHideCloseBtn;
        UpdateCloseButtonVisible();
    }
}

bool TabCtrlItem::IsAutoHideCloseButton() const
{
    return m_bAutoHideCloseBtn;
}

void TabCtrlItem::SetCloseButtonShowMode(TabCtrlCloseButtonShowMode mode)
{
    if (m_closeBtnShowMode != mode) {
        m_closeBtnShowMode = mode;
        UpdateCloseButtonVisible();
    }
}

TabCtrlCloseButtonShowMode TabCtrlItem::GetCloseButtonShowMode() const
{
    return m_closeBtnShowMode;
}

bool TabCtrlItem::MouseEnter(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseEnter(msg);
    UpdateCloseButtonVisible();
    return bRet;
}

bool TabCtrlItem::MouseLeave(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseLeave(msg);
    UiPoint pt = msg.ptMouse;
    pt.Offset(GetScrollOffsetInScrollBox());
    if (IsFixed()) {
        if (m_pCloseBtn != nullptr) {
            m_pCloseBtn->SetVisible(false);
        }
    }
    else if (!GetRect().ContainsPt(pt)) {
        //Refresh the close button according to the current display policy (including fade in/out)
        UpdateCloseButtonVisible();
    }
    return bRet;
}

void TabCtrlItem::OnPrivateSetSelected()
{
    BaseClass::OnPrivateSetSelected();
    UpdateCloseButtonVisible();
    //Handle separator state
    AdjustItemLineStatus();
    //Update the title text color and font
    UpdateTitleTextColor();
    UpdateTitleFont();
}

bool TabCtrlItem::OnSetFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnSetFocus(msg);
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        //When focus enters the tab item, the parent control needs to repaint the focus rectangle
        pTabCtrl->Invalidate();
    }
    return bRet;
}

bool TabCtrlItem::OnKillFocus(const EventArgs& msg)
{
    bool bRet = BaseClass::OnKillFocus(msg);
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        //When focus leaves the tab item, the parent control needs to repaint the focus rectangle
        pTabCtrl->Invalidate();
    }
    return bRet;
}

bool TabCtrlItem::ButtonDown(const EventArgs& msg)
{
    TabCtrl* pTabCtrl = GetTabCtrl();
    if ((pTabCtrl != nullptr) && (msg.eventType == kEventMouseButtonDown)) {
        //The tab item covers the entire tab bar area; forward clicks on overflow arrows / new tab button to TabCtrl here
        if (pTabCtrl->HandleTabStripClick(msg.ptMouse)) {
            return true;
        }
    }
    bool bRet = BaseClass::ButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return false;
    }
    if (!IsSelected() && IsActivatable()) {
        //Select on left mouse button press
        uint64_t vkFlag = kVkLButton;
        if (this->IsKeyDown(msg, ModifierKey::kControl)) {
            vkFlag |= kVkControl;
        }
        if (this->IsKeyDown(msg, ModifierKey::kShift)) {
            vkFlag |= kVkShift;
        }
        Selected(true, true, vkFlag);
    }
    if ((pTabCtrl != nullptr) && pTabCtrl->IsEnabled()) {
        //After clicking a tab, give focus to the tab bar to show the keyboard focus rectangle
        pTabCtrl->SetFocus();
    }
    return bRet;
}

bool TabCtrlItem::MButtonDown(const EventArgs& msg)
{
    bool bRet = BaseClass::MButtonDown(msg);
    if (msg.IsSenderExpired()) {
        return bRet;
    }
    TabCtrl* pTabCtrl = GetTabCtrl();
    if ((pTabCtrl != nullptr) && pTabCtrl->IsEnableMiddleClickClose() &&
        m_bClosable && !IsFixed()) {
        //Middle mouse button: send the close request event; do not delete the tab (deletion is done by the business layer)
        pTabCtrl->NotifyTabCloseRequest(this);
        return true;
    }
    return bRet;
}

bool TabCtrlItem::MouseWheel(const EventArgs& msg)
{
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        //The tab item covers the entire tab bar area; wheel messages must be forwarded to TabCtrl
        EventArgs newMsg = msg;
        pTabCtrl->SendEvent(kEventMouseWheel, newMsg);
        return true;
    }
    return BaseClass::MouseWheel(msg);
}

void TabCtrlItem::PaintStateColors(IRender* pRender)
{
    //Paint the shape of the tab page (expressed through color)
    if (IsSelected()) {
        TabCtrl* pTabCtrl = GetTabCtrl();
        if ((pTabCtrl == nullptr) || pTabCtrl->IsSelectedTabItemShowBg()) {
            PaintTabItemSelected(pRender);
        }
        //When still hovered while selected, overlay hover feedback to avoid "selected + hover" showing no change at all
        if (IsEnabled() &&
            ((GetState() == ControlStateType::kControlStateHovered) ||
             (GetState() == ControlStateType::kControlStatePressed) ||
             IsAnimationPlayerPlaying(AnimationType::kAnimationHovered))) {
            PaintTabItemHovered(pRender);
        }
    }
    else if ((GetState() == ControlStateType::kControlStateHovered)    ||
             (GetState() == ControlStateType::kControlStatePressed) ||
             IsAnimationPlayerPlaying(AnimationType::kAnimationHovered)) {
        //Mouse hover state
        PaintTabItemHovered(pRender);
    }
    else {
        BaseClass::PaintStateColors(pRender);
    }
}

void TabCtrlItem::PaintTabItemSelected(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }

    UiSize roundSize = GetSelectedRoundCorner();
    if (rc.Width() < roundSize.cx * 2) {
        roundSize.cx = rc.Width() / 3;
    }
    if (rc.Height() < roundSize.cy * 2) {
        roundSize.cy = rc.Height() / 3;
    }

    std::string color = GetSelectStateColor(ControlStateType::kControlStateNormal);
    if (color.empty()) {
        return;
    }

    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory != nullptr) {
        //Brush cache for the selected background: rebuild only when the color changes
        if ((m_spSelectedBgBrush == nullptr) || (m_selectedBgBrushColor != color)) {
            m_selectedBgBrushColor = color;
            m_spSelectedBgBrush.reset(pRenderFactory->CreateBrush(GetUiColor(color)));
        }
        if (m_spSelectedBgBrush != nullptr) {
            //Outline parameters
            float fOutlineWidth = 0.0f;
            UiColor outlineColor;
            std::string strOutlineColor;
            TabCtrl* pTabCtrl = GetTabCtrl();
            if (pTabCtrl != nullptr) {
                fOutlineWidth = pTabCtrl->GetSelectedTabItemOutlineWidth();
                strOutlineColor = pTabCtrl->GetSelectedTabItemOutlineColor();

                fOutlineWidth = pTabCtrl->Dpi().GetScaleFloat(fOutlineWidth);
                if (!strOutlineColor.empty()) {
                    outlineColor = GetUiColor(strOutlineColor);
                }
            }
            //Pen cache for the outline: rebuild only when color or width changes
            IPen* pOutlinePen = nullptr;
            if ((fOutlineWidth > 0.01f) && !outlineColor.IsEmpty()) {
                if ((m_spSelectedOutlinePen == nullptr) ||
                    (m_fSelectedOutlinePenWidth != fOutlineWidth) ||
                    (m_selectedOutlinePenColor != strOutlineColor)) {
                    m_fSelectedOutlinePenWidth = fOutlineWidth;
                    m_selectedOutlinePenColor = strOutlineColor;
                    m_spSelectedOutlinePen.reset(pRenderFactory->CreatePen(outlineColor, fOutlineWidth));
                }
                pOutlinePen = m_spSelectedOutlinePen.get();
            }
            bool bVertical = (pTabCtrl != nullptr) &&
                             (pTabCtrl->GetTabCtrlOrientation() == TabCtrlOrientation::kVertical);
            if (pOutlinePen != nullptr) {
                //Leave space for the outline
                if (bVertical) {
                    rc.right -= (int32_t)std::round(fOutlineWidth / 2);
                }
                else {
                    rc.top += (int32_t)std::round(fOutlineWidth / 2);
                }
            }
            //Background path cache for the selected tab: rebuild only when the rectangle or corner radius changes
            if ((m_spSelectedPath == nullptr) ||
                !m_bSelectedPathValid ||
                !m_rcSelectedPath.Equals(rc) ||
                (m_szSelectedPathRound.cx != roundSize.cx) ||
                (m_szSelectedPathRound.cy != roundSize.cy)) {
                if (m_spSelectedPath == nullptr) {
                    m_spSelectedPath.reset(pRenderFactory->CreatePath());
                }
                if (m_spSelectedPath != nullptr) {
                    m_spSelectedPath->Reset();
                    AddTabItemPath(m_spSelectedPath.get(), rc, roundSize);
                    m_rcSelectedPath = rc;
                    m_szSelectedPathRound = roundSize;
                    m_bSelectedPathValid = true;
                }
            }
            if (m_spSelectedPath == nullptr) {
                return;
            }
            IPath* pPath = m_spSelectedPath.get();
            if (pOutlinePen != nullptr) {
                //Paint the outline of the selected tab
                pRender->DrawPath(pPath, pOutlinePen);
                UiRect rcSelectItem = rc;
                if (pTabCtrl != nullptr) {
                    UiRect rcTabCtrl = pTabCtrl->GetRect();
                    if (bVertical) {
                        //Vertical tab bar: draw a vertical line on the right side (facing the content area), connecting the top and bottom bounds of the selected tab
                        rcSelectItem.top = std::max(rcSelectItem.top, rcTabCtrl.top);
                        rcSelectItem.bottom = std::min(rcSelectItem.bottom, rcTabCtrl.bottom);
                        pRender->DrawLine(UiPointF(rcSelectItem.right, rcSelectItem.top),
                                          UiPointF(rcSelectItem.right, rcSelectItem.bottom),
                                          pOutlinePen);
                    }
                    else {
                        float fRoundWidth = 0;
                        float fRoundHeight = 0;
                        pTabCtrl->GetBorderRound(fRoundWidth, fRoundHeight);
                        rcTabCtrl.left += (int32_t)fRoundWidth;
                        rcTabCtrl.right -= (int32_t)fRoundWidth;

                        rcSelectItem.left = std::max(rcSelectItem.left, rcTabCtrl.left);
                        rcSelectItem.right = std::min(rcSelectItem.right, rcTabCtrl.right);
                        pRender->DrawLine(UiPointF(rcSelectItem.left, rcSelectItem.bottom),
                                          UiPointF(rcSelectItem.right, rcSelectItem.bottom),
                                          pOutlinePen);
                    }
                }
                else {
                    //When not associated with a TabCtrl (should not happen), treat as horizontal
                    pRender->DrawLine(UiPointF(rcSelectItem.left, rcSelectItem.bottom),
                                      UiPointF(rcSelectItem.right, rcSelectItem.bottom),
                                      pOutlinePen);
                }
            }
            //Paint the selected tab style (from the path)
            pRender->FillPath(pPath, m_spSelectedBgBrush.get());
        }
    }
}

/*************************************************************************
 * Function:
 * Draw a closed path for a Tab item with [rounded top corners, rounded bottom corners, straight sides]
 * Used to paint the tab background shape of TabCtrl
 *
 * Parameters:
 * @path    : Output path object (created by the caller)
 * @rect    : Overall drawing region of the Tab item
 * @roundSize: Corner radius (cx = corner width, cy = corner height)
 *************************************************************************/
void TabCtrlItem::AddTabItemPath(IPath* path, const UiRect& rect, UiSize roundSize) const
{
    // Safety check: the path object must not be null
    ASSERT(path != nullptr);
    if (path == nullptr) {
        return;
    }

    // ==========================
    // Ensure the corner width and height are both [even]
    // to avoid half-pixel blurring when painting
    // ==========================
    if ((roundSize.cx % 2) != 0) {
        roundSize.cx += 1;
    }
    if ((roundSize.cy % 2) != 0) {
        roundSize.cy += 1;
    }

    // If the drawing region width is smaller than the corner width, it cannot be drawn normally; return directly
    if (rect.Width() < roundSize.cx) {
        return;
    }

    // If the drawing region height is smaller than the corner height, it cannot be drawn normally; return directly
    if (rect.Height() < roundSize.cy) {
        return;
    }

    // ==========================
    // Compute the inset region of the actual drawing path
    // Inset half the corner width on each side to make room for the corners
    // ==========================
    UiRect rc = rect;
    rc.left += roundSize.cx / 2;
    rc.right -= roundSize.cx / 2;

    // ==========================
    // Begin drawing the path (clockwise)
    // ==========================

    // 1. Left vertical line: bottom-left -> top-left (start of the corner)
    path->AddLine(rc.left, rc.bottom - roundSize.cy / 2, rc.left, rc.top + roundSize.cy);

    // 2. Top-left arc: start angle 180 degrees, sweep 90 degrees
    path->AddArc(UiRect(rc.left, rc.top, rc.left + roundSize.cx, rc.top + roundSize.cy), 180, 90);

    // 3. Top horizontal line: left -> right
    path->AddLine(rc.left + roundSize.cx / 2, rc.top, rc.right - roundSize.cx / 2, rc.top);

    // 4. Top-right arc: start angle 270 degrees, sweep 90 degrees
    path->AddArc(UiRect(rc.right - roundSize.cx, rc.top, rc.right, rc.top + roundSize.cy), 270, 90);

    // 5. Right vertical line: top-right -> bottom-right
    path->AddLine(rc.right, rc.top + roundSize.cy / 2, rc.right, rc.bottom - roundSize.cy / 2);

    // 6. Bottom-left arc: start angle 0 degrees, sweep 90 degrees
    path->AddArc(UiRect(rc.left - roundSize.cx, rc.bottom - roundSize.cy, rc.left, rc.bottom), 0, 90);

    // 7. Bottom-right arc: start angle 90 degrees, sweep 90 degrees
    path->AddArc(UiRect(rc.right, rc.bottom - roundSize.cy, rc.right + roundSize.cx, rc.bottom), 90, 90);

    // 8. Bottom horizontal line: left -> right
    path->AddLine(rc.left - roundSize.cx / 2, rc.bottom, rc.right + roundSize.cx / 2, rc.bottom);

    // Close the path to form the complete Tab shape
    path->Close();
}

void TabCtrlItem::PaintTabItemHovered(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    UiPadding hotPadding = GetHoveredPadding();
    rc.top += hotPadding.top;
    rc.left += hotPadding.left;
    rc.right -= hotPadding.right;
    rc.bottom -= hotPadding.bottom;
 
    UiSize roundSize = GetHoveredRoundCorner();
    std::string color = GetStateColor(ControlStateType::kControlStateHovered);
    if (color.empty()) {
        return;
    }
    //Hover background color cache: reparse only when the color string changes
    if (m_hoveredColorKey != color) {
        m_hoveredColorKey = color;
        m_hoveredColorValue = GetUiColor(color);
    }
    uint8_t uFade = 255;
    if (IsAnimationPlayerPlaying(AnimationType::kAnimationHovered)) {
        uFade = GetHoveredAlpha();
    }
    pRender->FillRoundRect(UiRectF::MakeFromRect(rc), (float)roundSize.cx, (float)roundSize.cy, m_hoveredColorValue, uFade);
}

void TabCtrl::PaintForeColor(IRender* pRender)
{
    BaseClass::PaintForeColor(pRender);
    //Paint the indicator after child controls are painted, to avoid being clipped by the tab item's own drawing region
    PaintSelectedTabIndicator(pRender);
    //Focus rectangle of the selected tab (visible feedback during keyboard operation)
    PaintTabFocusRect(pRender);
    //Insertion position hint during drag reordering
    PaintDragInsertIndicator(pRender);
    //Scroll arrow buttons when tabs overflow
    PaintOverflowButtons(pRender);
    //"New Tab" button
    PaintNewTabButton(pRender);
}

void TabCtrl::PaintSelectedTabIndicator(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    const std::string& indicatorColor = GetSelectedTabItemIndicatorColor();
    if (indicatorColor.empty()) {
        ResetIndicatorAnimation();
        return;
    }
    //Color parsing result cache: reparse only when the color string changes
    if (m_indicatorColorKey != indicatorColor) {
        m_indicatorColorKey = indicatorColor;
        m_indicatorColorValue = GetUiColor(indicatorColor);
    }
    if (m_indicatorColorValue.IsEmpty()) {
        ResetIndicatorAnimation();
        return;
    }

    UiRect rcTargetRect;
    if (!CalcSelectedIndicatorRect(pRender, rcTargetRect)) {
        //No indicator configured or no selected item: stop the animation and clear the cache
        ResetIndicatorAnimation();
        return;
    }
    const UiRectF rcTarget = UiRectF::MakeFromRect(rcTargetRect);

    //Drawing helper (corner radius is half the short side, forming an indicator with semicircular ends)
    auto DrawIndicator = [&](const UiRectF& rcIndicator) {
        const float fRound = std::min(rcIndicator.Width(), rcIndicator.Height()) / 2.0f;
        pRender->FillRoundRect(rcIndicator, fRound, fRound, m_indicatorColorValue, 255);
    };

    const bool bAnimationEnabled = m_bEnableIndicatorAnimation && (m_nIndicatorAnimationDuration > 0);
    if (!bAnimationEnabled) {
        //Animation disabled: snap directly to the target position
        ResetIndicatorAnimation();
        m_rcIndicatorLast = rcTarget;
        m_bIndicatorLastValid = true;
        m_bIndicatorAnimateNext = false;
        DrawIndicator(rcTarget);
        return;
    }
    if (!m_bIndicatorLastValid) {
        //First paint: snap directly without animation
        m_rcIndicatorLast = rcTarget;
        m_bIndicatorLastValid = true;
        m_bIndicatorAnimateNext = false;
        DrawIndicator(rcTarget);
        return;
    }
    if (m_bIndicatorAnimating) {
        //Target changes during animation: restart with the current painted position as the new start to avoid jumping back to the old start
        if (!IsRectFAlmostEqual(rcTarget, m_rcIndicatorTo)) {
            StartIndicatorAnimation(m_rcIndicatorLast, rcTarget);
        }
        const uint64_t nElapsed = GetSteadyTimeMs() - m_nIndicatorAnimStartMs;
        double fProgress = (double)nElapsed / (double)m_nIndicatorAnimationDuration;
        if (fProgress < 0.0) {
            fProgress = 0.0;
        }
        if (fProgress > 1.0) {
            fProgress = 1.0;
        }
        const EasingFunction easing = EasingFunctions::GetEasingFunction(EaseOutCubic);
        const double fEased = (easing != nullptr) ? easing(fProgress) : fProgress;
        UiRectF rcDraw = LerpRectF(m_rcIndicatorFrom, m_rcIndicatorTo, fEased);
        if (fProgress >= 1.0) {
            //Animation ended: snap to the target position and stop the timer
            rcDraw = m_rcIndicatorTo;
            m_bIndicatorAnimating = false;
            if (m_nIndicatorTimerId > 0) {
                GlobalManager::Instance().Timer().RemoveTimer(m_nIndicatorTimerId);
                m_nIndicatorTimerId = 0;
            }
        }
        m_rcIndicatorLast = rcDraw;
        DrawIndicator(rcDraw);
        return;
    }
    if (m_bIndicatorAnimateNext && !IsRectFAlmostEqual(m_rcIndicatorLast, rcTarget)) {
        //Selection changed: slide from the last painted position to the target position
        m_bIndicatorAnimateNext = false;
        StartIndicatorAnimation(m_rcIndicatorLast, rcTarget);
        m_rcIndicatorLast = m_rcIndicatorFrom;
        DrawIndicator(m_rcIndicatorFrom);
        return;
    }
    //No animation requested (target changes caused by layout/scrolling, etc.): snap directly
    m_bIndicatorAnimateNext = false;
    m_rcIndicatorLast = rcTarget;
    DrawIndicator(rcTarget);
}

bool TabCtrl::CalcSelectedIndicatorRect(IRender* pRender, UiRect& rcIndicator)
{
    rcIndicator.Clear();
    const float fIndicatorWidth = GetSelectedTabItemIndicatorWidth();
    const float fIndicatorHeight = GetSelectedTabItemIndicatorHeight();
    const bool bAutoWidth = IsSelectedTabItemIndicatorAutoWidth();
    if ((!bAutoWidth && (fIndicatorWidth <= 0.01f)) || (fIndicatorHeight <= 0.01f)) {
        //Indicator width/height not configured: do not paint
        return false;
    }

    //Get the rectangle of the currently selected tab item
    std::vector<size_t> selectedIndexs;
    GetSelectedItems(selectedIndexs);
    if (selectedIndexs.empty()) {
        return false;
    }
    Control* pSelectedItem = GetItemAt(selectedIndexs[0]);
    if (pSelectedItem == nullptr) {
        return false;
    }
    //Prefer centering on the tab text region so the indicator aligns with the text
    UiRect rcItem = pSelectedItem->GetRect();
    TabCtrlItem* pTabItem = dynamic_cast<TabCtrlItem*>(pSelectedItem);
    if (pTabItem != nullptr) {
        Control* pTitleLabel = pTabItem->GetTextLabel();
        if ((pTitleLabel != nullptr) && !pTitleLabel->GetRect().IsEmpty()) {
            rcItem = pTitleLabel->GetRect();
        }
    }
    //Child controls are offset by the scroll amount when painted; convert to the current painting coordinate system here
    const UiSize szScroll = GetScrollOffset();
    rcItem.Offset(-szScroll.cx, -szScroll.cy);
    const UiRect rcTabCtrl = GetRect();
    if (rcItem.IsEmpty() || rcTabCtrl.IsEmpty()) {
        return false;
    }

    //Scale the indicator width and height by DPI
    const DpiManager& dpi = Dpi();
    int32_t nIndicatorWidth = 0;
    if (bAutoWidth) {
        //Width automatically follows the tab title text
        nIndicatorWidth = CalcAutoIndicatorLength(pRender, pSelectedItem, rcItem);
    }
    else {
        nIndicatorWidth = (int32_t)std::round(dpi.GetScaleFloat(fIndicatorWidth));
    }
    int32_t nIndicatorHeight = (int32_t)std::round(dpi.GetScaleFloat(fIndicatorHeight));
    if ((nIndicatorWidth <= 0) || (nIndicatorHeight <= 0)) {
        return false;
    }

    if (GetTabCtrlOrientation() == TabCtrlOrientation::kVertical) {
        //Vertical tab bar: the indicator sits on the side facing the content area (right side), vertically centered on the current tab
        int32_t nCenterY = (rcItem.top + rcItem.bottom) / 2;
        rcIndicator.left = rcTabCtrl.right - nIndicatorHeight;
        rcIndicator.right = rcTabCtrl.right;
        rcIndicator.top = nCenterY - nIndicatorWidth / 2;
        rcIndicator.bottom = rcIndicator.top + nIndicatorWidth;
        //Clamp within the top and bottom bounds of the tab bar
        if (rcIndicator.top < rcTabCtrl.top) {
            rcIndicator.top = rcTabCtrl.top;
            rcIndicator.bottom = rcIndicator.top + nIndicatorWidth;
        }
        if (rcIndicator.bottom > rcTabCtrl.bottom) {
            rcIndicator.bottom = rcTabCtrl.bottom;
            rcIndicator.top = rcIndicator.bottom - nIndicatorWidth;
            if (rcIndicator.top < rcTabCtrl.top) {
                rcIndicator.top = rcTabCtrl.top;
            }
        }
    }
    else {
        //Horizontal tab bar: the indicator sits at the bottom of the tab bar, horizontally centered on the current tab
        int32_t nCenterX = (rcItem.left + rcItem.right) / 2;
        rcIndicator.left = nCenterX - nIndicatorWidth / 2;
        rcIndicator.right = rcIndicator.left + nIndicatorWidth;
        rcIndicator.bottom = rcTabCtrl.bottom;
        rcIndicator.top = rcIndicator.bottom - nIndicatorHeight;
        //Clamp within the left and right bounds of the tab bar
        if (rcIndicator.left < rcTabCtrl.left) {
            rcIndicator.left = rcTabCtrl.left;
            rcIndicator.right = rcIndicator.left + nIndicatorWidth;
        }
        if (rcIndicator.right > rcTabCtrl.right) {
            rcIndicator.right = rcTabCtrl.right;
            rcIndicator.left = rcIndicator.right - nIndicatorWidth;
            if (rcIndicator.left < rcTabCtrl.left) {
                rcIndicator.left = rcTabCtrl.left;
            }
        }
    }
    return !rcIndicator.IsEmpty();
}

void TabCtrl::StartIndicatorAnimation(const UiRectF& rcFrom, const UiRectF& rcTo)
{
    m_rcIndicatorFrom = rcFrom;
    m_rcIndicatorTo = rcTo;
    m_rcIndicatorLast = rcFrom;
    m_nIndicatorAnimStartMs = GetSteadyTimeMs();
    m_bIndicatorAnimating = true;
    m_bIndicatorLastValid = true;
    if (m_nIndicatorTimerId == 0) {
        m_indicatorTimerFlag.Cancel();
        m_nIndicatorTimerId = GlobalManager::Instance().Timer().AddTimer(
            m_indicatorTimerFlag.GetWeakFlag(),
            UiBind(&TabCtrl::OnIndicatorAnimationTimer, this),
            kIndicatorAnimationTimerIntervalMs, -1);
    }
}

void TabCtrl::ResetIndicatorAnimation()
{
    m_bIndicatorAnimating = false;
    m_bIndicatorAnimateNext = false;
    m_bIndicatorLastValid = false;
    m_nIndicatorAnimStartMs = 0;
    m_indicatorTimerFlag.Cancel();
    if (m_nIndicatorTimerId > 0) {
        GlobalManager::Instance().Timer().RemoveTimer(m_nIndicatorTimerId);
        m_nIndicatorTimerId = 0;
    }
}

void TabCtrl::OnIndicatorAnimationTimer()
{
    if (!m_bIndicatorAnimating || (GetWindow() == nullptr) || !IsVisible()) {
        ResetIndicatorAnimation();
        return;
    }
    //Animation progress is computed during painting; the timer only triggers repaints
    Invalidate();
}

bool TabCtrl::IsFocusWithin() const
{
    const Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return false;
    }
    Control* pFocusControl = pWindow->GetFocusControl();
    while (pFocusControl != nullptr) {
        if (pFocusControl == this) {
            return true;
        }
        pFocusControl = pFocusControl->GetParent();
    }
    return false;
}

void TabCtrl::PaintTabFocusRect(IRender* pRender)
{
    if ((pRender == nullptr) || !IsShowFocusedRect() || !IsFocusWithin()) {
        return;
    }
    //Do not paint the focus rectangle when the window is not active
    Window* pWindow = GetWindow();
    if ((pWindow == nullptr) || !pWindow->IsWindowFocused()) {
        return;
    }
    //Consistent with native Windows behavior: show the focus rectangle only when the most recent input came from the keyboard
    if (!pWindow->IsKeyboardCueVisible()) {
        return;
    }
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    if (pRenderFactory == nullptr) {
        return;
    }
    std::vector<size_t> selectedIndexs;
    GetSelectedItems(selectedIndexs);
    if (selectedIndexs.empty()) {
        return;
    }
    Control* pSelectedItem = GetItemAt(selectedIndexs[0]);
    if (pSelectedItem == nullptr) {
        return;
    }
    UiRect rcFocusRect = pSelectedItem->GetRect();
    //Child controls are offset by the scroll amount when painted; convert to the current painting coordinate system here
    const UiSize szScroll = GetScrollOffset();
    rcFocusRect.Offset(-szScroll.cx, -szScroll.cy);
    const int32_t nFocusGap = Dpi().GetScaleInt(2);
    rcFocusRect.Deflate(nFocusGap, nFocusGap);
    if (rcFocusRect.IsEmpty()) {
        return;
    }
    UiColor borderColor;
    const std::string focusRectColor = GetFocusedRectColor();
    if (!focusRectColor.empty()) {
        borderColor = GetUiColor(focusRectColor);
    }
    if (borderColor.IsEmpty()) {
        borderColor = GetUiColor("border_focus_ring");
    }
    if (borderColor.IsEmpty()) {
        borderColor = UiColor(UiColors::Gray);
    }
    const float fWidth = Dpi().GetScaleFloat(1.5f);
    std::unique_ptr<IPen> pPen(pRenderFactory->CreatePen(borderColor, fWidth));
    pPen->SetDashStyle(IPen::DashStyle::kDashStyleDot);
    pRender->DrawLine(UiPointF(rcFocusRect.left, rcFocusRect.top), UiPointF(rcFocusRect.left, rcFocusRect.bottom), pPen.get());
    pRender->DrawLine(UiPointF(rcFocusRect.left, rcFocusRect.top), UiPointF(rcFocusRect.right, rcFocusRect.top), pPen.get());
    pRender->DrawLine(UiPointF(rcFocusRect.right, rcFocusRect.top), UiPointF(rcFocusRect.right, rcFocusRect.bottom), pPen.get());
    pRender->DrawLine(UiPointF(rcFocusRect.left, rcFocusRect.bottom), UiPointF(rcFocusRect.right, rcFocusRect.bottom), pPen.get());
}

int32_t TabCtrl::CalcAutoIndicatorLength(IRender* pRender, Control* pSelectedItem, const UiRect& rcItem)
{
    int32_t nLength = 0;
    if (GetTabCtrlOrientation() == TabCtrlOrientation::kVertical) {
        //Vertical tab bar: the indicator extends vertically; length is the height of the title region
        nLength = rcItem.Height();
    }
    else {
        //Horizontal tab bar: the indicator extends horizontally; length is the painted width of the title text
        TabCtrlItem* pTabItem = dynamic_cast<TabCtrlItem*>(pSelectedItem);
        Label* pLabel = (pTabItem != nullptr) ? pTabItem->GetTextLabel() : nullptr;
        if ((pLabel != nullptr) && (pRender != nullptr)) {
            const std::string text = pLabel->GetText();
            const std::string fontId = pLabel->GetFontId();
            IFont* pFont = GetIFontById(fontId);
            if (!text.empty() && (pFont != nullptr)) {
                //Measurement result cache: remeasure only when text or font changes
                if (!m_bIndicatorTextLengthValid ||
                    (m_indicatorTextCache != text) ||
                    (m_indicatorFontIdCache != fontId)) {
                    MeasureStringParam param;
                    param.pFont = pFont;
                    param.uFormat = TEXT_SINGLELINE;
                    m_indicatorTextLength = pRender->MeasureString(text, param).Width();
                    m_indicatorTextCache = text;
                    m_indicatorFontIdCache = fontId;
                    m_bIndicatorTextLengthValid = true;
                }
                nLength = m_indicatorTextLength;
            }
        }
        if (nLength <= 0) {
            //When text cannot be measured, use the width of the title region
            nLength = rcItem.Width();
        }
    }
    //Clamp within the tab item's own bounds
    if (pSelectedItem != nullptr) {
        const UiRect rcSelectedItem = pSelectedItem->GetRect();
        const int32_t nMaxLength = (GetTabCtrlOrientation() == TabCtrlOrientation::kVertical) ?
                                   rcSelectedItem.Height() : rcSelectedItem.Width();
        if ((nMaxLength > 0) && (nLength > nMaxLength)) {
            nLength = nMaxLength;
        }
    }
    if (nLength < 0) {
        nLength = 0;
    }
    return nLength;
}

void TabCtrlItem::SetIcon(const std::string& iconImageString)
{
    Control* pIconControl = GetIconControl();
    if (pIconControl != nullptr) {
        pIconControl->SetBkImage(iconImageString);
        m_iconImageString.clear();
        CheckIconVisible();
    }
    else {
        m_iconImageString = iconImageString;
    }
}

std::string TabCtrlItem::GetIcon() const
{
    std::string iconString;
    Control* pIconControl = GetIconControl();
    if (pIconControl != nullptr) {
        iconString = pIconControl->GetBkImage();
    }
    else {
        iconString = m_iconImageString.c_str();
    }
    return iconString;
}

bool TabCtrlItem::SetIconData(int32_t nWidth, int32_t nHeight, const uint8_t* pPixelBits, int32_t nPixelBitsSize)
{
    bool bRet = false;
    IconControl* pIconControl = GetIconControl();
    if (pIconControl != nullptr) {
        bRet = pIconControl->SetIconData(nWidth, nHeight, pPixelBits, nPixelBitsSize);
        if (bRet) {
            CheckIconVisible();
        }
    }
    return bRet;
}

void TabCtrlItem::ClearIconData()
{
    IconControl* pIconControl = GetIconControl();
    if (pIconControl != nullptr) {
        pIconControl->ClearIconData();
    }
}

void TabCtrlItem::CheckIconVisible()
{
    IconControl* pIconControl = GetIconControl();
    if (pIconControl != nullptr) {
        bool bVisible = !pIconControl->GetBkImage().empty() || pIconControl->HasIconData();
        if (!IsVisible()) {
            bVisible = false;
        }
        if (pIconControl->IsVisible() != bVisible) {
            pIconControl->SetVisible(bVisible);
        }        
    }
}

void TabCtrlItem::SetTitle(const std::string& title)
{
    Label* pLabel = GetTextLabel();
    if (pLabel != nullptr) {
        pLabel->SetText(title);
        m_title.clear();
    }
    else {
        m_title = title;
    }
}

std::string TabCtrlItem::GetTitle() const
{
    std::string title;
    Label* pLabel = GetTextLabel();
    if (pLabel != nullptr) {
        title = pLabel->GetText();
    }
    else {
        title = m_title.c_str();
    }
    return title;
}

void TabCtrlItem::SetTitleId(const std::string& titleId)
{
    Label* pLabel = GetTextLabel();
    if (pLabel != nullptr) {
        pLabel->SetTextId(titleId);
        m_titleId.clear();
    }
    else {
        m_titleId = titleId;
    }
}

std::string TabCtrlItem::GetTitleId() const
{
    std::string titleId;
    Label* pLabel = GetTextLabel();
    if (pLabel != nullptr) {
        titleId = pLabel->GetTextId();
    }
    else {
        titleId = m_titleId.c_str();
    }
    return titleId;
}

void TabCtrlItem::SetTabBoxItemIndex(size_t nTabBoxItemIndex)
{
    m_nTabBoxItemIndex = nTabBoxItemIndex;
}

size_t TabCtrlItem::GetTabBoxItemIndex() const
{
    return m_nTabBoxItemIndex;
}

bool TabCtrlItem::IsEnableDragOrder() const
{
    TabCtrl* pTabCtrl = GetTabCtrl();
    if (pTabCtrl != nullptr) {
        if (!pTabCtrl->IsEnableDragOrder()) {
            //Master switch of TabCtrl, controls overall feature disabling
            return false;
        }
    }
    return BaseClass::IsEnableDragOrder();
}

void TabCtrlItem::SetFixed(bool bFixed)
{
    if (m_bFixed != bFixed) {
        m_bFixed = bFixed;
        //Pinned tabs cannot be dragged or used as drop targets; restore the user-configured toggle when unpinned
        SetEnableDragOrder(bFixed ? false : m_bUserDragOrder);
        UpdateCloseButtonVisible();

        //Reposition: guarantee the invariant "pinned tabs are always at the front of the tab bar"
        //(otherwise index computation after the pinned block becomes inaccurate and newly inserted tabs fall into the pinned region)
        TabCtrl* pTabCtrl = GetTabCtrl();
        if ((pTabCtrl != nullptr) && pTabCtrl->IsInited()) {
            const size_t nIndex = pTabCtrl->GetItemIndex(this);
            if (nIndex != Box::InvalidIndex) {
                const size_t nFixedCount = pTabCtrl->GetFixedItemCount();
                //Set as pinned: move to the end of the pinned block (the count already includes itself, hence -1)
                //Unpin: move to the first position after the pinned block
                const size_t nTarget = bFixed ? (nFixedCount - 1) : nFixedCount;
                if (nTarget != nIndex) {
                    pTabCtrl->SetItemIndex(this, nTarget);
                }
            }
        }
    }
}

bool TabCtrlItem::IsFixed() const
{
    return m_bFixed;
}

void TabCtrlItem::SetClosable(bool bClosable)
{
    if (m_bClosable != bClosable) {
        m_bClosable = bClosable;
        UpdateCloseButtonVisible();
    }
}

bool TabCtrlItem::IsClosable() const
{
    return m_bClosable;
}

void TabCtrlItem::UpdateLineOrientation(bool bVertical)
{
    if (m_pLine == nullptr) {
        //Separator control not yet created: record the direction; OnInit applies it after creation
        m_bLineVertical = bVertical;
        m_bLineOrientationValid = false;
        return;
    }
    if (m_bLineOrientationValid && (m_bLineVertical == bVertical)) {
        return;
    }
    const bool bWasVertical = m_bLineVertical;
    m_bLineVertical = bVertical;
    m_bLineOrientationValid = true;
    if (!GetLineClass().empty()) {
        //First restore the default layout configured in the Class (including float/halign/width/height/margin), then override by direction
        m_pLine->SetClass(GetLineClass());
    }
    if (bVertical) {
        //Vertical tab bar: the separator becomes a horizontal line at the bottom of the tab
        //Note: float must be explicitly disabled, otherwise width=stretch has no effect on a floating control and the separator collapses/misaligns
        m_pLine->SetAttribute("float", "false");
        m_pLine->SetAttribute("width", "stretch");
        m_pLine->SetAttribute("height", "1");
        //halign only supports left/center/right; width is controlled by width=stretch
        m_pLine->SetAttribute("valign", "bottom");
        m_pLine->SetAttribute("margin", "4,0,4,0");
    }
    else if (bWasVertical && GetLineClass().empty()) {
        //When no Class is configured, restore the default layout for horizontal mode
        m_pLine->SetAttribute("float", "true");
        m_pLine->SetAttribute("width", "1");
        m_pLine->SetAttribute("height", "22");
        m_pLine->SetAttribute("halign", "right");
        m_pLine->SetAttribute("valign", "center");
        m_pLine->SetAttribute("margin", "0,0,0,0");
    }
    //Restore the show/hide state of the separator
    m_pLine->SetAlpha(m_bLineVisible ? 255 : 0);
}

void TabCtrlItem::UpdateCloseButtonVisible()
{
    if (m_pCloseBtn == nullptr) {
        return;
    }
    if (IsFixed() || !m_bClosable) {
        //Pinned tabs or non-closable tabs do not show the close button
        m_pCloseBtn->SetVisible(false);
        return;
    }
    const bool bHovered = (GetState() == ControlStateType::kControlStateHovered) ||
                          (GetState() == ControlStateType::kControlStatePressed) ||
                          IsAnimationPlayerPlaying(AnimationType::kAnimationHovered);
    switch (m_closeBtnShowMode) {
    case TabCtrlCloseButtonShowMode::kAlways:
        //Use fade-in display to ensure no leftover alpha=0 when switching from "hover only" mode
        m_pCloseBtn->SetFadeVisible(true);
        break;
    case TabCtrlCloseButtonShowMode::kHover:
        //Show only on mouse hover (not always shown even when selected), suitable for indicator style
        m_pCloseBtn->SetFadeVisible(bHovered);
        break;
    case TabCtrlCloseButtonShowMode::kAuto:
    default:
        if (IsAutoHideCloseButton()) {
            //Auto hide: show when selected or hovered
            m_pCloseBtn->SetFadeVisible(IsSelected() || bHovered);
        }
        else {
            m_pCloseBtn->SetFadeVisible(true);
        }
        break;
    }
}

}//namespace ui


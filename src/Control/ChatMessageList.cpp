#include "dui/Control/ChatMessageList.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Control/Menu.h"
#include <algorithm>
#include <chrono>

namespace ui
{


namespace
{
    /** Time separator height (pixels, not DPI-scaled)
    */
    constexpr int32_t kTimeDividerHeight = 28;

    /** Gap between status text and bubble (pixels, not DPI-scaled)
    */
    constexpr int32_t kStatusGap = 4;

    /** Vertical padding of the quote block and gap to the body text (pixels, not DPI-scaled)
    */
    constexpr int32_t kQuotePadV = 4;
    constexpr int32_t kQuoteGap = 6;

    /** Width of the vertical bar on the left of the quote block (pixels, not DPI-scaled)
    */
    constexpr int32_t kQuoteBarWidth = 3;

    /** Drag-selection threshold (pixels): drag selection starts only after the mouse moves beyond this distance, avoiding misclassifying clicks as drags
    */
    constexpr int32_t kSelectMinMovePixels = 8;

    /** Gap between bubbles and scroll bar (pixels, not DPI-scaled)
    */
    constexpr int32_t kContentScrollbarGap = 10;

    /** Interval (milliseconds) and per-step distance (pixels, not DPI-scaled) for drag-selection auto-scroll
    */
    constexpr uint32_t kDragScrollIntervalMs = 40;
    constexpr int32_t kDragScrollStep = 24;

    /** Tolerance for considering the view "already at bottom" (pixels, not DPI-scaled)
    */
    constexpr int32_t kNearBottomTolerance = 2;

    /** Padding and bottom offset of the "back to latest message" tip (pixels, not DPI-scaled)
    */
    constexpr int32_t kNewMessageTipPaddingH = 14;
    constexpr int32_t kNewMessageTipPaddingV = 7;
    constexpr int32_t kNewMessageTipMargin = 12;

    /** Adjust a character index to a complete code point boundary
     *
     *  Under UTF-16 (Windows), emoji and similar characters are represented by surrogate pairs;
     *  an index found by width binary search may land inside a surrogate pair, so validation must back up to the start of the code point.
    */
    int32_t AdjustToCodePointBoundary(const std::string& strText, int32_t nIndex)
    {
        if constexpr (sizeof(std::string::value_type) == 2) {
            const int32_t nLen = static_cast<int32_t>(strText.length());
            if ((nIndex > 0) && (nIndex < nLen)) {
                const uint32_t uPrev = static_cast<uint32_t>(strText[nIndex - 1]);
                const uint32_t uCur = static_cast<uint32_t>(strText[nIndex]);
                const bool bPrevIsHigh = (uPrev >= 0xD800) && (uPrev <= 0xDBFF);
                const bool bCurIsLow = (uCur >= 0xDC00) && (uCur <= 0xDFFF);
                if (bPrevIsHigh && bCurIsLow) {
                    return nIndex - 1;
                }
            }
        }
        return nIndex;
    }
}

ChatMessageList::ChatMessageList(Window* pWindow) :
    BaseClass(pWindow),
    m_bLayoutDirty(true),
    m_nLayoutWidth(-1),
    m_nAvatarSize(36),
    m_nBubbleMaxWidth(480),
    m_nBubblePaddingH(12),
    m_nBubblePaddingV(8),
    m_nBubbleRadius(10),
    m_nBubbleSpacing(14),
    m_bShowTime(true),
    m_strAvatarFont("system_bold_14"),
    m_strTextFont("system_regular_14"),
    m_strTimeFont("system_regular_12"),
    m_strBubbleColorSelf("color_accent"),
    m_strBubbleColorOther("bg_window_card"),
    m_strTextColorSelf("color_white"),
    m_strTextColorOther("text_default"),
    m_strAvatarTextColor("color_white"),
    m_strSystemTextColor("text_muted"),
    m_strSelectionBkColor("bg_list_item_selected"),
    m_strSelectionTextColor("text_selected"),
    m_strScrollbarTrackColor("bg_scrollbar_normal"),
    m_strScrollbarThumbColor("bg_scrollbar_thumb_normal"),
    m_bAutoHideScrollbar(true),
    m_bAutoScrollToBottom(true),
    m_nImageMaxWidth(180),
    m_nImageMaxHeight(180),
    m_strQuoteTextColor("text_muted"),
    m_strQuoteBkColor("bg_window_main"),
    m_strRecalledTextColor("text_muted"),
    m_strHighlightColor("color_accent"),
    m_nReadPos(0),
    m_bShowNewMessageTip(true),
    m_bEnableSelection(true),
    m_nScrollPos(0),
    m_nContentHeight(0),
    m_bShowStatus(true),
    m_strStatusFont("system_regular_12"),
    m_strStatusTextColor("text_muted"),
    m_strStatusFailedColor("color_error"),
    m_bPendingClick(false),
    m_nClickIndex(0),
    m_eClickArea(ChatMessageHitArea::kNone),
    m_nContextMenuMessageId(0),
    m_nLocateHighlightId(0),
    m_bSelecting(false),
    m_bPendingSelect(false),
    m_bHasSelection(false),
    m_ptMouseDown(),
    m_ptSelectEnd(),
    m_nAnchorIndex(0),
    m_nAnchorChar(0),
    m_nSelStartIndex(0),
    m_nSelEndIndex(0),
    m_nSelStartChar(0),
    m_nSelEndChar(0),
    m_nDragScrollDir(0),
    m_bDragScrollPosted(false),
    m_pContentPlaceholder(nullptr)
{
}

ChatMessageList::~ChatMessageList()
{
    // The placeholder control is managed by the container; only clear the reference here
    m_pContentPlaceholder = nullptr;
}

std::string ChatMessageList::GetType() const
{
    return DUI_CTR_CHATMESSAGELIST;
}

void ChatMessageList::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "avatar_size") {
        m_nAvatarSize = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "bubble_max_width") {
        m_nBubbleMaxWidth = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "bubble_padding_h") {
        m_nBubblePaddingH = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "bubble_padding_v") {
        m_nBubblePaddingV = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "bubble_radius") {
        m_nBubbleRadius = StringUtil::StringToInt32(strValue);
    }
    else if (strName == "bubble_spacing") {
        m_nBubbleSpacing = StringUtil::StringToInt32(strValue);
        InvalidateLayoutCache();
    }
    else if (strName == "show_time") {
        m_bShowTime = (strValue != "false");
        InvalidateLayoutCache();
    }
    else if (strName == "avatar_font") {
        m_strAvatarFont = strValue;
    }
    else if (strName == "text_font") {
        m_strTextFont = strValue;
        InvalidateWidthCache();
    }
    else if (strName == "time_font") {
        m_strTimeFont = strValue;
        InvalidateWidthCache();
    }
    else if (strName == "bubble_color_self") {
        m_strBubbleColorSelf = strValue;
    }
    else if (strName == "bubble_color_other") {
        m_strBubbleColorOther = strValue;
    }
    else if (strName == "text_color_self") {
        m_strTextColorSelf = strValue;
    }
    else if (strName == "text_color_other") {
        m_strTextColorOther = strValue;
    }
    else if (strName == "avatar_text_color") {
        m_strAvatarTextColor = strValue;
    }
    else if (strName == "system_text_color") {
        m_strSystemTextColor = strValue;
    }
    else if (strName == "selection_bk_color") {
        m_strSelectionBkColor = strValue;
    }
    else if (strName == "selection_text_color") {
        m_strSelectionTextColor = strValue;
    }
    else if (strName == "show_status") {
        SetShowStatus(strValue != "false");
    }
    else if (strName == "status_font") {
        m_strStatusFont = strValue;
        InvalidateWidthCache();
    }
    else if (strName == "status_text_color") {
        m_strStatusTextColor = strValue;
    }
    else if (strName == "status_failed_color") {
        m_strStatusFailedColor = strValue;
    }
    else if (strName == "scrollbar_track_color") {
        m_strScrollbarTrackColor = strValue;
    }
    else if (strName == "scrollbar_thumb_color") {
        m_strScrollbarThumbColor = strValue;
    }
    else if (strName == "auto_hide_scrollbar") {
        m_bAutoHideScrollbar = (strValue != "false");
    }
    else if (strName == "enable_selection") {
        m_bEnableSelection = (strValue != "false");
        if (!m_bEnableSelection) {
            ClearSelection();
        }
    }
    else if (strName == "show_new_message_tip") {
        m_bShowNewMessageTip = (strValue != "false");
        Invalidate();
    }
    else if (strName == "image_folder") {
        m_strImageFolder = strValue;
        m_chatImages.clear();
        m_chatImageSizes.clear();
        InvalidateWidthCache();
    }
    else if (strName == "image_max_width") {
        m_nImageMaxWidth = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "image_max_height") {
        m_nImageMaxHeight = StringUtil::StringToInt32(strValue);
        InvalidateWidthCache();
    }
    else if (strName == "quote_text_color") {
        m_strQuoteTextColor = strValue;
    }
    else if (strName == "quote_bk_color") {
        m_strQuoteBkColor = strValue;
    }
    else if (strName == "recalled_text_color") {
        m_strRecalledTextColor = strValue;
    }
    else if (strName == "highlight_color") {
        m_strHighlightColor = strValue;
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void ChatMessageList::SetPos(UiRect rc)
{
    // First compute message layout and placeholder height with the new size,
    // so ScrollBox can derive the scroll range from the correct content height during this layout pass.
    UpdateContentSize(rc);
    BaseClass::SetPos(rc);

    // Scroll bar position: flush with the right edge of the content area, with height fixed to the content area height.
    // A purely custom-drawn container has no child controls to drive scroll bar sizing; without a fixed height,
    // ScrollBox would squeeze it into a short segment during layout, making it look like it is "floating in the middle of the message area".
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (pVScrollBar != nullptr) {
        UiRect rcBar = rc;
        rcBar.Deflate(GetPadding());
        rcBar.Deflate(GetScrollBarPadding());
        const int32_t nBarWidth = pVScrollBar->GetFixedWidth().GetInt32();
        if ((nBarWidth > 0) && (rcBar.Height() > 0)) {
            pVScrollBar->SetFixedHeight(UiFixedInt(rcBar.Height()), false, false);
            pVScrollBar->SetPos(UiRect(rcBar.right - nBarWidth, rcBar.top, rcBar.right, rcBar.bottom));
        }
        // Note: scroll bar visibility is not modified here.
        // This control has purely custom-drawn content and no child controls to drive ScrollBox scroll bar visibility,
        // so visibility is handled by the framework's ScrollBox::MouseEnter mechanism (shown on hover in auto_hide mode).
    }

    // After layout, ScrollBox may have clamped the scroll position; sync the custom-drawn offset
    m_nScrollPos = static_cast<int32_t>(BaseClass::GetScrollPos().cy);
}

void ChatMessageList::UpdateContentSize(const UiRect& rc)
{
    IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
    if (pRender == nullptr) {
        return;
    }
    const int32_t nContentWidth = CalcContentWidthFor(rc);
    if (nContentWidth <= 0) {
        return;
    }
    if (!EnsureLayout(pRender, nContentWidth)) {
        return;
    }
    UpdateContentPlaceholder(m_nContentHeight);
}

void ChatMessageList::SetWindow(Window* pWindow)
{
    const bool bHadVScrollBar = (GetVScrollBar() != nullptr);
    BaseClass::SetWindow(pWindow);
    if (!bHadVScrollBar && (pWindow != nullptr)) {
        // Purely custom-drawn content has no child controls, so explicitly enable the scroll bar and set its style class
        EnableScrollBar(true, false);
        ScrollBar* pVScrollBar = GetVScrollBar();
        if (pVScrollBar != nullptr) {
            // The style class is specified by XML vscrollbar_class; do not override it here
            pVScrollBar->SetAutoHideScroll(m_bAutoHideScrollbar);
        }

        // Create a transparent placeholder control to carry the content height:
        // ScrollBox derives its scroll range from child control layout sizes; the framework hides the scroll bar when there are no children.
        // The placeholder must stay visible (otherwise it is excluded from layout); use a transparent background to make it invisible.
        m_pContentPlaceholder = new Control(pWindow);
        if (m_pContentPlaceholder != nullptr) {
            m_pContentPlaceholder->SetName("content_placeholder");
            m_pContentPlaceholder->SetFixedWidth(ui::UiFixedInt(0), false, false);
            m_pContentPlaceholder->SetFixedHeight(ui::UiFixedInt(0), false, false);
            m_pContentPlaceholder->SetBkColor(UiColor(0x00000000));
            m_pContentPlaceholder->SetMouseEnabled(false);
            AddItem(m_pContentPlaceholder);
        }
    }
}

void ChatMessageList::OnScrollOffsetChanged(const UiSize& oldScrollOffset, const UiSize& newScrollOffset)
{
    BaseClass::OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    // Mouse wheel, thumb dragging, track clicks, etc. are driven by the framework scroll bar,
    // so custom-drawn content must follow this offset; otherwise the view will not scroll with it.
    const int32_t nPos = static_cast<int32_t>(newScrollOffset.cy);
    if (nPos != m_nScrollPos) {
        m_nScrollPos = nPos;
        // Scrolling may bring new messages into view; advance the "read position" accordingly
        UpdateReadPos();
        Invalidate();
    }
}

void ChatMessageList::UpdateContentPlaceholder(int32_t nContentHeight)
{
    if (m_pContentPlaceholder == nullptr) {
        return;
    }
    // The placeholder control's height is the total content height; width is fixed at 0 to avoid affecting content width calculation
    m_pContentPlaceholder->SetFixedHeight(ui::UiFixedInt(std::max(0, nContentHeight)), false, false);
}

void ChatMessageList::InvalidateLayoutCache()
{
    // Message content changed: offsets become invalid, while heights of messages not marked dirty can still be reused
    m_bLayoutDirty = true;
    Invalidate();
}

void ChatMessageList::InvalidateWidthCache()
{
    // Width or font changed: all message heights and line-break results must be recomputed
    m_msgHeights.clear();
    m_msgOffsets.clear();
    InvalidateLineCache(m_messages.size());
    m_nLayoutWidth = -1;
    m_bLayoutDirty = true;
    Invalidate();
}

void ChatMessageList::InvalidateLineCache(size_t nIndex)
{
    if (nIndex < m_msgLineCache.size()) {
        // Invalidate only the specified message's line-break result
        m_msgLineCache[nIndex].nMaxTextWidth = -1;
        m_msgLineCache[nIndex].nLineHeight = 0;
        m_msgLineCache[nIndex].lines.clear();
    }
    else {
        // Out-of-range means invalidate all
        for (LineCache& lineCache : m_msgLineCache) {
            lineCache.nMaxTextWidth = -1;
            lineCache.nLineHeight = 0;
            lineCache.lines.clear();
        }
    }
}

void ChatMessageList::MarkMessageHeightDirty(size_t nIndex)
{
    if (nIndex < m_msgHeights.size()) {
        m_msgHeights[nIndex] = -1;
    }
    // After message content changes, that message's line-break result can no longer be reused
    InvalidateLineCache(nIndex);
    m_bLayoutDirty = true;
    Invalidate();
}

bool ChatMessageList::IsTimeDividerShown(size_t nIndex) const
{
    if (!m_bShowTime || (nIndex >= m_messages.size())) {
        return false;
    }
    const std::string& strTime = m_messages[nIndex].time;
    if (strTime.empty()) {
        return false;
    }
    if (nIndex == 0) {
        return true;
    }
    return strTime != m_messages[nIndex - 1].time;
}

bool ChatMessageList::EnsureLayout(IRender* pRender, int32_t nContentWidth)
{
    if ((pRender == nullptr) || (nContentWidth <= 0)) {
        return false;
    }
    const size_t nCount = m_messages.size();

    // Width changed: all message heights must be re-measured
    if (m_nLayoutWidth != nContentWidth) {
        m_nLayoutWidth = nContentWidth;
        m_msgHeights.assign(nCount, -1);
        m_bLayoutDirty = true;
    }
    if (m_msgHeights.size() != nCount) {
        m_msgHeights.resize(nCount, -1);
        m_bLayoutDirty = true;
    }
    if (!m_bLayoutDirty && (m_msgOffsets.size() == nCount)) {
        return true;
    }

    // Rebuild the offset table: only measure messages marked dirty; reuse cached heights for the rest
    m_msgOffsets.assign(nCount, 0);
    const int32_t nDividerHeight = Dpi().GetScaleInt(kTimeDividerHeight);
    const int32_t nSpacing = Dpi().GetScaleInt(m_nBubbleSpacing);
    int32_t nOffset = 0;
    for (size_t index = 0; index < nCount; ++index) {
        if (IsTimeDividerShown(index)) {
            nOffset += nDividerHeight;
        }
        m_msgOffsets[index] = nOffset;
        if (m_msgHeights[index] < 0) {
            m_msgHeights[index] = CalcMessageHeight(pRender, m_messages[index], nContentWidth, index);
        }
        nOffset += m_msgHeights[index] + nSpacing;
    }
    m_nContentHeight = (nCount > 0) ? std::max(0, nOffset - nSpacing) : 0;
    m_bLayoutDirty = false;
    return true;
}

bool ChatMessageList::GetMessageRect(size_t nIndex, UiRect& rcMessage) const
{
    if ((nIndex >= m_msgOffsets.size()) || (nIndex >= m_msgHeights.size())) {
        return false;
    }
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    const int32_t nContentWidth = CalcContentWidth();
    if (nContentWidth <= 0) {
        return false;
    }
    const int32_t nTop = rc.top - m_nScrollPos + m_msgOffsets[nIndex];
    rcMessage = UiRect(rc.left, nTop, rc.left + nContentWidth, nTop + m_msgHeights[nIndex]);
    return true;
}

size_t ChatMessageList::FindFirstVisibleIndex(int32_t nContentOffset) const
{
    // The offset table is monotonically increasing; binary search for the first message whose bottom crosses this position
    size_t nLow = 0;
    size_t nHigh = m_msgOffsets.size();
    while (nLow < nHigh) {
        const size_t nMid = nLow + (nHigh - nLow) / 2;
        const int32_t nBottom = m_msgOffsets[nMid] + m_msgHeights[nMid];
        if (nBottom <= nContentOffset) {
            nLow = nMid + 1;
        }
        else {
            nHigh = nMid;
        }
    }
    return nLow;
}

int64_t ChatMessageList::AddMessage(const Message& message)
{
    return InsertMessageInternal(m_messages.size(), message);
}

int64_t ChatMessageList::AddMessage(ChatMessageSide side, const std::string& strText,
                                    const std::string& strAvatarText, const std::string& strTime)
{
    Message message;
    message.side = side;
    message.type = (side == ChatMessageSide::kSystem) ? ChatMessageType::kSystem : ChatMessageType::kText;
    message.text = strText;
    message.avatarText = strAvatarText;
    message.time = strTime;
    return AddMessage(message);
}

int64_t ChatMessageList::InsertMessage(size_t index, const Message& message)
{
    return InsertMessageInternal(index, message);
}

int64_t ChatMessageList::InsertMessageInternal(size_t index, const Message& message)
{
    Message msg = message;
    if (msg.id == 0) {
        msg.id = GenerateMessageId();
    }
    if (index > m_messages.size()) {
        index = m_messages.size();
    }

    // Record whether the view is at the bottom before insertion: only auto-follow scrolling when the user is viewing the latest messages.
    // Otherwise, when the user scrolls up through history, a single new message would yank the view away and ruin their browsing.
    // Messages sent by the user are an exception: newly sent content should be seen immediately, so scroll directly to the bottom.
    const size_t nOldCount = m_messages.size();
    const bool bAppendToEnd = (index >= nOldCount);
    const bool bSelfMessage = (msg.side == ChatMessageSide::kSelf);
    const bool bStickToBottom = m_bAutoScrollToBottom && (IsNearBottom() || (bAppendToEnd && bSelfMessage));
    m_messages.insert(m_messages.begin() + static_cast<std::ptrdiff_t>(index), msg);

    // Insert into the height cache, offset table, and line-break cache together (pad to the pre-insert count first to avoid out-of-range insert)
    if (m_msgHeights.size() < nOldCount) {
        m_msgHeights.resize(nOldCount, -1);
    }
    if (m_msgOffsets.size() < nOldCount) {
        m_msgOffsets.resize(nOldCount, 0);
    }
    if (m_msgLineCache.size() < nOldCount) {
        m_msgLineCache.resize(nOldCount);
    }
    m_msgHeights.insert(m_msgHeights.begin() + static_cast<std::ptrdiff_t>(index), -1);
    m_msgOffsets.insert(m_msgOffsets.begin() + static_cast<std::ptrdiff_t>(index), 0);
    m_msgLineCache.insert(m_msgLineCache.begin() + static_cast<std::ptrdiff_t>(index), LineCache());
    InvalidateLayoutCache();

    // When inserting a message before or within the selection, the selection's message indexes must shift accordingly;
    // otherwise the selection would shift onto a different message (e.g., copying an adjacent one).
    SyncSelectionOnInsert(index);

    // The read position is a "first N messages have been seen" prefix: when inserting a message before it, the prefix length must also increase by 1,
    // otherwise this old message would be treated as unread and the unread count would increase out of nowhere.
    // Note it must be strictly less than: when appending at the end, index == m_nReadPos, and the new message itself is not yet read, so the prefix must not advance.
    if (index < static_cast<size_t>(std::max(0, m_nReadPos))) {
        ++m_nReadPos;
    }

    if (bStickToBottom) {
        // Delay scrolling until the next message loop iteration, when layout is complete and the content height is accurate
        Window* pWindow = GetWindow();
        if (pWindow != nullptr) {
            ChatMessageList* pThis = this;
            GlobalManager::Instance().Thread().PostTask(kThreadUI, [pThis]() {
                // The window may have been destroyed by the time the task runs; do not operate on the control then
                if ((pThis != nullptr) && (pThis->GetWindow() != nullptr) &&
                    !pThis->GetWindow()->IsClosingWnd()) {
                    pThis->ScrollToBottom();
                }
                });
        }
    }
    // When appending at the end while the user is not at the bottom, do not force scrolling: the unread count is derived automatically from the "read position",
    // so no counter needs to be maintained here (see UpdateReadPos / GetUnreadBelowCount).
    Invalidate();
    return msg.id;
}

void ChatMessageList::SyncSelectionOnInsert(size_t nInsertIndex)
{
    if (!m_bHasSelection && !m_bSelecting && !m_bPendingSelect) {
        return;
    }
    if (nInsertIndex <= m_nSelStartIndex) {
        ++m_nSelStartIndex;
    }
    if (nInsertIndex <= m_nSelEndIndex) {
        ++m_nSelEndIndex;
    }
    if (nInsertIndex <= m_nAnchorIndex) {
        ++m_nAnchorIndex;
    }
}

bool ChatMessageList::UpdateMessage(int64_t id, const Message& message)
{
    if (id == 0) {
        return false;
    }
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (m_messages[index].id == id) {
            // Keep the original id and replace all other fields
            Message msg = message;
            msg.id = id;
            m_messages[index] = msg;
            // Invalidate only this message's height cache
            MarkMessageHeightDirty(index);
            return true;
        }
    }
    return false;
}

bool ChatMessageList::RemoveMessage(int64_t id)
{
    if (id == 0) {
        return false;
    }
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (m_messages[index].id == id) {
            m_messages.erase(m_messages.begin() + static_cast<std::ptrdiff_t>(index));
            // Delete from the height cache and offset table together
            if (index < m_msgHeights.size()) {
                m_msgHeights.erase(m_msgHeights.begin() + static_cast<std::ptrdiff_t>(index));
            }
            if (index < m_msgOffsets.size()) {
                m_msgOffsets.erase(m_msgOffsets.begin() + static_cast<std::ptrdiff_t>(index));
            }
            if (index < m_msgLineCache.size()) {
                m_msgLineCache.erase(m_msgLineCache.begin() + static_cast<std::ptrdiff_t>(index));
            }
            // Clear the selection after deletion to avoid stale indexes
            ClearSelection();
            // When deleting an already-seen message, decrement the read prefix length accordingly
            if (static_cast<int32_t>(index) < m_nReadPos) {
                --m_nReadPos;
            }
            InvalidateLayoutCache();
            return true;
        }
    }
    return false;
}

const ChatMessageList::Message* ChatMessageList::GetMessageById(int64_t id) const
{
    if (id == 0) {
        return nullptr;
    }
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (m_messages[index].id == id) {
            return &m_messages[index];
        }
    }
    return nullptr;
}

int64_t ChatMessageList::GenerateMessageId()
{
    static int64_t s_nextId = 1;
    return s_nextId++;
}

void ChatMessageList::ClearMessages()
{
    m_messages.clear();
    m_msgHeights.clear();
    m_msgOffsets.clear();
    m_msgLineCache.clear();
    // After clearing messages, image objects and size caches have no references; release them promptly to avoid steady memory growth over long runs
    m_chatImages.clear();
    m_chatImageSizes.clear();
    m_nLayoutWidth = -1;
    m_nScrollPos = 0;
    m_nContentHeight = 0;
    m_nReadPos = 0;
    m_bPendingClick = false;
    ClearSelection();
    InvalidateLayoutCache();
}

const ChatMessageList::Message* ChatMessageList::GetMessageAt(size_t index) const
{
    if (index >= m_messages.size()) {
        return nullptr;
    }
    return &m_messages[index];
}

void ChatMessageList::ScrollToBottom()
{
    IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
    UpdateScrollRange(pRender);
    // The placeholder height may have just changed, so ScrollBox must recompute the scroll range immediately.
    // Call the base class implementation, bypassing this class's SetPos override to avoid "layout -> resize -> layout" reentrancy.
    const UiRect rc = GetRect();
    if ((rc.Width() > 0) && (rc.Height() > 0)) {
        BaseClass::SetPos(rc);
    }
    // The scroll range is maintained by ScrollBox; scroll directly to the end of the range here
    BaseClass::SetScrollPos(UiSize64(0, BaseClass::GetScrollRange().cy));
    m_nScrollPos = static_cast<int32_t>(BaseClass::GetScrollPos().cy);
    Invalidate();
}

void ChatMessageList::SetChatScrollPos(int32_t nPos)
{
    if (nPos < 0) {
        nPos = 0;
    }
    BaseClass::SetScrollPos(UiSize64(0, nPos));
    m_nScrollPos = static_cast<int32_t>(BaseClass::GetScrollPos().cy);
    Invalidate();
}

int32_t ChatMessageList::GetVisibleHeight() const
{
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    return std::max(0, rc.Height());
}

void ChatMessageList::SetAutoScrollToBottom(bool bAutoScroll)
{
    m_bAutoScrollToBottom = bAutoScroll;
}

bool ChatMessageList::IsNearBottom() const
{
    const int32_t nRange = static_cast<int32_t>(BaseClass::GetScrollRange().cy);
    const int32_t nPos = static_cast<int32_t>(BaseClass::GetScrollPos().cy);
    // Allow some tolerance: scroll positions are integer pixels, so a few pixels of rounding error often occur at the end
    return (nRange - nPos) <= Dpi().GetScaleInt(kNearBottomTolerance);
}

int32_t ChatMessageList::GetUnreadBelowCount() const
{
    // Unread count = number of messages after the read position: treat messages as a "first N seen" prefix,
    // so the unread count depends only on the "read position" and total message count, without drift from missed/extra increments.
    const int32_t nCount = static_cast<int32_t>(m_messages.size());
    const int32_t nReadPos = std::clamp(m_nReadPos, 0, nCount);
    return nCount - nReadPos;
}

void ChatMessageList::ClearUnreadBelowCount()
{
    const int32_t nCount = static_cast<int32_t>(m_messages.size());
    if (m_nReadPos != nCount) {
        m_nReadPos = nCount;
        Invalidate();
    }
}

void ChatMessageList::UpdateReadPos()
{
    const int32_t nCount = static_cast<int32_t>(m_messages.size());
    if (nCount <= 0) {
        m_nReadPos = 0;
        return;
    }
    // Skip the check when layout data is incomplete; compute it on the next paint (after EnsureLayout)
    if (m_bLayoutDirty || (m_msgOffsets.size() != m_messages.size()) ||
        (m_msgHeights.size() != m_messages.size())) {
        return;
    }
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }
    // Position of the viewport bottom in content coordinates, consistent with the clipping range used when painting
    const int32_t nViewBottom = m_nScrollPos + rc.Height();

    int32_t nReadPos = std::clamp(m_nReadPos, 0, nCount);
    while (nReadPos < nCount) {
        const int32_t nHeight = m_msgHeights[nReadPos];
        if (nHeight <= 0) {
            break;
        }
        // A message counts as seen only when it is fully within the viewport; partially visible ones remain unread
        if ((m_msgOffsets[nReadPos] + nHeight) > nViewBottom) {
            break;
        }
        ++nReadPos;
    }
    if (nReadPos != m_nReadPos) {
        // The read position only moves forward, never backward: scrolling up must not make "seen" messages unread again
        m_nReadPos = nReadPos;
    }
}

void ChatMessageList::SetShowNewMessageTip(bool bShow)
{
    if (m_bShowNewMessageTip != bShow) {
        m_bShowNewMessageTip = bShow;
        Invalidate();
    }
}

void ChatMessageList::SetAvatarSize(int32_t nSize)
{
    m_nAvatarSize = nSize;
    InvalidateWidthCache();
}

void ChatMessageList::SetBubbleMaxWidth(int32_t nWidth)
{
    m_nBubbleMaxWidth = nWidth;
    InvalidateWidthCache();
}

void ChatMessageList::SetBubbleRadius(int32_t nRadius)
{
    m_nBubbleRadius = nRadius;
    Invalidate();
}

void ChatMessageList::SetShowTime(bool bShowTime)
{
    m_bShowTime = bShowTime;
    InvalidateLayoutCache();
}

void ChatMessageList::SetImageFolder(const std::string& strFolder)
{
    if (m_strImageFolder == strFolder) {
        return;
    }
    m_strImageFolder = strFolder;
    // The image folder changed, so cached image objects and sizes are no longer valid
    m_chatImages.clear();
    m_chatImageSizes.clear();
    InvalidateWidthCache();
}

void ChatMessageList::SetImageMaxSize(int32_t nWidth, int32_t nHeight)
{
    m_nImageMaxWidth = std::max(0, nWidth);
    m_nImageMaxHeight = std::max(0, nHeight);
    InvalidateWidthCache();
}

void ChatMessageList::SetQuoteTextColor(const std::string& strColor)
{
    m_strQuoteTextColor = strColor;
    Invalidate();
}

void ChatMessageList::SetQuoteBkColor(const std::string& strColor)
{
    m_strQuoteBkColor = strColor;
    Invalidate();
}

void ChatMessageList::SetRecalledTextColor(const std::string& strColor)
{
    m_strRecalledTextColor = strColor;
    Invalidate();
}

void ChatMessageList::SetHighlightColor(const std::string& strColor)
{
    m_strHighlightColor = strColor;
    Invalidate();
}

bool ChatMessageList::RecallMessage(int64_t id, const std::string& strRecallText)
{
    if (id == 0) {
        return false;
    }
    for (size_t nIndex = 0; nIndex < m_messages.size(); ++nIndex) {
        Message& message = m_messages[nIndex];
        if (message.id != id) {
            continue;
        }
        if (message.bRecalled) {
            return true;
        }
        message.bRecalled = true;
        // After recall, original content is no longer shown; only the notice text is kept (provided by the application layer)
        if (!strRecallText.empty()) {
            message.text = strRecallText;
        }
        message.quoteText.clear();
        message.quoteName.clear();
        message.quoteId = 0;
        // Recalled messages do not participate in text selection; line-break results and height must be recomputed
        InvalidateLineCache(nIndex);
        MarkMessageHeightDirty(nIndex);
        InvalidateLayoutCache();
        return true;
    }
    return false;
}

bool ChatMessageList::IsMessageRecalled(int64_t id) const
{
    const Message* pMessage = GetMessageById(id);
    return (pMessage != nullptr) && pMessage->bRecalled;
}

bool ChatMessageList::ScrollToMessage(int64_t id)
{
    const Message* pMessage = GetMessageById(id);
    if (pMessage == nullptr) {
        return false;
    }
    IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
    if (pRender == nullptr) {
        return false;
    }
    if (!EnsureLayout(pRender, CalcContentWidth())) {
        return false;
    }
    size_t nIndex = static_cast<size_t>(pMessage - m_messages.data());
    if ((nIndex >= m_msgOffsets.size()) || (nIndex >= m_msgHeights.size())) {
        return false;
    }
    // Scroll to the message top with a small margin so the message does not touch the control edge
    const int32_t nTarget = std::max(0, m_msgOffsets[nIndex] - Dpi().GetScaleInt(12));
    SetChatScrollPos(nTarget);
    // Briefly highlight the target message so the user can see which one was jumped to
    m_nLocateHighlightId = id;
    m_tpLocateHighlightExpire = std::chrono::steady_clock::now() + std::chrono::milliseconds(1500);
    Invalidate();
    return true;
}

int64_t ChatMessageList::GetMessageIdAtCursor()
{
    if (GetWindow() == nullptr) {
        return 0;
    }
    UiPoint point;
    GetWindow()->GetCursorPos(point);
    if (!ScreenToClient(point)) {
        return 0;
    }
    size_t nIndex = 0;
    ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
    int32_t nCharIndex = -1;
    if (!HitTestMessage(point, nIndex, hitArea, nCharIndex)) {
        return 0;
    }
    if (nIndex >= m_messages.size()) {
        return 0;
    }
    return m_messages[nIndex].id;
}

void ChatMessageList::SetBubbleColor(ChatMessageSide side, const std::string& strColor)
{
    if (side == ChatMessageSide::kSelf) {
        m_strBubbleColorSelf = strColor;
    }
    else if (side == ChatMessageSide::kOther) {
        m_strBubbleColorOther = strColor;
    }
    Invalidate();
}

void ChatMessageList::SetTextColor(ChatMessageSide side, const std::string& strColor)
{
    if (side == ChatMessageSide::kSelf) {
        m_strTextColorSelf = strColor;
    }
    else if (side == ChatMessageSide::kOther) {
        m_strTextColorOther = strColor;
    }
    Invalidate();
}

void ChatMessageList::SetAvatarTextColor(const std::string& strColor)
{
    m_strAvatarTextColor = strColor;
    Invalidate();
}

void ChatMessageList::SetSystemTextColor(const std::string& strColor)
{
    m_strSystemTextColor = strColor;
    Invalidate();
}

void ChatMessageList::SetSelectionBkColor(const std::string& strColor)
{
    m_strSelectionBkColor = strColor;
    Invalidate();
}

void ChatMessageList::SetSelectionTextColor(const std::string& strColor)
{
    m_strSelectionTextColor = strColor;
    Invalidate();
}

void ChatMessageList::SetScrollbarTrackColor(const std::string& strColor)
{
    m_strScrollbarTrackColor = strColor;
    Invalidate();
}

void ChatMessageList::SetScrollbarThumbColor(const std::string& strColor)
{
    m_strScrollbarThumbColor = strColor;
    Invalidate();
}

void ChatMessageList::SetAutoHideScrollbar(bool bAutoHide)
{
    m_bAutoHideScrollbar = bAutoHide;
    ScrollBar* pVScrollBar = GetVScrollBar();
    if (pVScrollBar != nullptr) {
        pVScrollBar->SetAutoHideScroll(bAutoHide);
    }
}

void ChatMessageList::SetEnableSelection(bool bEnable)
{
    m_bEnableSelection = bEnable;
    if (!m_bEnableSelection) {
        ClearSelection();
    }
}

void ChatMessageList::AttachMessageClick(const ChatMessageClickEvent& callback)
{
    m_msgClickCallback = callback;
}

void ChatMessageList::AttachMessageDoubleClick(const ChatMessageActionEvent& callback)
{
    m_msgDoubleClickCallback = callback;
}

void ChatMessageList::AttachMessageRightClick(const ChatMessageActionEvent& callback)
{
    m_msgRightClickCallback = callback;
}

bool ChatMessageList::SetMessageStatus(int64_t id, ChatMessageStatus status)
{
    if (id == 0) {
        return false;
    }
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (m_messages[index].id == id) {
            if (m_messages[index].status != status) {
                m_messages[index].status = status;
                // Status text affects message height; invalidate only this message's height cache
                MarkMessageHeightDirty(index);
            }
            return true;
        }
    }
    return false;
}

bool ChatMessageList::SetMessageStatusAt(size_t index, ChatMessageStatus status)
{
    if (index >= m_messages.size()) {
        return false;
    }
    if (m_messages[index].status != status) {
        m_messages[index].status = status;
        MarkMessageHeightDirty(index);
    }
    return true;
}

ChatMessageStatus ChatMessageList::GetMessageStatus(size_t index) const
{
    if (index >= m_messages.size()) {
        return ChatMessageStatus::kNone;
    }
    return m_messages[index].status;
}

void ChatMessageList::SetStatusText(ChatMessageStatus status, const std::string& strText)
{
    switch (status) {
    case ChatMessageStatus::kSending:
        m_strStatusTextSending = strText;
        break;
    case ChatMessageStatus::kFailed:
        m_strStatusTextFailed = strText;
        break;
    case ChatMessageStatus::kDelivered:
        m_strStatusTextDelivered = strText;
        break;
    case ChatMessageStatus::kRead:
        m_strStatusTextRead = strText;
        break;
    default:
        return;
    }
    // Changes in status text width affect the layout of the status line below the bubble
    InvalidateWidthCache();
}

std::string ChatMessageList::GetStatusText(ChatMessageStatus status) const
{
    // Prefer custom text from the application layer; when unset, use the default text from language resources
    const std::string* pCustomText = nullptr;
    const std::string::value_type* pDefaultId = nullptr;
    switch (status) {
    case ChatMessageStatus::kSending:
        pCustomText = &m_strStatusTextSending;
        pDefaultId = "STRID_PUBLIC_CHAT_STATUS_SENDING";
        break;
    case ChatMessageStatus::kFailed:
        pCustomText = &m_strStatusTextFailed;
        pDefaultId = "STRID_PUBLIC_CHAT_STATUS_FAILED";
        break;
    case ChatMessageStatus::kDelivered:
        pCustomText = &m_strStatusTextDelivered;
        pDefaultId = "STRID_PUBLIC_CHAT_STATUS_DELIVERED";
        break;
    case ChatMessageStatus::kRead:
        pCustomText = &m_strStatusTextRead;
        pDefaultId = "STRID_PUBLIC_CHAT_STATUS_READ";
        break;
    default:
        return std::string();
    }
    if ((pCustomText != nullptr) && !pCustomText->empty()) {
        return *pCustomText;
    }
    if (pDefaultId == nullptr) {
        return std::string();
    }
    return GlobalManager::Instance().Lang().GetStringByID(pDefaultId);
}

std::string ChatMessageList::GetStatusColor(ChatMessageStatus status) const
{
    if (status == ChatMessageStatus::kFailed) {
        return m_strStatusFailedColor;
    }
    return m_strStatusTextColor;
}

void ChatMessageList::SetShowStatus(bool bShowStatus)
{
    if (m_bShowStatus == bShowStatus) {
        return;
    }
    m_bShowStatus = bShowStatus;
    // Status text participates in height calculation; re-measure after the toggle changes
    InvalidateWidthCache();
}

void ChatMessageList::PaintStateImages(IRender* pRender)
{
    BaseClass::PaintStateImages(pRender);
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }
    if (m_messages.empty()) {
        return;
    }

    // Auto-clear the locate highlight after it expires
    if ((m_nLocateHighlightId != 0) && (std::chrono::steady_clock::now() > m_tpLocateHighlightExpire)) {
        m_nLocateHighlightId = 0;
    }

    // Content width always reserves scroll bar width (see the note in CalcContentWidth)
    const int32_t nContentWidth = CalcContentWidth();
    if (nContentWidth <= 0) {
        return;
    }
    // Update the scroll range (rebuilds message heights and offset table as needed internally)
    UpdateScrollRange(pRender);
    if ((m_msgOffsets.size() != m_messages.size()) || (m_msgHeights.size() != m_messages.size())) {
        return;
    }
    // Layout data was just rebuilt; only now can we determine which messages have entered the viewport
    UpdateReadPos();

    const UiRect rcContent(rc.left, rc.top, rc.left + nContentWidth, rc.bottom);
    // Clip to the control area to prevent messages from drawing outside bounds
    std::unique_ptr<AutoClip> spClip = CreateRectClip(pRender, rc, true);

    const int32_t nViewTop = m_nScrollPos;
    const int32_t nViewBottom = m_nScrollPos + rc.Height();
    const int32_t nContentTop = rc.top - m_nScrollPos;
    const int32_t nDividerHeight = Dpi().GetScaleInt(kTimeDividerHeight);

    // Binary search for the first visible message and paint only the visible range, avoiding a full traversal each frame for long lists
    size_t index = FindFirstVisibleIndex(nViewTop);
    for (; index < m_messages.size(); ++index) {
        if (m_msgOffsets[index] >= nViewBottom) {
            break;
        }
        const Message& message = m_messages[index];
        if (IsTimeDividerShown(index)) {
            const int32_t nDividerTop = nContentTop + m_msgOffsets[index] - nDividerHeight;
            PaintTimeDivider(pRender, message.time,
                             UiRect(rcContent.left, nDividerTop, rcContent.right, nDividerTop + nDividerHeight));
        }
        const int32_t nTop = nContentTop + m_msgOffsets[index];
        const UiRect rcMessage(rcContent.left, nTop, rcContent.right, nTop + m_msgHeights[index]);
        PaintMessage(pRender, index, message, rcMessage);
    }

    // Draw the "back to latest message" tip on the top layer
    PaintNewMessageTip(pRender);
    spClip.reset();
}

bool ChatMessageList::CalcBubbleLayout(IRender* pRender, const Message& message, const UiRect& rcMessage,
                                       BubbleLayout& layout, size_t nMessageIndex)
{
    layout = BubbleLayout();
    if (pRender == nullptr) {
        return false;
    }

    const int32_t nAvatarSize = Dpi().GetScaleInt(m_nAvatarSize);
    const int32_t nPadH = Dpi().GetScaleInt(m_nBubblePaddingH);
    const int32_t nPadV = Dpi().GetScaleInt(m_nBubblePaddingV);
    const int32_t nGap = Dpi().GetScaleInt(10);

    // Maximum bubble width
    const int32_t nMaxBubbleWidth = CalcMaxBubbleWidth(rcMessage.Width());
    const int32_t nMaxTextWidth = std::max(1, nMaxBubbleWidth - 2 * nPadH);

    // Message form: quote block, image message, recalled message
    layout.bRecalled = message.bRecalled;
    layout.bHasQuote = !message.quoteText.empty() && !message.bRecalled;
    layout.bHasImage = (message.type == ChatMessageType::kImage) &&
                       !message.imagePath.empty() && !message.bRecalled;

    int32_t nTextWidth = 0;
    int32_t nTextHeight = 0;
    int32_t nBubbleWidth = 0;
    int32_t nBubbleHeight = 0;
    if (layout.bHasImage) {
        // Image message: the bubble is the image itself (no extra bubble padding for the image)
        const UiSize imgSize = GetChatImageSize(message);
        nTextWidth = imgSize.cx;
        nTextHeight = imgSize.cy;
        nBubbleWidth = imgSize.cx;
        nBubbleHeight = imgSize.cy;
        layout.nLineHeight = 0;
    }
    else {
        // Text width: the smaller of natural width and maximum width
        nTextWidth = MeasureNaturalTextWidth(pRender, message.text, m_strTextFont);
        if (nTextWidth > nMaxTextWidth) {
            nTextWidth = nMaxTextWidth;
        }
        if (nTextWidth < 1) {
            nTextWidth = 1;
        }

        // Wrap by text width: painting, selection highlight, and hit testing all reuse these line data,
        // avoiding mismatches between text and highlight boxes from three separate line-break calculations.
        // Line-break results for the same message at the same text width are cached,
        // otherwise every visible message would redo O(log n) text measurements every frame while scrolling.
        LineCache* pLineCache = (nMessageIndex < m_msgLineCache.size()) ? &m_msgLineCache[nMessageIndex] : nullptr;
        if ((pLineCache != nullptr) && (pLineCache->nMaxTextWidth == nTextWidth) && (pLineCache->nLineHeight > 0)) {
            // Reference cached line data directly to avoid allocating and copying a line array per visible message every frame
            layout.pCachedLines = &pLineCache->lines;
            layout.nLineHeight = pLineCache->nLineHeight;
        }
        else {
            WrapTextLines(pRender, message.text, nTextWidth, m_strTextFont, layout.lines);
            layout.nLineHeight = GetTextLineHeight(pRender, m_strTextFont);
            if (pLineCache != nullptr) {
                pLineCache->nMaxTextWidth = nTextWidth;
                pLineCache->nLineHeight = layout.nLineHeight;
                pLineCache->lines = layout.lines;
            }
        }
        nTextHeight = static_cast<int32_t>(layout.GetLines().size()) * layout.nLineHeight;
        nBubbleWidth = nTextWidth + 2 * nPadH;
        nBubbleHeight = nTextHeight + 2 * nPadV;
    }

    // Quote block: at the top inside the bubble, with a single-line summary height
    int32_t nQuoteHeight = 0;
    if (layout.bHasQuote) {
        nQuoteHeight = GetTextLineHeight(pRender, m_strTimeFont) + 2 * Dpi().GetScaleInt(kQuotePadV);
        nBubbleHeight += nQuoteHeight + Dpi().GetScaleInt(kQuoteGap);
    }

    // Bubble horizontal position: self on the right, other on the left
    int32_t nBubbleLeft = rcMessage.left;
    if (message.side == ChatMessageSide::kSelf) {
        nBubbleLeft = rcMessage.right - nAvatarSize - nGap - nBubbleWidth;
    }
    else {
        nBubbleLeft = rcMessage.left + nAvatarSize + nGap;
    }

    layout.rcBubble = UiRect(nBubbleLeft, rcMessage.top, nBubbleLeft + nBubbleWidth, rcMessage.top + nBubbleHeight);
    if (layout.bHasImage) {
        // Image message: the entire bubble is the image area
        layout.rcImage = layout.rcBubble;
        layout.rcText = layout.rcBubble;
    }
    else {
        int32_t nContentTop = layout.rcBubble.top + nPadV;
        if (layout.bHasQuote) {
            layout.rcQuote = UiRect(layout.rcBubble.left + nPadH, nContentTop,
                                    layout.rcBubble.right - nPadH, nContentTop + nQuoteHeight);
            nContentTop = layout.rcQuote.bottom + Dpi().GetScaleInt(kQuoteGap);
        }
        layout.rcText = UiRect(layout.rcBubble.left + nPadH, nContentTop,
                               layout.rcBubble.right - nPadH, nContentTop + nTextHeight);
    }
    // Avatar position: self on the right, other on the left
    if (message.side == ChatMessageSide::kSelf) {
        layout.rcAvatar = UiRect(rcMessage.right - nAvatarSize, rcMessage.top,
                                  rcMessage.right, rcMessage.top + nAvatarSize);
    }
    else {
        layout.rcAvatar = UiRect(rcMessage.left, rcMessage.top,
                                  rcMessage.left + nAvatarSize, rcMessage.top + nAvatarSize);
    }
    layout.nTextWidth = nTextWidth;
    layout.nTextHeight = nTextHeight;

    // Status text: shown only for messages sent by self, drawn below the bubble and aligned to its right edge
    layout.bShowStatus = false;
    if (m_bShowStatus && (message.side == ChatMessageSide::kSelf) &&
        (message.status != ChatMessageStatus::kNone)) {
        const std::string strStatus = GetStatusText(message.status);
        if (!strStatus.empty()) {
            const int32_t nStatusWidth = MeasureNaturalTextWidth(pRender, strStatus, m_strStatusFont);
            if (nStatusWidth > 0) {
                const int32_t nStatusHeight = MeasureTextHeight(pRender, strStatus, nStatusWidth, m_strStatusFont);
                if (nStatusHeight > 0) {
                    const int32_t nStatusGap = Dpi().GetScaleInt(kStatusGap);
                    layout.rcStatus = UiRect(layout.rcBubble.right - nStatusWidth,
                                             layout.rcBubble.bottom + nStatusGap,
                                             layout.rcBubble.right,
                                             layout.rcBubble.bottom + nStatusGap + nStatusHeight);
                    layout.bShowStatus = true;
                }
            }
        }
    }
    layout.bValid = true;
    return true;
}

int32_t ChatMessageList::CalcMaxBubbleWidth(int32_t nContentWidth) const
{
    const int32_t nAvatarSize = Dpi().GetScaleInt(m_nAvatarSize);
    const int32_t nGap = Dpi().GetScaleInt(10);
    int32_t nMaxBubbleWidth = Dpi().GetScaleInt(m_nBubbleMaxWidth);
    // Constrained by control width (minus avatar, gaps, and margins)
    const int32_t nAvailable = nContentWidth - nAvatarSize - nGap - Dpi().GetScaleInt(24);
    if (nMaxBubbleWidth > nAvailable) {
        nMaxBubbleWidth = std::max(nAvailable, Dpi().GetScaleInt(80));
    }
    return std::max(nMaxBubbleWidth, Dpi().GetScaleInt(40));
}

int32_t ChatMessageList::MeasureNaturalTextWidth(IRender* pRender, const std::string& strText,
                                                  const std::string& strFontId) const
{
    if ((pRender == nullptr) || strText.empty()) {
        return 0;
    }
    MeasureStringParam measureParam;
    measureParam.pFont = GetIFontById(strFontId);
    measureParam.uFormat = TEXT_SINGLELINE;
    return pRender->MeasureString(strText, measureParam).Width();
}

int32_t ChatMessageList::CalcMessageHeight(IRender* pRender, const Message& message, int32_t nContentWidth,
                                          size_t nMessageIndex)
{
    if (pRender == nullptr) {
        return 0;
    }
    if (message.side == ChatMessageSide::kSystem || message.type == ChatMessageType::kSystem) {
        // System notice: single line of small text
        return MeasureTextHeight(pRender, message.text, nContentWidth, m_strTimeFont);
    }

    const int32_t nAvatarSize = Dpi().GetScaleInt(m_nAvatarSize);
    UiRect rcMessage(0, 0, nContentWidth, 0);
    BubbleLayout layout;
    if (!CalcBubbleLayout(pRender, message, rcMessage, layout, nMessageIndex)) {
        return nAvatarSize;
    }
    int32_t nHeight = std::max(nAvatarSize, layout.rcBubble.Height());
    if (layout.bShowStatus) {
        // Status text is below the bubble, so message height must extend to the bottom of the status line
        nHeight = std::max(nHeight, layout.rcStatus.bottom - rcMessage.top);
    }
    return nHeight;
}

int32_t ChatMessageList::CalcContentWidth() const
{
    return CalcContentWidthFor(GetRect());
}

int32_t ChatMessageList::CalcContentWidthFor(const UiRect& rcControl) const
{
    UiRect rc = rcControl;
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    int32_t nWidth = rc.Width();
    // Always reserve scroll bar width to prevent content width from jumping when the scroll bar appears/disappears
    ScrollBar* pVScrollBar = const_cast<ChatMessageList*>(this)->GetVScrollBar();
    if ((pVScrollBar != nullptr) && !GetScrollBarFloat()) {
        nWidth -= pVScrollBar->GetFixedWidth().GetInt32();
    }
    // Leave a gap between bubbles and the scroll bar; otherwise bubbles press against it and look too crowded
    nWidth -= Dpi().GetScaleInt(kContentScrollbarGap);
    return std::max(0, nWidth);
}

void ChatMessageList::UpdateScrollRange(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    // Content width always reserves scroll bar width.
    // Note: do not use ScrollBar::IsValid() here to decide whether to subtract it - IsValid depends on the scroll range,
    // the scroll range depends on content height, and content height depends on content width, creating a circular dependency
    // that makes the width jump repeatedly and invalidates caches. Always reserve it here so the width stays constant.
    const int32_t nContentWidth = CalcContentWidth();
    if (nContentWidth <= 0) {
        return;
    }

    // Compute heights and offsets lazily: when width and messages are unchanged, reuse the cache directly
    if (!EnsureLayout(pRender, nContentWidth)) {
        return;
    }

    // Only sync the placeholder height. Scroll range and thumb position are derived uniformly by ScrollBox from the placeholder control;
    // do not set them manually here, to avoid two range sources overriding each other and desynchronizing the thumb from the content.
    UpdateContentPlaceholder(m_nContentHeight);

    // The framework may have clamped the scroll position; the custom-drawn offset follows it
    const int32_t nScrollPos = static_cast<int32_t>(BaseClass::GetScrollPos().cy);
    if (nScrollPos != m_nScrollPos) {
        m_nScrollPos = nScrollPos;
    }
}

void ChatMessageList::PaintMessage(IRender* pRender, size_t nMessageIndex, const Message& message,
                                   const UiRect& rcMessage)
{
    if (message.side == ChatMessageSide::kSystem || message.type == ChatMessageType::kSystem) {
        // System notice: centered small text
        UiRect rcText = rcMessage;
        DrawChatText(pRender, message.text, rcText, TEXT_HCENTER | TEXT_VCENTER | TEXT_SINGLELINE,
                     m_strSystemTextColor, m_strTimeFont);
        return;
    }

    BubbleLayout layout;
    if (!CalcBubbleLayout(pRender, message, rcMessage, layout, nMessageIndex)) {
        return;
    }

    // Avatar: draw the image when available
    if (!message.avatarImage.empty()) {
        PaintAvatarImage(pRender, layout.rcAvatar, message);
    }
    else {
        PaintAvatar(pRender, layout.rcAvatar, message.avatarText);
    }

    if (layout.bHasImage) {
        // Image message: do not draw a bubble background; draw the image directly
        PaintChatImage(pRender, message, layout);
        return;
    }

    if (layout.bRecalled) {
        // Recalled message: do not draw a bubble background; show the notice in gray text only
        DrawChatText(pRender, message.text, layout.rcText,
                     TEXT_LEFT | TEXT_TOP | TEXT_SINGLELINE, m_strRecalledTextColor, m_strTextFont);
        return;
    }

    // Bubble background color
    UiColor colorBubble = GetUiColor(message.side == ChatMessageSide::kSelf ?
                                     m_strBubbleColorSelf : m_strBubbleColorOther);
    if (colorBubble.IsEmpty()) {
        colorBubble = UiColor(0xFFFFFFFF);
    }
    const int32_t nRadius = Dpi().GetScaleInt(m_nBubbleRadius);
    pRender->FillRoundRect(UiRectF(static_cast<float>(layout.rcBubble.left), static_cast<float>(layout.rcBubble.top),
                                   static_cast<float>(layout.rcBubble.right), static_cast<float>(layout.rcBubble.bottom)),
                            static_cast<float>(nRadius), static_cast<float>(nRadius), colorBubble);

    // Quote block: at the top inside the bubble
    if (layout.bHasQuote) {
        PaintQuote(pRender, message, layout);
    }

    // Selection background: must be drawn above the bubble background, otherwise the bubble would cover it
    PaintSelection(pRender, nMessageIndex, layout);

    // Bubble text: selected part is drawn separately in the selected text color
    std::string strTextColor = (message.side == ChatMessageSide::kSelf) ?
                           m_strTextColorSelf : m_strTextColorOther;
    DrawMessageText(pRender, nMessageIndex, message, layout, strTextColor);

    // Locate highlight: briefly stroke the message when jumping to it
    if (message.id == m_nLocateHighlightId) {
        UiColor colorHighlight = GetUiColor(m_strHighlightColor);
        if (!colorHighlight.IsEmpty()) {
            const float fWidth = static_cast<float>(Dpi().GetScaleInt(2));
            pRender->DrawRoundRect(UiRectF(static_cast<float>(layout.rcBubble.left),
                                       static_cast<float>(layout.rcBubble.top),
                                       static_cast<float>(layout.rcBubble.right),
                                       static_cast<float>(layout.rcBubble.bottom)),
                                  static_cast<float>(nRadius), static_cast<float>(nRadius),
                                  colorHighlight, fWidth);
        }
    }

    // Status text: sending / send failed / delivered / read
    if (layout.bShowStatus) {
        PaintStatus(pRender, message, layout);
    }
}

void ChatMessageList::PaintStatus(IRender* pRender, const Message& message, const BubbleLayout& layout)
{
    if (!layout.bShowStatus) {
        return;
    }
    const std::string strStatus = GetStatusText(message.status);
    if (strStatus.empty()) {
        return;
    }
    DrawChatText(pRender, strStatus, layout.rcStatus,
                 TEXT_RIGHT | TEXT_TOP | TEXT_SINGLELINE, GetStatusColor(message.status), m_strStatusFont);
}

void ChatMessageList::DrawMessageText(IRender* pRender, size_t nMessageIndex, const Message& message,
                                       const BubbleLayout& layout, const std::string& strTextColor)
{
    const std::string& strText = message.text;
    if (strText.empty() || layout.GetLines().empty() || (layout.nLineHeight <= 0)) {
        return;
    }
    const int32_t nTextLen = static_cast<int32_t>(strText.length());

    // Selected character range within this message (treated as empty when nothing is selected)
    bool bHasSel = m_bHasSelection && (nMessageIndex >= m_nSelStartIndex) && (nMessageIndex <= m_nSelEndIndex);
    int32_t nSelStart = nTextLen;
    int32_t nSelEnd = nTextLen;
    if (bHasSel) {
        nSelStart = (nMessageIndex == m_nSelStartIndex) ? std::max(0, m_nSelStartChar) : 0;
        nSelEnd = (nMessageIndex == m_nSelEndIndex) ? std::min(nTextLen, m_nSelEndChar) : nTextLen;
        bHasSel = (nSelEnd > nSelStart);
    }

    // Draw line by line: the leading and trailing segments use normal text color, the selected segment uses selected text color.
    // Note: must draw line by line; do not draw the entire text as a single line, or multi-line text will be garbled.
    const int32_t nLineCount = static_cast<int32_t>(layout.GetLines().size());
    for (int32_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        const TextLine& line = layout.GetLines()[nLineIndex];
        if (line.nEnd <= line.nStart) {
            continue;
        }
        const int32_t nTop = layout.rcText.top + nLineIndex * layout.nLineHeight;
        const UiRect rcLine(layout.rcText.left, nTop, layout.rcText.right, nTop + layout.nLineHeight);

        // Intersection of this line with the selection
        const int32_t nLineSelStart = bHasSel ? std::max(line.nStart, nSelStart) : line.nEnd;
        const int32_t nLineSelEnd = bHasSel ? std::min(line.nEnd, nSelEnd) : line.nEnd;
        if (nLineSelEnd <= nLineSelStart) {
            DrawChatText(pRender, strText.substr(static_cast<size_t>(line.nStart),
                                                 static_cast<size_t>(line.nEnd - line.nStart)),
                         rcLine, TEXT_LEFT | TEXT_TOP | TEXT_SINGLELINE, strTextColor, m_strTextFont);
            continue;
        }

        const int32_t nX1 = MeasureTextRangeWidth(pRender, strText, line.nStart, nLineSelStart, m_strTextFont);
        const int32_t nX2 = MeasureTextRangeWidth(pRender, strText, line.nStart, nLineSelEnd, m_strTextFont);

        // Segment before selection (normal color)
        if (nLineSelStart > line.nStart) {
            UiRect rcHead = rcLine;
            rcHead.right = rcHead.left + nX1;
            DrawChatText(pRender, strText.substr(static_cast<size_t>(line.nStart),
                                                 static_cast<size_t>(nLineSelStart - line.nStart)),
                         rcHead, TEXT_LEFT | TEXT_TOP | TEXT_SINGLELINE, strTextColor, m_strTextFont);
        }
        // Selected segment (selected text color)
        {
            const UiRect rcSel(rcLine.left + nX1, rcLine.top, rcLine.left + nX2 + 1, rcLine.bottom);
            DrawChatText(pRender, strText.substr(static_cast<size_t>(nLineSelStart),
                                                 static_cast<size_t>(nLineSelEnd - nLineSelStart)),
                         rcSel, TEXT_LEFT | TEXT_TOP | TEXT_SINGLELINE,
                         m_strSelectionTextColor, m_strTextFont);
        }
        // Segment after selection (normal color)
        if (nLineSelEnd < line.nEnd) {
            const UiRect rcTail(rcLine.left + nX2, rcLine.top, rcLine.right, rcLine.bottom);
            DrawChatText(pRender, strText.substr(static_cast<size_t>(nLineSelEnd),
                                                 static_cast<size_t>(line.nEnd - nLineSelEnd)),
                         rcTail, TEXT_LEFT | TEXT_TOP | TEXT_SINGLELINE, strTextColor, m_strTextFont);
        }
    }
}

void ChatMessageList::PaintSelection(IRender* pRender, size_t nMessageIndex, const BubbleLayout& layout)
{
    if (!m_bHasSelection || !layout.bValid || layout.GetLines().empty() || (layout.nLineHeight <= 0)) {
        return;
    }
    if ((nMessageIndex < m_nSelStartIndex) || (nMessageIndex > m_nSelEndIndex)) {
        return;
    }

    // Selected character range within the current message
    const std::string& strText = m_messages[nMessageIndex].text;
    const int32_t nTextLen = static_cast<int32_t>(strText.length());
    int32_t nStart = (nMessageIndex == m_nSelStartIndex) ? m_nSelStartChar : 0;
    int32_t nEnd = (nMessageIndex == m_nSelEndIndex) ? m_nSelEndChar : nTextLen;
    nStart = std::max(0, nStart);
    nEnd = std::min(nTextLen, nEnd);
    if (nStart >= nEnd) {
        return;
    }

    UiColor colorBk = GetUiColor(m_strSelectionBkColor);
    if (colorBk.IsEmpty()) {
        colorBk = UiColor(0xFF3399FF);
    }

    // Draw highlight backgrounds line by line: line data is shared with text drawing via layout.GetLines(),
    // so highlight boxes align strictly with text lines without crossing lines or spilling outside the bubble.
    const int32_t nLineCount = static_cast<int32_t>(layout.GetLines().size());
    for (int32_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        const TextLine& line = layout.GetLines()[nLineIndex];
        const int32_t nLineSelStart = std::max(line.nStart, nStart);
        const int32_t nLineSelEnd = std::min(line.nEnd, nEnd);
        if (nLineSelEnd <= nLineSelStart) {
            continue;
        }
        const int32_t nX1 = MeasureTextRangeWidth(pRender, strText, line.nStart, nLineSelStart, m_strTextFont);
        const int32_t nX2 = MeasureTextRangeWidth(pRender, strText, line.nStart, nLineSelEnd, m_strTextFont);
        const int32_t nTop = layout.rcText.top + nLineIndex * layout.nLineHeight;
        const UiRectF rcSel(static_cast<float>(layout.rcText.left + nX1), static_cast<float>(nTop),
                            static_cast<float>(layout.rcText.left + nX2), static_cast<float>(nTop + layout.nLineHeight));
        pRender->FillRect(rcSel, colorBk);
    }
}

void ChatMessageList::PaintTimeDivider(IRender* pRender, const std::string& strTime, const UiRect& rcDivider)
{
    if (strTime.empty()) {
        return;
    }
    DrawChatText(pRender, strTime, rcDivider, TEXT_HCENTER | TEXT_VCENTER | TEXT_SINGLELINE,
                 m_strSystemTextColor, m_strTimeFont);
}

std::string ChatMessageList::GetNewMessageTipText() const
{
    if (GetUnreadBelowCount() <= 0) {
        return std::string();
    }
    // The text template comes from language resources; %d is replaced with the unread count
    std::string strTemplate = GlobalManager::Instance().Lang().GetStringByID("STRID_PUBLIC_CHAT_NEW_MESSAGES").c_str();
    if (strTemplate.empty()) {
        strTemplate = "New messages: %d";
    }
    const std::string strText = StringUtil::Printf(strTemplate.c_str(), static_cast<int>(GetUnreadBelowCount()));
    return strText;
}

UiRect ChatMessageList::GetNewMessageTipRect(IRender* pRender)
{
    if (!m_bShowNewMessageTip || (GetUnreadBelowCount() <= 0) || (pRender == nullptr)) {
        return UiRect();
    }
    const std::string strText = GetNewMessageTipText();
    if (strText.empty()) {
        return UiRect();
    }
    const int32_t nTextWidth = MeasureNaturalTextWidth(pRender, strText, m_strStatusFont);
    const int32_t nTextHeight = MeasureTextHeight(pRender, strText, nTextWidth, m_strStatusFont);
    if ((nTextWidth <= 0) || (nTextHeight <= 0)) {
        return UiRect();
    }

    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return UiRect();
    }
    const int32_t nPadH = Dpi().GetScaleInt(kNewMessageTipPaddingH);
    const int32_t nPadV = Dpi().GetScaleInt(kNewMessageTipPaddingV);
    const int32_t nTipWidth = nTextWidth + 2 * nPadH;
    const int32_t nTipHeight = nTextHeight + 2 * nPadV;

    // Horizontally centered in the content area, vertically near the bottom of the control
    const int32_t nContentWidth = CalcContentWidth();
    int32_t nLeft = rc.left + (std::max(0, nContentWidth) - nTipWidth) / 2;
    if (nLeft < rc.left) {
        nLeft = rc.left;
    }
    const int32_t nBottomMargin = Dpi().GetScaleInt(kNewMessageTipMargin);
    int32_t nTop = rc.bottom - nBottomMargin - nTipHeight;
    if (nTop < rc.top) {
        nTop = rc.top;
    }
    return UiRect(nLeft, nTop, nLeft + nTipWidth, nTop + nTipHeight);
}

void ChatMessageList::PaintNewMessageTip(IRender* pRender)
{
    const UiRect rcTip = GetNewMessageTipRect(pRender);
    if (rcTip.IsEmpty()) {
        return;
    }
    const std::string strText = GetNewMessageTipText();
    if (strText.empty()) {
        return;
    }
    // The tip floats over message content, so its background must not match the bubble color (self bubbles use color_accent,
    // and an accent color would make the pill blend into the bubble); use neutral dark gray + white text so it is readable in both light and dark themes.
    UiColor colorBk = GetUiColor("color_gray_dark");
    if (colorBk.IsEmpty()) {
        colorBk = UiColor(0xFF4D4D4D);
    }
    // Pill shape: corner radius is half the height
    const float fRadius = static_cast<float>(rcTip.Height()) / 2.0f;
    pRender->FillRoundRect(UiRectF(static_cast<float>(rcTip.left), static_cast<float>(rcTip.top),
                                   static_cast<float>(rcTip.right), static_cast<float>(rcTip.bottom)),
                            fRadius, fRadius, colorBk);
    DrawChatText(pRender, strText, rcTip, TEXT_HCENTER | TEXT_VCENTER | TEXT_SINGLELINE,
                 "color_white", m_strStatusFont);
}

void ChatMessageList::PaintAvatar(IRender* pRender, const UiRect& rcAvatar, const std::string& strText)
{
    if (rcAvatar.Width() <= 0 || rcAvatar.Height() <= 0) {
        return;
    }
    UiColor colorAvatar = GetAvatarColor(strText);
    // Circular avatar: draw centered on the rectangle center
    const UiPointF ptCenter(static_cast<float>((rcAvatar.left + rcAvatar.right) / 2),
                            static_cast<float>((rcAvatar.top + rcAvatar.bottom) / 2));
    const float fRadius = static_cast<float>(rcAvatar.Width()) / 2.0f;
    pRender->FillCircle(ptCenter, fRadius, colorAvatar);

    if (strText.empty()) {
        return;
    }
    // Draw the first character at the center of the circle
    const std::string strOne = strText.substr(0, 1);
    UiColor colorText = GetUiColor(m_strAvatarTextColor);
    if (colorText.IsEmpty()) {
        colorText = UiColor(0xFFFFFFFF);
    }
    DrawChatText(pRender, strOne, rcAvatar, TEXT_HCENTER | TEXT_VCENTER | TEXT_SINGLELINE,
                 m_strAvatarTextColor, m_strAvatarFont);
}

UiColor ChatMessageList::GetAvatarColor(const std::string& strText) const
{
    // Generate a stable color from the text content so the same person always gets the same color
    static const UiColor s_colors[] = {
        UiColor(0xFF5B9BF8), UiColor(0xFF7ED3A0), UiColor(0xFFF5A623),
        UiColor(0xFFB07CE8), UiColor(0xFFEB6F6F), UiColor(0xFF3BC9DB),
        UiColor(0xFFF08A5D), UiColor(0xFF8C9EFF)
    };
    if (strText.empty()) {
        return s_colors[0];
    }
    uint32_t uHash = 0;
    for (size_t i = 0; i < strText.length(); ++i) {
        uHash = uHash * 31 + static_cast<uint32_t>(strText[i]);
    }
    return s_colors[uHash % (sizeof(s_colors) / sizeof(s_colors[0]))];
}

void ChatMessageList::PaintAvatarImage(IRender* pRender, const UiRect& rcAvatar, const Message& message)
{
    std::shared_ptr<Image> pImage = GetChatImage(message.avatarImage);
    if (pImage == nullptr) {
        // Fall back to a text avatar if image loading fails
        PaintAvatar(pRender, rcAvatar, message.avatarText);
        return;
    }
    pImage->SetDrawDestRect(rcAvatar);
    UiRect rcSource, rcSourceCorners;
    PrepareImageSource(pImage, rcSource);
    bool bDecodeError = false;
    std::shared_ptr<IBitmap> pBitmap = pImage->GetCurrentBitmap(true, rcAvatar, rcSource, rcSourceCorners,
                                                                 &bDecodeError);
    if (pBitmap == nullptr) {
        PaintAvatar(pRender, rcAvatar, message.avatarText);
        return;
    }
    ImageDrawParam drawParam;
    drawParam.rcPaint = GetRect();
    pRender->DrawImage(pBitmap.get(), rcAvatar, rcSource, drawParam);
}

void ChatMessageList::PaintQuote(IRender* pRender, const Message& message, const BubbleLayout& layout)
{
    if (!layout.bHasQuote) {
        return;
    }
    // Quote block background color
    UiColor colorBk = GetUiColor(m_strQuoteBkColor);
    if (!colorBk.IsEmpty()) {
        const int32_t nRadius = Dpi().GetScaleInt(4);
        pRender->FillRoundRect(UiRectF(static_cast<float>(layout.rcQuote.left), static_cast<float>(layout.rcQuote.top),
                                       static_cast<float>(layout.rcQuote.right), static_cast<float>(layout.rcQuote.bottom)),
                                static_cast<float>(nRadius), static_cast<float>(nRadius), colorBk);
    }
    // Left vertical bar
    const int32_t nBarWidth = Dpi().GetScaleInt(kQuoteBarWidth);
    UiColor colorBar = GetUiColor(m_strQuoteTextColor);
    if (colorBar.IsEmpty()) {
        colorBar = UiColor(0xFF999999);
    }
    pRender->FillRect(UiRectF(static_cast<float>(layout.rcQuote.left), static_cast<float>(layout.rcQuote.top),
                              static_cast<float>(layout.rcQuote.left + nBarWidth),
                              static_cast<float>(layout.rcQuote.bottom)), colorBar);

    // Summary text: "nickname: content", ellipsized when exceeding width
    const int32_t nTextLeft = layout.rcQuote.left + nBarWidth + Dpi().GetScaleInt(6);
    UiRect rcText(layout.rcQuote.left, layout.rcQuote.top, layout.rcQuote.right, layout.rcQuote.bottom);
    rcText.left = nTextLeft;
    std::string strQuote = message.quoteText;
    if (!message.quoteName.empty()) {
        strQuote = message.quoteName + ": " + strQuote;
    }
    DrawChatText(pRender, strQuote, rcText, TEXT_LEFT | TEXT_VCENTER | TEXT_SINGLELINE | TEXT_END_ELLIPSIS,
                 m_strQuoteTextColor, m_strTimeFont);
}

void ChatMessageList::PaintChatImage(IRender* pRender, const Message& message, const BubbleLayout& layout)
{
    if (!layout.bHasImage) {
        return;
    }
    std::shared_ptr<Image> pImage = GetChatImage(message.imagePath);
    if (pImage == nullptr) {
        // Draw a placeholder box if image loading fails to avoid a blank message area
        UiColor colorBk = GetUiColor(m_strBubbleColorOther);
        if (colorBk.IsEmpty()) {
            colorBk = UiColor(0xFFFFFFFF);
        }
        pRender->FillRoundRect(UiRectF(static_cast<float>(layout.rcImage.left), static_cast<float>(layout.rcImage.top),
                                       static_cast<float>(layout.rcImage.right), static_cast<float>(layout.rcImage.bottom)),
                                static_cast<float>(Dpi().GetScaleInt(m_nBubbleRadius)),
                                static_cast<float>(Dpi().GetScaleInt(m_nBubbleRadius)), colorBk);
        return;
    }
    pImage->SetDrawDestRect(layout.rcImage);
    UiRect rcSource, rcSourceCorners;
    PrepareImageSource(pImage, rcSource);
    bool bDecodeError = false;
    std::shared_ptr<IBitmap> pBitmap = pImage->GetCurrentBitmap(true, layout.rcImage, rcSource, rcSourceCorners,
                                                                 &bDecodeError);
    if (pBitmap == nullptr) {
        return;
    }
    ImageDrawParam drawParam;
    drawParam.rcPaint = GetRect();
    pRender->DrawImage(pBitmap.get(), layout.rcImage, rcSource, drawParam);
}

std::string ChatMessageList::GetChatImagePath(const std::string& strPath) const
{
    if (strPath.empty() || m_strImageFolder.empty()) {
        return strPath;
    }
    // Use absolute paths directly
    if ((strPath.length() > 1) && ((strPath[1] == ':') || (strPath[0] == '/') ||
                                    (strPath[0] == '\\'))) {
        return strPath;
    }
    std::string strFullPath = m_strImageFolder;
    if (!strFullPath.empty() && (strFullPath[strFullPath.length() - 1] != '/') &&
        (strFullPath[strFullPath.length() - 1] != '\\')) {
        strFullPath += "/";
    }
    strFullPath += strPath;
    return strFullPath;
}

std::shared_ptr<Image> ChatMessageList::GetChatImage(const std::string& strPath)
{
    if (strPath.empty()) {
        return nullptr;
    }
    const std::string strFullPath = GetChatImagePath(strPath);
    if (strFullPath.empty()) {
        return nullptr;
    }
    auto it = m_chatImages.find(strFullPath);
    if (it != m_chatImages.end()) {
        return it->second;
    }
    std::shared_ptr<Image> pImage = std::make_shared<Image>();
    pImage->SetControl(this);
    pImage->SetImageString(strFullPath, Dpi());
    // Image info enters the global cache, so repeated loads do not re-decode
    LoadImageInfo(*pImage, true);
    m_chatImages[strFullPath] = pImage;
    return pImage;
}

void ChatMessageList::PrepareImageSource(const std::shared_ptr<Image>& pImage, UiRect& rcSource)
{
    rcSource = UiRect();
    if (pImage == nullptr) {
        return;
    }
    std::shared_ptr<ImageInfo> pImageInfo = pImage->GetImageInfo();
    if (pImageInfo == nullptr) {
        return;
    }
    // Image::GetCurrentBitmap requires a non-empty source region; otherwise it returns nullptr
    const int32_t nWidth = pImageInfo->GetWidth();
    const int32_t nHeight = pImageInfo->GetHeight();
    if ((nWidth > 0) && (nHeight > 0)) {
        rcSource = UiRect(0, 0, nWidth, nHeight);
    }
}

UiSize ChatMessageList::GetChatImageSize(const Message& message)
{
    const int32_t nMaxWidth = Dpi().GetScaleInt(m_nImageMaxWidth);
    const int32_t nMaxHeight = Dpi().GetScaleInt(m_nImageMaxHeight);
    int32_t nWidth = Dpi().GetScaleInt(message.imageWidth);
    int32_t nHeight = Dpi().GetScaleInt(message.imageHeight);
    if ((nWidth <= 0) || (nHeight <= 0)) {
        // Full size not specified: scale proportionally from the image's original size
        const UiSize orgSize = GetChatImageOriginSize(message.imagePath);
        if ((orgSize.cx <= 0) || (orgSize.cy <= 0)) {
            // Original size unavailable (e.g., SVG vector images): fall back to the maximum size
            nWidth = (nMaxWidth > 0) ? nMaxWidth : Dpi().GetScaleInt(120);
            nHeight = (nMaxHeight > 0) ? nMaxHeight : Dpi().GetScaleInt(120);
        }
        else if ((nWidth > 0) && (nHeight <= 0)) {
            nHeight = orgSize.cy * nWidth / std::max(1, orgSize.cx);
        }
        else if ((nHeight > 0) && (nWidth <= 0)) {
            nWidth = orgSize.cx * nHeight / std::max(1, orgSize.cy);
        }
        else {
            nWidth = orgSize.cx;
            nHeight = orgSize.cy;
        }
    }
    // Limit to the maximum size (scale proportionally)
    if ((nMaxWidth > 0) && (nWidth > nMaxWidth)) {
        nHeight = nHeight * nMaxWidth / std::max(1, nWidth);
        nWidth = nMaxWidth;
    }
    if ((nMaxHeight > 0) && (nHeight > nMaxHeight)) {
        nWidth = nWidth * nMaxHeight / std::max(1, nHeight);
        nHeight = nMaxHeight;
    }
    return UiSize(std::max(1, nWidth), std::max(1, nHeight));
}

UiSize ChatMessageList::GetChatImageOriginSize(const std::string& strPath)
{
    if (strPath.empty()) {
        return UiSize();
    }
    const std::string strFullPath = GetChatImagePath(strPath);
    auto it = m_chatImageSizes.find(strFullPath);
    if (it != m_chatImageSizes.end()) {
        return it->second;
    }
    UiSize size;
    std::shared_ptr<Image> pImage = GetChatImage(strFullPath);
    if (pImage != nullptr) {
        std::shared_ptr<ImageInfo> pImageInfo = pImage->GetImageInfo();
        // Vector images such as SVG cannot report an original size; the application layer must specify the display size explicitly
        if ((pImageInfo != nullptr) && !pImageInfo->IsSvgImage()) {
            UiRect rcDest, rcSource, rcSourceCorners;
            PrepareImageSource(pImage, rcSource);
            bool bDecodeError = false;
            std::shared_ptr<IBitmap> pBitmap = pImage->GetCurrentBitmap(false, rcDest, rcSource, rcSourceCorners,
                                                                         &bDecodeError);
            if (pBitmap != nullptr) {
                // Convert bitmap pixel size to control coordinates: pixel count * window scale / image DPI scale
                const int32_t nDpiScale = Dpi().GetScaleInt(100);
                const uint32_t nFileScale = std::max(1u, pImageInfo->GetImageFileDpiScale());
                size.cx = static_cast<int32_t>(pBitmap->GetWidth()) * nDpiScale / static_cast<int32_t>(nFileScale);
                size.cy = static_cast<int32_t>(pBitmap->GetHeight()) * nDpiScale / static_cast<int32_t>(nFileScale);
            }
        }
    }
    if ((size.cx > 0) && (size.cy > 0)) {
        // Cache only when a valid size is obtained, to avoid permanently falling back to the maximum size after a load failure
        m_chatImageSizes[strFullPath] = size;
    }
    return size;
}

bool ChatMessageList::IsSelectableMessage(const Message& message) const
{
    // Image messages have no text; recalled messages only have a notice; neither participates in text selection or copying
    if (message.bRecalled) {
        return false;
    }
    if ((message.type == ChatMessageType::kImage) && message.text.empty()) {
        return false;
    }
    return !message.text.empty();
}

int32_t ChatMessageList::MeasureTextHeight(IRender* pRender, const std::string& strText, int32_t nWidth,
                                           const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty()) {
        return 0;
    }
    MeasureStringParam param;
    param.pFont = GetIFontById(strFontId);
    param.limitWidth = nWidth;
    UiRect rc = pRender->MeasureString(strText, param);
    return rc.Height();
}

int32_t ChatMessageList::MeasureTextPrefixWidth(IRender* pRender, const std::string& strText, int32_t nCharCount,
                                                const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty() || (nCharCount <= 0)) {
        return 0;
    }
    if (nCharCount >= static_cast<int32_t>(strText.length())) {
        return MeasureNaturalTextWidth(pRender, strText, strFontId);
    }
    MeasureStringParam param;
    param.pFont = GetIFontById(strFontId);
    param.uFormat = TEXT_SINGLELINE;
    const std::string strPrefix = strText.substr(0, static_cast<size_t>(nCharCount));
    return pRender->MeasureString(strPrefix, param).Width();
}

int32_t ChatMessageList::MeasureTextRangeWidth(IRender* pRender, const std::string& strText, int32_t nStart, int32_t nEnd,
                                                const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty() || (nEnd <= nStart)) {
        return 0;
    }
    const int32_t nStartWidth = MeasureTextPrefixWidth(pRender, strText, nStart, strFontId);
    const int32_t nEndWidth = MeasureTextPrefixWidth(pRender, strText, nEnd, strFontId);
    return std::max(0, nEndWidth - nStartWidth);
}

int32_t ChatMessageList::GetTextLineHeight(IRender* pRender, const std::string& strFontId)
{
    if (pRender == nullptr) {
        return 0;
    }
    // Measure single-line height with a few typical characters (do not measure the whole text, which yields the total height of multi-line text)
    const int32_t nHeight = MeasureTextHeight(pRender, "Ag", 4096, strFontId);
    return (nHeight > 0) ? nHeight : Dpi().GetScaleInt(16);
}

void ChatMessageList::WrapTextLines(IRender* pRender, const std::string& strText, int32_t nMaxWidth,
                                     const std::string& strFontId, std::vector<TextLine>& lines)
{
    lines.clear();
    if ((pRender == nullptr) || strText.empty()) {
        return;
    }
    const int32_t nTextLen = static_cast<int32_t>(strText.length());
    const int32_t nWidth = std::max(1, nMaxWidth);

    int32_t nParaStart = 0;
    while (nParaStart <= nTextLen) {
        // First split into paragraphs by explicit line breaks
        int32_t nParaEnd = nParaStart;
        while ((nParaEnd < nTextLen) && (strText[nParaEnd] != L'\n') && (strText[nParaEnd] != L'\r')) {
            ++nParaEnd;
        }

        if (nParaEnd == nParaStart) {
            // Empty line (including when the text starts/ends with a line break)
            lines.push_back(TextLine{ nParaStart, nParaStart });
        }
        else {
            int32_t nLineStart = nParaStart;
            while (nLineStart < nParaEnd) {
                // Binary search for the maximum number of characters that fit on this line
                int32_t nLow = nLineStart + 1;
                int32_t nHigh = nParaEnd;
                int32_t nBest = nLineStart + 1;
                while (nLow <= nHigh) {
                    const int32_t nMid = (nLow + nHigh) / 2;
                    if (MeasureTextRangeWidth(pRender, strText, nLineStart, nMid, strFontId) <= nWidth) {
                        nBest = nMid;
                        nLow = nMid + 1;
                    }
                    else {
                        nHigh = nMid - 1;
                    }
                }
                int32_t nLineEnd = nBest;
                // When wrapping, prefer breaking at spaces/hyphens to avoid splitting English words in the middle
                if (nLineEnd < nParaEnd) {
                    for (int32_t nIndex = nLineEnd; nIndex > nLineStart; --nIndex) {
                        const std::string::value_type ch = strText[nIndex - 1];
                        if ((ch == ' ') || (ch == '\t') || (ch == '-')) {
                            nLineEnd = nIndex;
                            break;
                        }
                    }
                }
                // Align the wrap point to a complete code point to avoid splitting surrogate pairs (emoji) across lines
                const int32_t nAdjustedEnd = AdjustToCodePointBoundary(strText, nLineEnd);
                if (nAdjustedEnd > nLineStart) {
                    nLineEnd = nAdjustedEnd;
                }
                lines.push_back(TextLine{ nLineStart, nLineEnd });
                nLineStart = nLineEnd;
            }
        }

        if (nParaEnd >= nTextLen) {
            break;
        }
        // Skip line break characters (handles CRLF)
        int32_t nNext = nParaEnd;
        while ((nNext < nTextLen) && ((strText[nNext] == L'\n') || (strText[nNext] == L'\r'))) {
            ++nNext;
        }
        if (nNext >= nTextLen) {
            // Text ends with a line break: add an empty line, matching common editor behavior
            lines.push_back(TextLine{ nTextLen, nTextLen });
            break;
        }
        nParaStart = nNext;
    }
}

int32_t ChatMessageList::HitTestTextChar(IRender* pRender, const std::string& strText, const BubbleLayout& layout,
                                          const UiPoint& ptMouse)
{
    if ((pRender == nullptr) || strText.empty() || layout.GetLines().empty() || (layout.nLineHeight <= 0)) {
        return 0;
    }
    const int32_t nLineCount = static_cast<int32_t>(layout.GetLines().size());

    // First locate the line by vertical position, then binary search within the line by horizontal position
    int32_t nLineIndex = (ptMouse.y - layout.rcText.top) / layout.nLineHeight;
    if (nLineIndex < 0) {
        nLineIndex = 0;
    }
    if (nLineIndex >= nLineCount) {
        nLineIndex = nLineCount - 1;
    }
    const TextLine& line = layout.GetLines()[nLineIndex];

    const int32_t nOffsetX = ptMouse.x - layout.rcText.left;
    if (nOffsetX <= 0) {
        return line.nStart;
    }
    if (nOffsetX >= MeasureTextRangeWidth(pRender, strText, line.nStart, line.nEnd, m_strTextFont)) {
        return line.nEnd;
    }
    int32_t nLow = line.nStart;
    int32_t nHigh = line.nEnd;
    while (nLow < nHigh) {
        const int32_t nMid = (nLow + nHigh) / 2;
        if (MeasureTextRangeWidth(pRender, strText, line.nStart, nMid, m_strTextFont) < nOffsetX) {
            nLow = nMid + 1;
        }
        else {
            nHigh = nMid;
        }
    }
    // Avoid landing inside surrogate pairs (emoji, etc.); back up to the code point start
    return AdjustToCodePointBoundary(strText, nLow);
}

void ChatMessageList::DrawChatText(IRender* pRender, const std::string& strText, const UiRect& rc,
                                   uint32_t uFormat, const std::string& strColor, const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty()) {
        return;
    }
    UiColor color = GetUiColor(strColor);
    if (color.IsEmpty()) {
        color = UiColor(0xFF000000);
    }
    DrawStringParam param;
    param.textRect = rc;
    param.dwTextColor = color;
    param.pFont = GetIFontById(strFontId);
    param.uFormat = uFormat;
    pRender->DrawString(strText, param);
}

bool ChatMessageList::HitTestMessageClamped(const UiPoint& ptMouse, size_t& nMessageIndex, int32_t& nCharIndex)
{
    nMessageIndex = 0;
    nCharIndex = 0;
    IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
    if ((pRender == nullptr) || m_messages.empty()) {
        return false;
    }
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if (!EnsureLayout(pRender, CalcContentWidth())) {
        return false;
    }

    const int32_t nOffset = ptMouse.y - rc.top + m_nScrollPos;
    size_t index = FindFirstVisibleIndex(nOffset);
    if (index >= m_messages.size()) {
        // After the last message: clamp to the end of the last message
        index = m_messages.size() - 1;
        nMessageIndex = index;
        nCharIndex = IsSelectableMessage(m_messages[index]) ?
                     static_cast<int32_t>(m_messages[index].text.length()) : 0;
        return true;
    }
    if (nOffset < m_msgOffsets[index]) {
        // On a time separator or message gap: snap to the end of the previous message; before the first message, snap to the start
        if (index == 0) {
            nMessageIndex = 0;
            nCharIndex = 0;
            return true;
        }
        --index;
        nMessageIndex = index;
        nCharIndex = IsSelectableMessage(m_messages[index]) ?
                     static_cast<int32_t>(m_messages[index].text.length()) : 0;
        return true;
    }

    nMessageIndex = index;
    const Message& message = m_messages[index];
    if ((message.side == ChatMessageSide::kSystem) || (message.type == ChatMessageType::kSystem)) {
        return true;
    }

    UiRect rcMessage;
    BubbleLayout layout;
    if (!GetMessageRect(index, rcMessage) || !CalcBubbleLayout(pRender, message, rcMessage, layout, index)) {
        return true;
    }
    if (!IsSelectableMessage(message)) {
        // Image messages and recalled messages have no selectable characters
        nCharIndex = 0;
        return true;
    }
    nCharIndex = HitTestTextChar(pRender, message.text, layout, ptMouse);
    return true;
}

bool ChatMessageList::HitTestMessage(const UiPoint& ptMouse, size_t& nMessageIndex,
                                     ChatMessageHitArea& hitArea, int32_t& nCharIndex)
{
    nMessageIndex = 0;
    hitArea = ChatMessageHitArea::kNone;
    nCharIndex = -1;

    IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
    if (pRender == nullptr) {
        return false;
    }

    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if (!rc.ContainsPt(ptMouse)) {
        return false;
    }
    const int32_t nContentWidth = CalcContentWidth();
    if (!EnsureLayout(pRender, nContentWidth)) {
        return false;
    }

    // Convert the mouse position to an offset "relative to the content top" and binary search the offset table for the hit message
    const int32_t nOffset = ptMouse.y - rc.top + m_nScrollPos;
    size_t index = FindFirstVisibleIndex(nOffset);
    if (index >= m_messages.size()) {
        return false;
    }
    if (nOffset < m_msgOffsets[index]) {
        // On a time separator or gap between messages
        return false;
    }
    nMessageIndex = index;

    const Message& message = m_messages[index];
    if ((message.side == ChatMessageSide::kSystem) || (message.type == ChatMessageType::kSystem)) {
        // System notices have no interactive area
        return true;
    }

    UiRect rcMessage;
    if (!GetMessageRect(index, rcMessage)) {
        return false;
    }
    BubbleLayout layout;
    if (!CalcBubbleLayout(pRender, message, rcMessage, layout, index)) {
        return true;
    }
    // The status text area has highest priority: clicking here on a send failure is "retry"
    if (layout.bShowStatus && layout.rcStatus.ContainsPt(ptMouse)) {
        hitArea = ChatMessageHitArea::kStatus;
        return true;
    }
    if (layout.rcAvatar.ContainsPt(ptMouse)) {
        hitArea = ChatMessageHitArea::kAvatar;
        return true;
    }
    // Quote block: double-clicking jumps to the quoted message
    if (layout.bHasQuote && layout.rcQuote.ContainsPt(ptMouse)) {
        hitArea = ChatMessageHitArea::kQuote;
        return true;
    }
    if (layout.rcBubble.ContainsPt(ptMouse)) {
        hitArea = ChatMessageHitArea::kBubble;
        if (!IsSelectableMessage(message)) {
            // Image messages and recalled messages have no selectable text
            nCharIndex = -1;
            return true;
        }
        // Character indexes are located by line and clamped: clicking padding or trailing whitespace on the last line
        // still resolves to the nearest character, allowing drag selection to work when starting from either side of the text
        nCharIndex = HitTestTextChar(pRender, message.text, layout, ptMouse);
        return true;
    }
    if (rcMessage.ContainsPt(ptMouse)) {
        // Whitespace on the same line as the bubble (right of left-aligned bubbles, left of right-aligned bubbles):
        // does not trigger click callbacks, but allows starting drag selection here with the anchor clamped to the nearest character
        hitArea = ChatMessageHitArea::kNone;
        nCharIndex = HitTestTextChar(pRender, message.text, layout, ptMouse);
        return true;
    }
    // Outside messages (gaps / time separators)
    hitArea = ChatMessageHitArea::kNone;
    return false;
}

bool ChatMessageList::ButtonDown(const EventArgs& msg)
{
    if (msg.eventType == kEventMouseButtonDown) {
        // The "back to latest message" tip responds first: clicking scrolls to the bottom
        if (GetUnreadBelowCount() > 0) {
            IRender* pRender = (GetWindow() != nullptr) ? GetWindow()->GetRender() : nullptr;
            const UiRect rcTip = GetNewMessageTipRect(pRender);
            if (!rcTip.IsEmpty() && rcTip.ContainsPt(msg.ptMouse)) {
                ScrollToBottom();
                ClearUnreadBelowCount();
                return true;
            }
        }
        const UiPoint pt = msg.ptMouse;
        size_t nMessageIndex = 0;
        ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
        int32_t nCharIndex = -1;
        const bool bHit = HitTestMessage(pt, nMessageIndex, hitArea, nCharIndex);

        // Record the click target: on mouse up, trigger the click callback if no drag selection occurred
        m_bPendingClick = bHit && (hitArea != ChatMessageHitArea::kNone);
        m_nClickIndex = nMessageIndex;
        m_eClickArea = hitArea;

        // Start a new drag selection whenever the press position resolves to a character (inside the bubble or in whitespace on the same line).
        // Note: do not require pressing directly on text, otherwise pressing to the left or right of the text could not select anything;
        // also do not require "no current selection", otherwise a new drag would not work when a selection already exists.
        if (m_bEnableSelection && bHit && (nCharIndex >= 0) &&
            (hitArea != ChatMessageHitArea::kStatus) && (hitArea != ChatMessageHitArea::kAvatar)) {
            // Record the mouse-down position; drag selection begins only after moving past the threshold to avoid misclassifying clicks as drags
            m_ptMouseDown = pt;
            m_bSelecting = false;
            m_bPendingSelect = true;
            // The anchor stays fixed at the press position and does not change with the drag direction
            m_nAnchorIndex = nMessageIndex;
            m_nAnchorChar = nCharIndex;
            m_nSelStartIndex = nMessageIndex;
            m_nSelEndIndex = nMessageIndex;
            m_nSelStartChar = nCharIndex;
            m_nSelEndChar = nCharIndex;
            m_bHasSelection = false;
            // Acquire focus so shortcuts like Ctrl+C / Ctrl+A are dispatched to this control
            SetFocus();
            Invalidate();
            // Let the base class maintain the pressed state (SetMouseFocused, etc.), paired with ButtonUp handling
            BaseClass::ButtonDown(msg);
            return true;
        }
        m_bPendingSelect = false;
        m_bSelecting = false;
        // Clear the selection when the press position cannot resolve to a character (time separators, message gaps, avatar, whitespace other than status text)
        if (m_bHasSelection && ((!bHit) || (hitArea == ChatMessageHitArea::kNone))) {
            ClearSelection();
            Invalidate();
        }
    }
    return BaseClass::ButtonDown(msg);
}

bool ChatMessageList::ButtonUp(const EventArgs& msg)
{
    if (msg.eventType == kEventMouseButtonUp) {
        // Mouse-up during drag selection does not count as a click
        const bool bWasSelecting = m_bSelecting;
        m_bPendingSelect = false;
        m_bSelecting = false;
        StopDragAutoScroll();

        if (m_bPendingClick && !bWasSelecting) {
            m_bPendingClick = false;
            // Confirm mouse-up is still on the same message and area as mouse-down to avoid false triggers
            size_t nMessageIndex = 0;
            ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
            int32_t nCharIndex = -1;
            if (HitTestMessage(msg.ptMouse, nMessageIndex, hitArea, nCharIndex) &&
                (nMessageIndex == m_nClickIndex) && (hitArea == m_eClickArea) &&
                (hitArea != ChatMessageHitArea::kNone) && (m_msgClickCallback != nullptr)) {
                ChatMessageEvent messageEvent;
                messageEvent.nIndex = nMessageIndex;
                messageEvent.id = m_messages[nMessageIndex].id;
                messageEvent.status = m_messages[nMessageIndex].status;
                messageEvent.hitArea = hitArea;
                messageEvent.ptMouse = msg.ptMouse;
                m_msgClickCallback(messageEvent);
            }
        }
        m_bPendingClick = false;
    }
    return BaseClass::ButtonUp(msg);
}

bool ChatMessageList::MouseMove(const EventArgs& msg)
{
    if (m_bPendingSelect || m_bSelecting) {
        const UiPoint pt = msg.ptMouse;
        // Drag selection truly begins only after moving past the threshold
        if (m_bPendingSelect) {
            if ((std::abs(pt.x - m_ptMouseDown.x) <= kSelectMinMovePixels) &&
                (std::abs(pt.y - m_ptMouseDown.y) <= kSelectMinMovePixels)) {
                return true;
            }
            m_bPendingSelect = false;
            m_bSelecting = true;
        }

        m_ptSelectEnd = pt;
        // Drag selection uses the clamped variant so the selection stays continuous when the mouse crosses gaps between messages
        size_t nMessageIndex = 0;
        int32_t nCharIndex = 0;
        if (HitTestMessageClamped(pt, nMessageIndex, nCharIndex)) {
            ApplySelectionRange(nMessageIndex, nCharIndex);
        }
        // Auto-scroll when dragging outside the viewport; otherwise long lists could only select within the visible range
        UpdateDragAutoScroll(pt);
        return true;
    }
    return BaseClass::MouseMove(msg);
}

void ChatMessageList::ApplySelectionRange(size_t nMessageIndex, int32_t nCharIndex)
{
    // The anchor stays unchanged; recompute the selection range each time from "anchor + current position".
    // Note: do not swap the moved end with the anchor, or the selection would shrink as you drag back and forth.
    if ((nMessageIndex < m_nAnchorIndex) ||
        ((nMessageIndex == m_nAnchorIndex) && (nCharIndex < m_nAnchorChar))) {
        m_nSelStartIndex = nMessageIndex;
        m_nSelStartChar = nCharIndex;
        m_nSelEndIndex = m_nAnchorIndex;
        m_nSelEndChar = m_nAnchorChar;
    }
    else {
        m_nSelStartIndex = m_nAnchorIndex;
        m_nSelStartChar = m_nAnchorChar;
        m_nSelEndIndex = nMessageIndex;
        m_nSelEndChar = nCharIndex;
    }
    m_bHasSelection = (m_nSelStartIndex != m_nSelEndIndex) ||
                      (m_nSelStartChar != m_nSelEndChar);
    Invalidate();
}

void ChatMessageList::UpdateDragAutoScroll(const UiPoint& ptMouse)
{
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    int32_t nDir = 0;
    if (ptMouse.y < rc.top) {
        nDir = -1;
    }
    else if (ptMouse.y > rc.bottom) {
        nDir = 1;
    }
    if (nDir == 0) {
        StopDragAutoScroll();
        return;
    }
    m_nDragScrollDir = nDir;
    if (!m_bDragScrollPosted) {
        m_bDragScrollPosted = true;
        PostDragScrollTask();
    }
}

void ChatMessageList::StopDragAutoScroll()
{
    // Only clear the direction: already queued tasks will terminate on their own when they see direction 0
    m_nDragScrollDir = 0;
}

void ChatMessageList::PostDragScrollTask()
{
    std::weak_ptr<WeakFlag> flag = GetWeakFlag();
    ChatMessageList* pThis = this;
    GlobalManager::Instance().Thread().PostDelayedTask(kThreadUI, [pThis, flag]() {
        if (flag.expired() || (pThis == nullptr)) {
            return;
        }
        pThis->OnDragScrollTask();
    }, kDragScrollIntervalMs);
}

void ChatMessageList::OnDragScrollTask()
{
    m_bDragScrollPosted = false;
    if (!m_bSelecting || (m_nDragScrollDir == 0)) {
        return;
    }
    // Scroll one frame
    const int32_t nOldPos = m_nScrollPos;
    const int32_t nStep = Dpi().GetScaleInt(kDragScrollStep);
    SetChatScrollPos(m_nScrollPos + m_nDragScrollDir * nStep);
    if (m_nScrollPos == nOldPos) {
        // Reached the boundary; stop scrolling for this drag selection
        m_nDragScrollDir = 0;
        return;
    }
    // After content scrolls, the same mouse position maps to a different character, so the selection end must be recomputed
    size_t nMessageIndex = 0;
    int32_t nCharIndex = 0;
    if (HitTestMessageClamped(m_ptSelectEnd, nMessageIndex, nCharIndex)) {
        ApplySelectionRange(nMessageIndex, nCharIndex);
    }
    // Continue scrolling until the mouse leaves the edge or the button is released
    m_bDragScrollPosted = true;
    PostDragScrollTask();
}

bool ChatMessageList::MouseWheel(const EventArgs& msg)
{
    return BaseClass::MouseWheel(msg);
}

bool ChatMessageList::MouseEnter(const EventArgs& msg)
{
    const bool bRet = BaseClass::MouseEnter(msg);
    // The scroll bar is purely custom-drawn and cannot rely on ScrollBox child controls to drive visibility,
    // so show it directly on mouse enter (no fade-in animation, avoiding invisibility while the animation is incomplete).
    if (m_bAutoHideScrollbar) {
        ScrollBar* pSB = GetVScrollBar();
        if ((pSB != nullptr) && pSB->IsValid() && !pSB->IsVisible()) {
            pSB->SetVisible(true);
        }
    }
    return bRet;
}

bool ChatMessageList::MouseLeave(const EventArgs& msg)
{
    if (m_bSelecting || m_bPendingSelect) {
        m_bSelecting = false;
        m_bPendingSelect = false;
        StopDragAutoScroll();
    }
    const bool bRet = BaseClass::MouseLeave(msg);
    // Hide the scroll bar on mouse leave (auto_hide mode); do not hide while the mouse is over the scroll bar
    if (m_bAutoHideScrollbar) {
        ScrollBar* pSB = GetVScrollBar();
        if ((pSB != nullptr) && pSB->IsVisible() && !pSB->IsMouseFocused()) {
            pSB->SetVisible(false);
        }
    }
    return bRet;
}

bool ChatMessageList::ButtonDoubleClick(const EventArgs& msg)
{
    if (msg.eventType == kEventMouseDoubleClick) {
        const UiPoint pt = msg.ptMouse;
        size_t nMessageIndex = 0;
        ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
        int32_t nCharIndex = -1;
        if (HitTestMessage(pt, nMessageIndex, hitArea, nCharIndex)) {
            // Notify the application layer first: returning true means handled, skipping the default "select the word at the click position"
            if ((m_msgDoubleClickCallback != nullptr) && (hitArea != ChatMessageHitArea::kNone)) {
                ChatMessageEvent messageEvent;
                messageEvent.nIndex = nMessageIndex;
                messageEvent.id = m_messages[nMessageIndex].id;
                messageEvent.status = m_messages[nMessageIndex].status;
                messageEvent.hitArea = hitArea;
                messageEvent.ptMouse = pt;
                if (m_msgDoubleClickCallback(messageEvent)) {
                    return true;
                }
            }
            if (!m_bEnableSelection || (hitArea != ChatMessageHitArea::kBubble) || (nCharIndex < 0)) {
                return BaseClass::ButtonDoubleClick(msg);
            }

            // Double-click word selection: select non-whitespace characters on both sides of the cursor
            const std::string& strText = m_messages[nMessageIndex].text;
            const int32_t nTextLen = static_cast<int32_t>(strText.length());
            int32_t nStart = nCharIndex;
            int32_t nEnd = nCharIndex;
            auto isWordChar = [](std::string::value_type ch) {
                return (ch != ' ') && (ch != '\t') && (ch != '\n') && (ch != '\r');
            };
            while ((nStart > 0) && isWordChar(strText[nStart - 1])) {
                --nStart;
            }
            while ((nEnd < nTextLen) && isWordChar(strText[nEnd])) {
                ++nEnd;
            }
            if (nEnd > nStart) {
                m_bHasSelection = true;
                m_nAnchorIndex = nMessageIndex;
                m_nAnchorChar = nStart;
                m_nSelStartIndex = nMessageIndex;
                m_nSelEndIndex = nMessageIndex;
                m_nSelStartChar = nStart;
                m_nSelEndChar = nEnd;
                // Acquire focus so Ctrl+C can copy selected text
                SetFocus();
                Invalidate();
            }
            return true;
        }
    }
    return BaseClass::ButtonDoubleClick(msg);
}

void ChatMessageList::HandleEvent(const EventArgs& msg)
{
    if (msg.eventType == kEventKeyDown) {
        // Ctrl+C copies selected text
        if (IsKeyDown(msg, ModifierKey::kControl) && (msg.vkCode == kVK_C) && m_bHasSelection) {
            CopySelectedText();
            return;
        }
        // Ctrl+A selects all
        if (IsKeyDown(msg, ModifierKey::kControl) && (msg.vkCode == kVK_A)) {
            SelectAll();
            return;
        }
        // ESC clears the selection
        if ((msg.vkCode == kVK_ESCAPE) && m_bHasSelection) {
            ClearSelection();
            Invalidate();
            return;
        }
    }
    else if (msg.eventType == kEventContextMenu) {
        // Context menu event: notify the application layer first; returning true means the application handles it,
        // in which case the default menu bound by AttachPopupMenu is not shown.
        if (m_msgRightClickCallback != nullptr) {
            size_t nMessageIndex = 0;
            ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
            int32_t nCharIndex = -1;
            if (HitTestMessage(msg.ptMouse, nMessageIndex, hitArea, nCharIndex) &&
                (hitArea != ChatMessageHitArea::kNone)) {
                ChatMessageEvent messageEvent;
                messageEvent.nIndex = nMessageIndex;
                messageEvent.id = m_messages[nMessageIndex].id;
                messageEvent.status = m_messages[nMessageIndex].status;
                messageEvent.hitArea = hitArea;
                messageEvent.ptMouse = msg.ptMouse;
                if (m_msgRightClickCallback(messageEvent)) {
                    return;
                }
            }
        }
    }
    BaseClass::HandleEvent(msg);
}

bool ChatMessageList::HasSelection() const
{
    return m_bHasSelection;
}

std::string ChatMessageList::GetSelectedText() const
{
    if (!m_bHasSelection) {
        return std::string();
    }
    std::string strResult;
    for (size_t index = m_nSelStartIndex; index <= m_nSelEndIndex && index < m_messages.size(); ++index) {
        // Image messages and recalled messages have no copyable text
        if (!IsSelectableMessage(m_messages[index])) {
            continue;
        }
        const std::string& strText = m_messages[index].text;
        int32_t nStart = 0;
        int32_t nEnd = static_cast<int32_t>(strText.length());
        if (index == m_nSelStartIndex) {
            nStart = m_nSelStartChar;
        }
        if (index == m_nSelEndIndex) {
            nEnd = m_nSelEndChar;
        }
        if (nStart < 0) {
            nStart = 0;
        }
        if (nEnd > static_cast<int32_t>(strText.length())) {
            nEnd = static_cast<int32_t>(strText.length());
        }
        if (nStart >= nEnd) {
            continue;
        }
        if (!strResult.empty()) {
            strResult += "\r\n";
        }
        strResult += strText.substr(static_cast<size_t>(nStart), static_cast<size_t>(nEnd - nStart));
    }
    return strResult;
}

void ChatMessageList::ClearSelection()
{
    m_bSelecting = false;
    m_bPendingSelect = false;
    StopDragAutoScroll();
    m_bHasSelection = false;
    m_nAnchorIndex = 0;
    m_nAnchorChar = 0;
    m_nSelStartIndex = 0;
    m_nSelEndIndex = 0;
    m_nSelStartChar = 0;
    m_nSelEndChar = 0;
}

void ChatMessageList::SelectAll()
{
    if (m_messages.empty()) {
        return;
    }
    // Start at the first message with text and end at the last message with text
    size_t nFirst = m_messages.size();
    size_t nLast = 0;
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (!IsSelectableMessage(m_messages[index])) {
            continue;
        }
        if (nFirst == m_messages.size()) {
            nFirst = index;
        }
        nLast = index;
    }
    if (nFirst == m_messages.size()) {
        return;
    }
    m_bHasSelection = true;
    m_nAnchorIndex = nFirst;
    m_nAnchorChar = 0;
    m_nSelStartIndex = nFirst;
    m_nSelStartChar = 0;
    m_nSelEndIndex = nLast;
    m_nSelEndChar = static_cast<int32_t>(m_messages[nLast].text.length());
    Invalidate();
}

bool ChatMessageList::SelectMessageText(size_t nIndex)
{
    if (nIndex >= m_messages.size()) {
        return false;
    }
    if (!IsSelectableMessage(m_messages[nIndex])) {
        return false;
    }
    const std::string& strText = m_messages[nIndex].text;
    m_bHasSelection = true;
    m_nAnchorIndex = nIndex;
    m_nAnchorChar = 0;
    m_nSelStartIndex = nIndex;
    m_nSelEndIndex = nIndex;
    m_nSelStartChar = 0;
    m_nSelEndChar = static_cast<int32_t>(strText.length());
    Invalidate();
    return true;
}

bool ChatMessageList::CopySelectedText()
{
    if (!m_bHasSelection) {
        return false;
    }
    const std::string strText = GetSelectedText();
    if (strText.empty()) {
        return false;
    }
    return Clipboard::SetClipboardText(strText);
}

bool ChatMessageList::CopyAllText()
{
    if (m_messages.empty()) {
        return false;
    }
    std::string strText;
    for (size_t index = 0; index < m_messages.size(); ++index) {
        if (!IsSelectableMessage(m_messages[index])) {
            continue;
        }
        if (!strText.empty()) {
            strText += "\r\n";
        }
        strText += m_messages[index].text;
    }
    if (strText.empty()) {
        return false;
    }
    return Clipboard::SetClipboardText(strText);
}

bool ChatMessageList::AttachPopupMenu(const std::string& menuXml,
                                       const ContextMenuActionEvent& actionCallback,
                                       const ContextMenuCreatingEvent& creatingCallback)
{
    // When no menu is specified, use the message list's dedicated context menu (only "Copy" and "Select All"; text is already localized).
    // The message list is read-only and does not provide rich-text menu items such as cut/paste/delete.
    std::string strXml = menuXml;
    if (strXml.empty()) {
        strXml = "public/menu/chat_message_menu.xml";
    }
    // When no callback is specified, let this control's OnContextMenuAction handle built-in menu items:
    // The framework forwards menu clicks to the application layer only when actionCallback is non-null,
    // so without wrapping, clicking "Copy/Select All" would have no effect.
    ContextMenuActionEvent callback = actionCallback;
    if (callback == nullptr) {
        ChatMessageList* pThis = this;
        callback = [pThis](const std::string& strItemName, size_t /*nItemIndex*/) {
            if (pThis != nullptr) {
                pThis->OnContextMenuAction(strItemName);
            }
            };
    }

    // Refresh menu item availability based on current state after the menu pops up: "Copy" is disabled without a selection, "Select All" is disabled without messages.
    // If the application layer passes creatingCallback, refresh built-in items first, then run the application callback.
    ChatMessageList* pThis = this;
    ContextMenuCreatingEvent creating = [pThis, creatingCallback](Menu* pMenu, Control* pSender) {
        if ((pThis != nullptr) && (pMenu != nullptr)) {
            // The menu is created before the right-click message is dispatched to the application layer, so the application has not yet "selected that message";
            // therefore the control fills in the selection based on mouse position so menu item availability is correct.
            pThis->PrepareContextMenuSelection();
            pThis->UpdateContextMenuItemEnabled(pMenu);
            // Record the message hit by the right click: when a menu item is clicked, the mouse has already moved onto the menu,
            // so hit-testing by mouse position at that time would no longer find the original message.
            pThis->m_nContextMenuMessageId = pThis->GetMessageIdAtCursor();
        }
        if (creatingCallback != nullptr) {
            creatingCallback(pMenu, pSender);
        }
        };
    return BaseClass::AttachPopupMenu(strXml, callback, creating);
}

void ChatMessageList::PrepareContextMenuSelection()
{
    if (m_bHasSelection || !m_bEnableSelection) {
        // When a selection already exists, keep the user's current selection; do not change it to "select whole message"
        return;
    }
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return;
    }
    // The menu just appeared and the mouse is still at the right-click position; use it to determine which message was right-clicked
    UiPoint pt;
    pWindow->GetCursorPos(pt);
    pWindow->ScreenToClient(pt);

    size_t nMessageIndex = 0;
    ChatMessageHitArea hitArea = ChatMessageHitArea::kNone;
    int32_t nCharIndex = -1;
    if (!HitTestMessage(pt, nMessageIndex, hitArea, nCharIndex)) {
        return;
    }
    if (hitArea == ChatMessageHitArea::kNone) {
        return;
    }
    SelectMessageText(nMessageIndex);
}

void ChatMessageList::UpdateContextMenuItemEnabled(Menu* pMenu)
{
    if (pMenu == nullptr) {
        return;
    }
    struct ItemState
    {
        const std::string::value_type* itemName;      // Menu item control name
        const std::string::value_type* textName;      // Menu item text control name (must also be grayed out when disabled)
        const std::string::value_type* shortcutName;  // Shortcut text control name
        bool bEnabled;              // Whether enabled
    };
    const ItemState items[] = {
        { "edit_menu_copy",    "edit_menu_copy_text",    "edit_menu_copy_shortcut",    m_bHasSelection },
        { "edit_menu_sel_all", "edit_menu_sel_all_text", "edit_menu_sel_all_shortcut", !m_messages.empty() }
    };
    for (const ItemState& item : items) {
        if (item.bEnabled) {
            // The menu is newly created each time and enabled by default; no need to "re-enable" here
            continue;
        }
        // Once a menu item is disabled it stops responding to the mouse; gray out the text control separately so the "disabled" visual feedback is visible
        const std::string::value_type* names[] = { item.itemName, item.textName, item.shortcutName };
        for (const std::string::value_type* name : names) {
            Control* pControl = pMenu->FindControl(name);
            if (pControl != nullptr) {
                pControl->SetEnabled(false);
            }
        }
    }
}

void ChatMessageList::OnContextMenuAction(const std::string& strItemName)
{
    if (strItemName == "edit_menu_copy") {
        // Copy only the current selection. Without a selection the menu item is already disabled; this is an extra safeguard
        // to prevent "Copy" from unexpectedly copying all messages.
        if (m_bHasSelection) {
            CopySelectedText();
        }
        return;
    }
    if (strItemName == "edit_menu_sel_all") {
        SelectAll();
        return;
    }
}

} // namespace ui

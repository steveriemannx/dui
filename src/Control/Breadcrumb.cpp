#include "dui/Control/Breadcrumb.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>
#include <list>
#include <memory>
#include <vector>

namespace ui
{

Breadcrumb::Breadcrumb(Window* pWindow) :
    BaseClass(pWindow),
    m_nCurrentIndex(-1),
    m_nSpacing(4),
    m_nItemPadding(6),
    m_nItemRound(4),
    m_bClickToJump(true),
    m_bMuteEvent(false),
    m_nHoveredIndex(-1),
    m_nPressedIndex(-1)
{
    //Default colors for each state (semantic color names; no hard-coded color values)
    m_strSeparator = "\u203A"; // ›
    m_strItemColor = "color_blue";
    m_strCurrentColor = "text_default";
    m_strHoveredColor = "color_blue_light";
    m_strPressedColor = "color_blue";
    m_strDisabledColor = "text_disabled";
    m_strSeparatorColor = "color_gray";
    m_strHoveredBgColor = "bg_btn_hovered";
    m_strPressedBgColor = "bg_btn_pressed";
    m_strFont = "system_regular_14";
    m_strCurrentFont = "system_bold_14";
}

Breadcrumb::~Breadcrumb()
{
}

std::string Breadcrumb::GetType() const
{
    return DUI_CTR_BREADCRUMB;
}

void Breadcrumb::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "item_text") || (strName == "itemtext")) {
        m_strItemTextIds.clear();
        ParseItemsField(strValue, false);
    }
    else if ((strName == "item_text_id") || (strName == "itemtextid")) {
        m_strItemTextIds = strValue;
        ParseItemsField(strValue, true);
    }
    else if ((strName == "current") || (strName == "current_index") || (strName == "currentindex")) {
        const int32_t nIndex = StringUtil::StringToInt32(strValue);
        m_nCurrentIndex = (nIndex < 0) ? -1 : nIndex;
        //Property order may be independent of item data: clamp immediately only when items already exist
        if (!m_items.empty()) {
            ClampCurrentIndex();
        }
        Invalidate();
    }
    else if ((strName == "separator") || (strName == "separator_text") || (strName == "separatortext")) {
        SetSeparator(strValue);
    }
    else if (strName == "spacing") {
        SetSpacing(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "item_padding") || (strName == "itempadding")) {
        SetItemPadding(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "item_round") || (strName == "itemround")) {
        SetItemRound(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "click_to_jump") || (strName == "clicktojump")) {
        SetClickToJump(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "disabled_items") || (strName == "disableditems")) {
        ParseDisabledItems(strValue);
    }
    else if ((strName == "item_color") || (strName == "itemcolor")) {
        SetItemColor(strValue);
    }
    else if ((strName == "current_color") || (strName == "currentcolor")) {
        SetCurrentColor(strValue);
    }
    else if ((strName == "hovered_color") || (strName == "hoveredcolor")) {
        SetHoveredColor(strValue);
    }
    else if ((strName == "pressed_color") || (strName == "pressedcolor")) {
        SetPressedColor(strValue);
    }
    else if ((strName == "disabled_color") || (strName == "disabledcolor")) {
        SetDisabledColor(strValue);
    }
    else if ((strName == "separator_color") || (strName == "separatorcolor")) {
        SetSeparatorColor(strValue);
    }
    else if ((strName == "hover_bg_color") || (strName == "hoverbgcolor")) {
        SetHoveredBgColor(strValue);
    }
    else if ((strName == "pressed_bg_color") || (strName == "pressedbgcolor")) {
        SetPressedBgColor(strValue);
    }
    else if (strName == "font") {
        SetFont(strValue);
    }
    else if ((strName == "current_font") || (strName == "currentfont")) {
        SetCurrentFont(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void Breadcrumb::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    //On language change, re-parse multi-language data bindings (item_text_id)
    if (!m_strItemTextIds.empty()) {
        ParseItemsField(m_strItemTextIds, true);
    }
}

void Breadcrumb::ParseItemsField(const std::string& strValue, bool bTranslate)
{
    //Text field only: replace all to avoid leftover old items
    m_items.clear();
    std::vector<std::string> parts = StringUtil::Split(strValue, "|");
    for (const std::string& part : parts) {
        std::string s = part;
        StringUtil::Trim(s);
        if (bTranslate && !s.empty()) {
            //Multi-language ID mode: look up actual text from the language file by STRID
            s = GlobalManager::GetTextById(s);
        }
        Item item;
        item.text = s;
        m_items.push_back(item);
    }
    ClampCurrentIndex();
    Invalidate();
}

void Breadcrumb::ParseDisabledItems(const std::string& strValue)
{
    //Normalize separators: replace commas with vertical bars, then split by `|`
    std::string str = strValue;
    std::replace(str.begin(), str.end(), ',', '|');
    std::vector<std::string> parts = StringUtil::Split(str, "|");
    m_disabledItems.clear();
    for (const std::string& part : parts) {
        std::string s = part;
        StringUtil::Trim(s);
        if (s.empty()) {
            continue;
        }
        const int32_t nIndex = StringUtil::StringToInt32(s);
        if (nIndex >= 0) {
            m_disabledItems.push_back(static_cast<size_t>(nIndex));
        }
    }
    Invalidate();
}

void Breadcrumb::ClampCurrentIndex()
{
    if (m_items.empty()) {
        m_nCurrentIndex = -1;
        return;
    }
    //-1 means automatically follow the last item; leave unchanged
    if (m_nCurrentIndex < 0) {
        return;
    }
    if (m_nCurrentIndex >= static_cast<int32_t>(m_items.size())) {
        m_nCurrentIndex = static_cast<int32_t>(m_items.size()) - 1;
    }
}

size_t Breadcrumb::GetCurrentIndex() const
{
    if (m_items.empty()) {
        return 0;
    }
    if ((m_nCurrentIndex < 0) || (m_nCurrentIndex >= static_cast<int32_t>(m_items.size()))) {
        return m_items.size() - 1;
    }
    return static_cast<size_t>(m_nCurrentIndex);
}

void Breadcrumb::SetCurrentIndex(size_t nIndex)
{
    if (m_items.empty()) {
        return;
    }
    size_t nTarget = nIndex;
    if (nTarget >= m_items.size()) {
        nTarget = m_items.size() - 1;
    }
    const size_t nOld = GetCurrentIndex();
    const bool bChanged = (nTarget != nOld);
    //Explicit set (even with the same value, switches from "auto-follow last item" to a fixed current item)
    m_nCurrentIndex = static_cast<int32_t>(nTarget);
    if (!bChanged) {
        return;
    }
    Invalidate();
    EmitCurrentChanged(nOld);
}

void Breadcrumb::SetCurrentIndexNoEvent(size_t nIndex)
{
    const bool bOldMute = m_bMuteEvent;
    m_bMuteEvent = true;
    SetCurrentIndex(nIndex);
    m_bMuteEvent = bOldMute;
}

bool Breadcrumb::GoTo(size_t nIndex)
{
    if (m_items.empty() || (nIndex >= m_items.size())) {
        return false;
    }
    if (IsItemDisabled(nIndex)) {
        return false;
    }
    if (nIndex == GetCurrentIndex()) {
        return false;
    }
    SetCurrentIndex(nIndex);
    return true;
}

bool Breadcrumb::GoToNoEvent(size_t nIndex)
{
    const bool bOldMute = m_bMuteEvent;
    m_bMuteEvent = true;
    const bool bRet = GoTo(nIndex);
    m_bMuteEvent = bOldMute;
    return bRet;
}

void Breadcrumb::EmitCurrentChanged(size_t nOldIndex)
{
    if (m_bMuteEvent) {
        return;
    }
    //Current item is passed via pEventData (temporary stack object, valid only during this synchronous dispatch)
    BreadcrumbValue value;
    value.currentIndex = GetCurrentIndex();
    value.oldIndex = nOldIndex;
    SendEvent(kEventValueChanged, (WPARAM)3, 0, static_cast<void*>(&value));
}

void Breadcrumb::AddItem(const std::string& text)
{
    Item item;
    item.text = text;
    m_items.push_back(item);
    ClampCurrentIndex();
    Invalidate();
}

bool Breadcrumb::InsertItem(size_t index, const std::string& text)
{
    if (index > m_items.size()) {
        return false;
    }
    Item item;
    item.text = text;
    m_items.insert(m_items.begin() + index, item);
    //When the item pointed to by the explicit current index is shifted by an insertion, the index follows it
    if ((m_nCurrentIndex >= 0) && (static_cast<size_t>(m_nCurrentIndex) >= index)) {
        ++m_nCurrentIndex;
    }
    ClampCurrentIndex();
    Invalidate();
    return true;
}

bool Breadcrumb::RemoveItemAt(size_t index)
{
    if (index >= m_items.size()) {
        return false;
    }
    m_items.erase(m_items.begin() + index);
    if (m_nCurrentIndex >= 0) {
        if (static_cast<size_t>(m_nCurrentIndex) > index) {
            --m_nCurrentIndex;
        }
    }
    ClampCurrentIndex();
    if (m_nHoveredIndex >= static_cast<int32_t>(m_items.size())) {
        m_nHoveredIndex = -1;
        UpdateCursor(m_nHoveredIndex);
    }
    if (m_nPressedIndex >= static_cast<int32_t>(m_items.size())) {
        m_nPressedIndex = -1;
    }
    Invalidate();
    return true;
}

void Breadcrumb::ClearItems()
{
    m_items.clear();
    m_disabledItems.clear();
    m_nCurrentIndex = -1;
    m_nHoveredIndex = -1;
    m_nPressedIndex = -1;
    UpdateCursor(m_nHoveredIndex);
    Invalidate();
}

void Breadcrumb::SetItems(const std::vector<Item>& items)
{
    m_items = items;
    ClampCurrentIndex();
    if (m_nHoveredIndex >= static_cast<int32_t>(m_items.size())) {
        m_nHoveredIndex = -1;
        UpdateCursor(m_nHoveredIndex);
    }
    if (m_nPressedIndex >= static_cast<int32_t>(m_items.size())) {
        m_nPressedIndex = -1;
    }
    Invalidate();
}

const Breadcrumb::Item* Breadcrumb::GetItemAt(size_t index) const
{
    if (index >= m_items.size()) {
        return nullptr;
    }
    return &m_items[index];
}

void Breadcrumb::SetItemEnabled(size_t index, bool bEnabled)
{
    if (index >= m_items.size()) {
        return;
    }
    auto it = std::find(m_disabledItems.begin(), m_disabledItems.end(), index);
    const bool bExists = (it != m_disabledItems.end());
    if (bEnabled && bExists) {
        m_disabledItems.erase(it);
        Invalidate();
    }
    else if (!bEnabled && !bExists) {
        m_disabledItems.push_back(index);
        if (m_nHoveredIndex == static_cast<int32_t>(index)) {
            m_nHoveredIndex = -1;
            UpdateCursor(m_nHoveredIndex);
        }
        if (m_nPressedIndex == static_cast<int32_t>(index)) {
            m_nPressedIndex = -1;
        }
        Invalidate();
    }
}

bool Breadcrumb::IsItemEnabled(size_t index) const
{
    return !IsItemDisabled(index);
}

bool Breadcrumb::IsItemDisabled(size_t index) const
{
    return std::find(m_disabledItems.begin(), m_disabledItems.end(), index) != m_disabledItems.end();
}

void Breadcrumb::SetDisabledItems(const std::vector<size_t>& disabledItems)
{
    m_disabledItems = disabledItems;
    Invalidate();
}

void Breadcrumb::SetSeparator(const std::string& strSeparator)
{
    m_strSeparator = strSeparator;
    Invalidate();
}

void Breadcrumb::SetSpacing(int32_t nSpacing)
{
    m_nSpacing = (nSpacing < 0) ? 0 : nSpacing;
    Invalidate();
}

void Breadcrumb::SetItemPadding(int32_t nPadding)
{
    m_nItemPadding = (nPadding < 0) ? 0 : nPadding;
    Invalidate();
}

void Breadcrumb::SetClickToJump(bool bEnable)
{
    if (m_bClickToJump == bEnable) {
        return;
    }
    m_bClickToJump = bEnable;
    if (!m_bClickToJump) {
        m_nHoveredIndex = -1;
        m_nPressedIndex = -1;
        UpdateCursor(m_nHoveredIndex);
    }
    Invalidate();
}

void Breadcrumb::SetItemColor(const std::string& strColor)
{
    m_strItemColor = strColor;
    Invalidate();
}

void Breadcrumb::SetCurrentColor(const std::string& strColor)
{
    m_strCurrentColor = strColor;
    Invalidate();
}

void Breadcrumb::SetHoveredColor(const std::string& strColor)
{
    m_strHoveredColor = strColor;
    Invalidate();
}

void Breadcrumb::SetPressedColor(const std::string& strColor)
{
    m_strPressedColor = strColor;
    Invalidate();
}

void Breadcrumb::SetDisabledColor(const std::string& strColor)
{
    m_strDisabledColor = strColor;
    Invalidate();
}

void Breadcrumb::SetSeparatorColor(const std::string& strColor)
{
    m_strSeparatorColor = strColor;
    Invalidate();
}

void Breadcrumb::SetFont(const std::string& strFontId)
{
    m_strFont = strFontId;
    Invalidate();
}

void Breadcrumb::SetCurrentFont(const std::string& strFontId)
{
    m_strCurrentFont = strFontId;
    Invalidate();
}

void Breadcrumb::SetHoveredBgColor(const std::string& strColor)
{
    m_strHoveredBgColor = strColor;
    Invalidate();
}

void Breadcrumb::SetPressedBgColor(const std::string& strColor)
{
    m_strPressedBgColor = strColor;
    Invalidate();
}

void Breadcrumb::SetItemRound(int32_t nRound)
{
    m_nItemRound = (nRound < 0) ? 0 : nRound;
    Invalidate();
}

bool Breadcrumb::IsItemInteractive(size_t index) const
{
    if ((index >= m_items.size()) || !IsEnabled() || !IsMouseEnabled() || !m_bClickToJump) {
        return false;
    }
    if (index == GetCurrentIndex()) {
        return false;
    }
    return !IsItemDisabled(index);
}

int32_t Breadcrumb::MeasureTextWidth(IRender* pRender, const std::string& strText, const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty()) {
        return 0;
    }
    MeasureStringParam param;
    param.pFont = GetIFontById(strFontId);
    param.uFormat = TEXT_SINGLELINE;
    return pRender->MeasureString(strText, param).Width();
}

void Breadcrumb::BuildLayout(IRender* pRender, const UiRect& rc)
{
    m_layout.clear();
    if ((pRender == nullptr) || m_items.empty() || (rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }

    const int32_t nPadding = Dpi().GetScaleInt(m_nItemPadding);
    const int32_t nSpacing = Dpi().GetScaleInt(m_nSpacing);

    //Measure the width of each item and separator (the current item uses a bold font and must be measured with that font)
    const size_t nCurrent = GetCurrentIndex();
    std::vector<int32_t> itemWidths;
    itemWidths.reserve(m_items.size());
    int32_t nTotalWidth = 0;
    for (size_t i = 0; i < m_items.size(); ++i) {
        const std::string& strFontId = (i == nCurrent) ? m_strCurrentFont : m_strFont;
        int32_t nWidth = MeasureTextWidth(pRender, m_items[i].text, strFontId) + nPadding * 2;
        if (nWidth < 1) {
            nWidth = 1;
        }
        itemWidths.push_back(nWidth);
        nTotalWidth += nWidth;
    }
    const int32_t nSeparatorWidth = MeasureTextWidth(pRender, m_strSeparator, m_strFont);
    const int32_t nSeparatorCount = static_cast<int32_t>(m_items.size()) - 1;
    if (nSeparatorCount > 0) {
        nTotalWidth += nSeparatorCount * (nSeparatorWidth + nSpacing * 2);
    }

    //Right-align when width is insufficient (left side clipped by AutoClip) to keep the last/current item visible
    int32_t x = rc.left;
    if (nTotalWidth > rc.Width()) {
        x = rc.right - nTotalWidth;
    }

    for (size_t i = 0; i < m_items.size(); ++i) {
        LayoutEntry entry;
        entry.nItemIndex = static_cast<int32_t>(i);
        entry.rc = UiRect(x, rc.top, x + itemWidths[i], rc.bottom);
        m_layout.push_back(entry);
        x += itemWidths[i];

        if ((i + 1 < m_items.size()) && !m_strSeparator.empty()) {
            x += nSpacing;
            if (nSeparatorWidth > 0) {
                LayoutEntry separator;
                separator.nItemIndex = -1;
                separator.rc = UiRect(x, rc.top, x + nSeparatorWidth, rc.bottom);
                m_layout.push_back(separator);
            }
            x += nSeparatorWidth + nSpacing;
        }
    }
}

int32_t Breadcrumb::HitTestItem(const UiPoint& ptMouse) const
{
    for (const LayoutEntry& entry : m_layout) {
        if ((entry.nItemIndex >= 0) && entry.rc.ContainsPt(ptMouse)) {
            return entry.nItemIndex;
        }
    }
    return -1;
}

void Breadcrumb::PaintStateImages(IRender* pRender)
{
    BaseClass::PaintStateImages(pRender);
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if ((rc.Width() <= 0) || (rc.Height() <= 0) || m_items.empty()) {
        m_layout.clear();
        return;
    }

    BuildLayout(pRender, rc);
    if (m_layout.empty()) {
        return;
    }

    std::unique_ptr<AutoClip> spClip = CreateRectClip(pRender, rc, true);
    const int32_t nPadding = Dpi().GetScaleInt(m_nItemPadding);
    const int32_t nRound = Dpi().GetScaleInt(m_nItemRound);
    const int32_t nPillPadding = Dpi().GetScaleInt(2);
    const size_t nCurrent = GetCurrentIndex();

    for (const LayoutEntry& entry : m_layout) {
        if (entry.nItemIndex < 0) {
            //Separators are not interactive and always use the separator color
            DrawBreadcrumbText(pRender, m_strSeparator, entry.rc,
                               TEXT_HCENTER | TEXT_SINGLELINE | TEXT_VCENTER,
                               GetUiColor(m_strSeparatorColor), m_strFont);
            continue;
        }

        const size_t nIndex = static_cast<size_t>(entry.nItemIndex);
        const bool bDisabled = IsItemDisabled(nIndex);
        const bool bPressed = (m_nPressedIndex == entry.nItemIndex);
        const bool bHovered = (m_nHoveredIndex == entry.nItemIndex);

        //Capsule background: drawn only on hover/press; hover takes priority over normal state
        std::string strBgColor;
        if (bPressed) {
            strBgColor = m_strPressedBgColor;
        }
        else if (bHovered) {
            strBgColor = m_strHoveredBgColor;
        }
        if (!strBgColor.empty()) {
            UiRect rcBg = entry.rc;
            rcBg.top += nPillPadding;
            rcBg.bottom -= nPillPadding;
            const UiColor bgColor = GetUiColor(strBgColor);
            if ((rcBg.Width() > 0) && (rcBg.Height() > 0) && !bgColor.IsEmpty()) {
                pRender->FillRoundRect(UiRectF((float)rcBg.left, (float)rcBg.top,
                                               (float)rcBg.right, (float)rcBg.bottom),
                                       (float)nRound, (float)nRound, bgColor);
            }
        }

        //Text color priority: disabled > pressed > hovered > current > normal
        UiColor textColor;
        if (bDisabled) {
            textColor = GetUiColor(m_strDisabledColor);
        }
        else if (bPressed) {
            textColor = GetUiColor(m_strPressedColor);
        }
        else if (bHovered) {
            textColor = GetUiColor(m_strHoveredColor);
        }
        else if (nIndex == nCurrent) {
            textColor = GetUiColor(m_strCurrentColor);
        }
        else {
            textColor = GetUiColor(m_strItemColor);
        }

        //Current item uses a bold font to highlight the "current level"
        const std::string& strFontId = (nIndex == nCurrent) ? m_strCurrentFont : m_strFont;

        UiRect rcText = entry.rc;
        rcText.left += nPadding;
        rcText.right -= nPadding;
        if (rcText.Width() <= 0) {
            continue;
        }
        DrawBreadcrumbText(pRender, m_items[nIndex].text, rcText,
                           TEXT_LEFT | TEXT_SINGLELINE | TEXT_VCENTER, textColor, strFontId);
    }
    spClip.reset();
}

void Breadcrumb::DrawBreadcrumbText(IRender* pRender, const std::string& strText, const UiRect& rc, uint32_t uFormat,
                                    UiColor textColor, const std::string& strFontId)
{
    if ((pRender == nullptr) || strText.empty()) {
        return;
    }
    if (textColor.IsEmpty()) {
        textColor = UiColor(0xFF000000);
    }
    DrawStringParam param;
    param.textRect = rc;
    param.dwTextColor = textColor;
    param.pFont = GetIFontById(strFontId);
    param.uFormat = uFormat;
    pRender->DrawString(strText, param);
}

void Breadcrumb::UpdateCursor(int32_t nHoveredIndex)
{
    if (nHoveredIndex >= 0) {
        SetCursorType(CursorType::kCursorHand);
    }
    else {
        SetCursorType(CursorType::kCursorArrow);
    }
}

bool Breadcrumb::ButtonDown(const EventArgs& msg)
{
    if (IsEnabled() && IsMouseEnabled() && m_bClickToJump && !m_items.empty()) {
        const int32_t nHit = HitTestItem(msg.ptMouse);
        if ((nHit >= 0) && IsItemInteractive(static_cast<size_t>(nHit))) {
            //Record pressed state and capture mouse focus so mouse messages continue to be received while held to end the pressed state
            m_nPressedIndex = nHit;
            SetMouseFocused(true);
            Invalidate();
            GoTo(static_cast<size_t>(nHit));
            return true;
        }
    }
    return BaseClass::ButtonDown(msg);
}

bool Breadcrumb::ButtonUp(const EventArgs& msg)
{
    if (m_nPressedIndex >= 0) {
        m_nPressedIndex = -1;
        Invalidate();
    }
    return BaseClass::ButtonUp(msg);
}

bool Breadcrumb::MouseMove(const EventArgs& msg)
{
    if (msg.eventType == kEventMouseMove) {
        //Update hovered item (only interactive ancestor items participate)
        int32_t nHit = -1;
        if (IsEnabled() && IsMouseEnabled() && m_bClickToJump && !m_items.empty()) {
            nHit = HitTestItem(msg.ptMouse);
            if ((nHit >= 0) && !IsItemInteractive(static_cast<size_t>(nHit))) {
                nHit = -1;
            }
        }
        if (nHit != m_nHoveredIndex) {
            m_nHoveredIndex = nHit;
            UpdateCursor(m_nHoveredIndex);
            Invalidate();
        }
    }
    return BaseClass::MouseMove(msg);
}

bool Breadcrumb::MouseLeave(const EventArgs& msg)
{
    if ((m_nHoveredIndex >= 0) || (m_nPressedIndex >= 0)) {
        m_nHoveredIndex = -1;
        m_nPressedIndex = -1;
        UpdateCursor(m_nHoveredIndex);
        Invalidate();
    }
    return BaseClass::MouseLeave(msg);
}

} // namespace ui

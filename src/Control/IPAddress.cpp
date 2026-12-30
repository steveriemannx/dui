#include "dui/Control/IPAddress.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/Label.h"
#include "dui/Core/Keyboard.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/StringUtil.h"

#include <algorithm>
#include <list>

namespace ui
{

namespace
{
    /** Number of segments (an IPv4 address is divided into four segments)
    */
    constexpr int32_t kSegmentCount = 4;

    /** Maximum value of each segment
    */
    constexpr int32_t kSegmentMaxValue = 255;

    /** Width of each segment edit box
    */
    constexpr int32_t kSegmentWidth = 28;

    /** Width of the separator ('.')
    */
    constexpr int32_t kSeparatorWidth = 6;

    /** Background color of the currently focused segment
    */
    const std::string kHighlightColor("bg_list_item_hovered");

    /** Clamp the value to the valid range
    */
    int32_t ClampSegmentValue(int32_t nValue)
    {
        if (nValue < 0) {
            return 0;
        }
        if (nValue > kSegmentMaxValue) {
            return kSegmentMaxValue;
        }
        return nValue;
    }

    /** Check whether the string consists entirely of numeric characters (returns false for an empty string)
    */
    bool IsAllDigits(const std::string& text)
    {
        if (text.empty()) {
            return false;
        }
        const std::string::value_type kCharZero = static_cast<std::string::value_type>('0');
        const std::string::value_type kCharNine = static_cast<std::string::value_type>('9');
        for (std::string::value_type ch : text) {
            if ((ch < kCharZero) || (ch > kCharNine)) {
                return false;
            }
        }
        return true;
    }

    /** Parse an IP address string; must be four pure-numeric segments; values are clamped to 0~255
     * @param [out] values Parsed four segment values
     * @return Returns true on successful parsing
     */
    bool TryParseIPAddress(const std::string& ipAddress, int32_t values[kSegmentCount])
    {
        std::vector<std::string> ipList = StringUtil::Split(ipAddress, ".");
        if (ipList.size() != static_cast<size_t>(kSegmentCount)) {
            return false;
        }
        int32_t index = 0;
        for (const std::string& part : ipList) {
            if (!IsAllDigits(part)) {
                return false;
            }
            values[index++] = ClampSegmentValue(StringUtil::StringToInt32(part));
        }
        return true;
    }

    /** Check whether the control is one of this control's edit boxes
    */
    bool IsSegmentControl(const std::vector<RichEdit*>& editList, Control* pControl)
    {
        return std::find(editList.begin(), editList.end(), pControl) != editList.end();
    }
}

IPAddress::IPAddress(Window* pWindow):
    HBox(pWindow),
    m_pLastFocus(nullptr),
    m_nFocusIndex(-1),
    m_bAllowEmpty(false),
    m_nSegmentWidth(kSegmentWidth)
{
    // Keyboard focus feedback for interactive controls: show the focus rect by default (drawn only after keyboard interaction, not for mouse interaction)
    SetShowFocusedRect(true);
}

std::string IPAddress::GetType() const { return DUI_CTR_IPADDRESS; }

void IPAddress::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "ip") {
        SetIPAddress(strValue);
    }
    else if (strName == "allow_empty") {
        // Whether to allow empty values (when all four segments are empty, GetIPAddress returns an empty string)
        m_bAllowEmpty = StringUtil::IsValueTrue(strValue);
    }
    else if (strName == "segment_width") {
        // Width of each segment edit box (logical pixels)
        int32_t nWidth = StringUtil::StringToInt32(strValue);
        if (nWidth < 1) {
            nWidth = 1;
        }
        m_nSegmentWidth = nWidth;
        for (RichEdit* pRichEdit : m_editList) {
            if (pRichEdit != nullptr) {
                pRichEdit->SetFixedWidth(UiFixedInt(m_nSegmentWidth), true, true);
            }
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void IPAddress::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    m_editList.clear();
    m_editList.reserve(static_cast<size_t>(kSegmentCount));
    for (int32_t index = 0; index < kSegmentCount; ++index) {
        RichEdit* pRichEdit = new RichEdit(GetWindow());
        pRichEdit->SetAttribute("text_align", "vcenter,hcenter");
        pRichEdit->SetAttribute("limit_text", "3");
        pRichEdit->SetAttribute("want_return_msg", "false");
        pRichEdit->SetAttribute("want_tab", "false");
        pRichEdit->SetAttribute("text_padding", "0,0,0,0");
        pRichEdit->SetAttribute("border_round", "3,3");
        // Show the placeholder "0" when empty to indicate that this segment requires a number
        pRichEdit->SetPromptMode(true);
        pRichEdit->SetPromptText("0");
        pRichEdit->SetAttribute("prompt_color", "text_richedit_prompt");
        pRichEdit->SetNumberOnly(true);
        pRichEdit->SetMinNumber(0);
        pRichEdit->SetMaxNumber(kSegmentMaxValue);
        pRichEdit->SetFixedWidth(UiFixedInt(m_nSegmentWidth), true, true);
        AddItem(pRichEdit);
        m_editList.push_back(pRichEdit);
        if (index != (kSegmentCount - 1)) {
            Label* pLabel = new Label(GetWindow());
            pLabel->SetText(".");
            pLabel->SetAttribute("text_align", "vcenter,hcenter");
            pLabel->SetFixedWidth(UiFixedInt(kSeparatorWidth), true, true);
            pLabel->SetTabStop(false);
            pLabel->SetNoFocus();
            pLabel->SetMouseEnabled(false);
            AddItem(pLabel);
        }
    }

    for (size_t index = 0; index < m_editList.size(); ++index) {
        RichEdit* pRichEdit = m_editList[index];
        if (pRichEdit == nullptr) {
            continue;
        }
        pRichEdit->AttachReturn([this, index](const EventArgs& /*args*/) {
            // Notify the outside (such as a property page) to handle Enter first; if the outside ends editing, do not switch edit boxes
            SendEvent(kEventReturn);
            if (!IsVisible()) {
                return true;
            }
            // After Enter, switch to the next edit box and wrap around
            if (index < m_editList.size()) {
                if (index == (m_editList.size() - 1)) {
                    FocusSegment(0, true);
                }
                else {
                    FocusSegment(index + 1, true);
                }
            }
            return true;
            });
        pRichEdit->AttachEsc([this](const EventArgs& /*args*/) {
            // Notify the outside (such as a property page) to cancel editing
            SendEvent(kEventEsc);
            return true;
            });
        pRichEdit->AttachKillFocus([this, pRichEdit](const EventArgs& args) {
            OnKillFocusEvent(pRichEdit, (Control*)args.wParam);
            return true;
            });
        pRichEdit->AttachSetFocus([this, index](const EventArgs& /*args*/) {
            OnSegmentSetFocus(index);
            return true;
            });
        pRichEdit->AttachTextChanged([this, index](const EventArgs& /*args*/) {
            OnSegmentTextChanged(index);
            return true;
            });
        pRichEdit->AttachEvent(kEventKeyDown, [this, index](const EventArgs& args) {
            return OnSegmentKeyDown(index, args);
            }, 0);
    }
    if (!m_ipAddress.empty()) {
        // IP address set before initialization: apply silently without triggering text change events
        int32_t values[kSegmentCount] = { 0 };
        if (TryParseIPAddress(std::string(m_ipAddress.c_str()), values)) {
            ApplyIPAddress(values);
        }
    }
    // Record the initial value to avoid triggering a text change event immediately after initialization
    m_lastIPAddress = GetSegmentText();
}

void IPAddress::SetFocus()
{
    if (IsNoFocus()) {
        return;
    }
    if (IsVisible() && IsEnabled() && !m_editList.empty()) {
        size_t nIndex = 0;
        auto iter = std::find(m_editList.begin(), m_editList.end(), m_pLastFocus);
        if ((m_pLastFocus != nullptr) && (iter != m_editList.end())) {
            nIndex = static_cast<size_t>(iter - m_editList.begin());
        }
        FocusSegment(nIndex, true);
    }
    else {
        BaseClass::SetFocus();
    }
}

void IPAddress::SetIPAddress(const std::string& ipAddress)
{
    if (ipAddress.empty()) {
        // Setting an empty string is equivalent to clearing the IP address
        ClearIPAddress();
        return;
    }
    int32_t values[kSegmentCount] = { 0 };
    if (!TryParseIPAddress(ipAddress, values)) {
        // Invalid format (not four pure-numeric segments): ignore this setting and do not modify the current value
        return;
    }
    m_ipAddress = ipAddress;
    if (m_editList.size() != static_cast<size_t>(kSegmentCount)) {
        // Not initialized yet; apply during OnInit
        return;
    }
    ApplyIPAddress(values);
    // Programmatic assignment counts as a value change, so send a text change event externally
    NotifyValueChanged();
}

void IPAddress::ApplyIPAddress(const int32_t values[4])
{
    for (int32_t index = 0; index < kSegmentCount; ++index) {
        RichEdit* pRichEdit = m_editList[static_cast<size_t>(index)];
        if (pRichEdit != nullptr) {
            // Programmatic assignment does not trigger text change events
            pRichEdit->SetTextNoEvent(StringUtil::Printf("%d", values[index]));
        }
    }
    UpdateSegmentBkColor();
}

std::string IPAddress::GetSegmentText() const
{
    if (m_editList.size() != static_cast<size_t>(kSegmentCount)) {
        // Before initialization completes, return the IP address set before initialization
        return m_ipAddress.empty() ? std::string() : std::string(m_ipAddress.c_str());
    }
    std::string segmentText;
    for (int32_t index = 0; index < kSegmentCount; ++index) {
        if (index != 0) {
            segmentText += '.';
        }
        RichEdit* pRichEdit = m_editList[static_cast<size_t>(index)];
        if (pRichEdit != nullptr) {
            segmentText += pRichEdit->GetText();
        }
    }
    return segmentText;
}

std::string IPAddress::GetIPAddress() const
{
    if (m_editList.size() != static_cast<size_t>(kSegmentCount)) {
        return m_ipAddress.empty() ? std::string() : std::string(m_ipAddress.c_str());
    }
    bool bAllEmpty = true;
    int32_t values[kSegmentCount] = { 0 };
    for (int32_t index = 0; index < kSegmentCount; ++index) {
        values[index] = GetSegmentNumber(static_cast<size_t>(index));
        RichEdit* pRichEdit = m_editList[static_cast<size_t>(index)];
        if ((pRichEdit != nullptr) && !pRichEdit->GetText().empty()) {
            bAllEmpty = false;
        }
    }
    if (m_bAllowEmpty && bAllEmpty) {
        return std::string();
    }
    return StringUtil::Printf("%d.%d.%d.%d", values[0], values[1], values[2], values[3]);
}

bool IPAddress::IsComplete() const
{
    if (m_editList.size() != static_cast<size_t>(kSegmentCount)) {
        // Before initialization completes, evaluate based on the IP address set before initialization
        int32_t values[kSegmentCount] = { 0 };
        return !m_ipAddress.empty() && TryParseIPAddress(std::string(m_ipAddress.c_str()), values);
    }
    for (RichEdit* pRichEdit : m_editList) {
        if ((pRichEdit == nullptr) || pRichEdit->GetText().empty()) {
            return false;
        }
    }
    return true;
}

bool IPAddress::IsValid() const
{
    if (m_editList.size() != static_cast<size_t>(kSegmentCount)) {
        // Before initialization completes, evaluate based on the IP address set before initialization
        int32_t values[kSegmentCount] = { 0 };
        return !m_ipAddress.empty() && TryParseIPAddress(std::string(m_ipAddress.c_str()), values);
    }
    for (RichEdit* pRichEdit : m_editList) {
        if (pRichEdit == nullptr) {
            return false;
        }
        std::string text = pRichEdit->GetText();
        if (!IsAllDigits(text)) {
            return false;
        }
        const int32_t nValue = StringUtil::StringToInt32(text);
        if ((nValue < 0) || (nValue > kSegmentMaxValue)) {
            return false;
        }
    }
    return true;
}

void IPAddress::ClearIPAddress()
{
    m_ipAddress.clear();
    for (RichEdit* pRichEdit : m_editList) {
        if (pRichEdit != nullptr) {
            pRichEdit->SetTextNoEvent("");
        }
    }
    NotifyValueChanged();
    UpdateSegmentBkColor();
}

bool IPAddress::IsFocused() const
{
    if (BaseClass::IsFocused()) {
        return true;
    }
    for (RichEdit* pRichEdit : m_editList) {
        if ((pRichEdit != nullptr) && pRichEdit->IsFocused()) {
            return true;
        }
    }
    return false;
}

void IPAddress::SendEventMsg(const EventArgs& msg)
{
    if ((msg.GetSender() == this) && (msg.eventType == kEventKillFocus)) {
        Control* pNewFocus = (Control*)msg.wParam;
        if (IsSegmentControl(m_editList, pNewFocus)) {
            // When focus moves from this control itself to one of its edit boxes, the base class also emits a KillFocus event;
            // focus is still inside the control, so a KillFocus event should not be emitted externally
            return;
        }
    }
    BaseClass::SendEventMsg(msg);
}

void IPAddress::OnKillFocusEvent(RichEdit* pRichEdit, Control* pNewFocus)
{
    if ((pNewFocus == this) || IsSegmentControl(m_editList, pNewFocus)) {
        // Focus moves within this control; not considered losing focus
        return;
    }
    m_pLastFocus = pRichEdit;
    m_nFocusIndex = -1;
    UpdateSegmentBkColor();
    // Focus moved to another control; emit the KillFocus event
    SendEvent(kEventKillFocus);
}

void IPAddress::OnSegmentTextChanged(size_t index)
{
    if (index >= m_editList.size()) {
        return;
    }
    RichEdit* pRichEdit = m_editList[index];
    if (pRichEdit == nullptr) {
        return;
    }
    // When 3 digits have been entered, automatically jump to the next segment (the last segment does not jump)
    if (((index + 1) < m_editList.size()) && (pRichEdit->GetText().size() >= 3)) {
        FocusSegment(index + 1, true);
    }
    UpdateSegmentBkColor();
    NotifyValueChanged();
}

bool IPAddress::OnSegmentKeyDown(size_t index, const EventArgs& msg)
{
    // Return value meaning: returning true means the key was not consumed by this control and continues to the edit box's default handling;
    // returning false means the key has been consumed and the edit box will not process it
    if (index >= m_editList.size()) {
        return true;
    }
    RichEdit* pRichEdit = m_editList[index];
    if (pRichEdit == nullptr) {
        return true;
    }
    const bool bCtrl = (msg.modifierKey & ModifierKey::kControl) != 0;
    switch (msg.vkCode) {
    case kVK_OEM_PERIOD:
    case kVK_DECIMAL:
        {
            // Typing '.' switches to the next segment (without inserting the character)
            if ((index + 1) < m_editList.size()) {
                FocusSegment(index + 1, true);
            }
            return false;
        }
    case kVK_BACK:
        {
            // Only switch to the end of the previous segment when the current segment is empty or the caret is at the segment start;
            // otherwise let the edit box handle it, deleting one character before the caret
            int32_t nStartChar = 0;
            int32_t nEndChar = 0;
            pRichEdit->GetSel(nStartChar, nEndChar);
            if ((index > 0) && (pRichEdit->GetText().empty() || ((nStartChar == 0) && (nEndChar == 0)))) {
                FocusSegment(index - 1, false);
                return false;
            }
            return true;
        }
    case kVK_LEFT:
        {
            // Only switch to the end of the previous segment when the caret is at the segment start;
            // otherwise let the edit box handle it, moving the caret left by one character
            int32_t nStartChar = 0;
            int32_t nEndChar = 0;
            pRichEdit->GetSel(nStartChar, nEndChar);
            if ((index > 0) && (nStartChar == 0) && (nEndChar == 0)) {
                FocusSegment(index - 1, false);
                return false;
            }
            return true;
        }
    case kVK_RIGHT:
        {
            // Only switch to the start of the next segment when the caret is at the segment end;
            // otherwise let the edit box handle it, moving the caret right by one character
            int32_t nStartChar = 0;
            int32_t nEndChar = 0;
            pRichEdit->GetSel(nStartChar, nEndChar);
            const int32_t nTextLength = static_cast<int32_t>(pRichEdit->GetText().size());
            if (((index + 1) < m_editList.size()) && (nStartChar == nTextLength) && (nEndChar == nTextLength)) {
                // Place the caret at the start of the next segment
                FocusSegment(index + 1, false, true);
                return false;
            }
            return true;
        }
    case kVK_UP:
        {
            // Ignore when modifier keys are held (e.g. Ctrl+Up) to avoid conflicts with framework shortcuts
            if ((msg.modifierKey & (ModifierKey::kShift | ModifierKey::kControl | ModifierKey::kAlt)) != 0) {
                return true;
            }
            SetSegmentNumber(index, GetSegmentNumber(index) + 1);
            return false;
        }
    case kVK_DOWN:
        {
            // Ignore when modifier keys are held (e.g. Ctrl+Down) to avoid conflicts with framework shortcuts
            if ((msg.modifierKey & (ModifierKey::kShift | ModifierKey::kControl | ModifierKey::kAlt)) != 0) {
                return true;
            }
            SetSegmentNumber(index, GetSegmentNumber(index) - 1);
            return false;
        }
    case kVK_C:
        {
            // Ctrl+C: copy the complete IP address (if the four segments are incomplete, let the edit box copy the currently selected text)
            if (!bCtrl || !IsComplete()) {
                return true;
            }
            const std::string ipAddress = GetIPAddress();
#ifdef DUI_UNICODE
            std::wstring clipboardText(ipAddress.c_str());
#else
            std::wstring clipboardText = StringConvert::UTF8ToWString(ipAddress);
#endif
            Clipboard::SetClipboardText(clipboardText);
            return false;
        }
    case kVK_V:
        {
            // Ctrl+V: if the clipboard contains a complete IP address, paste it as a whole
            if (!bCtrl) {
                return true;
            }
            std::wstring clipboardText;
            if (!Clipboard::GetClipboardText(clipboardText) || clipboardText.empty()) {
                return true;
            }
#ifdef DUI_UNICODE
            std::string text(clipboardText.c_str());
#else
            std::string text = StringConvert::WStringToUTF8(clipboardText);
#endif
            int32_t values[kSegmentCount] = { 0 };
            if (!TryParseIPAddress(text, values)) {
                return true;
            }
            // Paste as a whole (SetIPAddress sends text change events externally when the value changes)
            SetIPAddress(text);
            return false;
        }
    default:
        break;
    }
    // All other keys (digits, Delete, Home/End, etc.) are handled by the edit box by default
    return true;
}

void IPAddress::OnSegmentSetFocus(size_t index)
{
    if (index >= m_editList.size()) {
        return;
    }
    const bool bWasFocused = (m_nFocusIndex >= 0);
    m_nFocusIndex = static_cast<int32_t>(index);
    m_pLastFocus = m_editList[index];
    UpdateSegmentBkColor();
    if (!bWasFocused) {
        // When focus enters from outside the control, emit the SetFocus event externally
        SendEvent(kEventSetFocus);
    }
}

void IPAddress::FocusSegment(size_t index, bool bSelectAll, bool bCaretAtStart)
{
    if (index >= m_editList.size()) {
        return;
    }
    RichEdit* pRichEdit = m_editList[index];
    if (pRichEdit == nullptr) {
        return;
    }
    pRichEdit->SetFocus();
    if (bSelectAll) {
        pRichEdit->SetSelAll();
    }
    else if (bCaretAtStart) {
        pRichEdit->SetSel(0, 0);
    }
    else {
        const int32_t nTextLength = static_cast<int32_t>(pRichEdit->GetText().size());
        pRichEdit->SetSel(nTextLength, nTextLength);
    }
}

void IPAddress::UpdateSegmentBkColor()
{
    for (size_t index = 0; index < m_editList.size(); ++index) {
        RichEdit* pRichEdit = m_editList[index];
        if (pRichEdit == nullptr) {
            continue;
        }
        std::string bkColor;
        if ((static_cast<int32_t>(index) == m_nFocusIndex) && pRichEdit->IsFocused()) {
            bkColor = kHighlightColor;
        }
        pRichEdit->SetBkColor(bkColor);
    }
}

void IPAddress::NotifyValueChanged()
{
    // Compare the raw text of all four segments to ensure value changes such as "a segment changes from empty to 0" also trigger events
    const std::string segmentText = GetSegmentText();
    if (!(m_lastIPAddress == segmentText)) {
        m_lastIPAddress = segmentText;
        SendEvent(kEventTextChanged);
    }
}

int32_t IPAddress::GetSegmentNumber(size_t index) const
{
    if (index >= m_editList.size()) {
        return 0;
    }
    RichEdit* pRichEdit = m_editList[index];
    if (pRichEdit == nullptr) {
        return 0;
    }
    const std::string text = pRichEdit->GetText();
    if (!IsAllDigits(text)) {
        return 0;
    }
    return ClampSegmentValue(StringUtil::StringToInt32(text));
}

void IPAddress::SetSegmentNumber(size_t index, int32_t nValue)
{
    if (index >= m_editList.size()) {
        return;
    }
    RichEdit* pRichEdit = m_editList[index];
    if (pRichEdit == nullptr) {
        return;
    }
    const std::string text = StringUtil::Printf("%d", ClampSegmentValue(nValue));
    if (pRichEdit->GetText() == text) {
        return;
    }
    pRichEdit->SetTextNoEvent(text);
    pRichEdit->SetSelAll();
    UpdateSegmentBkColor();
    NotifyValueChanged();
}

}//namespace ui

#include "dui/Control/HotKey.h"
#include "dui/Control/RichEdit.h"
#include "dui/Core/Keyboard.h"
#include "dui/Utils/StringUtil.h"
#include <map>
#include <list>

namespace ui
{

/** When the system API cannot provide a key name, parse the virtual key code using a fixed English key name (only letters, digits, and F1-F24 are supported)
*/
static uint8_t FindFixedVirtualKey(const std::string& keyName)
{
    if (keyName.size() == 1) {
        const wchar_t chKey = keyName[0];
        if ((chKey >= 'a') && (chKey <= 'z')) {
            return static_cast<uint8_t>(kVK_A + (chKey - 'a'));
        }
        if ((chKey >= '0') && (chKey <= '9')) {
            return static_cast<uint8_t>(kVK_0 + (chKey - '0'));
        }
    }
    else if ((keyName.size() >= 2) && (keyName[0] == 'f')) {
        const int32_t nIndex = StringUtil::StringToInt32(keyName.c_str() + 1);
        if ((nIndex >= 1) && (nIndex <= 24)) {
            return static_cast<uint8_t>(kVK_F1 + nIndex - 1);
        }
    }
    return 0;
}

/** When the system API cannot provide a key name, use a fixed English key name (for displaying hotkeys)
*/
static std::string FindFixedKeyName(uint8_t wVirtualKeyCode)
{
    if ((wVirtualKeyCode >= kVK_A) && (wVirtualKeyCode <= kVK_Z)) {
        return std::string(1, (wchar_t)('A' + (wVirtualKeyCode - kVK_A)));
    }
    if ((wVirtualKeyCode >= kVK_0) && (wVirtualKeyCode <= kVK_9)) {
        return std::string(1, (wchar_t)('0' + (wVirtualKeyCode - kVK_0)));
    }
    if ((wVirtualKeyCode >= kVK_NUMPAD0) && (wVirtualKeyCode <= kVK_NUMPAD9)) {
        return "Num" + std::string(1, (wchar_t)('0' + (wVirtualKeyCode - kVK_NUMPAD0)));
    }
    if ((wVirtualKeyCode >= kVK_F1) && (wVirtualKeyCode <= kVK_F24)) {
        return "F" + StringUtil::Int32ToString((int32_t)wVirtualKeyCode - (int32_t)kVK_F1 + 1);
    }
    switch (wVirtualKeyCode) {
    case kVK_BACK:      return "Backspace";
    case kVK_TAB:       return "Tab";
    case kVK_RETURN:    return "Enter";
    case kVK_SHIFT:     return "Shift";
    case kVK_CONTROL:   return "Ctrl";
    case kVK_MENU:      return "Alt";
    case kVK_PAUSE:     return "Pause";
    case kVK_CAPITAL:   return "CapsLock";
    case kVK_ESCAPE:    return "Esc";
    case kVK_SPACE:     return "Space";
    case kVK_PRIOR:     return "PageUp";
    case kVK_NEXT:      return "PageDown";
    case kVK_END:       return "End";
    case kVK_HOME:      return "Home";
    case kVK_LEFT:      return "Left";
    case kVK_UP:        return "Up";
    case kVK_RIGHT:     return "Right";
    case kVK_DOWN:      return "Down";
    case kVK_INSERT:    return "Insert";
    case kVK_DELETE:    return "Delete";
    case kVK_SNAPSHOT:  return "PrintScreen";
    case kVK_NUMLOCK:   return "NumLock";
    case kVK_SCROLL:    return "ScrollLock";
    case kVK_MULTIPLY:  return "Num*";
    case kVK_ADD:       return "Num+";
    case kVK_SUBTRACT:  return "Num-";
    case kVK_DECIMAL:   return "Num.";
    case kVK_DIVIDE:    return "Num/";
    default:            break;
    }
    return "";
}

#define HOTKEYF_SHIFT           0x01
#define HOTKEYF_CONTROL         0x02
#define HOTKEYF_ALT             0x04
#define HOTKEYF_EXT             0x08

/** Convert modifier key flags in a key message to internal HOTKEYF_* flags
*/
static uint8_t GetHotKeyModifiers(const EventArgs& msg)
{
    uint8_t wModifiers = 0;
    if (msg.modifierKey & ModifierKey::kShift) {
        wModifiers |= HOTKEYF_SHIFT;
    }
    if (msg.modifierKey & ModifierKey::kControl) {
        wModifiers |= HOTKEYF_CONTROL;
    }
    if (msg.modifierKey & ModifierKey::kAlt) {
        wModifiers |= HOTKEYF_ALT;
    }
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    // Extended key flag: only Windows native messages include this in lParam (not available under SDL; ignored)
    if ((msg.lParam >> 16) & kKF_EXTENDED) {
        wModifiers |= HOTKEYF_EXT;
    }
#endif
    return wModifiers;
}

class HotKeyRichEdit : public RichEdit
{
    typedef RichEdit BaseClass;
public:
    HotKeyRichEdit(Window* pWindow, HotKey* pOwner):
        RichEdit(pWindow),
        m_pOwner(pOwner)
    {
    }

    /** Input character
    */
    virtual bool OnChar(const EventArgs& /*msg*/) override
    {
        // Disallow character input
        return true;
    }

    /** Key event
    */
    virtual bool OnKeyDown(const EventArgs& msg) override
    {
        HotKey* pOwner = m_pOwner;
        if (pOwner == nullptr) {
            return true;
        }
        // Modifier flags for this key press
        const uint8_t wModifiers = GetHotKeyModifiers(msg);

        // Esc: cancel this input, restore display of the committed hotkey, and notify the outside (such as a property page) to exit editing
        if (msg.vkCode == kVK_ESCAPE) {
            pOwner->RestoreDisplayText();
            pOwner->SendEvent(kEventEsc);
            return true;
        }
        // Enter: apply the current hotkey and notify the outside (such as a property page) to exit editing
        if (msg.vkCode == kVK_RETURN) {
            pOwner->SendEvent(kEventReturn);
            return true;
        }
        // Delete/Backspace: clear the hotkey
        if ((msg.vkCode == kVK_DELETE) || (msg.vkCode == kVK_BACK)) {
            pOwner->ClearHotKey();
            return true;
        }
        // Windows keys are not recorded as hotkeys
        if ((msg.vkCode == kVK_LWIN) || (msg.vkCode == kVK_RWIN)) {
            return true;
        }
        // Alt plus system combinations are not recorded as hotkeys (to avoid being handled preferentially by the system)
        if ((wModifiers & HOTKEYF_ALT) &&
            ((msg.vkCode == kVK_F4) || (msg.vkCode == kVK_TAB) ||
             (msg.vkCode == kVK_SPACE))) {
            return true;
        }
        // Modifier-only press: preview display only, do not modify the hotkey value
        if ((msg.vkCode == kVK_SHIFT) || (msg.vkCode == kVK_CONTROL) || (msg.vkCode == kVK_MENU)) {
            pOwner->PreviewHotKey(wModifiers);
            return true;
        }
        // Normal key: commit the hotkey (must follow hotkey rules; if not, keep the existing hotkey unchanged)
        std::string sKeyName = Keyboard::GetKeyName(msg.vkCode, (wModifiers & HOTKEYF_EXT) != 0);
        if (sKeyName.empty()) {
            // When the system API cannot provide a key name, use a fixed English key name
            sKeyName = FindFixedKeyName((uint8_t)msg.vkCode);
        }
        if (!sKeyName.empty()) {
            pOwner->ApplyHotKey(static_cast<uint8_t>(msg.vkCode), wModifiers);
        }
        return true;
    }

    /** Key event
    */
    virtual bool OnKeyUp(const EventArgs& msg) override
    {
        // When a modifier key is released, end preview and restore display of the committed hotkey
        if ((msg.vkCode == kVK_SHIFT) || (msg.vkCode == kVK_CONTROL) ||
            (msg.vkCode == kVK_MENU) || (msg.vkCode == kVK_LWIN) || (msg.vkCode == kVK_RWIN)) {
            if (m_pOwner != nullptr) {
                m_pOwner->RestoreDisplayText();
            }
        }
        return true;
    }

private:
    /** Owning hotkey control
    */
    HotKey* m_pOwner;
};

HotKey::HotKey(Window* pWindow):
    HBox(pWindow),
    m_pRichEdit(nullptr),
    m_wVirtualKeyCode(0),
    m_wModifiers(0),
    m_nLastHotKeyValue(0),
    m_bPreviewing(false)
{
    ASSERT(pWindow != nullptr);
    m_pRichEdit = new HotKeyRichEdit(pWindow, this);
    m_pRichEdit->SetAttribute("text_align", "vcenter,left");
    m_pRichEdit->SetAttribute("text_padding", "8,0,8,0");
    m_pRichEdit->SetAttribute("want_tab", "false");
    // When no hotkey is set, display gray placeholder hint text
    m_pRichEdit->SetAttribute("prompt_mode", "true");
    m_pRichEdit->SetAttribute("prompt_color", "text_richedit_prompt");
    m_pRichEdit->SetAttribute("width", "100%");
    m_pRichEdit->SetAttribute("height", "100%");
}

HotKey::~HotKey()
{
    if (!IsInited()) {
        if (m_pRichEdit != nullptr) {
            delete m_pRichEdit;
            m_pRichEdit = nullptr;
        }
    }
}

std::string HotKey::GetType() const { return DUI_CTR_HOTKEY; }

void HotKey::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "default_text") {
        if (m_pRichEdit != nullptr) {
            // Displayed only as placeholder hint text; does not modify the hotkey value
            m_pRichEdit->SetPromptText(strValue);
        }
    }
    else if (strName == "default_text_id") {
        if (m_pRichEdit != nullptr) {
            // Displayed only as placeholder hint text; does not modify the hotkey value
            m_pRichEdit->SetPromptTextId(strValue);
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void HotKey::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    HotKeyRichEdit* pRichEdit = m_pRichEdit;
    ASSERT(pRichEdit != nullptr);
    if (pRichEdit == nullptr) {
        return;
    }
    AddItem(pRichEdit);

    // Use the RichEdit control's focus as the focus of the whole control
    pRichEdit->AttachSetFocus([this](const EventArgs&) {
        // Refresh the focus border display after focus changes
        Invalidate();
        SendEvent(kEventSetFocus);
        return true;
        });
    pRichEdit->AttachKillFocus([this](const EventArgs&) {
        // When focus is lost, end the modifier key preview state
        RestoreDisplayText();
        Invalidate();
        SendEvent(kEventKillFocus);
        return true;
        });

    // Synchronize the displayed text (a hotkey may have been set before initialization)
    UpdateDisplayText();
}

void HotKey::SetFocus()
{
    if (IsVisible() && IsEnabled() && (m_pRichEdit != nullptr)) {
        m_pRichEdit->SetFocus();
    }
}

bool HotKey::IsFocused() const
{
    if (BaseClass::IsFocused()) {
        return true;
    }
    return (m_pRichEdit != nullptr) && m_pRichEdit->IsFocused();
}

bool HotKey::SetHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    uint8_t wNewModifiers = 0;
    if (wModifiers & kHotKey_Shift) {
        wNewModifiers |= (HOTKEYF_SHIFT);
    }
    if (wModifiers & kHotKey_Contrl) {
        wNewModifiers |= (HOTKEYF_CONTROL);
    }
    if (wModifiers & kHotKey_Alt) {
        wNewModifiers |= (HOTKEYF_ALT);
    }
    if (wModifiers & kHotKey_Ext) {
        wNewModifiers |= (HOTKEYF_EXT);
    }
    return ApplyHotKey(wVirtualKeyCode, wNewModifiers);
}

void HotKey::GetHotKey(uint8_t& wVirtualKeyCode, uint8_t& wModifiers) const
{
    wVirtualKeyCode = m_wVirtualKeyCode;
    wModifiers = m_wModifiers;
}

bool HotKey::SetHotKey(uint16_t dwHotKey)
{
    uint8_t wVirtualKeyCode = LOBYTE(dwHotKey);
    uint8_t wModifiers = HIBYTE(dwHotKey);
    return SetHotKey(wVirtualKeyCode, wModifiers);
}

uint16_t HotKey::GetHotKey() const
{
    return MAKEWORD(m_wVirtualKeyCode, m_wModifiers);
}

void HotKey::ClearHotKey()
{
    ApplyHotKey(0, 0);
}

std::string HotKey::GetHotKeyName() const
{
    return FormatHotKeyName(m_wVirtualKeyCode, m_wModifiers);
}

bool HotKey::SetHotKeyName(const std::string& hotKeyName)
{
    std::string hotKeyText = hotKeyName;
    StringUtil::Trim(hotKeyText);
    if (hotKeyText.empty()) {
        // Empty name: equivalent to clearing the hotkey
        ClearHotKey();
        return true;
    }

    std::vector<std::string> hotKeyList = StringUtil::Split(hotKeyText, "+");
    for (std::string& hotKey : hotKeyList) {
        StringUtil::Trim(hotKey);
        hotKey = StringUtil::MakeLowerString(hotKey);
    }
    if (hotKeyList.empty()) {
        return false;
    }
    std::string keyCtrl = GetKeyName(kVK_CONTROL, false);
    std::string keyShift = GetKeyName(kVK_SHIFT, false);
    std::string keyAlt = GetKeyName(kVK_MENU, false);
    keyCtrl = StringUtil::MakeLowerString(keyCtrl);
    keyShift = StringUtil::MakeLowerString(keyShift);
    keyAlt = StringUtil::MakeLowerString(keyAlt);

    uint8_t wModifiers = 0;
    auto iter = hotKeyList.begin();
    while (iter != hotKeyList.end()) {
        const std::string& hotKey = *iter;
        // Modifier matching: accepts both system-localized names and English names, avoiding parse failures under different input methods/keyboard layouts
        if ((hotKey == keyCtrl) || (hotKey == "ctrl") || (hotKey == "control")) {
            wModifiers |= kHotKey_Contrl;
            iter = hotKeyList.erase(iter);
            continue;
        }
        else if ((hotKey == keyShift) || (hotKey == "shift")) {
            wModifiers |= kHotKey_Shift;
            iter = hotKeyList.erase(iter);
            continue;
        }
        else if ((hotKey == keyAlt) || (hotKey == "alt") || (hotKey == "menu")) {
            wModifiers |= kHotKey_Alt;
            iter = hotKeyList.erase(iter);
            continue;
        }
        else {
            ++iter;
        }
    }
    uint8_t wVirtualKeyCode = 0;
    if (!hotKeyList.empty()) {
        std::map<std::string, uint8_t> vkCodeMap;
        std::string temp;
        for (uint32_t vkCode = 0; vkCode <= 256; ++vkCode) {
            temp = StringUtil::MakeLowerString(GetKeyName((uint8_t)vkCode, false));
            if (!temp.empty()) {
                // The same name may map to multiple virtual key codes (for example, some reserved value names duplicate letter keys); keep the first (the standard key code)
                vkCodeMap.insert(std::make_pair(temp, (uint8_t)vkCode));
            }
        }
        for (const std::string& hotKey : hotKeyList) {
            auto pos = vkCodeMap.find(hotKey);
            if (pos != vkCodeMap.end()) {
                // Only one key is supported; ignore the rest
                wVirtualKeyCode = pos->second;
                break;
            }
        }
    }
    if ((wVirtualKeyCode == 0) && !hotKeyList.empty()) {
        std::map<std::string, uint8_t> vkCodeExtMap;
        std::string temp;
        for (uint32_t vkCode = 0; vkCode <= 256; ++vkCode) {
            temp = StringUtil::MakeLowerString(GetKeyName((uint8_t)vkCode, true));
            if (!temp.empty()) {
                vkCodeExtMap.insert(std::make_pair(temp, (uint8_t)vkCode));
            }
        }
        for (const std::string& hotKey : hotKeyList) {
            auto pos = vkCodeExtMap.find(hotKey);
            if (pos != vkCodeExtMap.end()) {
                // Only one key is supported; ignore the rest
                wVirtualKeyCode = pos->second;
                wModifiers |= kHotKey_Ext;
                break;
            }
        }
    }
    if ((wVirtualKeyCode == 0) && !hotKeyList.empty()) {
        // When the system API cannot provide a key name, fall back to fixed English key names (such as letters, digits, F1-F24)
        for (const std::string& hotKey : hotKeyList) {
            uint8_t vkCode = FindFixedVirtualKey(hotKey);
            if (vkCode != 0) {
                wVirtualKeyCode = vkCode;
                break;
            }
        }
    }

    if (wVirtualKeyCode == 0) {
        // Without a main key (for example just "Ctrl"), it is not a valid hotkey
        return false;
    }
    return SetHotKey(wVirtualKeyCode, wModifiers);
}

std::string HotKey::GetKeyName(uint8_t wVirtualKeyCode, bool fExtended)
{
    return Keyboard::GetKeyName((VirtualKeyCode)wVirtualKeyCode, fExtended);
}

bool HotKey::IsValidHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    // The main key cannot be empty or a modifier key itself: a hotkey must include a non-modifier key
    if ((wVirtualKeyCode == 0) ||
        (wVirtualKeyCode == kVK_SHIFT) ||
        (wVirtualKeyCode == kVK_CONTROL) ||
        (wVirtualKeyCode == kVK_MENU)) {
        return false;
    }
    const uint8_t wKeyModifiers = wModifiers & (kHotKey_Contrl | kHotKey_Shift | kHotKey_Alt);
    if (wKeyModifiers == 0) {
        // Without modifiers, only function keys (F1-F24) may be used alone as hotkeys;
        // individual character keys such as letters and digits must be combined with modifiers
        return (wVirtualKeyCode >= kVK_F1) && (wVirtualKeyCode <= kVK_F24);
    }
    if ((wKeyModifiers & kHotKey_Alt) && !(wKeyModifiers & (kHotKey_Contrl | kHotKey_Shift))) {
        // System-reserved Alt combinations are not allowed
        if ((wVirtualKeyCode == kVK_TAB) || (wVirtualKeyCode == kVK_F4) ||
            (wVirtualKeyCode == kVK_ESCAPE) || (wVirtualKeyCode == kVK_SPACE)) {
            return false;
        }
    }
    if ((wKeyModifiers == kHotKey_Contrl) && (wVirtualKeyCode == kVK_ESCAPE)) {
        // Ctrl+Esc is a system-reserved combination (opens the Start menu)
        return false;
    }
    return true;
}

bool HotKey::ApplyHotKey(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    if (wVirtualKeyCode == 0) {
        // An empty virtual key code is treated as clearing the hotkey
        wModifiers = 0;
    }
    else if (!IsValidHotKey(wVirtualKeyCode, wModifiers)) {
        // Does not follow hotkey rules: do not modify the current hotkey
        return false;
    }
    m_bPreviewing = false;
    m_wVirtualKeyCode = wVirtualKeyCode;
    m_wModifiers = wModifiers;
    UpdateDisplayText();
    NotifyHotKeyChanged();
    return true;
}

void HotKey::UpdateDisplayText()
{
    m_bPreviewing = false;
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetTextNoEvent(GetHotKeyName());
        // Place the caret at the start of the text: for long text, prioritize showing leading modifiers (avoid showing only trailing keys)
        m_pRichEdit->SetSel(0, 0);
        m_pRichEdit->ScrollCaret();
    }
}

void HotKey::PreviewHotKey(uint8_t wModifiers)
{
    if ((m_pRichEdit == nullptr) || (wModifiers == 0)) {
        return;
    }
    m_bPreviewing = true;
    m_pRichEdit->SetTextNoEvent(FormatHotKeyName(0, wModifiers));
}

void HotKey::RestoreDisplayText()
{
    if (m_bPreviewing) {
        UpdateDisplayText();
    }
}

void HotKey::NotifyHotKeyChanged()
{
    const uint16_t nHotKeyValue = MAKEWORD(m_wVirtualKeyCode, m_wModifiers);
    if (nHotKeyValue != m_nLastHotKeyValue) {
        m_nLastHotKeyValue = nHotKeyValue;
        SendEvent(kEventTextChanged);
    }
}

std::string HotKey::FormatHotKeyName(uint8_t wVirtualKeyCode, uint8_t wModifiers)
{
    std::string sKeyName;
    auto appendKey = [&sKeyName](const std::string& sKey) {
        if (!sKey.empty()) {
            if (!sKeyName.empty()) {
                sKeyName += " + ";
            }
            sKeyName += sKey;
        }
        };
    // Get key names: modifiers uniformly use fixed names (Ctrl/Shift/Alt); other keys use names from the system API
    // Note: system API names depend on platform/language (for example, the Alt key shows as "Menu" in some environments), which does not match common usage conventions
    auto getKeyName = [](VirtualKeyCode nVirtKey, bool fExtended) -> std::string {
        if ((nVirtKey == kVK_CONTROL) || (nVirtKey == kVK_SHIFT) || (nVirtKey == kVK_MENU)) {
            return FindFixedKeyName((uint8_t)nVirtKey);
        }
        std::string sKey = Keyboard::GetKeyName(nVirtKey, fExtended);
        if (sKey.empty()) {
            sKey = FindFixedKeyName((uint8_t)nVirtKey);
        }
        return sKey;
        };
    if (wModifiers & HOTKEYF_CONTROL) {
        appendKey(getKeyName(kVK_CONTROL, false));
    }
    if (wModifiers & HOTKEYF_SHIFT) {
        appendKey(getKeyName(kVK_SHIFT, false));
    }
    if (wModifiers & HOTKEYF_ALT) {
        appendKey(getKeyName(kVK_MENU, false));
    }
    if ((wVirtualKeyCode != 0) &&
        (wVirtualKeyCode != kVK_SHIFT) && (wVirtualKeyCode != kVK_CONTROL) && (wVirtualKeyCode != kVK_MENU)) {
        appendKey(getKeyName((VirtualKeyCode)wVirtualKeyCode, (wModifiers & HOTKEYF_EXT) != 0));
    }
    return sKeyName;
}

}//namespace ui

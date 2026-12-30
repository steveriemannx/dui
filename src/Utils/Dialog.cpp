#include "dui/Utils/Dialog.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Control/Label.h"
#include "dui/Control/Button.h"
#include "dui/Utils/StringUtil.h"

#include <algorithm>
#include <utility>

namespace ui
{

Dialog::Dialog() :
    m_skinFolder("public"),
    m_nWidth(480),
    m_nHeight(360),
    m_bTextId(false),
    m_bTitleBarVisible(true),
    m_nClickedIndex(-1)
{
}

Dialog::~Dialog()
{
}

void Dialog::SetTitle(const std::string& title)
{
    m_title = title;
}

void Dialog::SetTextIdMode(bool bTextId)
{
    m_bTextId = bTextId;
}

bool Dialog::IsTextIdMode() const
{
    return m_bTextId;
}

void Dialog::SetSkinFolder(const std::string& skinFolder)
{
    m_skinFolder = skinFolder;
}

void Dialog::SetSize(int32_t nWidth, int32_t nHeight)
{
    // Avoid the window being too small for the title bar and button area to be visible
    m_nWidth = std::max<int32_t>(nWidth, 160);
    m_nHeight = std::max<int32_t>(nHeight, 120);
}

void Dialog::SetTitleBarVisible(bool bVisible)
{
    m_bTitleBarVisible = bVisible;
}

void Dialog::SetContentXml(const std::string& contentXml)
{
    m_contentXml = contentXml;
}

bool Dialog::AddButton(const std::string& id, const std::string& text, bool bDefault)
{
    // The button ID must be non-empty: after DoModal returns, it is used to distinguish which button was clicked
    ASSERT(!id.empty());
    if (id.empty()) {
        return false;
    }
    // The button ID must be unique: GetClickedButtonId returns results by ID, so duplicates cannot be distinguished
    for (const ButtonItem& button : m_buttons) {
        if (button.id == id) {
            ASSERT(0);
            return false;
        }
    }

    if (bDefault) {
        // Keep only one default button: the one set later takes effect
        for (ButtonItem& button : m_buttons) {
            button.bDefault = false;
        }
    }
    ButtonItem item;
    item.id = id;
    item.text = text;
    item.bDefault = bDefault;
    m_buttons.push_back(std::move(item));
    return true;
}

void Dialog::AttachInit(std::function<void(Dialog*)> callback)
{
    m_initCallback = std::move(callback);
}

void Dialog::AttachButtonClick(std::function<bool(Dialog*, int32_t)> callback)
{
    m_buttonClickCallback = std::move(callback);
}

std::string Dialog::GetSkinFolder()
{
    return m_skinFolder;
}

std::string Dialog::GetSkinFile()
{
    return BuildWindowXml();
}

std::string Dialog::BuildWindowXml()
{
    std::string xml;
    xml += "<Window class=\"popup_window\"";
    xml += " size=\"";
    xml += StringUtil::Int32ToString(m_nWidth);
    xml += ",";
    xml += StringUtil::Int32ToString(m_nHeight);
    xml += "\"";
    if (m_bTitleBarVisible) {
        xml += " caption=\"0,0,0,36\" sys_menu_rect=\"0,0,36,36\"";
    }
    xml += " icon=\"public/caption/logo.ico\">";

    // Root container: title bar + content area + button area
    xml += "<VBox width=\"stretch\" height=\"stretch\" bkcolor=\"bg_window_main\">";
    if (m_bTitleBarVisible) {
        xml += "<HBox class=\"window_title_bar\">";
        xml += "<Control width=\"18\" height=\"18\" bkimage=\"public/caption/logo.svg\" valign=\"center\" margin=\"8\" tab_stop=\"false\"/>";
        xml += "<Label class=\"title_bar_title\" name=\"dialog_title\" tab_stop=\"false\"/>";
        xml += "<Control tab_stop=\"false\"/>";
        xml += "<Button class=\"btn_window_close\" tab_stop=\"false\"/>";
        xml += "</HBox>";
    }

    // Content area: the XML snippet provided by the caller is inserted as-is
    xml += "<VBox name=\"dialog_content\" width=\"stretch\" height=\"stretch\" padding=\"20,16,20,8\">";
    xml += m_contentXml;
    xml += "</VBox>";

    // Button area: right-aligned; the number of buttons and their text are determined by the caller
    xml += "<HBox name=\"dialog_buttons\" width=\"stretch\" height=\"auto\" child_halign=\"right\" padding=\"20,8,20,20\" child_margin_x=\"10\">";
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        const ButtonItem& item = m_buttons[i];
        xml += "<Button class=\"";
        xml += item.bDefault ? "btn_global_icon_primary" : "btn_global_icon_secondary";
        xml += "\" name=\"dialog_btn_";
        xml += StringUtil::Int32ToString((int32_t)i);
        xml += "\" width=\"80\" height=\"32\"";
        if ((m_bTextId && GlobalManager::Instance().Lang().HasStringByID(item.text))) {
            xml += " text_id=\"";
            xml += XmlEscape(item.text);
            xml += "\"";
        }
        else {
            xml += " text=\"";
            xml += XmlEscape(item.text);
            xml += "\"";
        }
        xml += "/>";
    }
    xml += "</HBox>";
    xml += "</VBox>";
    xml += "</Window>";
    return xml;
}

std::string Dialog::XmlEscape(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (std::string::value_type ch : text) {
        switch (ch) {
        case '&':   result += "&amp;";  break;
        case '<':   result += "&lt;";   break;
        case '>':   result += "&gt;";   break;
        case '\"':  result += "&quot;"; break;
        case '\'':  result += "&apos;"; break;
        default:        result += ch;           break;
        }
    }
    return result;
}

void Dialog::OnInitWindow()
{
    BaseClass::OnInitWindow();

    ui::Label* pTitleLabel = dynamic_cast<ui::Label*>(FindControl("dialog_title"));
    if (pTitleLabel != nullptr) {
        if (m_bTextId) {
            pTitleLabel->SetTextId(m_title);
        }
        else {
            pTitleLabel->SetText(m_title);
        }
    }

    for (size_t i = 0; i < m_buttons.size(); ++i) {
        std::string btnName = "dialog_btn_" + StringUtil::Int32ToString((int32_t)i);
        ui::Button* pButton = dynamic_cast<ui::Button*>(FindControl(btnName));
        if (pButton == nullptr) {
            continue;
        }
        const int32_t nIndex = (int32_t)i;
        pButton->AttachClick([this, nIndex](const ui::EventArgs& /*args*/) {
            m_nClickedIndex = nIndex;
            // The callback runs before the window is destroyed, so content-area control state can be read; returning false keeps the dialog open
            if (m_buttonClickCallback && !m_buttonClickCallback(this, nIndex)) {
                m_nClickedIndex = -1;
                return true;
            }
            CloseWnd(kResultButtonBase + nIndex);
            return true;
        });
    }

    // Initial focus is consistent with the Enter default button mapping: prefer the first default button, otherwise the first button
    const int32_t nDefaultIndex = GetDefaultButtonIndex();
    if (nDefaultIndex >= 0) {
        std::string btnName = "dialog_btn_" + StringUtil::Int32ToString(nDefaultIndex);
        ui::Button* pDefaultButton = dynamic_cast<ui::Button*>(FindControl(btnName));
        if (pDefaultButton != nullptr) {
            pDefaultButton->SetFocus();
        }
    }

#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    // Register with NativeWindow_Windows' Enter key passthrough list so IsDialogMessageDuiLib allows VK_RETURN for this window
    ui::NativeWindow_Windows::SetEnterKeyPassthrough(NativeWnd()->GetHWND(), true);
#endif

    if (m_initCallback) {
        m_initCallback(this);
    }
}

void Dialog::OnPreCloseWindow()
{
#if defined (DUI_BUILD_FOR_WIN) && !defined (DUI_BUILD_FOR_SDL)
    // Unregister Enter key passthrough to avoid affecting other modal dialogs if the window handle is reused
    ui::NativeWindow_Windows::SetEnterKeyPassthrough(NativeWnd()->GetHWND(), false);
#endif
    BaseClass::OnPreCloseWindow();
}

LRESULT Dialog::OnKeyDownMsg(VirtualKeyCode vkCode, uint32_t modifierKey, const NativeMsg& nativeMsg, bool& bHandled)
{
    if (vkCode == kVK_TAB) {
        // On the first TAB navigation, enable focus rectangle display for all buttons (only the focused button is actually visible)
        for (size_t i = 0; i < m_buttons.size(); ++i) {
            std::string btnName = "dialog_btn_" + StringUtil::Int32ToString((int32_t)i);
            ui::Button* pButton = dynamic_cast<ui::Button*>(FindControl(btnName));
            if (pButton != nullptr) {
                pButton->SetShowFocusRect(true);
            }
        }
    }
    return BaseClass::OnKeyDownMsg(vkCode, modifierKey, nativeMsg, bHandled);
}

int32_t Dialog::DoModal(ui::WindowBase* pParentWindow)
{
    m_nClickedIndex = -1;

    // When no button is specified, provide an "OK" button to prevent the dialog from being unclosable
    if (m_buttons.empty()) {
        std::string text;
        if (m_bTextId) {
            text = "STRID_MSGBOX_OK";
        }
        else {
            text = ui::GlobalManager::GetTextById("STRID_MSGBOX_OK");
            if (text.empty()) {
                text = "Ok";
            }
        }
        AddButton("ok", text, true);
    }

    // In bTextId mode, the native window title for the taskbar/Alt+Tab needs to use the translated text
    std::string strWindowTitle = m_title;
    if (m_bTextId) {
        strWindowTitle = ui::GlobalManager::GetTextById(m_title);
    }
    ui::WindowCreateParam createParam(strWindowTitle, true, m_bTextId ? m_title : "");

    // bCloseByEsc=true: ESC closes and returns kWindowCloseCancel(2)
#if defined (DUI_BUILD_FOR_SDL)
    // The SDL platform modal loop treats Enter directly as closing the window, so input controls in the content area cannot receive Enter;
    // disable that behavior here so Enter is handled by the focused control (the default button initially has focus)
    int32_t nResult = BaseClass::DoModal(pParentWindow, createParam, true, false);
#else
    // On Windows, bCloseByEnter=true: Enter closes and returns kWindowCloseOK(1), which is then mapped to the default button;
    // when an inline hook exists, Enter is passed through to the window procedure and handled by the focused button, so this branch is not reached
    int32_t nResult = BaseClass::DoModal(pParentWindow, createParam, true, true);
#endif
    if (nResult < 0) {
        // Window creation failed (NativeWindow returns -1), distinguished from cancel semantics
        return kResultFailed;
    }

    if (nResult == kWindowCloseOK) {
        // Enter key: equivalent to clicking the default button
        m_nClickedIndex = GetDefaultButtonIndex();
        return m_nClickedIndex;
    }

    if (nResult >= kResultButtonBase) {
        // A bottom button was clicked: strip the internal encoding and return the button index
        const int32_t nIndex = nResult - kResultButtonBase;
        if (nIndex < (int32_t)m_buttons.size()) {
            m_nClickedIndex = nIndex;
            return nIndex;
        }
    }

    // ESC key, title bar close button (kWindowCloseNormal=0)
    m_nClickedIndex = -1;
    return kResultCancel;
}

int32_t Dialog::GetDefaultButtonIndex() const
{
    for (size_t i = 0; i < m_buttons.size(); ++i) {
        if (m_buttons[i].bDefault) {
            return (int32_t)i;
        }
    }
    return m_buttons.empty() ? -1 : 0;
}

int32_t Dialog::GetClickedButtonIndex() const
{
    return m_nClickedIndex;
}

std::string Dialog::GetClickedButtonId() const
{
    if ((m_nClickedIndex < 0) || (m_nClickedIndex >= (int32_t)m_buttons.size())) {
        return std::string();
    }
    return m_buttons[(size_t)m_nClickedIndex].id;
}

}//namespace ui

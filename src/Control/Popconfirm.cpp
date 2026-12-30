#include "dui/Control/Popconfirm.h"
#include "dui/Control/Flyout.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Callback.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

namespace
{
/** Parse the icon attribute in XML (case-insensitive, ignoring underscores and hyphens; falls back to the warning icon if unrecognized)
*/
PopconfirmIcon ParseIcon(const std::string& strValue)
{
    std::string strIcon = StringUtil::MakeLowerString(strValue);
    StringUtil::ReplaceAll("_", "", strIcon);
    StringUtil::ReplaceAll("-", "", strIcon);
    if (strIcon == "info") {
        return PopconfirmIcon::kInfo;
    }
    if (strIcon == "success") {
        return PopconfirmIcon::kSuccess;
    }
    if (strIcon == "error") {
        return PopconfirmIcon::kError;
    }
    if (strIcon == "none") {
        return PopconfirmIcon::kNone;
    }
    return PopconfirmIcon::kWarning;
}

/** Parse the ok_type attribute in XML (case-insensitive, ignoring underscores and hyphens; falls back to the primary-color button if unrecognized)
*/
PopconfirmOkType ParseOkType(const std::string& strValue)
{
    std::string strType = StringUtil::MakeLowerString(strValue);
    StringUtil::ReplaceAll("_", "", strType);
    StringUtil::ReplaceAll("-", "", strType);
    if (strType == "default") {
        return PopconfirmOkType::kDefault;
    }
    if (strType == "danger") {
        return PopconfirmOkType::kDanger;
    }
    return PopconfirmOkType::kPrimary;
}

/** Localization key: OK */
const std::string& GetOkLangId()
{
    static const std::string kOkId("STRID_PUBLIC_STRING_OK");
    return kOkId;
}

/** Localization key: Cancel */
const std::string& GetCancelLangId()
{
    static const std::string kCancelId("STRID_PUBLIC_STRING_CANCEL");
    return kCancelId;
}
} // namespace

Popconfirm::Popconfirm(Window* pWindow) :
    BaseClass(pWindow)
{
    // Button text defaults to the framework localization keys and follows language switching automatically
    m_strOkTextId = GetOkLangId();
    m_strCancelTextId = GetCancelLangId();
}

Popconfirm::~Popconfirm() = default;

std::string Popconfirm::GetType() const
{
    return DUI_CTR_POPCONFIRM;
}

void Popconfirm::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "description") {
        SetDescription(strValue);
    }
    else if ((strName == "description_id") || (strName == "descriptionid")) {
        SetDescriptionId(strValue);
    }
    else if ((strName == "content") ) {
        // Compatible with usage migrated from Popover: the Popconfirm description text is the original Popover body text
        SetDescription(strValue);
    }
    else if ((strName == "content_id") || (strName == "contentid")) {
        SetDescriptionId(strValue);
    }
    else if (strName == "icon") {
        SetIcon(ParseIcon(strValue));
    }
    else if ((strName == "ok_text") || (strName == "oktext")) {
        SetOkText(strValue);
    }
    else if ((strName == "ok_text_id") || (strName == "oktextid")) {
        SetOkTextId(strValue);
    }
    else if ((strName == "cancel_text") || (strName == "canceltext")) {
        SetCancelText(strValue);
    }
    else if ((strName == "cancel_text_id") || (strName == "canceltextid")) {
        SetCancelTextId(strValue);
    }
    else if ((strName == "show_cancel") || (strName == "showcancel")) {
        SetShowCancel(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "ok_type") || (strName == "oktype")) {
        SetOkType(ParseOkType(strValue));
    }
    else if ((strName == "close_on_ok") || (strName == "closeonok")) {
        SetCloseOnOk(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void Popconfirm::SetDescription(const std::string& strDescription)
{
    // Description changes only affect the next opening: an already open card keeps its content to avoid flicker
    m_strDescription = strDescription;
    m_strDescriptionId.clear();
}

std::string Popconfirm::GetDescription() const
{
    if (!m_strDescriptionId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strDescriptionId.c_str());
    }
    return m_strDescription;
}

void Popconfirm::SetDescriptionId(const std::string& strDescriptionId)
{
    m_strDescriptionId = strDescriptionId;
    m_strDescription.clear();
}

void Popconfirm::SetIcon(PopconfirmIcon icon)
{
    // The icon affects the card XML structure; an already shown card stays unchanged and takes effect on next opening
    m_icon = icon;
}

void Popconfirm::SetOkText(const std::string& strText)
{
    m_strOkText = strText;
    if (!strText.empty()) {
        // Literal text explicitly set: the localization ID yields (otherwise the ID takes precedence and the setting appears to have "no effect")
        m_strOkTextId.clear();
    }
    else {
        m_strOkTextId = GetOkLangId();
    }
}

std::string Popconfirm::GetOkText() const
{
    if (!m_strOkTextId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strOkTextId.c_str());
    }
    return m_strOkText;
}

void Popconfirm::SetOkTextId(const std::string& strTextId)
{
    m_strOkTextId = strTextId;
    if (!strTextId.empty()) {
        m_strOkText.clear();
    }
    else {
        m_strOkTextId = GetOkLangId();
    }
}

void Popconfirm::SetCancelText(const std::string& strText)
{
    m_strCancelText = strText;
    if (!strText.empty()) {
        m_strCancelTextId.clear();
    }
    else {
        m_strCancelTextId = GetCancelLangId();
    }
}

std::string Popconfirm::GetCancelText() const
{
    if (!m_strCancelTextId.empty()) {
        return GlobalManager::Instance().Lang().GetStringByID(m_strCancelTextId.c_str());
    }
    return m_strCancelText;
}

void Popconfirm::SetCancelTextId(const std::string& strTextId)
{
    m_strCancelTextId = strTextId;
    if (!strTextId.empty()) {
        m_strCancelText.clear();
    }
    else {
        m_strCancelTextId = GetCancelLangId();
    }
}

void Popconfirm::SetShowCancel(bool bShowCancel)
{
    // The button row affects the card XML structure; an already shown card stays unchanged and takes effect on next opening
    m_bShowCancel = bShowCancel;
}

void Popconfirm::SetOkType(PopconfirmOkType okType)
{
    m_okType = okType;
}

void Popconfirm::SetCloseOnOk(bool bCloseOnOk)
{
    m_bCloseOnOk = bCloseOnOk;
}

void Popconfirm::Confirm()
{
    SendEvent(kEventPopconfirmConfirm);
    if (m_bCloseOnOk) {
        HideWithReason(PopoverCloseReason::kConfirm);
    }
}

void Popconfirm::Cancel()
{
    SendEvent(kEventPopconfirmCancel);
    HideWithReason(PopoverCloseReason::kCancel);
}

void Popconfirm::AppendTextAttribute(std::string& xml, const std::string& strTextId, const std::string& strText) const
{
    if (!strTextId.empty()) {
        xml += " text_id=\"";
        xml += EscapeXmlText(strTextId);
        xml += "\"";
    }
    else {
        xml += " text=\"";
        xml += EscapeXmlText(strText);
        xml += "\"";
    }
}

std::string Popconfirm::GetOkClassName() const
{
    switch (m_okType) {
    case PopconfirmOkType::kDefault:
        return "popconfirm_btn_ok_default";
    case PopconfirmOkType::kDanger:
        return "popconfirm_btn_ok_danger";
    default:
        return "popconfirm_btn_ok_primary";
    }
}

std::string Popconfirm::BuildCardBodyXml() const
{
    // Title row: icon + title (when the title is empty, only the icon is shown)
    std::string xml;
    xml += "<HBox width=\"stretch\" height=\"auto\">";
    if (m_icon != PopconfirmIcon::kNone) {
        std::string strIconClass = "popconfirm_icon_warning";
        switch (m_icon) {
        case PopconfirmIcon::kInfo:
            strIconClass = "popconfirm_icon_info";
            break;
        case PopconfirmIcon::kSuccess:
            strIconClass = "popconfirm_icon_success";
            break;
        case PopconfirmIcon::kError:
            strIconClass = "popconfirm_icon_error";
            break;
        default:
            break;
        }
        xml += "<Control class=\"";
        xml += strIconClass;
        // Vertically center the icon and the first line of the title text: the icon is 16 and the title line height is about 20, so a 1-pixel downward offset aligns them
        xml += "\" width=\"16\" height=\"16\" margin=\"0,1,8,0\" mouse_enabled=\"false\" tab_stop=\"false\"/>";
    }
    xml += "<Label class=\"popconfirm_title\"";
    AppendTextAttribute(xml, GetTitleId(), GetTitle());
    xml += "/>";
    xml += "</HBox>";

    // Description (optional)
    if (!m_strDescription.empty() || !m_strDescriptionId.empty()) {
        xml += "<Label class=\"popconfirm_description\"";
        AppendTextAttribute(xml, GetDescriptionId(), GetDescription());
        xml += " margin=\"0,6,0,0\"/>";
    }

    // Button row: right-aligned; Cancel button first, OK button last (consistent with Ant Design)
    xml += "<HBox width=\"auto\" height=\"auto\" halign=\"right\" margin=\"0,12,0,0\">";
    if (m_bShowCancel) {
        xml += "<Button class=\"popconfirm_btn_cancel\" name=\"popconfirm_cancel\"";
        AppendTextAttribute(xml, GetCancelTextId(), GetCancelText());
        xml += "/>";
    }
    xml += "<Button class=\"";
    xml += GetOkClassName();
    xml += "\" name=\"popconfirm_ok\"";
    AppendTextAttribute(xml, GetOkTextId(), GetOkText());
    if (m_bShowCancel) {
        xml += " margin=\"8,0,0,0\"";
    }
    xml += "/>";
    xml += "</HBox>";
    return xml;
}

void Popconfirm::InitializeCard(Flyout* pFlyout)
{
    if (pFlyout != nullptr) {
        Control* pOk = pFlyout->FindControl("popconfirm_ok");
        if (pOk != nullptr) {
            pOk->AttachEvent(kEventClick, UiBind(this, [this](const EventArgs& /*msg*/) -> bool {
                Confirm();
                return true;
                }, std::placeholders::_1), 0);
        }
        Control* pCancel = pFlyout->FindControl("popconfirm_cancel");
        if (pCancel != nullptr) {
            pCancel->AttachEvent(kEventClick, UiBind(this, [this](const EventArgs& /*msg*/) -> bool {
                Cancel();
                return true;
                }, std::placeholders::_1), 0);
        }
    }
    // The base class binds the card's own mouse enter/leave events (close timing when triggered by hover)
    BaseClass::InitializeCard(pFlyout);
}

} // namespace ui

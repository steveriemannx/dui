#include "dui/Control/TagInput.h"
#include "dui/Control/RichEdit.h"
#include "dui/Control/Button.h"
#include "dui/Control/Label.h"
#include "dui/Box/HBox.h"
#include "dui/Layout/HFlowLayout.h"
#include "dui/Utils/StringUtil.h"
#include <algorithm>
#include <list>
#include <memory>

namespace ui
{
/** Horizontal flow layout dedicated to TagInput: the last child control (the edit control) always fills the
*   remaining width of its row; when the remaining width is smaller than the minimum width of the edit control,
*   the edit control starts a new row and fills the whole row. The other child controls (the tags) are arranged
*   and wrapped by the original HFlowLayout rules.
*/
class TagInputLayout : public HFlowLayout
{
    typedef HFlowLayout BaseClass;
public:
    TagInputLayout() = default;

    /** Sets the edit control (the last visible non-floating child control)
    */
    void SetEditControl(Control* pEdit) { m_pEdit = pEdit; }

    virtual UiSize64 ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly = false) override
    {
        if (m_pEdit != nullptr) {
            AdjustEditWidth(items, rc);
        }
        return BaseClass::ArrangeChildren(items, rc, bEstimateOnly);
    }

    virtual UiSize64 EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable) override
    {
        if (m_pEdit != nullptr) {
            UiRect rc(0, 0, szAvailable.cx, szAvailable.cy);
            AdjustEditWidth(items, rc);
        }
        return BaseClass::EstimateLayoutSize(items, szAvailable);
    }

private:
    /** Computes the width of the edit control from the arrangement of the tags and sets it as a fixed width
    */
    void AdjustEditWidth(const std::vector<Control*>& items, UiRect rc)
    {
        if (m_pEdit == nullptr) {
            return;
        }
        //Kept consistent with HFlowLayout: remove the container padding first
        DeflatePadding(rc);

        const UiSize szAvailable(rc.Width(), rc.Height());
        int32_t nPosX = rc.left;
        bool bRowHasItem = false;
        for (Control* pControl : items) {
            if ((pControl == nullptr) || (pControl == m_pEdit) || !pControl->IsVisible() || pControl->IsFloat()) {
                continue;
            }
            const UiMargin rcMargin = pControl->GetMargin();
            UiEstSize estSize = pControl->EstimateSize(szAvailable);
            int32_t nWidth = estSize.cx.GetInt32();
            if (estSize.cx.IsStretch()) {
                //Tags should not have a stretch width; clamp it as a fallback
                nWidth = 0;
            }
            nWidth = std::clamp(nWidth, pControl->GetMinWidth(), pControl->GetMaxWidth());
            nWidth = std::max(nWidth, 0);

            if (bRowHasItem && (nPosX + rcMargin.left + nWidth + rcMargin.right > rc.right)) {
                //Wrap to the next row
                nPosX = rc.left;
            }
            nPosX += rcMargin.left + nWidth + rcMargin.right + GetChildMarginX();
            bRowHasItem = true;
        }

        //The edit control comes after the tags; reserve at least its minimum width, otherwise start a new row
        const UiMargin rcEditMargin = m_pEdit->GetMargin();
        const int32_t nMinWidth = std::max(m_pEdit->GetMinWidth(), 0);
        if (bRowHasItem && (nPosX + rcEditMargin.left + nMinWidth + rcEditMargin.right > rc.right)) {
            nPosX = rc.left;
        }
        int32_t nEditWidth = rc.right - nPosX - rcEditMargin.left - rcEditMargin.right;
        nEditWidth = std::max(nEditWidth, nMinWidth);
        //Set the fixed width during layout: do not trigger a re-layout and do not scale by DPI again (the value is already in physical pixels)
        m_pEdit->SetFixedWidth(UiFixedInt(nEditWidth), false, false);
    }

private:
    /** Non-owning observer of the internal edit control owned by the TagInput container
    */
    Control* m_pEdit = nullptr;
};

/** Edit control dedicated to TagInput: pressing Backspace in an empty text deletes the last tag
*/
class TagInputEdit : public RichEdit
{
    typedef RichEdit BaseClass;
public:
    explicit TagInputEdit(Window* pWindow) : RichEdit(pWindow), m_pOwner(nullptr) {}

    /** Sets the owning TagInput control
    */
    void SetOwner(TagInput* pOwner) { m_pOwner = pOwner; }

    virtual bool OnKeyDown(const EventArgs& msg) override
    {
        if ((msg.vkCode == kVK_BACK) && (m_pOwner != nullptr)) {
            std::string text = GetText();
            if (StringUtil::Trim(text).empty()) {
                //When the edit control is empty, Backspace is handled by TagInput to delete the last tag
                if (m_pOwner->HandleEditBackspace()) {
                    return true;
                }
            }
        }
        return BaseClass::OnKeyDown(msg);
    }

private:
    /** Non-owning back-pointer to the owning TagInput control, which owns this edit control
    */
    TagInput* m_pOwner;
};

TagInput::TagInput(Window* pWindow) :
    BaseClass(pWindow, new TagInputLayout()),
    m_pEdit(nullptr),
    m_bAllowDuplicate(false),
    m_nMaxCount(0),
    m_bRemovingTag(false)
{
}

std::string TagInput::GetType() const
{
    return DUI_CTR_TAG_INPUT;
}

void TagInput::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    //dui does not support variable expansion in attribute values
    const std::string& strValue = strValue2;
    if ((strName == "prompt_text") || (strName == "prompttext")) {
        m_promptText = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "prompt_text_id") || (strName == "prompt_textid") || (strName == "prompttextid")) {
        m_promptTextId = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "prompt_color") || (strName == "promptcolor")) {
        m_promptColor = strValue;
        if (m_pEdit != nullptr) {
            m_pEdit->SetAttribute(strName, strValue);
        }
    }
    else if ((strName == "allow_duplicate") || (strName == "allowduplicate")) {
        SetAllowDuplicate(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "max_count") || (strName == "maxcount")) {
        SetMaxCount(StringUtil::StringToInt32(strValue.c_str()));
    }
    else if (strName == "delimiter") {
        m_delimiter = strValue;
    }
    else if (strName == "tags") {
        if (m_pEdit != nullptr) {
            RemoveAllTags();
            ParseInitTags(strValue);
        }
        else {
            m_initTags = strValue;
        }
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void TagInput::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    //Create the internal edit control first so it always is the last child control; new tags are inserted before it
    auto pEdit = std::make_unique<TagInputEdit>(GetWindow());
    TagInputEdit* pEditControl = pEdit.get();
    pEditControl->SetOwner(this);
    pEditControl->SetClass("tag_input_edit");
    pEditControl->SetAttribute("single_line", "true");
    pEditControl->SetAttribute("want_tab", "false");
    //Do not handle Enter as a new line; TagInput receives the Enter key and creates a tag
    pEditControl->SetAttribute("want_return", "false");
    pEditControl->SetAttribute("prompt_mode", "true");
    if (!m_promptText.empty()) {
        pEditControl->SetAttribute("prompt_text", std::string(m_promptText.c_str()));
    }
    if (!m_promptTextId.empty()) {
        pEditControl->SetAttribute("prompt_text_id", std::string(m_promptTextId.c_str()));
    }
    if (!m_promptColor.empty()) {
        pEditControl->SetAttribute("prompt_color", std::string(m_promptColor.c_str()));
    }
    if (!AddOwnedItem(std::move(pEdit))) {
        return;
    }
    // m_pEdit is a non-owning observer; the container owns the edit control.
    m_pEdit = pEditControl;
    static_cast<TagInputLayout*>(GetLayout())->SetEditControl(m_pEdit);

    //Enter: commit the tag
    m_pEdit->AttachReturn([this](const EventArgs& /*args*/) {
        CommitInput();
        return true;
        });
    //Text changed: a delimiter creates a tag and the text-changed event is forwarded
    m_pEdit->AttachTextChanged([this](const EventArgs& /*args*/) {
        HandleEditTextChanged();
        return true;
        });

    //A click on an empty area of the container moves the focus to the edit control
    AttachButtonDown([this](const EventArgs& /*args*/) {
        if (m_pEdit != nullptr) {
            m_pEdit->SetFocus();
        }
        return true;
        });

    //Create the initial tags (the edit control is in place now, so the tags are inserted before it)
    if (!m_initTags.empty()) {
        ParseInitTags(m_initTags.c_str());
    }
}

void TagInput::SetFocus()
{
    if (m_pEdit != nullptr) {
        m_pEdit->SetFocus();
    }
    else {
        BaseClass::SetFocus();
    }
}

bool TagInput::AddTag(const std::string& text)
{
    if (m_pEdit == nullptr) {
        //The control is not initialized yet, so cache the tag in the initial tags
        std::string strText = StringUtil::Trim(text.c_str());
        if (strText.empty()) {
            return false;
        }
        if (m_initTags.empty()) {
            m_initTags = strText;
        }
        else {
            std::string init = m_initTags.c_str();
            init += ";";
            init += strText;
            m_initTags = init;
        }
        return true;
    }

    std::string strText = StringUtil::Trim(text.c_str());
    if (strText.empty()) {
        return false;
    }
    if (!m_bAllowDuplicate && IsTagExists(strText)) {
        return false;
    }
    if ((m_nMaxCount > 0) && (static_cast<int32_t>(m_tags.size()) >= m_nMaxCount)) {
        return false;
    }

    std::unique_ptr<Control> pTag(CreateTagItem(strText));
    if (!pTag) {
        return false;
    }
    const size_t nIndex = m_tags.size();
    if (!AddOwnedItemAt(std::move(pTag), nIndex)) {
        return false;
    }
    m_tags.push_back(strText);
    SendEvent(kEventTagAdded, static_cast<WPARAM>(nIndex));
    return true;
}

bool TagInput::RemoveTagAt(size_t index)
{
    if (m_bRemovingTag) {
        //Reentrancy guard: deleting a tag again inside an event callback would make the index and container state inconsistent; ignore it
        return false;
    }
    if (index >= m_tags.size()) {
        return false;
    }
    m_bRemovingTag = true;
    //Trigger the event first so the callback can still read the text of the deleted tag
    SendEvent(kEventTagRemoved, static_cast<WPARAM>(index));
    //The event callback may have modified the tag collection; revalidate the index before removal
    if (index < m_tags.size()) {
        RemoveItemAt(index);
        m_tags.erase(m_tags.begin() + index);
    }
    m_bRemovingTag = false;
    return true;
}

void TagInput::RemoveAllTags()
{
    while (!m_tags.empty()) {
        //Exit when inside a removal callback or removal fails, avoiding infinite loops caused by reentrancy
        if (!RemoveTagAt(m_tags.size() - 1)) {
            break;
        }
    }
}

size_t TagInput::GetTagCount() const
{
    return m_tags.size();
}

std::string TagInput::GetTagText(size_t index) const
{
    if (index >= m_tags.size()) {
        return std::string();
    }
    return std::string(m_tags[index].c_str());
}

void TagInput::SetAllowDuplicate(bool bAllowDuplicate)
{
    m_bAllowDuplicate = bAllowDuplicate;
}

bool TagInput::IsAllowDuplicate() const
{
    return m_bAllowDuplicate;
}

void TagInput::SetMaxCount(int32_t nMaxCount)
{
    m_nMaxCount = (nMaxCount > 0) ? nMaxCount : 0;
}

int32_t TagInput::GetMaxCount() const
{
    return m_nMaxCount;
}

RichEdit* TagInput::GetEditControl() const
{
    return m_pEdit;
}

Control* TagInput::CreateTagItem(const std::string& text)
{
    std::unique_ptr<HBox> pTag = std::make_unique<HBox>(GetWindow());
    pTag->SetClass("tag_input_tag");

    std::unique_ptr<Label> pText = std::make_unique<Label>(GetWindow());
    pText->SetClass("tag_input_tag_text");
    //The text does not intercept the mouse; clicks pass through to the tag container
    pText->SetMouseEnabled(false);
    pText->SetText(text);
    if (!pTag->AddOwnedItem(std::move(pText))) {
        return nullptr;
    }

    std::unique_ptr<Button> pClose = std::make_unique<Button>(GetWindow());
    pClose->SetClass("tag_input_tag_close");
    //The close button does not take part in Tab key navigation
    pClose->SetTabStop(false);
    Button* pCloseControl = pClose.get();
    if (!pTag->AddOwnedItem(std::move(pClose))) {
        return nullptr;
    }

    //Legacy transfer boundary: the returned raw pointer is adopted immediately by AddTag through AddOwnedItemAt.
    //The callbacks capture pTagControl/pCloseControl, which stay alive for the lifetime of the owned children.
    HBox* pTagControl = pTag.get();

    //Click on the body of the tag (not on the close button)
    pTagControl->AttachButtonUp([this, pTagControl](const EventArgs& /*args*/) {
        size_t nIndex = GetItemIndex(pTagControl);
        if (nIndex != Box::InvalidIndex) {
            SendEvent(kEventTagClick, static_cast<WPARAM>(nIndex));
        }
        return true;
        });

    //Click on the close button: remove by the current actual index (the index may have changed during removal)
    pCloseControl->AttachClick([this, pTagControl](const EventArgs& /*args*/) {
        size_t nIndex = GetItemIndex(pTagControl);
        if (nIndex != Box::InvalidIndex) {
            RemoveTagAt(nIndex);
        }
        return true;
        });
    return pTag.release();
}

void TagInput::CommitInput()
{
    if (m_pEdit == nullptr) {
        return;
    }
    std::string text = m_pEdit->GetText();
    text = StringUtil::Trim(text.c_str());
    if (text.empty()) {
        return;
    }
    if (AddTag(text)) {
        m_pEdit->SetText("");
        m_pEdit->SetFocus();
    }
}

bool TagInput::HandleEditBackspace()
{
    if (m_tags.empty()) {
        return false;
    }
    return RemoveTagAt(m_tags.size() - 1);
}

void TagInput::HandleEditTextChanged()
{
    //Forward the text-changed event
    SendEvent(kEventTextChanged);

    if ((m_pEdit == nullptr) || m_delimiter.empty()) {
        return;
    }
    std::string text = m_pEdit->GetText();
    const std::string delimiter = m_delimiter.c_str();
    size_t nPos = text.find(delimiter);
    if (nPos == std::string::npos) {
        return;
    }
    std::string prefix = StringUtil::Trim(text.substr(0, nPos).c_str());
    std::string suffix = text.substr(nPos + delimiter.size());
    if (!prefix.empty()) {
        AddTag(prefix);
    }
    m_pEdit->SetText(suffix);
    m_pEdit->SetFocus();
}

bool TagInput::IsTagExists(const std::string& text) const
{
    for (const UiString& tag : m_tags) {
        if (text == tag.c_str()) {
            return true;
        }
    }
    return false;
}

void TagInput::ParseInitTags(const std::string& tags)
{
    if (tags.empty()) {
        return;
    }
    std::vector<std::string> tagList = StringUtil::Split(std::string(tags), std::string(";"));
    for (const std::string& tag : tagList) {
        std::string strTag = StringUtil::Trim(tag.c_str());
        if (!strTag.empty()) {
            AddTag(strTag);
        }
    }
}

} // namespace ui

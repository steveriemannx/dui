#ifndef UI_CONTROL_OPTION_H_
#define UI_CONTROL_OPTION_H_

#include "dui/Control/CheckBox.h"
#include "dui/dui_defs.h"

namespace ui
{

/** Radio button control (historical name; XML node name is Option)

    Option is a historical name kept permanently for XML resource compatibility; do not rename it.
    Its actual semantics are a radio button: it inherits CheckBox's two states and icons, and uses the group attribute together with
    Window's OptionGroup table to enforce mutual exclusion within a group.

    New code should use the equivalent RadioButton control (see dui/Control/RadioButton.h):
    the two are two labels for the same implementation, behave identically, and share the same group table — within the same group name
    they remain mutually exclusive across both types. No behavioral difference may be introduced between them.

    Note: this template is also inherited by ListBoxItemTemplate / ListCtrlItemTemplate,
    where it acts as the "selectable item base class", so the template name is not renamed to Radio.
*/
template<typename InheritType = Control>
class OptionTemplate : public CheckBoxTemplate<InheritType>
{
    typedef CheckBoxTemplate<InheritType> BaseClass;
public:
    explicit OptionTemplate(Window* pWindow);
    virtual ~OptionTemplate() override;
        
    /// Override the parent class method to provide personalized functionality; please refer to the parent class declaration
    virtual std::string GetType() const override;
    virtual void SetWindow(Window* pWindow) override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void Selected(bool bSelected, bool bTriggerEvent = false, uint64_t vkFlag = 0) override;
    virtual void Activate(const EventArgs* pMsg) override;

    /**
     * @brief Get the name of the group it belongs to
     * @return Returns the group name
     */
    virtual std::string GetGroup() const;

    /**
     * @brief Set the group it belongs to
     * @param[in] strGroupName The group name
     * @return None
     */
    virtual void SetGroup(const std::string& strGroupName);

private:

    //Name of the group it belongs to (controls in the same group perform radio state control)
    UiString m_sGroupName;
};

template<typename InheritType>
OptionTemplate<InheritType>::OptionTemplate(Window* pWindow) :
    CheckBoxTemplate<InheritType>(pWindow),
    m_sGroupName()
{
}

template<typename InheritType>
OptionTemplate<InheritType>::~OptionTemplate()
{
    if (!m_sGroupName.empty() && this->GetWindow()) {
        this->GetWindow()->RemoveOptionGroup(m_sGroupName.c_str(), this);
    }
}

template<typename InheritType>
inline std::string OptionTemplate<InheritType>::GetType() const { return DUI_CTR_OPTION; }

template<>
inline std::string OptionTemplate<Box>::GetType() const { return DUI_CTR_OPTIONBOX; }

template<>
inline std::string OptionTemplate<HBox>::GetType() const { return DUI_CTR_OPTIONHBOX; }

template<>
inline std::string OptionTemplate<VBox>::GetType() const { return DUI_CTR_OPTIONVBOX; }

template<typename InheritType>
void OptionTemplate<InheritType>::SetWindow(Window* pWindow)
{
    BaseClass::SetWindow(pWindow);
    if (!m_sGroupName.empty()) {
        if (this->GetWindow()) {
            this->GetWindow()->AddOptionGroup(m_sGroupName.c_str(), this);
        }
    }
}

template<typename InheritType>
void OptionTemplate<InheritType>::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "group") {
        SetGroup(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

template<typename InheritType>
void OptionTemplate<InheritType>::Selected(bool bSelected, bool bTriggerEvent, uint64_t /*vkFlag*/)
{
    bool isChanged = this->IsSelected() != bSelected;
    this->SetSelected(bSelected);

    if (this->GetWindow() != nullptr) {
        if (this->IsSelected()) {
            if (!m_sGroupName.empty()) {
                std::vector<Control*>* aOptionGroup = this->GetWindow()->GetOptionGroup(m_sGroupName.c_str());
                ASSERT(aOptionGroup);
                if (aOptionGroup) {
                    for (auto it = aOptionGroup->begin(); it != aOptionGroup->end(); ++it) {
                        //The group may contain instances with different InheritType (such as Option and OptionBox,
                        //or RadioButton/ListBoxItem derived from this template), so dynamic_cast must be used to verify
                        auto pControl = dynamic_cast<OptionTemplate<InheritType>*>(*it);
                        if ((pControl != nullptr) && pControl != this) {
                            pControl->Selected(false, bTriggerEvent);
                        }
                    }
                }
            }

            if (isChanged && bTriggerEvent) {
                this->SendEvent(kEventSelect);
            }
        }
        else {
            if (isChanged && bTriggerEvent) {
                this->SendEvent(kEventUnSelect);
            }
        }
    }

    this->Invalidate();
}

template<typename InheritType>
void OptionTemplate<InheritType>::Activate(const EventArgs* pMsg)
{
    if (!this->IsActivatable()) {
        return;
    }
    uint64_t vkFlag = 0;
    if (pMsg != nullptr) {
        if ((pMsg->eventType == kEventMouseButtonDown) || (pMsg->eventType == kEventMouseButtonUp)) {
            vkFlag |= kVkLButton;
        }
        if ((pMsg->eventType == kEventMouseRButtonDown) || (pMsg->eventType == kEventMouseRButtonUp)) {
            vkFlag |= kVkRButton;
        }
        if (this->IsKeyDown(*pMsg, ModifierKey::kControl)) {
            vkFlag |= kVkControl;
        }
        if (this->IsKeyDown(*pMsg, ModifierKey::kShift)) {
            vkFlag |= kVkShift;
        }
    }    
    Selected(true, true, vkFlag);
    ButtonTemplate<InheritType>::Activate(pMsg);
}

template<typename InheritType>
std::string OptionTemplate<InheritType>::GetGroup() const
{
    return m_sGroupName.c_str();
}

template<typename InheritType>
void OptionTemplate<InheritType>::SetGroup(const std::string& strGroupName)
{
    if (strGroupName.empty()) {
        if (m_sGroupName.empty()) {
            return;
        }
        if (this->GetWindow()) {
            this->GetWindow()->RemoveOptionGroup(m_sGroupName.c_str(), this);
        }
        m_sGroupName.clear();
    }
    else {
        if (m_sGroupName == strGroupName) {
            return;
        }
        if (!m_sGroupName.empty() && this->GetWindow()) {
            this->GetWindow()->RemoveOptionGroup(m_sGroupName.c_str(), this);
        }
        m_sGroupName = strGroupName;
        if (this->GetWindow()) {
            this->GetWindow()->AddOptionGroup(m_sGroupName.c_str(), this);
        }
    }

    Selected(this->IsSelected(), true);
}

typedef OptionTemplate<Control> Option;
typedef OptionTemplate<Box> OptionBox;
typedef OptionTemplate<HBox> OptionHBox;
typedef OptionTemplate<VBox> OptionVBox;

}

#endif // UI_CONTROL_OPTION_H_

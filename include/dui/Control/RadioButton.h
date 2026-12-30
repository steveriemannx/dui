#ifndef UI_CONTROL_RADIOBUTTON_H_
#define UI_CONTROL_RADIOBUTTON_H_

#include "dui/Control/Option.h"
#include "dui/dui_defs.h"

namespace ui
{

/** Radio button control (recommended name, XML node name RadioButton)

    RadioButton and Option are two labels for the same implementation, with no behavioral difference:
    this class only overrides GetType(); group exclusivity, group attribute parsing, and the checked event are all inherited from
    OptionTemplate, so changes to the base class take effect for both without maintaining two implementations.

    - New code is recommended to use RadioButton / <RadioButton>;
    - Option / <Option> is a legacy name kept permanently as an XML resource compatibility name;
    - Both share the same OptionGroup table in Window: the same group name is mutually exclusive across both types.

    Container forms correspond one-to-one with Option and are all registered as XML nodes:
      RadioButton       / <RadioButton>       inherits Control
      RadioButtonBox    / <RadioButtonBox>    inherits Box
      RadioButtonHBox   / <RadioButtonHBox>   inherits HBox
      RadioButtonVBox   / <RadioButtonVBox>   inherits VBox
*/
template<typename InheritType = Control>
class RadioButtonTemplate : public OptionTemplate<InheritType>
{
    typedef OptionTemplate<InheritType> BaseClass;
public:
    explicit RadioButtonTemplate(Window* pWindow);

    /// Override the parent class method: only change the control type name; all other functionality is identical to the parent
    virtual std::string GetType() const override;

    // This class adds no members; cleanup of the owning group is handled by the base class destructor
};

template<typename InheritType>
RadioButtonTemplate<InheritType>::RadioButtonTemplate(Window* pWindow) :
    OptionTemplate<InheritType>(pWindow)
{
}

template<typename InheritType>
inline std::string RadioButtonTemplate<InheritType>::GetType() const { return DUI_CTR_RADIOBUTTON; }

template<>
inline std::string RadioButtonTemplate<Box>::GetType() const { return DUI_CTR_RADIOBUTTONBOX; }

template<>
inline std::string RadioButtonTemplate<HBox>::GetType() const { return DUI_CTR_RADIOBUTTONHBOX; }

template<>
inline std::string RadioButtonTemplate<VBox>::GetType() const { return DUI_CTR_RADIOBUTTONVBOX; }

/** Radio button (XML node name RadioButton)
*/
typedef RadioButtonTemplate<Control> RadioButton;

/** Radio button container (XML node name RadioButtonBox)
*/
typedef RadioButtonTemplate<Box> RadioButtonBox;

/** Horizontally arranged radio button container (XML node name RadioButtonHBox)
*/
typedef RadioButtonTemplate<HBox> RadioButtonHBox;

/** Vertically arranged radio button container (XML node name RadioButtonVBox)
*/
typedef RadioButtonTemplate<VBox> RadioButtonVBox;

}

#endif // UI_CONTROL_RADIOBUTTON_H_

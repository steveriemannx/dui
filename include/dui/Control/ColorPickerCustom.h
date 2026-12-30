#ifndef UI_CONTROL_COLORPICKER_CUSTOM_H_
#define UI_CONTROL_COLORPICKER_CUSTOM_H_

#include "dui/Core/Box.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Control/ColorControl.h"
#include "dui/Control/ColorSlider.h"
#include "dui/Control/RichEdit.h"

namespace ui
{
/** Color picker: custom color
*/
class RichEdit;
class ColorPickerRegular;
class DUI_API ColorPickerCustom : public Box
{
    typedef Box BaseClass;
public:
    explicit ColorPickerCustom(Window* pWindow);

    /** Gets the control type
    */
    virtual std::string GetType() const override;

    /** Selects a color
    */
    void SelectColor(const UiColor& color);

    /** Sets the control position
    */
    virtual void SetPos(UiRect rc) override;

    /** Listens for color selection events
    * @param [in] callback Callback invoked when the selected color changes
    * @param [in] callbackID The ID corresponding to this callback (used to remove the callback)
    * Parameter description:
    *    wParam: The newly selected color value; construct a color with UiColor((uint32_t)wParam)
    *    lParam: The previously selected color value; construct a color with UiColor((uint32_t)lParam)
    */
    void AttachSelectColor(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelectColor, callback, callbackID); }

private:
    /** Reason for the color change
    */
    enum class ChangeReason
    {
        ColorUpdate,    // Color value updated from another page
        ColorSpectrum,    // Color spectrum
        ColorRegular,    // Standard color table
        NewColorEdit,    // Editable box for the new color

        ColorARGB_A,    // ARGB color change
        ColorARGB_R,    // ARGB color change
        ColorARGB_G,    // ARGB color change
        ColorARGB_B,    // ARGB color change

        ColorHSV_H,        // HSV color change
        ColorHSV_S,        // HSV color change
        ColorHSV_V,        // HSV color change

        ColorHSL_H,        // HSL color change
        ColorHSL_S,        // HSL color change
        ColorHSL_L,        // HSL color change
    };

    /** Initialization
    */
    void InitPicker();

    /** The color changed
    */
    void OnColorChanged(WPARAM wParam, LPARAM lParam, ChangeReason reason);

    /** Checks whether the input is a valid color string, for example "#FF123456"
    */
    bool IsValidColorString(const std::string& colorText) const;

private:
    /** UI controls for one color channel
    */
    struct ColorUI
    {
        // Control that displays the color value
        RichEdit* m_pColorEdit = nullptr;

        // Control that adjusts the color value
        ColorSlider* m_pColorSlider = nullptr;
    };

    /** Initializes an RGB channel
    */
    void InitRGB(const ColorUI& colorUI, ChangeReason reason);

    /** Initializes an HSV channel
    */
    void InitHSV(const ColorUI& colorUI, int32_t maxValue, ChangeReason reason);

    /** Initializes an HSL channel
    */
    void InitHSL(const ColorUI& colorUI, int32_t maxValue, ChangeReason reason);

    /** Updates RGB
    * @param [in] flag: 0 - A, 1 - R, 2 - G, 3 - B
    */
    void UpdateRGB(const ColorUI& colorUI, const UiColor& color, int32_t flag);

    /** Updates HSV
    */
    void UpdateHSV(const ColorUI& colorUIH, const ColorUI& colorUIS, const ColorUI& colorUIV, const UiColor& color, ChangeReason reason);

    /** Updates HSL
    */
    void UpdateHSL(const ColorUI& colorUIH, const ColorUI& colorUIS, const ColorUI& colorUIL, const UiColor& color, ChangeReason reason);

    /** RGB color changed
    */
    void OnRGBChanged(ChangeReason reason);

    /** HSV color changed
    */
    void OnHSVChanged(ChangeReason reason);

    /** HSL color changed
    */
    void OnHSLChanged(ChangeReason reason);

private:
    /** Whether initialization has completed
    */
    bool m_bPickerInited;

    /** The old color
    */
    UiColor m_oldColor;

    /** Standard color picker control pointer
    */
    ColorPickerRegular* m_pRegularPicker;

    /** Spectrum control
    */
    ColorControl* m_pSpectrumControl;

    /** Text box control pointer for the newly selected color
    */
    ControlPtrT<RichEdit> m_pNewColorEdit;

private:
    /** RGB color adjustment controls
    */
    ColorUI m_rgbA;
    ColorUI m_rgbR;
    ColorUI m_rgbG;
    ColorUI m_rgbB;

    /** HSV color adjustment controls
    */
    ColorUI m_hsvH;
    ColorUI m_hsvS;
    ColorUI m_hsvV;

    /** HSL color adjustment controls
    */
    ColorUI m_hslH;
    ColorUI m_hslS;
    ColorUI m_hslL;
};

}//namespace ui

#endif //UI_CONTROL_COLORPICKER_CUSTOM_H_

#ifndef UI_CORE_STATE_COLOR_MAP2_H_
#define UI_CORE_STATE_COLOR_MAP2_H_

#include "dui/Render/IRender.h"
#include "dui/Core/UiTypes.h"

namespace ui 
{
/** Mapping between control states and color values, with support for more properties
*/
class Control;
class IRender;
class DUI_API StateColorMap2
{
public:
    explicit StateColorMap2(Control* pControl);

    /** Get the color value; returns empty if the color is not present
    * @param [in] stateType State for which to get the color value; see the ControlStateType enum
    * @return The color string configured for the specified state
    */
    std::string GetStateColor(ControlStateType stateType) const;

    /** Get the control color rectangle margin for the specified state
     * @param [in] stateType State for which to get the color value; see the ControlStateType enum
     * @return The color rectangle margin configured for the specified state
     */
    UiMargin GetStateColorMargin(ControlStateType stateType) const;

    /** Get the control color rectangle corner radius for the specified state
     * @param [in] stateType State for which to get the color value; see the ControlStateType enum
     * @return The color rectangle corner radius configured for the specified state
     */
    UiSize GetStateColorRound(ControlStateType stateType) const;

    /** Set the control color, color margin, and color rectangle corner radius for the specified state
     * @param [in] stateType State for which to set the color value; see the ControlStateType enum
     * @param [in] color Color value to set; this value must exist in global.xml
     * @param [in] colorMargin Color rectangle margin to set; if not set, the color rectangle coincides with the control rectangle
     * @param [in] colorRound Color rectangle corner radius to set; if not set, the color rectangle follows the shape of the control rectangle
     */
    void SetStateColor(ControlStateType stateType, const std::string& color);
    void SetStateColorMargin(ControlStateType stateType, const UiMargin& colorMargin);
    void SetStateColorRound(ControlStateType stateType, const UiSize& colorRound);

    /** Set the minimum width or height of the state color area (resolves line width distortion caused by precision loss after DPI scaling)
    * @param [in] fMinWidth Minimum width of the state color area to set, before DPI scaling
    * @param [in] fMinHeight Minimum height of the state color area to set, before DPI scaling
    */
    void SetStateColorMinWidth(float fMinWidth);
    void SetStateColorMinHeight(float fMinHeight);

    /** Get the minimum width or height of the state color area (before DPI scaling)
    */
    float GetStateColorMinWidth() const;
    float GetStateColorMinHeight() const;

public:
    /** Whether a color is defined for the Hovered state
    */
    bool HasHotColor() const { return HasHoveredColor(); }
    bool HasHoveredColor() const;

    /** Whether a color value is defined for the specified state
    */
    bool HasStateColor(ControlStateType stateType) const;

    /** Whether a color value is available for painting the specified state (includes inactive-state colors; intended for performance-sensitive paths and does not construct strings)
    */
    bool HasPaintStateColor(ControlStateType stateType) const;

    /** Whether any color values are present
    */
    bool HasStateColors() const;

public:
    /** Paint the color for the specified state
    */
    void PaintStateColor(IRender* pRender, const UiRect& rcPaint, ControlStateType stateType) const;

private:
    /** Get the state color value for painting (inactive state takes priority; falls back to the active state color when not configured)
    */
    std::string GetPaintStateColor(ControlStateType stateType) const;

    /** Paint the color for the specified state (using a pre-fetched color value)
    */
    void DoPaintStateColor(IRender* pRender, const UiRect& rcPaint, ControlStateType stateType, UiColor colorValue, uint8_t nAlpha = 255) const;

private:
    /** Basic properties of each color
    */
    struct TColorProperty
    {
        //Color string
        UiString m_colorStr;

        //Margin of this color
        UiMargin16 m_colorMargin;

        //Corner radius of this color
        UiSize16 m_colorRound;
    };

private:
    /** Associated control interface
    */
    Control* m_pControl;

    /** Minimum width of the state color area (before DPI scaling)
    */
    float m_fStateColorMinWidth;

    /** Minimum height of the state color area (before DPI scaling)
    */
    float m_fStateColorMinHeight;

    /** Mapping table of states to color values
    */
    std::vector<TColorProperty> m_stateColors;
};

} // namespace ui

#endif // UI_CORE_STATE_COLOR_MAP2_H_

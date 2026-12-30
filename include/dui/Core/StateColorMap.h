#ifndef UI_CORE_STATE_COLOR_MAP_H_
#define UI_CORE_STATE_COLOR_MAP_H_

#include "dui/Render/IRender.h"
#include "dui/Core/UiTypes.h"

namespace ui 
{
/** Mapping of control states to color values
*/
class Control;
class IRender;
class DUI_API StateColorMap
{
public:
    explicit StateColorMap(Control* pControl);

    /** Get the color value; returns empty if the color is not included
    */
    std::string GetStateColor(ControlStateType stateType) const;

    /** Set the color value
    */
    void SetStateColor(ControlStateType stateType, const std::string& color);

public:
    /** Whether it contains the color of the Hot state
    */
    bool HasHotColor() const;
    bool HasHoveredColor() const { return HasHotColor(); }
    bool EqualsStateColor(ControlStateType stateType, const std::string& color) const;

    /** Whether it contains the specified color value
    */
    bool HasStateColor(ControlStateType stateType) const;

    /** Whether it contains any color value
    */
    bool HasStateColors() const;

public:
    /** Draw the color of the specified state
    */
    void PaintStateColor(IRender* pRender, const UiRect& rcPaint, ControlStateType stateType) const;

private:
    /** The associated control interface
    */
    Control* m_pControl;

    /** Mapping table from states to color values (the state count is fixed at kControlStateCount; uses a built-in array to avoid extra heap allocations)
    */
    UiString m_stateColors[kControlStateCount];
};

} // namespace ui

#endif // UI_CORE_STATE_COLOR_MAP_H_

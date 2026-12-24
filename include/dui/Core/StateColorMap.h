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
    bool EqualsStateColor(ControlStateType stateType, const std::string& color) const { return GetStateColor(stateType) == color; }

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

    /** 状态与颜色值的映射表（状态数量固定为kControlStateCount，使用内置数组，避免额外的堆分配）
    */
    UiString m_stateColors[kControlStateCount];
};

} // namespace ui

#endif // UI_CORE_STATE_COLOR_MAP_H_

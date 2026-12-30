#ifndef UI_CONTROL_COLORPICKER_STANDARD_H_
#define UI_CONTROL_COLORPICKER_STANDARD_H_

#include "dui/Core/Control.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Color picker: standard colors
*/
class DUI_API ColorPickerStandard : public Control
{
    typedef Control BaseClass;
public:
    explicit ColorPickerStandard(Window* pWindow);

/** Get the control type
    */
    virtual std::string GetType() const override;

/** Select a color
    */
    void SelectColor(const UiColor& color);

    /**
* @brief Entry point for painting the control
* @param[in] pRender Target drawing area
* @param[in] rcPaint Drawing coordinates
* @return None
    */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;

/** Draw a color map of tiled regular hexagons inside a rectangle, filling the rectangle as much as possible
    */
    void DrawColorMap(IRender* pRender, const UiRect& rect);

/** Draw a regular hexagon (filled via a polygon vertex path)
* @param [in] pRender Render interface
* @param [in] centerPt Center point of the regular hexagon
* @param [in] radius Radius of the regular hexagon, the distance from the center to a vertex (also the side length)
* @param [in] penColor Pen color; if 0, no border is drawn
* @param [in] penWidth Pen width; if 0, no border is drawn
* @param [in] brushColor Brush color; if 0, fill with the color
    */
    bool DrawRegularHexagon(IRender* pRender, const UiPointF& centerPt, int32_t radius,
                            const UiColor& penColor, float penWidth, const UiColor& brushColor);

/** Mouse move
    */
    virtual bool MouseMove(const EventArgs& msg) override;

/** Left mouse button down
    */
    virtual bool ButtonDown(const EventArgs& msg) override;

/** Get the color information at the current mouse position
    */
    bool GetColorInfo(const UiPoint& ptMouse, UiColor& ptColor, std::string& colorNameId) const;

/** Calculate the distance between two points
    */
    float GetPointsDistance(const UiPointF& pt1, const UiPointF& pt2) const;

/** Initialize the color table
    */
    void InitColorMap();

/** Listen for color selection events
* @param [in] callback Callback invoked when the selected color changes
* @param [in] callbackID ID associated with this callback (used to remove the callback)
* Parameter description:
*    wParam: The newly selected color value; create a color with UiColor((uint32_t)wParam)
*    lParam: The previously selected color value; create a color with UiColor((uint32_t)lParam)
    */
    void AttachSelectColor(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelectColor, callback, callbackID); }

private:
/** Color table
    */
    struct ColorInfo
    {
// Color value
        UiColor color;

// Display name of the color value
        UiString colorNameId;

// Center point of the hexagon for this color
        UiPointF centerPt;
    };
    std::vector<ColorInfo> m_colorMap;

/** Radius of the regular hexagon
    */
    int32_t m_radius;

/** Currently selected color
    */
    UiColor m_selectedColor;
};

}//namespace ui

#endif //UI_CONTROL_COLORPICKER_STANDARD_H_

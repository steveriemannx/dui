#ifndef UI_CONTROL_COLORPICKER_STANDARD_GRAY_H_
#define UI_CONTROL_COLORPICKER_STANDARD_GRAY_H_

#include "dui/Core/Control.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Color picker: standard colors, gray
*/
class DUI_API ColorPickerStandardGray : public Control
{
    typedef Control BaseClass;
public:
    explicit ColorPickerStandardGray(Window* pWindow);

    /** Get the control type
    */
    virtual std::string GetType() const override;

    /** Select a color
    */
    void SelectColor(const UiColor& color);

    /**
    * @brief Entry function for painting the control
    * @param[in] pRender Specifies the drawing area
    * @param[in] rcPaint Specifies the drawing rectangle
    * @return None
    */
    virtual void Paint(IRender* pRender, const UiRect& rcPaint) override;

    /** Calculate the control size (width and height)
        If an image is set and either width or height is set to auto, the final size is calculated from the image size and text size
     *  @param [in] szAvailable Available size, excluding padding and margin
     *  @return Estimated control size, including padding (Box) and excluding margin
     */
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;

    /** Draw a color map tiled with regular hexagons within a rectangle, filling the rectangle as much as possible
    */
    void DrawColorMap(IRender* pRender, const UiRect& rect);

    /** Draw a regular hexagon (fills the path using polygon vertices)
    * @param [in] pRender Render interface
    * @param [in] centerPt Coordinates of the hexagon center
    * @param [in] radius Radius of the hexagon, the distance from the center to a vertex (also the side length)
    * @param [in] penColor Pen color; if 0, no border is drawn
    * @param [in] penWidth Pen width; if 0, no border is drawn
    * @param [in] brushColor Brush color; if 0, the color is filled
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

    /** Initialize the color map
    */
    void InitColorMap();

    /** Listen for color selection events
    * @param [in] callback Callback invoked when the selected color changes
    * @param [in] callbackID ID of the callback (used to remove the callback)
    *  Parameters:
    *    wParam: The newly selected color value; UiColor((uint32_t)wParam) creates the color
    *    lParam: The previously selected color value; UiColor((uint32_t)lParam) creates the color
    */
    void AttachSelectColor(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelectColor, callback, callbackID); }

private:
    /** Color map
    */
    struct ColorInfo
    {
        // Color value
        UiColor color;

        // Coordinates of the hexagon center for this color
        UiPointF centerPt;

        /** Radius of the hexagon
        */
        int32_t m_radius;

        // Color name resource ID
        UiString m_colorNameId;
    };
    std::vector<ColorInfo> m_colorMap;

    /** The currently selected color
    */
    UiColor m_selectedColor;
};

}//namespace ui

#endif //UI_CONTROL_COLORPICKER_STANDARD_GRAY_H_


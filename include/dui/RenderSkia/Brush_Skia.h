#ifndef UI_RENDER_SKIA_BRUSH_H_
#define UI_RENDER_SKIA_BRUSH_H_

#include "dui/Render/IRender.h"

class SkPaint;
class SkBitmap;

namespace ui 
{

/** Brush_Skia is the Skia implementation of IBrush, used to describe solid or gradient fills; key points:
 *  1. Stores the brush color, type, and gradient start/end points
 *  2. Sets the corresponding shader on SkPaint according to the brush type
 */
class Brush_Skia : public IBrush
{
public:
    explicit Brush_Skia(UiColor color);
    Brush_Skia(const Brush_Skia& r);
    Brush_Skia& operator=(const Brush_Skia& r) = delete;

    /// Override parent class methods; refer to the parent class declaration
    virtual std::unique_ptr<IBrush> Clone() const override;

    /** Get the brush type
    */
    virtual BrushType GetBrushType() const override;

    /** Get the brush color (start color for gradient brushes)
    */
    virtual UiColor GetColor() const override;

    /** Set the brush to a solid color brush
    */
    virtual void SetSolid(UiColor color) override;

    /** Set a linear gradient
    */
    virtual void SetLinearGradient(UiColor endColor, const UiPointF& startPt, const UiPointF& endPt) override;

    /** Set a radial gradient
    */
    virtual void SetRadialGradient(UiColor endColor, const UiPointF& center, float radius) override;

public:
    /** Set the corresponding shader on the Paint object according to the brush type (effective for non-solid brushes)
    * @param [in,out] skPaint Target Paint object
    * @param [in] offsetX Canvas origin offset on the X axis
    * @param [in] offsetY Canvas origin offset on the Y axis
    */
    void ApplyShader(SkPaint& skPaint, float offsetX, float offsetY) const;

private:
    /** Brush color (start color for gradient brushes)
    */
    UiColor m_color;

    /** Brush type
    */
    BrushType m_brushType;

    /** Gradient end color
    */
    UiColor m_endColor;

    /** Gradient start point / gradient center point
    */
    UiPointF m_startPt;

    /** Gradient end point
    */
    UiPointF m_endPt;

    /** Radius of the radial gradient
    */
    float m_fRadius;
};

} // namespace ui

#endif // UI_RENDER_SKIA_BRUSH_H_

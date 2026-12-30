#ifndef UI_RENDER_SKIA_PEN_H_
#define UI_RENDER_SKIA_PEN_H_

#include "dui/Render/IRender.h"

#include <vector>

namespace ui 
{

class Pen_Skia : public IPen
{
public:
    explicit Pen_Skia(UiColor color, float fWidth = 1.0f);
    Pen_Skia(const Pen_Skia& r);
    Pen_Skia& operator=(const Pen_Skia& r) = delete;

    /** Set the pen width
    */
    virtual void SetWidth(float fWidth) override;

    /** Get the pen width
    */
    virtual float GetWidth() const override;

    /** Set the pen color
    */
    virtual void SetColor(UiColor color) override;

    /** Get the pen color
    */
    virtual UiColor GetColor() const override;

    /** Set the cap style at the start of a line segment
    */
    virtual void SetStartCap(LineCap cap) override;

    /** Get the cap style at the start of a line segment
    */
    virtual LineCap GetStartCap() const override;

    /** Set the cap style at the end of a line segment
    */
    virtual void SetEndCap(LineCap cap) override;

    /** Get the cap style at the end of a line segment
    */
    virtual LineCap GetEndCap() const override;

    /** Set the dash cap style
    */
    virtual void SetDashCap(LineCap cap) override;

    /** Get the dash cap style
    */
    virtual LineCap GetDashCap() const override;

    /** Set the join style used at the ends of line segments
    */
    virtual void SetLineJoin(LineJoin join) override;

    /** Get the join style used at the ends of line segments
    */
    virtual LineJoin GetLineJoin() const override;

    /** Set the line style to draw
    */
    virtual void SetDashStyle(DashStyle style) override;

    /** Get the line style to draw
    */
    virtual DashStyle GetDashStyle() const override;

    /** Set a custom dash pattern
    */
    virtual void SetDashPattern(const float* intervals, int32_t count) override;

    /** Whether a custom dash pattern is set
    */
    virtual bool HasDashPattern() const override;

    /** Set whether anti-aliasing is enabled
    */
    virtual void SetAntiAlias(bool bAntiAlias) override;

    /** Whether anti-aliasing is enabled
    */
    virtual bool IsAntiAlias() const override;

    /** Set the miter limit at joins
    */
    virtual void SetMiterLimit(float fMiterLimit) override;

    /** Get the miter limit at joins
    */
    virtual float GetMiterLimit() const override;

    /** Get the element list of the custom dash pattern (empty means not set)
    */
    const std::vector<float>& GetDashPattern() const;

    /** Copy the Pen object
    */
    virtual std::unique_ptr<IPen> Clone() const override;

private:
    /** Pen color
    */
    UiColor m_color;

    /** Pen width
    */
    float m_fWidth;

    /** Cap shape at the start of a line segment
    */
    LineCap m_startCap;

    /** Dash cap shape
    */
    LineCap m_dashCap;

    /** Cap shape at the end of a line segment
    */
    LineCap m_endCap;

    /** Join style used at the ends of line segments where this segment meets another segment
    */
    LineJoin m_lineJoin;

    /** Dash style
    */
    DashStyle m_dashStyle;

    /** Custom dash pattern (pairs of solid length and gap length)
    */
    std::vector<float> m_dashPattern;

    /** Whether anti-aliasing is enabled
    */
    bool m_bAntiAlias;

    /** Miter limit at joins
    */
    float m_fMiterLimit;
};

} // namespace ui

#endif // UI_RENDER_SKIA_PEN_H_

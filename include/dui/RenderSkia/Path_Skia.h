#ifndef UI_RENDER_SKIA_PATH_H_
#define UI_RENDER_SKIA_PATH_H_

#include "dui/Render/IRender.h"

class SkPathBuilder;

namespace ui 
{

/** Path_Skia is the Skia implementation of IPath. It builds and transforms paths using SkPathBuilder. Key capabilities:
 *  1. Supports adding geometric shapes such as lines, Bezier curves, rectangles, ellipses, arcs and polygons
 *  2. Supports setting the fill type and transforming paths with a matrix
 *  3. Supports computing the path's bounding rectangle and cloning the path object
 */
class Path_Skia : public IPath
{
public:
    Path_Skia();
    virtual ~Path_Skia() override;
    Path_Skia(const Path_Skia& r);
    Path_Skia& operator=(const Path_Skia& r) = delete;

    /// Overrides base-class methods; see the base-class declarations: clone and reset
    virtual std::unique_ptr<IPath> Clone() const override;
    virtual void Reset() override;

    /** Closes the current path
    */
    virtual void Close() override;

    /// Overrides base-class methods; see the base-class declarations: fill type
    virtual void SetFillType(FillType mode) override;
    virtual FillType GetFillType() const override;

    /// Overrides base-class methods; see the base-class declarations: add geometry
    virtual void AddLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2) override;
    virtual void AddLine(float x1, float y1, float x2, float y2) override;
    virtual void AddLines(const UiPoint* points, int32_t count) override;
    virtual void AddLines(const UiPointF* points, int32_t count) override;
    virtual void AddBezier(int32_t x1, int32_t y1, int32_t x2, int32_t y2, int32_t x3, int32_t y3, int32_t x4, int32_t y4) override;
    virtual void AddBezier(float x1, float y1, float x2, float y2, float x3, float y3, float x4, float y4) override;
    virtual void AddBeziers(const UiPoint* points, int32_t count) override;
    virtual void AddBeziers(const UiPointF* points, int32_t count) override;
    virtual void AddRect(const UiRect& rect) override;
    virtual void AddRect(const UiRectF& rect) override;
    virtual void AddEllipse(const UiRect& rect) override;
    virtual void AddEllipse(const UiRectF& rect) override;
    virtual void AddArc(const UiRect& rect, float startAngle, float sweepAngle) override;
    virtual void AddArc(const UiRectF& rect, float startAngle, float sweepAngle) override;
    virtual void AddPolygon(const UiPoint* points, int32_t count) override;
    virtual void AddPolygon(const UiPointF* points, int32_t count) override;

    /// Overrides base-class methods; see the base-class declarations: path transform
    virtual void Transform(const IMatrix* pMatrix) override;

    /// Overrides base-class methods; see the base-class declarations: get path bounds
    virtual UiRect GetBounds(const IPen* pen) const override;

public:
    /** Gets the Skia path
    */
    SkPathBuilder* GetSkPathBuilder() const;

private:
    /** Moves the drawing start point to the specified point (x1, y1)
    */
    void MoveToPoint(int32_t x1, int32_t y1);
    void MoveToPoint(float x1, float y1);

private:
    /** Skia path object
    */
    std::unique_ptr<SkPathBuilder> m_skPathBuilder;
};

} // namespace ui

#endif // UI_RENDER_SKIA_PATH_H_

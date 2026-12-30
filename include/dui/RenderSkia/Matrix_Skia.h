#ifndef UI_RENDER_SKIA_MATRIX_H_
#define UI_RENDER_SKIA_MATRIX_H_

#include "dui/Render/IRender.h"

class SkMatrix;

namespace ui 
{

/** Matrix_Skia is the Skia implementation of IMatrix, wrapping SkMatrix internally. Key features:
 *  1. Provides transform operations including translate, scale, rotate, skew, concatenation, and inversion
 *  2. Supports checking for the identity matrix and mapping point coordinates through the current transform
 */
class Matrix_Skia : public IMatrix
{
public:
    Matrix_Skia();
    virtual ~Matrix_Skia();

    /// Overrides base class methods; see base class declarations: translate
    virtual void Translate(float offsetX, float offsetY) override;

    /// Overrides base class methods; see base class declarations: scale
    virtual void Scale(float scaleX, float scaleY) override;
    virtual void Scale(float scaleX, float scaleY, float px, float py) override;

    /// Overrides base class methods; see base class declarations: rotate
    virtual void Rotate(float angle) override;
    virtual void RotateAt(float angle, float px, float py) override;

    /// Overrides base class methods; see base class declarations: skew
    virtual void Skew(float kx, float ky) override;
    virtual void Skew(float kx, float ky, float px, float py) override;

    /// Overrides base class methods; see base class declarations: reset, concatenate, invert, and point mapping
    virtual void Reset() override;
    virtual void Concat(const IMatrix* pMatrix) override;
    virtual bool Invert() override;
    virtual bool IsIdentity() const override;
    virtual UiPointF MapPoint(const UiPointF& pt) const override;

    /** Gets the internal SkMatrix object
    * @return Returns a SkMatrix pointer, never nullptr
    */
    SkMatrix* GetMatrix() { return m_matrix.get(); }

    /** Gets the internal SkMatrix object (read-only)
    * @return Returns a SkMatrix pointer, never nullptr
    */
    const SkMatrix* GetMatrix() const { return m_matrix.get(); }

private:
    /** Internal wrapped SkMatrix object
    */
    std::unique_ptr<SkMatrix> m_matrix;
};

} // namespace ui

#endif // UI_RENDER_SKIA_MATRIX_H_

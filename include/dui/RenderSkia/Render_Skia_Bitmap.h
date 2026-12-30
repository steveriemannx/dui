#ifndef UI_RENDER_SKIA_RENDER_BITMAP_H_
#define UI_RENDER_SKIA_RENDER_BITMAP_H_

#include "dui/RenderSkia/Render_Skia.h"
#include "include/core/SkRefCnt.h"

class SkSurface;
class SkCanvas;

namespace ui 
{
class IBitmap;

/** Bitmap render implementation: draws directly into the specified bitmap (zero-copy)
*
* Drawing output is written directly into the bitmap's pixel memory without copying;
* this object does not own the bitmap, and the bitmap must outlive this object.
*/
class Render_Skia_Bitmap : public Render_Skia
{
public:
    /** Constructor
    * @param [in] pBitmap Bitmap that is the drawing target
    */
    explicit Render_Skia_Bitmap(IBitmap* pBitmap);
    Render_Skia_Bitmap(const Render_Skia_Bitmap& r) = delete;
    Render_Skia_Bitmap& operator = (const Render_Skia_Bitmap& r) = delete;
    virtual ~Render_Skia_Bitmap() override;

public:
    /** Gets the rendering backend type
    */
    virtual RenderBackendType GetRenderBackendType() const override;

    /** Resizes the canvas (the target bitmap size is immutable; returns true only when the size matches)
    */
    virtual bool Resize(int32_t width, int32_t height) override;

    /** Gets the width
    */
    virtual int32_t GetWidth() const override;

    /** Gets the height
    */
    virtual int32_t GetHeight() const override;

    /** Clones a new render object (the new object is an independent offscreen canvas and does not write back to the bitmap)
    */
    virtual std::unique_ptr<IRender> Clone() const override;

    /** Gets the SkSurface interface
    */
    virtual SkSurface* GetSkSurface() const override;

    /** Gets the SkCanvas interface
    */
    virtual SkCanvas* GetSkCanvas() const override;

    /** Returns whether it is successfully associated with a valid bitmap
    */
    bool IsValid() const;

private:
    /** Bitmap that is the drawing target (not owned)
    */
    IBitmap* m_pBitmap;

    /** Canvas directly wrapping the bitmap pixel data (zero-copy)
    */
    sk_sp<SkSurface> m_skSurface;

    /** Alpha type of the bitmap
    */
    AlphaType m_alphaType;
};

} // namespace ui

#endif // UI_RENDER_SKIA_RENDER_BITMAP_H_

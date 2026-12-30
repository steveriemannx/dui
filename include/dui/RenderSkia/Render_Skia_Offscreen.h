#ifndef UI_RENDER_SKIA_RENDER_OFFSCREEN_H_
#define UI_RENDER_SKIA_RENDER_OFFSCREEN_H_

#include "dui/RenderSkia/Render_Skia.h"
#include "include/core/SkRefCnt.h"

class SkSurface;
class GrDirectContext;

namespace ui 
{
/** Offscreen rendering implementation (not associated with any window, so the IRenderWindow interface is not implemented)
*/
class Render_Skia_Offscreen : public Render_Skia
{
public:
    /** Constructor
    * @param [in] nWidth Canvas width (physical pixels), can be 0
    * @param [in] nHeight Canvas height (physical pixels), can be 0
    * @param [in] backendType Backend rendering method
    * @param [in] alphaType Alpha type of the canvas
    */
    Render_Skia_Offscreen(uint32_t nWidth, uint32_t nHeight,
                          RenderBackendType backendType = RenderBackendType::kRaster_BackendType,
                          AlphaType alphaType = AlphaType::kPremul);
    Render_Skia_Offscreen(const Render_Skia_Offscreen& r) = delete;
    Render_Skia_Offscreen& operator = (const Render_Skia_Offscreen& r) = delete;
    virtual ~Render_Skia_Offscreen() override;

public:
    /** Maximum edge length supported by the offscreen canvas (pixels)
    */
    static constexpr int32_t kMaxOffscreenSize = 16384;

    /** Get the backend rendering type
    */
    virtual RenderBackendType GetRenderBackendType() const override;

    /** Size changed (the canvas is recreated; existing content is not preserved)
    * @param [in] width Canvas width (physical pixels), can be 0
    * @param [in] height Canvas height (physical pixels), can be 0
    * @return Returns true on success; returns false if the size is invalid or creation fails
    */
    virtual bool Resize(int32_t width, int32_t height) override;

    /** Get width
    */
    virtual int32_t GetWidth() const override;

    /** Get height
    */
    virtual int32_t GetHeight() const override;

    /** Clone a new render object
    */
    virtual std::unique_ptr<IRender> Clone() const override;

    /** Get the SkSurface interface
    */
    virtual SkSurface* GetSkSurface() const override;

    /** Get the SkCanvas interface
    */
    virtual SkCanvas* GetSkCanvas() const override;

    /** Check whether the offscreen canvas has been created successfully (returns false when width or height is 0)
    */
    bool IsValid() const;

private:
    /** Create/recreate the canvas
    */
    bool CreateSurface(int32_t width, int32_t height);

private:
    /** Offscreen canvas
    */
    sk_sp<SkSurface> m_skSurface;

    /** Backend rendering method
    */
    RenderBackendType m_backendType;

    /** Alpha type of the canvas
    */
    AlphaType m_alphaType;

    /** Graphics context used by the GPU backend (nullptr for the Raster backend)
    * Note: sk_sp is used to hold a reference, avoiding access to a released object after the shared window context is destroyed;
    *     after the context is abandoned (abandonContext), Skia drawing calls become safe no-ops
    */
    sk_sp<GrDirectContext> m_pGrContext;
};

} // namespace ui

#endif // UI_RENDER_SKIA_RENDER_OFFSCREEN_H_

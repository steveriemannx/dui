#include "dui/RenderSkia/Render_Skia_Offscreen.h"
#include "dui/RenderSkia/SkOffscreenGLContext.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/GpuTypes.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui {

namespace {

/** Converts AlphaType to Skia's alpha type
*/
SkAlphaType ToSkAlphaType(AlphaType alphaType)
{
    switch (alphaType) {
    case AlphaType::kUnknown:   return SkAlphaType::kUnknown_SkAlphaType;
    case AlphaType::kOpaque:    return SkAlphaType::kOpaque_SkAlphaType;
    case AlphaType::kPremul:    return SkAlphaType::kPremul_SkAlphaType;
    case AlphaType::kUnpremul:  return SkAlphaType::kUnpremul_SkAlphaType;
    default:
        break;
    }
    return SkAlphaType::kPremul_SkAlphaType;
}

} // namespace

Render_Skia_Offscreen::Render_Skia_Offscreen(uint32_t nWidth, uint32_t nHeight,
                                             RenderBackendType backendType,
                                             AlphaType alphaType):
    m_backendType(backendType),
    m_alphaType(alphaType)
{
    if (m_backendType != RenderBackendType::kRaster_BackendType) {
        // GPU backend: obtain the graphics context shared by the current thread (increments the reference count to prevent premature release)
        m_pGrContext = sk_ref_sp(OffscreenGLContext::GetDirectContext());
    }
    if ((nWidth > 0) || (nHeight > 0)) {
        Resize((int32_t)nWidth, (int32_t)nHeight);
    }
}

Render_Skia_Offscreen::~Render_Skia_Offscreen() = default;

RenderBackendType Render_Skia_Offscreen::GetRenderBackendType() const
{
    return m_backendType;
}

bool Render_Skia_Offscreen::CreateSurface(int32_t width, int32_t height)
{
    ASSERT((width >= 0) && (height >= 0));
    if ((width < 0) || (height < 0)) {
        return false;
    }
    if ((width > kMaxOffscreenSize) || (height > kMaxOffscreenSize)) {
        return false;
    }
    if (((width == 0) && (height != 0)) || ((width != 0) && (height == 0))) {
        // Width and height must both be 0 (meaning no canvas is created) or both greater than 0
        return false;
    }
    m_skSurface.reset();
    if ((width == 0) || (height == 0)) {
        // When width and height are 0, do not create a canvas (it can be created later via Resize)
        return true;
    }

    SkImageInfo imageInfo = SkImageInfo::Make(width, height, kN32_SkColorType, ToSkAlphaType(m_alphaType));
    if (m_backendType == RenderBackendType::kRaster_BackendType) {
        m_skSurface = SkSurfaces::Raster(imageInfo);
    }
    else {
        // GPU backend: create an independent RenderTarget canvas (does not use the shared context's backing buffer)
        if (!m_pGrContext) {
            return false;
        }
        m_skSurface = SkSurfaces::RenderTarget(m_pGrContext.get(), skgpu::Budgeted::kNo, imageInfo);
    }
    return m_skSurface != nullptr;
}

bool Render_Skia_Offscreen::Resize(int32_t width, int32_t height)
{
    if ((width < 0) || (height < 0)) {
        return false;
    }
    if ((width > kMaxOffscreenSize) || (height > kMaxOffscreenSize)) {
        return false;
    }
    if (((width == 0) && (height != 0)) || ((width != 0) && (height == 0))) {
        // Width and height must both be 0 (meaning no canvas is created) or both greater than 0
        return false;
    }
    if ((width == GetWidth()) && (height == GetHeight())) {
        // Size unchanged; keep the existing contents
        return true;
    }
    return CreateSurface(width, height);
}

int32_t Render_Skia_Offscreen::GetWidth() const
{
    SkSurface* pSkSurface = GetSkSurface();
    return (pSkSurface != nullptr) ? pSkSurface->width() : 0;
}

int32_t Render_Skia_Offscreen::GetHeight() const
{
    SkSurface* pSkSurface = GetSkSurface();
    return (pSkSurface != nullptr) ? pSkSurface->height() : 0;
}

std::unique_ptr<IRender> Render_Skia_Offscreen::Clone() const
{
    const int32_t nWidth = GetWidth();
    const int32_t nHeight = GetHeight();
    auto pClone = std::make_unique<Render_Skia_Offscreen>(0, 0, m_backendType, m_alphaType);
    pClone->Resize(nWidth, nHeight);
    pClone->SetRenderDpi(GetRenderDpi());
    pClone->SetRenderFactory(GetRenderFactory());
    pClone->SetImageSamplingQuality(GetImageSamplingQuality());
    if (IsValid() && pClone->IsValid()) {
        pClone->BitBlt(0, 0, nWidth, nHeight, this, 0, 0, RopMode::kSrcCopy);
    }
    return pClone;
}

SkSurface* Render_Skia_Offscreen::GetSkSurface() const
{
    return m_skSurface.get();
}

SkCanvas* Render_Skia_Offscreen::GetSkCanvas() const
{
    SkSurface* pSkSurface = GetSkSurface();
    return (pSkSurface != nullptr) ? pSkSurface->getCanvas() : nullptr;
}

bool Render_Skia_Offscreen::IsValid() const
{
    return m_skSurface != nullptr;
}

} // namespace ui

#include "dui/RenderSkia/Render_Skia.h"
#include "dui/RenderSkia/VerticalDrawText.h"
#include "dui/RenderSkia/HorizontalDrawText.h"
#include "dui/RenderSkia/DrawRichText.h"
#include "dui/RenderSkia/DrawSkiaText.h"
#include "dui/RenderSkia/Bitmap_Skia.h"
#include "dui/RenderSkia/Path_Skia.h"
#include "dui/RenderSkia/Brush_Skia.h"
#include "dui/RenderSkia/Pen_Skia.h"
#include "dui/RenderSkia/Matrix_Skia.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/SkTextBox.h"
#include "dui/RenderSkia/DrawSkiaImage.h"
#include "dui/Render/BitmapAlpha.h"

#include "dui/Utils/StringUtil.h"
#include "dui/Core/SharePtr.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkMatrix.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkImage.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkSurface.h"
#include "include/core/SkPaint.h"
#include "include/core/SkSamplingOptions.h"
#include "include/core/SkColorFilter.h"
#include "include/core/SkPath.h"
#include "include/core/SkPathBuilder.h"
#include "include/core/SkRRect.h"
#include "include/core/SkRegion.h"
#include "include/core/SkTypeface.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontStyle.h"
#include "include/core/SkFontMetrics.h"
#include "include/core/SkPathEffect.h"
#include "include/effects/SkDashPathEffect.h"
#include "include/effects/SkGradient.h"
#include "include/effects/SkImageFilters.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include <unordered_set>
#include <unordered_map>
#include <cstdint>
#include <cmath>
#include <vector>

namespace ui {

/** Convert image sampling quality to Skia sampling parameters
*/
static SkSamplingOptions ToSkSamplingOptions(ImageSamplingQuality quality)
{
    switch (quality) {
    case ImageSamplingQuality::kLinear:
        return SkSamplingOptions(SkFilterMode::kLinear, SkMipmapMode::kNone);
    case ImageSamplingQuality::kCubic:
        return SkSamplingOptions(SkCubicResampler::Mitchell());
    case ImageSamplingQuality::kNearest:
    default:
        return SkSamplingOptions(SkFilterMode::kNearest, SkMipmapMode::kNone);
    }
}

Render_Skia::Render_Skia():
    m_saveCount(0),
    m_pRenderFactory(nullptr),
    m_imageSamplingQuality(ImageSamplingQuality::kNearest),
    m_blendMode(BlendMode::kSrcOver)
{
    m_pSkPointOrg = std::make_unique<SkPoint>();
    m_pSkPointOrg->iset(0, 0);
    m_pSkPaint = std::make_unique<SkPaint>();
    m_pSkPaint->setAntiAlias(true);
    m_pSkPaint->setDither(true);
}

Render_Skia::~Render_Skia()
{
}

SkPoint& Render_Skia::GetPointOrg() const
{
    return *m_pSkPointOrg;
}

IRenderDpiPtr Render_Skia::GetRenderDpi() const
{
    return m_spRenderDpi;
}

void* Render_Skia::GetPixelBits() const
{
    void* pPixelBits = nullptr;
    SkCanvas* skCanvas = GetSkCanvas();
    if (skCanvas != nullptr) {
        SkPixmap pixmap;
        if (skCanvas->peekPixels(&pixmap)) {
            pPixelBits = pixmap.writable_addr();
        }
    }
    if (pPixelBits == nullptr) {
        // An empty canvas (size 0) is normal; only when the canvas size is valid but pixels still cannot be accessed is the backend type unexpected
        ASSERT((GetWidth() <= 0) || (GetHeight() <= 0) || (GetRenderBackendType() != RenderBackendType::kRaster_BackendType));
    }
    return pPixelBits;
}

/** Convert non-premultiplied ARGB color to premultiplied alpha format
    (offscreen canvas pixel format is premultiplied alpha by default; writing non-premultiplied color directly makes colors appear too bright)
*/
static uint32_t PremultiplyARGB(uint32_t nARGB)
{
    const uint32_t nAlpha = (nARGB >> 24) & 0xFF;
    if ((nAlpha == 0) || (nAlpha == 0xFF)) {
        return (nAlpha == 0) ? 0 : nARGB;
    }
    const uint32_t nRed = (((nARGB >> 16) & 0xFF) * nAlpha + 127) / 255;
    const uint32_t nGreen = (((nARGB >> 8) & 0xFF) * nAlpha + 127) / 255;
    const uint32_t nBlue = ((nARGB & 0xFF) * nAlpha + 127) / 255;
    return (nAlpha << 24) | (nRed << 16) | (nGreen << 8) | nBlue;
}

/** Fill a contiguous pixel span with the specified 32-bit pixel value
    Note: a simple scalar loop is used; the compiler optimizes it into rep stosd or vector stores,
          giving fill performance for large memory blocks comparable to memset without hand-written SIMD.
*/
static void FillPixelSpan(uint32_t* pPixel, size_t nCount, uint32_t nARGB)
{
    uint32_t* pEnd = pPixel + nCount;
    while (pPixel < pEnd) {
        *pPixel++ = nARGB;
    }
}

void Render_Skia::Clear(const UiColor& uiColor)
{
    void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        const int32_t nWidth = GetWidth();
        const int32_t nHeight = GetHeight();
        if (nWidth > 0 && nHeight > 0) {
            // Prevent nWidth * nHeight from overflowing int32_t
            if ((size_t)nWidth <= SIZE_MAX / (size_t)nHeight) {
                const size_t totalPixels = (size_t)nWidth * (size_t)nHeight;
                if (totalPixels <= (SIZE_MAX / sizeof(uint32_t))) {
                    const size_t totalBytes = totalPixels * sizeof(uint32_t);
                    uint32_t nARGB = PremultiplyARGB(uiColor.GetARGB());
                    if (nARGB == 0) {
                        // When nARGB == 0, use memset for efficient zeroing
                        ::memset(pPixelBits, 0, totalBytes);
                    }
                    else {
                        // Non-zero fill: hand contiguous memory to FillPixelSpan (memset if all bytes are equal, otherwise SSE2)
                        FillPixelSpan((uint32_t*)pPixelBits, totalPixels, nARGB);
                    }
                }
            }
        }
    }
    else {
        // Pixel data cannot be accessed directly with the GPU backend; clear via the Skia interface instead
        SkCanvas* skCanvas = GetSkCanvas();
        if (skCanvas != nullptr) {
            skCanvas->clear(SkColor(uiColor.GetARGB()));
        }
    }
}

void Render_Skia::ClearRect(const UiRect& rcDirty, const UiColor& uiColor)
{
    // Consistent with other drawing interfaces: rcDirty uses client coordinates and must be converted to device coordinates using the viewport origin
    const UiRect rcDevice((int32_t)rcDirty.left + (int32_t)m_pSkPointOrg->fX,
                          (int32_t)rcDirty.top + (int32_t)m_pSkPointOrg->fY,
                          (int32_t)rcDirty.right + (int32_t)m_pSkPointOrg->fX,
                          (int32_t)rcDirty.bottom + (int32_t)m_pSkPointOrg->fY);
    void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        const int32_t nWidth = GetWidth();
        const int32_t nHeight = GetHeight();
        if (nWidth > 0 && nHeight > 0) {
            const int32_t nLeft = std::max((int32_t)rcDevice.left, 0);
            const int32_t nTop = std::max((int32_t)rcDevice.top, 0);
            const int32_t nRight = std::min((int32_t)rcDevice.right, nWidth);
            const int32_t nBottom = std::min((int32_t)rcDevice.bottom, nHeight);
            if ((nRight > nLeft) && (nBottom > nTop)) {
                // Compute bytes per row (promote to size_t before multiplying to avoid nWidth*4 overflow)
                const size_t bytesPerRow = (size_t)nWidth * sizeof(uint32_t);
                // The pixel buffer is premultiplied alpha; colors must be premultiplied first
                const uint32_t nARGB = PremultiplyARGB(uiColor.GetARGB());
                const size_t nCount = (size_t)(nRight - nLeft);
                uint8_t* pBase = (uint8_t*)pPixelBits;
                if ((nLeft == 0) && (nRight == nWidth)) {
                    // When covering a full horizontal row, rows are contiguous in memory and are merged into one fill
                    FillPixelSpan((uint32_t*)pBase + (size_t)nTop * (size_t)nWidth,
                                  (size_t)(nBottom - nTop) * (size_t)nWidth, nARGB);
                }
                else {
                    for (int32_t i = nTop; i < nBottom; ++i) {
                        uint32_t* pLineStart = (uint32_t*)(pBase + (size_t)i * bytesPerRow) + nLeft;
                        FillPixelSpan(pLineStart, nCount, nARGB);
                    }
                }
            }
        }
    }
    else {
        // Pixel data cannot be accessed directly with the GPU backend; fill via the Skia interface instead
        SkCanvas* skCanvas = GetSkCanvas();
        if (skCanvas != nullptr) {
            SkPaint skPaint;
            skPaint.setBlendMode(SkBlendMode::kSrc);
            skPaint.setColor(SkColor(uiColor.GetARGB()));
            SkRect skRect = SkRect::MakeLTRB((SkScalar)rcDevice.left, (SkScalar)rcDevice.top,
                                             (SkScalar)rcDevice.right, (SkScalar)rcDevice.bottom);
            skCanvas->drawRect(skRect, skPaint);
        }
    }
}

IBitmap* Render_Skia::MakeImageSnapshot()
{
    int32_t nWidth = GetWidth();
    int32_t nHeight = GetHeight();
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return nullptr;
    }
    void* pPixelBits = GetPixelBits();
    Bitmap_Skia* pBitmap = new Bitmap_Skia;
    if (pPixelBits != nullptr) {
        if (!pBitmap->Init(nWidth, nHeight, pPixelBits)) {
            delete pBitmap;
            pBitmap = nullptr;
        }
        return pBitmap;
    }

    // Pixel data cannot be accessed directly with the GPU backend; allocate a bitmap first, then read pixels back via SkSurface
    bool bRet = pBitmap->Init(nWidth, nHeight, nullptr);
    if (bRet) {
        SkSurface* pSkSurface = GetSkSurface();
        void* pDstBits = pBitmap->LockPixelBits();
        bRet = (pDstBits != nullptr) && (pSkSurface != nullptr);
        if (bRet) {
            SkImageInfo imageInfo = SkImageInfo::Make(nWidth, nHeight, SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType);
            bRet = pSkSurface->readPixels(imageInfo, pDstBits, pBitmap->GetRowBytes(), 0, 0);
        }
        pBitmap->UnLockPixelBits();
    }
    if (!bRet) {
        delete pBitmap;
        pBitmap = nullptr;
    }
    return pBitmap;
}

IBitmap* Render_Skia::MakeImageSnapshot(const UiRect& rc)
{
    const int32_t nWidth = GetWidth();
    const int32_t nHeight = GetHeight();
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return nullptr;
    }
    // Clip to the canvas bounds
    const int32_t nLeft = std::max((int32_t)rc.left, 0);
    const int32_t nTop = std::max((int32_t)rc.top, 0);
    const int32_t nRight = std::min((int32_t)rc.right, nWidth);
    const int32_t nBottom = std::min((int32_t)rc.bottom, nHeight);
    if ((nRight <= nLeft) || (nBottom <= nTop)) {
        return nullptr;
    }
    const uint32_t nCopyWidth = (uint32_t)(nRight - nLeft);
    const uint32_t nCopyHeight = (uint32_t)(nBottom - nTop);
    const void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        const size_t nRowBytes = (size_t)nWidth * sizeof(uint32_t);
        std::vector<uint32_t> pixels((size_t)nCopyWidth * (size_t)nCopyHeight);
        const uint8_t* pSrcBase = (const uint8_t*)pPixelBits;
        for (uint32_t i = 0; i < nCopyHeight; ++i) {
            const uint32_t* pSrcLine = (const uint32_t*)(pSrcBase + (size_t)(nTop + (int32_t)i) * nRowBytes) + nLeft;
            ::memcpy(pixels.data() + (size_t)i * nCopyWidth, pSrcLine, (size_t)nCopyWidth * sizeof(uint32_t));
        }
        Bitmap_Skia* pBitmap = new Bitmap_Skia;
        if (!pBitmap->Init(nCopyWidth, nCopyHeight, pixels.data())) {
            delete pBitmap;
            pBitmap = nullptr;
        }
        return pBitmap;
    }

    // Pixel data cannot be accessed directly with the GPU backend; allocate a bitmap first, then read pixels back via SkSurface
    Bitmap_Skia* pBitmap = new Bitmap_Skia;
    bool bRet = pBitmap->Init(nCopyWidth, nCopyHeight, nullptr);
    if (bRet) {
        SkSurface* pSkSurface = GetSkSurface();
        void* pDstBits = pBitmap->LockPixelBits();
        bRet = (pDstBits != nullptr) && (pSkSurface != nullptr);
        if (bRet) {
            SkImageInfo imageInfo = SkImageInfo::Make(nCopyWidth, nCopyHeight, SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType);
            bRet = pSkSurface->readPixels(imageInfo, pDstBits, pBitmap->GetRowBytes(), nLeft, nTop);
        }
        pBitmap->UnLockPixelBits();
    }
    if (!bRet) {
        delete pBitmap;
        pBitmap = nullptr;
    }
    return pBitmap;
}

void Render_Skia::GetAlphaDirtyRects(const UiRect& rcDirty, std::vector<UiRect>& rcDirtyList) const
{
    rcDirtyList.clear();
    if (rcDirty.IsEmpty()) {
        return;
    }
    if (m_paintRects.empty()) {
        // No dirty region list set: process the whole rectangle, consistent with the original logic
        rcDirtyList.push_back(rcDirty);
        return;
    }
    // The dirty region list uses client coordinates from BeginPaintRects and must be converted to the current drawing coordinate system
    const int32_t nOffsetX = m_ptPaintRectsOrg.x - SkScalarTruncToInt(m_pSkPointOrg->fX);
    const int32_t nOffsetY = m_ptPaintRectsOrg.y - SkScalarTruncToInt(m_pSkPointOrg->fY);
    SkRegion skRegion;
    UiRect rcItem;
    UiRect rcResult;
    for (const UiRect& rcPaint : m_paintRects) {
        rcItem = rcPaint;
        if ((nOffsetX != 0) || (nOffsetY != 0)) {
            rcItem.Offset(nOffsetX, nOffsetY);
        }
        if (UiRect::Intersect(rcResult, rcDirty, rcItem)) {
            skRegion.op(SkIRect::MakeLTRB(rcResult.left, rcResult.top, rcResult.right, rcResult.bottom),
                        SkRegion::kUnion_Op);
        }
    }
    // SkRegion iteration yields non-overlapping regions, avoiding the same pixel being processed twice (RestoreAlpha applied twice to the same pixel gives wrong results)
    SkRegion::Iterator it(skRegion);
    for (; !it.done(); it.next()) {
        const SkIRect& skRect = it.rect();
        rcDirtyList.push_back(UiRect(skRect.fLeft, skRect.fTop, skRect.fRight, skRect.fBottom));
    }
}

void Render_Skia::ClearAlpha(const UiRect& rcDirty, uint8_t alpha)
{
    void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        BitmapAlpha bitmapAlpha((uint8_t*)pPixelBits, GetWidth(), GetHeight(), sizeof(uint32_t));
        std::vector<UiRect> rcDirtyList;
        GetAlphaDirtyRects(rcDirty, rcDirtyList);
        for (const UiRect& rcItem : rcDirtyList) {
            bitmapAlpha.ClearAlpha(rcItem, alpha);
        }
    }
}

void Render_Skia::RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding, uint8_t alpha)
{
    void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        BitmapAlpha bitmapAlpha((uint8_t*)pPixelBits, GetWidth(), GetHeight(), sizeof(uint32_t));
        std::vector<UiRect> rcDirtyList;
        GetAlphaDirtyRects(rcDirty, rcDirtyList);
        for (const UiRect& rcItem : rcDirtyList) {
            bitmapAlpha.RestoreAlpha(rcItem, rcShadowPadding, alpha);
        }
    }
}

void Render_Skia::RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding)
{
    void* pPixelBits = GetPixelBits();
    if (pPixelBits != nullptr) {
        BitmapAlpha bitmapAlpha((uint8_t*)pPixelBits, GetWidth(), GetHeight(), sizeof(uint32_t));
        std::vector<UiRect> rcDirtyList;
        GetAlphaDirtyRects(rcDirty, rcDirtyList);
        for (const UiRect& rcItem : rcDirtyList) {
            bitmapAlpha.RestoreAlpha(rcItem, rcShadowPadding);
        }
    }
}

UiPoint Render_Skia::OffsetWindowOrg(UiPoint ptOffset)
{
    // The member m_pSkPointOrg stores the "overall offset of drawn content":
    //  device coordinates = client coordinates + m_pSkPointOrg
    // The "viewport origin" (WindowOrg) means: client coordinate pt is mapped to device coordinate (0,0),
    // i.e. device coordinates = client coordinates - WindowOrg,
    // therefore m_pSkPointOrg == -WindowOrg (opposite signs; public interfaces uniformly use WindowOrg semantics)
    UiPoint ptOldWindowOrg = { -SkScalarTruncToInt(m_pSkPointOrg->fX), -SkScalarTruncToInt(m_pSkPointOrg->fY) };
    // When the viewport origin increases by ptOffset, the drawn content offset must decrease accordingly
    m_pSkPointOrg->offset(-SkIntToScalar(ptOffset.x), -SkIntToScalar(ptOffset.y));
    return ptOldWindowOrg;
}

UiPoint Render_Skia::SetWindowOrg(UiPoint ptOffset)
{
    UiPoint ptOldWindowOrg = { -SkScalarTruncToInt(m_pSkPointOrg->fX), -SkScalarTruncToInt(m_pSkPointOrg->fY) };
    m_pSkPointOrg->fX = -SkIntToScalar(ptOffset.x);
    m_pSkPointOrg->fY = -SkIntToScalar(ptOffset.y);
    return ptOldWindowOrg;
}

UiPoint Render_Skia::GetWindowOrg() const
{
    return UiPoint { -SkScalarTruncToInt(m_pSkPointOrg->fX), -SkScalarTruncToInt(m_pSkPointOrg->fY) };
}

void Render_Skia::SetTransform(const IMatrix* pMatrix)
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    if (pMatrix == nullptr) {
        // Restore to the identity matrix
        skCanvas->resetMatrix();
        return;
    }
    const Matrix_Skia* pSkiaMatrix = dynamic_cast<const Matrix_Skia*>(pMatrix);
    ASSERT(pSkiaMatrix != nullptr);
    if (pSkiaMatrix != nullptr) {
        skCanvas->setMatrix(*pSkiaMatrix->GetMatrix());
    }
}

void Render_Skia::ConcatMatrix(const IMatrix* pMatrix)
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if ((skCanvas == nullptr) || (pMatrix == nullptr)) {
        return;
    }
    const Matrix_Skia* pSkiaMatrix = dynamic_cast<const Matrix_Skia*>(pMatrix);
    ASSERT(pSkiaMatrix != nullptr);
    if (pSkiaMatrix != nullptr) {
        skCanvas->concat(*pSkiaMatrix->GetMatrix());
    }
}

void Render_Skia::SetBlendMode(BlendMode blendMode)
{
    m_blendMode = blendMode;
    SkBlendMode skBlendMode = SkBlendMode::kSrcOver;
    switch (blendMode) {
    case BlendMode::kClear:    skBlendMode = SkBlendMode::kClear; break;
    case BlendMode::kMultiply: skBlendMode = SkBlendMode::kMultiply; break;
    case BlendMode::kScreen:   skBlendMode = SkBlendMode::kScreen; break;
    case BlendMode::kXor:      skBlendMode = SkBlendMode::kXor; break;
    case BlendMode::kPlus:     skBlendMode = SkBlendMode::kPlus; break;
    case BlendMode::kSrcOver:
    default:                   skBlendMode = SkBlendMode::kSrcOver; break;
    }
    // m_pSkPaint is the base draw-state object for all drawing interfaces; changes take effect for subsequent draws
    m_pSkPaint->setBlendMode(skBlendMode);
}

BlendMode Render_Skia::GetBlendMode() const
{
    return m_blendMode;
}

void Render_Skia::SaveClip(int32_t& nState)
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        m_saveCount = skCanvas->save();
        nState = m_saveCount;
    }
}

void Render_Skia::RestoreClip(int32_t nState)
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    // nState may come from an earlier SaveClip/ClipRect/ClipRoundRect/ClipPath call (multi-level nesting);
    // at that point the current save state is no longer nState, but restoring to that state is still valid, so we must not assert they are equal
    if ((nState > 0) && (skCanvas != nullptr)) {
        skCanvas->restoreToCount(nState);
        // After restoring, synchronize the save-state flag to keep assertions in later SaveClip/ClipRect/RestoreClip consistent
        // (Skia's save() returns the stack depth before pushing; after restoreToCount(nState) the depth is nState,
        //  so the flag corresponding to the current stack top is nState - 1)
        m_saveCount = skCanvas->getSaveCount() - 1;
    }
}

int32_t Render_Skia::ClipRect(const UiRect& rc, bool bIntersect)
{
    // An empty rectangle is valid input (meaning nothing drawable after clipping) and cannot return -1 directly:
    // -1 means "no clip state pushed", which callers cannot restore with RestoreClip;
    // therefore perform save+clip as usual so Skia produces an empty clip region and IsClipEmpty() returns true
    SkIRect rcSkI = { rc.left, rc.top, rc.right, rc.bottom };
    SkRect rcSk = SkRect::Make(rcSkI);
    rcSk.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        // Synchronize m_saveCount to stay consistent with Skia's internal save stack
        m_saveCount = skCanvas->save();
        if (bIntersect) {
            skCanvas->clipRect(rcSk, SkClipOp::kIntersect, true);
        }
        else {
            skCanvas->clipRect(rcSk, SkClipOp::kDifference, true);
        }
        return m_saveCount;
    }
    return -1;
}

int32_t Render_Skia::ClipRoundRect(const UiRect& rc, float rx, float ry, bool bIntersect)
{
    SkIRect rcSkI = { rc.left, rc.top, rc.right, rc.bottom };

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return -1;
    }
    // Synchronize m_saveCount to stay consistent with Skia's internal save stack
    m_saveCount = skCanvas->save();

    if ((rc.right <= rc.left) || (rc.bottom <= rc.top)) {
        // Empty rectangle: clip to an empty region (consistent with ClipRect, still pushing a clip state)
        SkRect rcEmpty = SkRect::Make(rcSkI);
        rcEmpty.offset(*m_pSkPointOrg);
        skCanvas->clipRect(rcEmpty, SkClipOp::kIntersect, true);
        return m_saveCount;
    }

    SkRect rcSk = SkRect::Make(rcSkI);
    rcSk.offset(*m_pSkPointOrg);
    // Corner radius cannot be negative
    const SkScalar fRx = std::max<SkScalar>(0, (SkScalar)rx);
    const SkScalar fRy = std::max<SkScalar>(0, (SkScalar)ry);
    const SkRRect skRRect = SkRRect::MakeRectXY(rcSk, fRx, fRy);
    // Use clipRRect instead of a SkRegion-based implementation: Skia handles rounded clipping directly with antialiasing, giving smoother edges
    if (bIntersect) {
        skCanvas->clipRRect(skRRect, SkClipOp::kIntersect, true);
    }
    else {
        skCanvas->clipRRect(skRRect, SkClipOp::kDifference, true);
    }
    return m_saveCount;
}

int32_t Render_Skia::ClipPath(const IPath* path, bool bIntersect)
{
    const Path_Skia* pSkiaPath = dynamic_cast<const Path_Skia*>(path);
    // A nullptr path is a caller error and returns -1; an assertion is only needed when path is valid but its type mismatches
    ASSERT((path == nullptr) || (pSkiaPath != nullptr));
    if (pSkiaPath == nullptr) {
        return -1;
    }
    // Clip regions use device coordinates, so the viewport origin offset must be added
    SkPath skPath = pSkiaPath->GetSkPathBuilder()->snapshot().makeOffset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        // Synchronize m_saveCount to stay consistent with Skia's internal save stack
        m_saveCount = skCanvas->save();
        // An empty path is valid input (nothing drawable after clipping); still push a clip state so callers can restore uniformly
        if (bIntersect) {
            skCanvas->clipPath(skPath, SkClipOp::kIntersect, true);
        }
        else {
            skCanvas->clipPath(skPath, SkClipOp::kDifference, true);
        }
        return m_saveCount;
    }
    return -1;
}

void Render_Skia::SaveLayer(const UiRect& rc, uint8_t alpha)
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    SkPaint layerPaint;
    layerPaint.setAlphaf((SkScalar)alpha / 255.0f);
    if ((rc.right > rc.left) && (rc.bottom > rc.top)) {
        SkRect rcLayer = SkRect::MakeLTRB((SkScalar)rc.left, (SkScalar)rc.top, (SkScalar)rc.right, (SkScalar)rc.bottom);
        rcLayer.offset(*m_pSkPointOrg);
        skCanvas->saveLayer(&rcLayer, &layerPaint);
    }
    else {
        // Passing an empty rectangle means the whole canvas
        skCanvas->saveLayer(nullptr, &layerPaint);
    }
    // Synchronize m_saveCount to stay consistent with Skia's internal save stack
    m_saveCount = skCanvas->getSaveCount() - 1;
}

void Render_Skia::RestoreLayer()
{
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    skCanvas->restore();
    // Synchronize m_saveCount to stay consistent with Skia's internal save stack
    m_saveCount = skCanvas->getSaveCount() - 1;
}

void Render_Skia::SetRopMode(SkPaint& skPaint, RopMode rop) const
{
    switch (rop) {
    case RopMode::kSrcCopy:
        // Overwrite the destination area with the source image
        skPaint.setBlendMode(SkBlendMode::kSrc);
        break;
    case RopMode::kDstInvert:
        // Invert the destination area: turn the source image pure white (preserving the source's alpha), then difference-blend with the destination,
        // giving 255 - dst (equivalent to DSTINVERT); source pixel colors do not participate in drawing
        skPaint.setBlendMode(SkBlendMode::kDifference);
        skPaint.setColorFilter(SkColorFilters::Blend(SK_ColorWHITE, SkBlendMode::kSrcIn));
        break;
    case RopMode::kSrcInvert:
        // XOR the source image with the destination area
        skPaint.setBlendMode(SkBlendMode::kXor);
        break;
    case RopMode::kSrcAnd:
        // Skia has no bitwise-AND blend mode; approximate with kSrcIn, keeping only the source image within the destination area
        skPaint.setBlendMode(SkBlendMode::kSrcIn);
        break;
    default:
        ASSERT(!"invalid RopMode");
        skPaint.setBlendMode(SkBlendMode::kSrcOver);
        break;
    }
}

bool Render_Skia::BitBlt(int32_t x, int32_t y, int32_t cx, int32_t cy, const IRender* pSrcRender, int32_t xSrc, int32_t ySrc, RopMode rop)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT(pSrcRender != nullptr);
    if (pSrcRender == nullptr) {
        return false;
    }
    // Prevent negative values or zero sizes from causing internal UB in Skia::drawImageRect
    if (cx <= 0 || cy <= 0) {
        return false;
    }

    const Render_Skia* pSkiaRender = dynamic_cast<const Render_Skia*>(pSrcRender);
    ASSERT(pSkiaRender != nullptr);
    if (pSkiaRender == nullptr) {
        return false;
    }
    SkSurface* skSurface = pSkiaRender->GetSkSurface();
    ASSERT(skSurface != nullptr);
    if (skSurface == nullptr) {
        return false;
    }
    sk_sp<SkImage> skSrcImage = skSurface->makeImageSnapshot();
    ASSERT(skSrcImage != nullptr);
    if (skSrcImage == nullptr) {
        return false;
    }

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setStyle(SkPaint::kFill_Style);
    SetRopMode(skPaint, rop);

    // Intersect the source area with the source canvas: clip parts outside the source canvas and adjust the destination position by the offset accordingly
    // (consistent with Win32 BitBlt semantics: out-of-bounds parts are clipped and the call still succeeds rather than failing)
    SkIRect rcSkSrcI = SkIRect::MakeXYWH(xSrc, ySrc, cx, cy);
    if (!rcSkSrcI.intersect(SkIRect::MakeWH(skSrcImage->width(), skSrcImage->height()))) {
        return false;
    }
    const int32_t nDstOffsetX = rcSkSrcI.left() - xSrc;
    const int32_t nDstOffsetY = rcSkSrcI.top() - ySrc;

    SkIRect rcSkDestI = SkIRect::MakeXYWH(x + nDstOffsetX, y + nDstOffsetY, rcSkSrcI.width(), rcSkSrcI.height());
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(*m_pSkPointOrg);

    SkRect rcSkSrc = SkRect::Make(rcSkSrcI);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawImageRect(skSrcImage, rcSkSrc, rcSkDest, ToSkSamplingOptions(m_imageSamplingQuality), &skPaint, SkCanvas::kFast_SrcRectConstraint);
        return true;
    }
    return false;
}

bool Render_Skia::StretchBlt(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest, const IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc, RopMode rop)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT(pSrcRender != nullptr);
    if (pSrcRender == nullptr) {
        return false;
    }
    // Prevent negative values or zero sizes from causing internal UB in Skia::drawImageRect
    if (widthDest <= 0 || heightDest <= 0 || widthSrc <= 0 || heightSrc <= 0) {
        return false;
    }

    const Render_Skia* pSkiaRender = dynamic_cast<const Render_Skia*>(pSrcRender);
    ASSERT(pSkiaRender != nullptr);
    if (pSkiaRender == nullptr) {
        return false;
    }
    SkSurface* skSurface = pSkiaRender->GetSkSurface();
    ASSERT(skSurface != nullptr);
    if (skSurface == nullptr) {
        return false;
    }
    sk_sp<SkImage> skSrcImage = skSurface->makeImageSnapshot();
    ASSERT(skSrcImage != nullptr);
    if (skSrcImage == nullptr) {
        return false;
    }

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setStyle(SkPaint::kFill_Style);
    SetRopMode(skPaint, rop);

    // Intersect the source area with the source canvas: clip parts outside the source canvas and adjust the destination area proportionally by the scale
    SkIRect rcSkSrcI = SkIRect::MakeXYWH(xSrc, ySrc, widthSrc, heightSrc);
    if (!rcSkSrcI.intersect(SkIRect::MakeWH(skSrcImage->width(), skSrcImage->height()))) {
        return false;
    }
    const double fScaleX = (double)widthDest / (double)widthSrc;
    const double fScaleY = (double)heightDest / (double)heightSrc;
    const int32_t nDstOffsetX = (int32_t)std::lround((rcSkSrcI.left() - xSrc) * fScaleX);
    const int32_t nDstOffsetY = (int32_t)std::lround((rcSkSrcI.top() - ySrc) * fScaleY);
    const int32_t nDstWidth = (int32_t)std::lround(rcSkSrcI.width() * fScaleX);
    const int32_t nDstHeight = (int32_t)std::lround(rcSkSrcI.height() * fScaleY);
    if ((nDstWidth <= 0) || (nDstHeight <= 0)) {
        return false;
    }

    SkIRect rcSkDestI = SkIRect::MakeXYWH(xDest + nDstOffsetX, yDest + nDstOffsetY, nDstWidth, nDstHeight);
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(*m_pSkPointOrg);

    SkRect rcSkSrc = SkRect::Make(rcSkSrcI);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawImageRect(skSrcImage, rcSkSrc, rcSkDest, ToSkSamplingOptions(m_imageSamplingQuality), &skPaint, SkCanvas::kFast_SrcRectConstraint);
        return true;
    }
    return false;
}

bool Render_Skia::AlphaBlend(int32_t xDest, int32_t yDest, int32_t widthDest, int32_t heightDest, IRender* pSrcRender, int32_t xSrc, int32_t ySrc, int32_t widthSrc, int32_t heightSrc, uint8_t alpha)
{
    // 1. Parameter validation: keep consistent with StretchBlt/BitBlt; filter invalid calls early to avoid internal Skia UB
    //    (width*/height* must be positive)
    if (widthDest <= 0 || heightDest <= 0 || widthSrc <= 0 || heightSrc <= 0) {
        return false;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT(pSrcRender != nullptr);
    if (pSrcRender == nullptr) {
        return false;
    }

    Render_Skia* pSkiaRender = dynamic_cast<Render_Skia*>(pSrcRender);
    ASSERT(pSkiaRender != nullptr);
    if (pSkiaRender == nullptr) {
        return false;
    }
    SkSurface* skSurface = pSkiaRender->GetSkSurface();
    ASSERT(skSurface != nullptr);
    if (skSurface == nullptr) {
        return false;
    }

    // 2. Get the target canvas early: GetSkCanvas() is virtual; calling it before makeImageSnapshot()
    //    allows fast failure when the canvas is invalid, avoiding the relatively expensive snapshot (GPU sync or pixel copy)
    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return false;
    }

    // 3. Source image snapshot: this is the relatively expensive part of the function (may involve GPU sync or pixel copy)
    sk_sp<SkImage> skSrcImage = skSurface->makeImageSnapshot();
    ASSERT(skSrcImage != nullptr);
    if (skSrcImage == nullptr) {
        return false;
    }

    // 4. Construct SkPaint: inherit properties from m_pSkPaint (color/filter, etc.), modifying only Style and Alpha
    SkPaint skPaint = *m_pSkPaint;
    skPaint.setStyle(SkPaint::kFill_Style);
    if (alpha != 0xFF) {
        skPaint.setAlpha(alpha);
    }

    // 5. Intersect the source area with the source canvas: clip parts outside the source canvas and adjust the destination area proportionally by the scale
    SkIRect rcSkSrcI = SkIRect::MakeXYWH(xSrc, ySrc, widthSrc, heightSrc);
    if (!rcSkSrcI.intersect(SkIRect::MakeWH(skSrcImage->width(), skSrcImage->height()))) {
        return false;
    }
    const double fScaleX = (double)widthDest / (double)widthSrc;
    const double fScaleY = (double)heightDest / (double)heightSrc;
    const int32_t nDstX = xDest + (int32_t)std::lround((rcSkSrcI.left() - xSrc) * fScaleX);
    const int32_t nDstY = yDest + (int32_t)std::lround((rcSkSrcI.top() - ySrc) * fScaleY);
    const int32_t nDstWidth = (int32_t)std::lround(rcSkSrcI.width() * fScaleX);
    const int32_t nDstHeight = (int32_t)std::lround(rcSkSrcI.height() * fScaleY);
    if ((nDstWidth <= 0) || (nDstHeight <= 0)) {
        return false;
    }

    const SkScalar orgX = m_pSkPointOrg->fX;
    const SkScalar orgY = m_pSkPointOrg->fY;
    SkRect rcSkDest = SkRect::MakeXYWH((SkScalar)nDstX + orgX,
                                       (SkScalar)nDstY + orgY,
                                       (SkScalar)nDstWidth,
                                       (SkScalar)nDstHeight);
    SkRect rcSkSrc = SkRect::Make(rcSkSrcI);

    // 6. Draw: use kFast_SrcRectConstraint to take Skia's fast path (this function has already validated the source rectangle)
    skCanvas->drawImageRect(skSrcImage, rcSkSrc, rcSkDest, ToSkSamplingOptions(m_imageSamplingQuality), &skPaint, SkCanvas::kFast_SrcRectConstraint);
    return true;
}

/** Compute how many times to draw in a loop when tiling an image (horizontally or vertically)
* @param [in] nAvailableSpace Total available drawing space (width or height)
* @param [in] nImageSize Image size (width or height)
* @param [in] nTiledMargin Spacing between consecutive draws; no spacing on the left (or top) side
* @param [in] bFullyTiled true means each draw must show the image completely, otherwise nothing is drawn; false means partial draws are allowed
*/
static int32_t CalcDrawImageTimes(int32_t nAvailableSpace, int32_t nImageSize, int32_t nTiledMargin, bool bFullyTiled)
{
    // Implementation idea
    //    Boundary handling: when available space <= 0 or image size <= 0, nothing can be drawn; return 0.
    //    Single draw check: determine whether the first image can be drawn (considering whether full display is required). If not, return 0.
    //    Multiple draw calculation: if the first image can be drawn, compute remaining space. Each further draw accounts for image size and spacing (spacing starts from the second draw), and the total count depends on whether full display is required.

    // Boundary condition: nothing can be drawn when available space or image size is invalid
    if (nAvailableSpace <= 0 || nImageSize <= 0) {
        return 0;
    }

    // Space required for the first image (no spacing needed)
    int32_t firstImageRequired = bFullyTiled ? nImageSize : 1; // When not requiring full display, 1 pixel suffices to draw
    if (nAvailableSpace < firstImageRequired) {
        return 0; // The first image cannot be drawn at all
    }

    // 1 draw completed; subtract the first image's usage from remaining space
    int32_t remainingSpace = nAvailableSpace - nImageSize;
    int32_t drawTimes = 1;

    // Return 1 directly when remaining space is insufficient
    if (remainingSpace <= 0) {
        return drawTimes;
    }

    // Preceding spacing for each subsequent draw (spacing is needed from the second draw onward)
    while (true) {
        // Deduct spacing first (if insufficient, cannot continue drawing)
        if (remainingSpace < nTiledMargin) {
            break;
        }
        remainingSpace -= nTiledMargin;

        // Check whether remaining space supports one draw (whether or not full display is required)
        if (remainingSpace <= 0) {
            break;
        }

        // Partial draw: as long as remaining space > 0, one draw is possible (even if only 1 pixel shows)
        // Full draw: requires remaining space >= image size
        if ((!bFullyTiled) || (remainingSpace >= nImageSize)) {
            drawTimes++;
            remainingSpace -= nImageSize; // Deduct the space used by the image (regardless of full display)
        }
        else {
            break; // In full-draw mode, remaining space is insufficient to continue
        }
    }

    return drawTimes;
}

void Render_Skia::DrawImage(const IBitmap* pBitmap, const UiRect& rcDest)
{
    // Draw the entire image when the source image area is invalid
    UiRect rcSource;
    if (pBitmap != nullptr) {
        rcSource.right = (int32_t)pBitmap->GetWidth();
        rcSource.bottom = (int32_t)pBitmap->GetHeight();
    }
    DrawImage(pBitmap, rcDest, rcSource, ImageDrawParam());
}

void Render_Skia::DrawImage(const IBitmap* pBitmap,
                            const UiRect& rcDest, const UiRect& rcSource,
                            const ImageDrawParam& drawParam)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT(pBitmap != nullptr);
    if (pBitmap == nullptr) {
        return;
    }
    // The transform matrix is mutually exclusive with nine-patch, tiling, and window shadow modes
    ASSERT((drawParam.pMatrix == nullptr) || drawParam.rcImageBorder.IsEmpty());
    ASSERT((drawParam.pMatrix == nullptr) || (drawParam.pTiledDrawParam == nullptr));
    ASSERT((drawParam.pMatrix == nullptr) || !drawParam.bWindowShadowMode);

    // Draw the entire image when the source image area is invalid
    UiRect rcDrawImageSource = rcSource;
    if (rcDrawImageSource.IsEmpty()) {
        rcDrawImageSource.left = 0;
        rcDrawImageSource.top = 0;
        rcDrawImageSource.right = (int32_t)pBitmap->GetWidth();
        rcDrawImageSource.bottom = (int32_t)pBitmap->GetHeight();
    }
    if (rcDrawImageSource.IsEmpty() || rcDest.IsEmpty()) {
        return;
    }

    // With a matrix transform, the actual draw position is determined by the matrix, so rcDest cannot be used for visibility; no early return
    const bool bCheckPaintRect = (drawParam.pMatrix == nullptr);
    UiRect rcEffectivePaint;
    if (bCheckPaintRect) {
        // Compute the region actually used for draw visibility testing (fall back to the current clip region when rcPaint is empty)
        rcEffectivePaint = GetEffectivePaintRect(drawParam.rcPaint);
        UiRect rcTestTemp;
        if (!UiRect::Intersect(rcTestTemp, rcDest, rcEffectivePaint)) {
            return;
        }
    }
#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "Render_Skia::DrawImage";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    const Bitmap_Skia* skiaBitmap = dynamic_cast<const Bitmap_Skia*>(pBitmap);
    ASSERT(skiaBitmap != nullptr);
    if (skiaBitmap == nullptr) {
        return;
    }
    
    // SkImage cached by Bitmap_Skia:
    //  The same Bitmap_Skia returns the same SkImage object across frames in DrawImage (uniqueID unchanged),
    //  hitting Skia Ganesh's texture cache means the GPU texture uploads only once, avoiding repeated CPU→GPU uploads every frame
    sk_sp<SkImage> skImage = skiaBitmap->GetSkImage();
    if (skImage == nullptr) {
        ASSERT(!"Bitmap_Skia::GetSkImage failed");
        return;
    }

    UiRect rcTemp;
    UiRect rcDrawSource;
    UiRect rcDrawDest;

    SkPaint skPaint = *m_pSkPaint;
    if (drawParam.uFade != 0xFF) {
        skPaint.setAlpha(drawParam.uFade);
    }

    // The default value is kSrcOver
    skPaint.setBlendMode(SkBlendMode::kSrcOver);

    // Sampling quality when scaling the image
    const SkSamplingOptions skSampling = ToSkSamplingOptions(m_imageSamplingQuality);

    // Drawing with a transform matrix: draws the whole image once; nine-patch, tiling, and window shadow modes are not supported
    if (drawParam.pMatrix != nullptr) {
        const Matrix_Skia* pSkMatrix = dynamic_cast<const Matrix_Skia*>(drawParam.pMatrix);
        ASSERT(pSkMatrix != nullptr);
        if (pSkMatrix == nullptr) {
            return;
        }
        skCanvas->save();
        skCanvas->setMatrix(SkM44(*pSkMatrix->GetMatrix()));
        DrawSkiaImage::DrawImage(skCanvas, rcDest, *m_pSkPointOrg, skImage, rcDrawImageSource, skPaint, skSampling);
        skCanvas->restore();
        return;
    }

    // Tiling-related parameters
    bool bTiledX = false;
    bool bTiledY = false;
    bool bFullTiledX = false;
    bool bFullTiledY = false;
    int32_t nTiledMarginX = 0;
    int32_t nTiledMarginY = 0;
    UiPadding rcTiledPadding;
    if (drawParam.pTiledDrawParam != nullptr) {
        bTiledX = drawParam.pTiledDrawParam->m_bTiledX;
        bTiledY = drawParam.pTiledDrawParam->m_bTiledY;
        bFullTiledX = drawParam.pTiledDrawParam->m_bFullTiledX;
        bFullTiledY = drawParam.pTiledDrawParam->m_bFullTiledY;
        nTiledMarginX = drawParam.pTiledDrawParam->m_nTiledMarginX;
        nTiledMarginY = drawParam.pTiledDrawParam->m_nTiledMarginY;
        rcTiledPadding = drawParam.pTiledDrawParam->m_rcTiledPadding;
    }

    // Nine-patch margins (destination area and source image share the same margins)
    const UiMargin& rcImageBorder = drawParam.rcImageBorder;

    // Nine-patch margins used for the destination area: when the destination area is smaller than the sum of margins, compress them proportionally
    // to avoid negative middle area sizes (which manifest as cut-off rounded corners or misaligned graphics)
    UiMargin rcDestBorder = rcImageBorder;
    if (!rcDestBorder.IsEmpty()) {
        const int32_t nBorderWidth = rcDestBorder.left + rcDestBorder.right;
        if ((nBorderWidth > 0) && (nBorderWidth > rcDest.Width())) {
            if (rcDest.Width() <= 0) {
                rcDestBorder.left = 0;
                rcDestBorder.right = 0;
            }
            else {
                rcDestBorder.left = (int32_t)((int64_t)rcDestBorder.left * rcDest.Width() / nBorderWidth);
                rcDestBorder.right = rcDest.Width() - rcDestBorder.left;
            }
        }
        const int32_t nBorderHeight = rcDestBorder.top + rcDestBorder.bottom;
        if ((nBorderHeight > 0) && (nBorderHeight > rcDest.Height())) {
            if (rcDest.Height() <= 0) {
                rcDestBorder.top = 0;
                rcDestBorder.bottom = 0;
            }
            else {
                rcDestBorder.top = (int32_t)((int64_t)rcDestBorder.top * rcDest.Height() / nBorderHeight);
                rcDestBorder.bottom = rcDest.Height() - rcDestBorder.top;
            }
        }
    }

    // Rectangle range for drawing the destination middle area
    rcDrawDest.left = rcDest.left + rcDestBorder.left;
    rcDrawDest.top = rcDest.top + rcDestBorder.top;
    rcDrawDest.right = rcDest.right - rcDestBorder.right;
    rcDrawDest.bottom = rcDest.bottom - rcDestBorder.bottom;

    if (bTiledX || bTiledY) {
        // Middle part: subtract the tiling inner padding
        rcDrawDest.Deflate(rcTiledPadding);
    }

    // Source area of the image (middle part)
    rcDrawSource.left = rcDrawImageSource.left + rcImageBorder.left;
    rcDrawSource.top = rcDrawImageSource.top + rcImageBorder.top;
    rcDrawSource.right = rcDrawImageSource.right - rcImageBorder.right;
    rcDrawSource.bottom = rcDrawImageSource.bottom - rcImageBorder.bottom;

    bool bWindowShadowMode = drawParam.bWindowShadowMode;
    if (rcImageBorder.IsEmpty()) {
        // Disable when not doing nine-patch drawing, to avoid the image not being drawn
        bWindowShadowMode = false;
    }

    if (!bWindowShadowMode && UiRect::Intersect(rcTemp, rcEffectivePaint, rcDrawDest)) {
        // Draw the middle part
        if (!bTiledX && !bTiledY) {
            // Draw by stretching
            DrawSkiaImage::DrawImage(skCanvas, rcDrawDest, *m_pSkPointOrg, skImage, rcDrawSource, skPaint, skSampling);
        }
        else if (bTiledX && bTiledY) {
            // Tiling: tile both horizontally and vertically
            const int32_t nImageWidth = rcDrawImageSource.Width() - rcImageBorder.left - rcImageBorder.right;
            const int32_t nAvailableSpaceX = rcDrawDest.Width();
            const int32_t iTimesX = CalcDrawImageTimes(nAvailableSpaceX, nImageWidth, nTiledMarginX, bFullTiledX);

            const int32_t nImageHeight = rcDrawImageSource.Height() - rcImageBorder.top - rcImageBorder.bottom;
            const int32_t nAvailableSpaceY = rcDrawDest.Height();
            const int32_t iTimesY = CalcDrawImageTimes(nAvailableSpaceY, nImageHeight, nTiledMarginY, bFullTiledY);

            int32_t nPosY = rcDrawDest.top;
            for (int32_t j = 0; j < iTimesY; ++j) {
                int32_t nPosX = rcDrawDest.left;
                if (j > 0) {
                    nPosY += nTiledMarginY;
                }
                int32_t lDestTop = nPosY;
                int32_t lDestBottom = lDestTop + nImageHeight;
                int32_t lDrawHeight = nImageHeight;
                if (lDestBottom > rcDrawDest.bottom) {
                    lDrawHeight -= (lDestBottom - rcDrawDest.bottom);
                    lDestBottom = rcDrawDest.bottom;
                }
                for (int32_t i = 0; i < iTimesX; ++i) {
                    if (i > 0) {
                        nPosX += nTiledMarginX;
                    }

                    int32_t lDestLeft = nPosX;
                    int32_t lDestRight = lDestLeft + nImageWidth;
                    int32_t lDrawWidth = nImageWidth;
                    if (lDestRight > rcDrawDest.right) {
                        lDrawWidth -= (lDestRight - rcDrawDest.right);
                        lDestRight = rcDrawDest.right;
                    }

                    rcDrawSource.left = rcDrawImageSource.left + rcImageBorder.left;
                    rcDrawSource.top = rcDrawImageSource.top + rcImageBorder.top;
                    rcDrawSource.right = rcDrawSource.left + lDrawWidth;
                    rcDrawSource.bottom = rcDrawSource.top + lDrawHeight;

                    UiRect rcDestTemp;
                    rcDestTemp.left = lDestLeft;
                    rcDestTemp.right = lDestRight;
                    rcDestTemp.top = lDestTop;
                    rcDestTemp.bottom = lDestBottom;
                    DrawSkiaImage::DrawImage(skCanvas, rcDestTemp, *m_pSkPointOrg, skImage, rcDrawSource, skPaint, skSampling);

                    nPosX += lDrawWidth;
                }
                nPosY += lDrawHeight;
            }
        }
        else if (bTiledX) {
            // Tile horizontally only; stretch vertically
            const int32_t nImageWidth = rcDrawImageSource.Width() - rcImageBorder.left - rcImageBorder.right;
            const int32_t nAvailableSpaceX = rcDrawDest.Width();
            const int32_t iTimesX = CalcDrawImageTimes(nAvailableSpaceX, nImageWidth, nTiledMarginX, bFullTiledX);

            int32_t nPosX = rcDrawDest.left;
            for (int32_t i = 0; i < iTimesX; ++i) {
                if (i > 0) {
                    nPosX += nTiledMarginX;
                }
                int32_t lDestLeft = nPosX;
                int32_t lDestRight = lDestLeft + nImageWidth;
                int32_t lDrawWidth = nImageWidth;
                if (lDestRight > rcDrawDest.right) {
                    lDrawWidth -= (lDestRight - rcDrawDest.right);
                    lDestRight = rcDrawDest.right;
                }

                // Source area: if corners are set, include only the middle area
                rcDrawSource.left = rcDrawImageSource.left + rcImageBorder.left;
                rcDrawSource.top = rcDrawImageSource.top + rcImageBorder.top;
                rcDrawSource.right = rcDrawSource.left + lDrawWidth;
                rcDrawSource.bottom = rcDrawImageSource.bottom - rcImageBorder.bottom;

                UiRect rcDestTemp;
                rcDestTemp.top = rcDrawDest.top;
                rcDestTemp.bottom = rcDrawDest.bottom;
                rcDestTemp.left = lDestLeft;
                rcDestTemp.right = lDestRight;

                DrawSkiaImage::DrawImage(skCanvas, rcDestTemp, *m_pSkPointOrg, skImage, rcDrawSource, skPaint, skSampling);

                nPosX += lDrawWidth;
            }
        }
        else { // bTiledY
            // Tile vertically only; stretch horizontally
            const int32_t nImageHeight = rcDrawImageSource.Height() - rcImageBorder.top - rcImageBorder.bottom;
            const int32_t nAvailableSpaceY = rcDrawDest.Height();
            const int32_t iTimesY = CalcDrawImageTimes(nAvailableSpaceY, nImageHeight, nTiledMarginY, bFullTiledY);

            int32_t nPosY = rcDrawDest.top;
            for (int32_t i = 0; i < iTimesY; ++i) {
                if (i > 0) {
                    nPosY += nTiledMarginY;
                }

                int32_t lDestTop = nPosY;
                int32_t lDestBottom = lDestTop + nImageHeight;
                int32_t lDrawHeight = nImageHeight;
                if (lDestBottom > rcDrawDest.bottom) {
                    lDrawHeight -= (lDestBottom - rcDrawDest.bottom);
                    lDestBottom = rcDrawDest.bottom;
                }

                rcDrawSource.left = rcDrawImageSource.left + rcImageBorder.left;
                rcDrawSource.top = rcDrawImageSource.top + rcImageBorder.top;
                rcDrawSource.right = rcDrawImageSource.right - rcImageBorder.right;
                rcDrawSource.bottom = rcDrawSource.top + lDrawHeight;

                UiRect rcDestTemp;
                rcDestTemp.left = rcDrawDest.left;
                rcDestTemp.right = rcDrawDest.right;
                rcDestTemp.top = lDestTop;
                rcDestTemp.bottom = lDestBottom;

                DrawSkiaImage::DrawImage(skCanvas, rcDestTemp, *m_pSkPointOrg, skImage, rcDrawSource, skPaint, skSampling);
                nPosY += lDrawHeight;
            }
        }
    }

    // Shared helper Lambda for drawing the four corners/edges of a nine-patch
    // Set destination and source rectangles, intersect with the draw area, and draw
    auto DrawCorner = [&](int32_t srcL, int32_t srcT, int32_t srcR, int32_t srcB,
                          int32_t dstL, int32_t dstT, int32_t dstR, int32_t dstB) {
        rcDrawSource = { srcL, srcT, srcR, srcB };
        rcDrawDest = { dstL, dstT, dstR, dstB };
        if (!bCheckPaintRect || UiRect::Intersect(rcTemp, rcEffectivePaint, rcDrawDest)) {
            DrawSkiaImage::DrawImage(skCanvas, rcDrawDest, *m_pSkPointOrg, skImage, rcDrawSource, skPaint, skSampling);
        }
    };

    // left-top
    if (rcDestBorder.left > 0 && rcDestBorder.top > 0) {
        // Top-left corner
        DrawCorner(
            rcDrawImageSource.left, rcDrawImageSource.top,
            rcDrawImageSource.left + rcImageBorder.left, rcDrawImageSource.top + rcImageBorder.top,
            rcDest.left, rcDest.top,
            rcDest.left + rcDestBorder.left, rcDest.top + rcDestBorder.top);
    }
    // top
    if (rcDestBorder.top > 0) {
        // Border: top
        DrawCorner(
            rcDrawImageSource.left + rcImageBorder.left, rcDrawImageSource.top,
            rcDrawImageSource.right - rcImageBorder.right, rcDrawImageSource.top + rcImageBorder.top,
            rcDest.left + rcDestBorder.left, rcDest.top,
            rcDest.right - rcDestBorder.right, rcDest.top + rcDestBorder.top);
    }
    // right-top
    if (rcDestBorder.right > 0 && rcDestBorder.top > 0) {
        // Top-right corner
        DrawCorner(
            rcDrawImageSource.right - rcImageBorder.right, rcDrawImageSource.top,
            rcDrawImageSource.right, rcDrawImageSource.top + rcImageBorder.top,
            rcDest.right - rcDestBorder.right, rcDest.top,
            rcDest.right, rcDest.top + rcDestBorder.top);
    }
    // left
    if (rcDestBorder.left > 0) {
        // Border: left
        DrawCorner(
            rcDrawImageSource.left, rcDrawImageSource.top + rcImageBorder.top,
            rcDrawImageSource.left + rcImageBorder.left, rcDrawImageSource.bottom - rcImageBorder.bottom,
            rcDest.left, rcDest.top + rcDestBorder.top,
            rcDest.left + rcDestBorder.left, rcDest.bottom - rcDestBorder.bottom);
    }
    // right
    if (rcDestBorder.right > 0) {
        // Border: right
        DrawCorner(
            rcDrawImageSource.right - rcImageBorder.right, rcDrawImageSource.top + rcImageBorder.top,
            rcDrawImageSource.right, rcDrawImageSource.bottom - rcImageBorder.bottom,
            rcDest.right - rcDestBorder.right, rcDest.top + rcDestBorder.top,
            rcDest.right, rcDest.bottom - rcDestBorder.bottom);
    }
    // left-bottom
    if (rcDestBorder.left > 0 && rcDestBorder.bottom > 0) {
        // Bottom-left corner
        DrawCorner(
            rcDrawImageSource.left, rcDrawImageSource.bottom - rcImageBorder.bottom,
            rcDrawImageSource.left + rcImageBorder.left, rcDrawImageSource.bottom,
            rcDest.left, rcDest.bottom - rcDestBorder.bottom,
            rcDest.left + rcDestBorder.left, rcDest.bottom);
    }
    // bottom
    if (rcDestBorder.bottom > 0) {
        // Border: bottom
        DrawCorner(
            rcDrawImageSource.left + rcImageBorder.left, rcDrawImageSource.bottom - rcImageBorder.bottom,
            rcDrawImageSource.right - rcImageBorder.right, rcDrawImageSource.bottom,
            rcDest.left + rcDestBorder.left, rcDest.bottom - rcDestBorder.bottom,
            rcDest.right - rcDestBorder.right, rcDest.bottom);
    }
    // right-bottom
    if (rcDestBorder.right > 0 && rcDestBorder.bottom > 0) {
        // Bottom-right corner
        DrawCorner(
            rcDrawImageSource.right - rcImageBorder.right, rcDrawImageSource.bottom - rcImageBorder.bottom,
            rcDrawImageSource.right, rcDrawImageSource.bottom,
            rcDest.right - rcDestBorder.right, rcDest.bottom - rcDestBorder.bottom,
            rcDest.right, rcDest.bottom);
    }
}

void Render_Skia::FillRect(const UiRectF& rc, UiColor dwColor, uint8_t uFade)
{
    if ((GetWidth() <= 0) || (GetHeight() <= 0)) {
        // Canvas size is 0 (uninitialized); skip drawing
        return;
    }
    // Skip empty rectangles: avoid invalid Skia drawRect calls (NaN/Inf degenerate to an empty rectangle)
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);
    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRect(rcSkDest, skPaint);
    }
}

void Render_Skia::InitGradientColor(SkPaint& skPaint, const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction) const
{
    if ((nColor2Direction != 2) && (nColor2Direction != 3) && (nColor2Direction != 4)) {
        nColor2Direction = 1;
    }
    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    SkPoint pts[2] = { {0, 0}, {0, 0} };
    pts[0].set(rcSkDest.fLeft, rcSkDest.fTop);
    if (nColor2Direction == 2) {
        // Top -> bottom
        pts[1].set(rcSkDest.fLeft, rcSkDest.fBottom);
    }
    else if (nColor2Direction == 3) {
        // Top-left -> bottom-right
        pts[1].set(rcSkDest.fRight, rcSkDest.fBottom);
    }
    else if (nColor2Direction == 4) {
        // Top-right -> bottom-left
        pts[0].set(rcSkDest.fRight, rcSkDest.fTop);
        pts[1].set(rcSkDest.fLeft, rcSkDest.fBottom);
    }
    else {
        // Left -> right
        pts[1].set(rcSkDest.fRight, rcSkDest.fTop);
    }

    SkColor4f colors[2];
    colors[0] = SkColor4f::FromColor(SkColorSetARGB(dwColor.GetA(), dwColor.GetR(), dwColor.GetG(), dwColor.GetB()));
    colors[1] = SkColor4f::FromColor(SkColorSetARGB(dwColor2.GetA(), dwColor2.GetR(), dwColor2.GetG(), dwColor2.GetB()));
    SkGradient::Colors skColors(SkSpan<const SkColor4f>(colors, 2), SkTileMode::kClamp);
    sk_sp<SkShader> shader(SkShaders::LinearGradient(pts, SkGradient(skColors, SkGradient::Interpolation())));
    skPaint.setShader(shader);
}

void Render_Skia::FillRect(const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade)
{
    if ((GetWidth() <= 0) || (GetHeight() <= 0)) {
        // Canvas size is 0 (uninitialized); skip drawing
        return;
    }
    if (dwColor2.IsEmpty()) {
        return FillRect(rc, dwColor, uFade);
    }
    if (rc.IsEmpty()) {
        return;
    }

    SkPaint skPaint = *m_pSkPaint;
    if (uFade != 0xFF) {
        skPaint.setAlpha(uFade);
    }
    skPaint.setStyle(SkPaint::kFill_Style);
    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    InitGradientColor(skPaint, rc, dwColor, dwColor2, nColor2Direction);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRect(rcSkDest, skPaint);
    }
}

void Render_Skia::DrawLine(const UiPointF& pt1, const UiPointF& pt2, UiColor penColor, float fWidth)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    // Degenerate check: skip drawLine when endpoints coincide (pt1==pt2)
    if (pt1.Equals(pt2)) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStyle(SkPaint::kStroke_Style);
    skPaint.setStrokeWidth(SkScalar(fWidth));

    SkPoint skPt1 = SkPoint::Make(pt1.x, pt1.y);
    skPt1.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkPoint skPt2 = SkPoint::Make(pt2.x, pt2.y);
    skPt2.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawLine(skPt1, skPt2, skPaint);
    }
}

void Render_Skia::DrawLine(const UiPointF& pt1, const UiPointF& pt2, IPen* pen)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkPoint skPt1 = SkPoint::Make(pt1.x, pt1.y);
    skPt1.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkPoint skPt2 = SkPoint::Make(pt2.x, pt2.y);
    skPt2.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawLine(skPt1, skPt2, skPaint);
    }
}

void Render_Skia::DrawRect(const UiRectF& rc, UiColor penColor, float fWidth, bool bLineInRect)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    // Skip empty rectangles: bLineInRect mode also subtracts half the line width, which may make fRight < fLeft
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStrokeWidth(SkIntToScalar(fWidth));
    skPaint.setStyle(SkPaint::kStroke_Style);

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    if (bLineInRect) {
        // Ensure drawn lines stay within the rectangle
        SkScalar fHalfStrokeWidth = skPaint.getStrokeWidth() / 2;
        rcSkDest.fLeft += fHalfStrokeWidth;
        rcSkDest.fRight -= fHalfStrokeWidth;
        rcSkDest.fTop += fHalfStrokeWidth;
        rcSkDest.fBottom -= fHalfStrokeWidth;        
    }
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRect(rcSkDest, skPaint);
    }
}

void Render_Skia::DrawRect(const UiRectF& rc, IPen* pen, bool bLineInRect)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    if (bLineInRect) {
        // Ensure drawn lines stay within the rectangle
        SkScalar fHalfStrokeWidth = skPaint.getStrokeWidth() / 2;
        rcSkDest.fLeft += fHalfStrokeWidth;
        rcSkDest.fRight -= fHalfStrokeWidth;
        rcSkDest.fTop += fHalfStrokeWidth;
        rcSkDest.fBottom -= fHalfStrokeWidth;
    }
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRect(rcSkDest, skPaint);
    }
}

void Render_Skia::DrawRoundRect(const UiRectF& rc, float rx, float ry, UiColor penColor, float fWidth)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStrokeWidth(SkIntToScalar(fWidth));
    skPaint.setStyle(SkPaint::kStroke_Style);

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRoundRect(rcSkDest, rx, ry, skPaint);
    }
}

void Render_Skia::DrawRoundRect(const UiRectF& rc, float rx, float ry, IPen* pen)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRoundRect(rcSkDest, rx, ry, skPaint);
    }
}

void Render_Skia::FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (rc.IsEmpty()) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRoundRect(rcSkDest, rx, ry, skPaint);
    }
}

void Render_Skia::FillRoundRect(const UiRectF& rc, float rx, float ry, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (dwColor2.IsEmpty()) {
        return FillRoundRect(rc, rx, ry, dwColor, uFade);
    }
    if (rc.IsEmpty()) {
        return;
    }

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setStyle(SkPaint::kFill_Style);
    if (uFade != 0xFF) {
        skPaint.setAlpha(uFade);
    }

    SkRect rcSkDest = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    rcSkDest.offset(*m_pSkPointOrg);

    InitGradientColor(skPaint, rc, dwColor, dwColor2, nColor2Direction);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawRoundRect(rcSkDest, rx, ry, skPaint);
    }
}

void Render_Skia::DrawCircle(const UiPointF& centerPt, float radius, UiColor penColor, float fWidth)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    // Degenerate check: skip when radius <= 0 or NaN; !(radius > 0) excludes both negatives and NaN
    if (!(radius > 0.0f)) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStrokeWidth(fWidth);
    skPaint.setStyle(SkPaint::kStroke_Style);

    SkPoint rcSkPoint = SkPoint::Make(centerPt.x, centerPt.y);
    rcSkPoint.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawCircle(rcSkPoint.fX, rcSkPoint.fY, radius, skPaint);
    }
}

void Render_Skia::DrawCircle(const UiPointF& centerPt, float radius, IPen* pen)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (!(radius > 0.0f)) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkPoint rcSkPoint = SkPoint::Make(centerPt.x, centerPt.y);
    rcSkPoint.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawCircle(rcSkPoint.fX, rcSkPoint.fY, radius, skPaint);
    }
}

void Render_Skia::FillCircle(const UiPointF& centerPt, float radius, UiColor dwColor, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if (!(radius > 0.0f)) {
        return;
    }
    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);

    SkPoint rcSkPoint = SkPoint::Make(centerPt.x, centerPt.y);
    rcSkPoint.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawCircle(rcSkPoint.fX, rcSkPoint.fY, radius, skPaint);
    }
}

void Render_Skia::DrawEllipse(const UiRectF& rc, UiColor penColor, float fWidth)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    // Degenerate check: skip when width or height is <= 0
    if ((rc.right <= rc.left) || (rc.bottom <= rc.top)) {
        return;
    }
    SkRect ovalRect = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    ovalRect.offset(*m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStrokeWidth(fWidth);
    skPaint.setStyle(SkPaint::kStroke_Style);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawOval(ovalRect, skPaint);
    }
}

void Render_Skia::DrawEllipse(const UiRectF& rc, const IPen* pen)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if ((rc.right <= rc.left) || (rc.bottom <= rc.top)) {
        return;
    }
    SkRect ovalRect = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    ovalRect.offset(*m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawOval(ovalRect, skPaint);
    }
}

void Render_Skia::FillEllipse(const UiRectF& rc, UiColor dwColor, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if ((rc.right <= rc.left) || (rc.bottom <= rc.top)) {
        return;
    }
    SkRect ovalRect = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    ovalRect.offset(*m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawOval(ovalRect, skPaint);
    }
}

/** Build a closed polygon path from a vertex array (vertex coordinates plus the viewport origin offset)
*/
static SkPath MakePolygonPath(const UiPointF* points, int32_t count, const SkPoint& skPointOrg)
{
    SkPathBuilder pathBuilder;
    pathBuilder.moveTo(points[0].x + skPointOrg.fX, points[0].y + skPointOrg.fY);
    for (int32_t nIndex = 1; nIndex < count; ++nIndex) {
        pathBuilder.lineTo(points[nIndex].x + skPointOrg.fX, points[nIndex].y + skPointOrg.fY);
    }
    pathBuilder.close();
    return pathBuilder.snapshot();
}

void Render_Skia::DrawPolygon(const UiPointF* points, int32_t count, UiColor penColor, float fWidth)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT((points != nullptr) && (count >= 3));
    if ((points == nullptr) || (count < 3)) {
        return;
    }
    const SkPath skPath = MakePolygonPath(points, count, *m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setARGB(penColor.GetA(), penColor.GetR(), penColor.GetG(), penColor.GetB());
    skPaint.setStrokeWidth(fWidth);
    skPaint.setStyle(SkPaint::kStroke_Style);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawPath(skPath, skPaint);
    }
}

void Render_Skia::DrawPolygon(const UiPointF* points, int32_t count, const IPen* pen)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT((points != nullptr) && (count >= 3));
    if ((points == nullptr) || (count < 3)) {
        return;
    }
    const SkPath skPath = MakePolygonPath(points, count, *m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    SetPaintByPen(skPaint, pen);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawPath(skPath, skPaint);
    }
}

void Render_Skia::FillPolygon(const UiPointF* points, int32_t count, UiColor dwColor, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT((points != nullptr) && (count >= 3));
    if ((points == nullptr) || (count < 3)) {
        return;
    }
    const SkPath skPath = MakePolygonPath(points, count, *m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawPath(skPath, skPaint);
    }
}

void Render_Skia::DrawArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter,
                          const IPen* pen,
                          const UiColor* gradientColor,
                          const UiRectF* gradientRect)
{
    ASSERT(pen != nullptr);
    if (pen == nullptr) {
        return;
    }
    SkPaint paint = *m_pSkPaint;
    SetPaintByPen(paint, pen);

    SkRect ovalRect = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    ovalRect.offset(*m_pSkPointOrg);

    if((gradientColor != nullptr) && (gradientRect != nullptr)) {
        UiColor dwColor = pen->GetColor();
        SkColor4f colors[2];        
        colors[0] = SkColor4f::FromColor(SkColorSetARGB(dwColor.GetA(), dwColor.GetR(), dwColor.GetG(), dwColor.GetB()));
        colors[1] = SkColor4f::FromColor(SkColorSetARGB(gradientColor->GetA(), gradientColor->GetR(), gradientColor->GetG(), gradientColor->GetB()));
        
        SkRect rcGradientDest = SkRect::MakeLTRB(gradientRect->left, gradientRect->top, gradientRect->right, gradientRect->bottom);
        rcGradientDest.offset(*m_pSkPointOrg);

        SkPoint pts[2] = { {0, 0}, {0, 0} };
        pts[0].set(rcGradientDest.fLeft, rcGradientDest.fTop);
        pts[1].set(rcGradientDest.fRight, rcGradientDest.fBottom);

        SkGradient::Colors skColors(SkSpan<const SkColor4f>(colors), SkTileMode::kClamp);
        sk_sp<SkShader> shaderA(SkShaders::LinearGradient(pts, SkGradient(skColors, SkGradient::Interpolation())));
        paint.setShader(shaderA);
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawArc(ovalRect, startAngle, sweepAngle, useCenter, paint);
    }
}

void Render_Skia::FillArc(const UiRectF& rc, float startAngle, float sweepAngle, bool useCenter,
                          UiColor dwColor, uint8_t uFade)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    if ((rc.right <= rc.left) || (rc.bottom <= rc.top)) {
        return;
    }
    SkRect ovalRect = SkRect::MakeLTRB(rc.left, rc.top, rc.right, rc.bottom);
    ovalRect.offset(*m_pSkPointOrg);

    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uAlpha = (uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uFade + 127) / 255);
    skPaint.setARGB(uAlpha, dwColor.GetR(), dwColor.GetG(), dwColor.GetB());
    skPaint.setStyle(SkPaint::kFill_Style);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawArc(ovalRect, startAngle, sweepAngle, useCenter, skPaint);
    }
}

void Render_Skia::DrawPath(const IPath* path, const IPen* pen)
{
    ASSERT(path != nullptr);
    ASSERT(pen != nullptr);
    if ((path == nullptr) || (pen == nullptr)) {
        return;
    }
    const Path_Skia* pSkiaPath = dynamic_cast<const Path_Skia*>(path);
    ASSERT(pSkiaPath != nullptr);
    if (pSkiaPath == nullptr) {
        return;
    }

    SkPaint paint = *m_pSkPaint;
    SetPaintByPen(paint, pen);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        // Optimization: use canvas translation instead of "deep-copy path + offset"; snapshot the path only once (save/restore is paired and does not affect the clip stack count)
        skCanvas->save();
        skCanvas->translate(m_pSkPointOrg->fX, m_pSkPointOrg->fY);
        skCanvas->drawPath(pSkiaPath->GetSkPathBuilder()->snapshot(), paint);
        skCanvas->restore();
    }
}

float Render_Skia::GetScaleFloat(float fValue) const
{
    if (m_spRenderDpi != nullptr) {
        return m_spRenderDpi->GetScaleFloat(fValue);
    }
    return fValue;
}

void Render_Skia::SetPaintByPen(SkPaint& skPaint, const IPen* pen)
{
    if (pen == nullptr) {
        return;
    }
    skPaint.setColor(pen->GetColor().GetARGB());
    skPaint.setAntiAlias(pen->IsAntiAlias());
    skPaint.setStrokeMiter(pen->GetMiterLimit());

    sk_sp<SkPathEffect> skPathEffect;
    IPen::DashStyle dashStyle = pen->GetDashStyle();
    // Line width multiplier
    float fRatio = pen->GetWidth() / GetScaleFloat(1.0f);
    const Pen_Skia* pSkiaPen = dynamic_cast<const Pen_Skia*>(pen);
    if ((pSkiaPen != nullptr) && !pSkiaPen->GetDashPattern().empty()) {
        // Custom dash style: array elements are used after DPI scaling (independent of pen width)
        const std::vector<float>& dashPattern = pSkiaPen->GetDashPattern();
        const float fDpiScale = GetScaleFloat(1.0f);
        std::vector<SkScalar> intervals;
        intervals.reserve(dashPattern.size());
        for (float fValue : dashPattern) {
            intervals.push_back((SkScalar)(fValue * fDpiScale));
        }
        skPathEffect = SkDashPathEffect::Make(SkSpan<const SkScalar>(intervals.data(), intervals.size()), 0.0f);
    }
    else {
        switch (dashStyle) {
    case IPen::kDashStyleSolid:
    {
        // Optimization: solid lines no longer create a degenerate {w, 0} DashPathEffect, avoiding the PathEffect draw path for every solid line (faster and free of degenerate parameters)
        break;
    }
    case IPen::kDashStyleDash:
    {
        float fValue = GetScaleFloat(5.0f) * fRatio;
        SkScalar intervals[] = { fValue * 1.0f, fValue * 1.0f };
        skPathEffect = SkDashPathEffect::Make(SkSpan<const SkScalar>(intervals, 2), 0.0f);
        break;
    }
    case IPen::kDashStyleDot:
    {
        float fValue1 = GetScaleFloat(1.0f) * fRatio;
        float fValue4 = GetScaleFloat(4.0f) * fRatio;
        SkScalar intervals[] = { fValue1 * 1.0f, fValue4 * 1.0f };
        skPathEffect = SkDashPathEffect::Make(SkSpan<const SkScalar>(intervals, 2), 0.0f);
        break;
    }
    case IPen::kDashStyleDashDot:
    {
        float fValue1 = GetScaleFloat(1.0f) * fRatio;
        float fValue4 = GetScaleFloat(4.0f) * fRatio;
        SkScalar intervals[] = { fValue4 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f };
        skPathEffect = SkDashPathEffect::Make(SkSpan<const SkScalar>(intervals, 4), 0.0f);
        break;
    }
    case IPen::kDashStyleDashDotDot:
    {
        float fValue1 = GetScaleFloat(1.0f) * fRatio;
        float fValue4 = GetScaleFloat(4.0f) * fRatio;
        SkScalar intervals[] = { fValue4 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f, fValue1 * 1.0f };
        skPathEffect = SkDashPathEffect::Make(SkSpan<const SkScalar>(intervals, 6), 0.0f);
        break;
    }
    default:
    {
        // Optimization: unknown styles are treated as solid lines and likewise do not create a degenerate DashPathEffect
        break;
    }
    }
    }
    skPaint.setPathEffect(skPathEffect);

    // Note: Skia supports only one cap style (applied to both ends of a line), so the start cap style is used;
    // end caps and dash caps cannot be expressed separately in Skia (for consistency and predictability, prefer the start cap)
    SkPaint::Cap cap = SkPaint::Cap::kDefault_Cap;
    switch (pen->GetStartCap()) {
    case IPen::kButt_Cap:
        cap = SkPaint::Cap::kButt_Cap;
        break;
    case IPen::kRound_Cap:
        cap = SkPaint::Cap::kRound_Cap;
        break;
    case IPen::kSquare_Cap:
        cap = SkPaint::Cap::kSquare_Cap;
        break;
    default:
        break;
    }

    skPaint.setStrokeCap(cap);

    SkPaint::Join join = SkPaint::Join::kDefault_Join;
    switch (pen->GetLineJoin()) {
    case IPen::LineJoin::kMiter_Join:
        join = SkPaint::Join::kMiter_Join;
        break;
    case IPen::LineJoin::kBevel_Join:
        join = SkPaint::Join::kBevel_Join;
        break;
    case IPen::LineJoin::kRound_Join:
        join = SkPaint::Join::kRound_Join;
        break;
    default:
        break;
    }

    skPaint.setStrokeJoin(join);
    skPaint.setStyle(SkPaint::kStroke_Style);
    // Note: the pen's original line width must be used here.
    // (A historical implementation applied a "line width - 0.5" correction for antialiased pens, making the actual width smaller than specified
    //  and inconsistent with overloads that specify line width directly, such as DrawRect/DrawRoundRect;
    //  pixel alignment of line width should be handled by callers through coordinates; the interface semantics are "draw with the specified line width")
    skPaint.setStrokeWidth((SkScalar)pen->GetWidth());
}

void Render_Skia::FillPath(const IPath* path, const IBrush* brush)
{
    ASSERT(path != nullptr);
    ASSERT(brush != nullptr);
    if ((path == nullptr) || (brush == nullptr)) {
        return;
    }
    const Path_Skia* pSkiaPath = dynamic_cast<const Path_Skia*>(path);
    ASSERT(pSkiaPath != nullptr);
    if (pSkiaPath == nullptr) {
        return;
    }

    SkPaint paint = *m_pSkPaint;
    paint.setColor(brush->GetColor().GetARGB());
    paint.setStyle(SkPaint::kFill_Style);
    const Brush_Skia* pSkiaBrush = dynamic_cast<const Brush_Skia*>(brush);
    if (pSkiaBrush != nullptr) {
        // Gradient brush: set the shader (overrides the solid color)
        pSkiaBrush->ApplyShader(paint, m_pSkPointOrg->fX, m_pSkPointOrg->fY);
    }

    // Optimization: snapshot first and translate in one go, avoiding an extra copy of the entire SkPathBuilder
    SkPath skPath = pSkiaPath->GetSkPathBuilder()->snapshot().makeOffset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawPath(skPath, paint);
    }
}

void Render_Skia::FillPath(const IPath* path, const UiRectF& rc, UiColor dwColor, UiColor dwColor2, int8_t nColor2Direction)
{
    ASSERT(path != nullptr);
    if (path == nullptr){
        return;
    }
    const Path_Skia* pSkiaPath = dynamic_cast<const Path_Skia*>(path);
    ASSERT(pSkiaPath != nullptr);
    if (pSkiaPath == nullptr) {
        return;
    }
    if (rc.IsEmpty()) {
        return;
    }

    SkPaint skPaint = *m_pSkPaint;
    skPaint.setStyle(SkPaint::kFill_Style);

    InitGradientColor(skPaint, rc, dwColor, dwColor2, nColor2Direction);
    
    // Optimization: snapshot first and translate in one go, avoiding an extra copy of the entire SkPathBuilder
    SkPath skPath = pSkiaPath->GetSkPathBuilder()->snapshot().makeOffset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas != nullptr) {
        skCanvas->drawPath(skPath, skPaint);
    }
}

void Render_Skia::DrawString(const std::string& strText, const DrawStringParam& drawParam)
{
    if ((GetWidth() <= 0) || (GetHeight() <= 0)) {
        // This is the case of a zero window size; return without asserting
        return;
    }
    if (drawParam.uFormat & TEXT_VERTICAL) {
        // Draw text vertically
        VerticalDrawText drawTextUtil(GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
        return drawTextUtil.DrawString(strText, drawParam);
    }
    else if ((drawParam.uFormat & TEXT_HJUSTIFY) || (drawParam.fLetterSpacing > 0.0001f)) {
        // For horizontal text with justified alignment or when letter spacing is set, use this implementation (modifying SkTextBox is difficult and hard to maintain)
        HorizontalDrawText drawTextUtil(GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
        return drawTextUtil.DrawString(strText, drawParam);
    }

#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "Render_Skia::DrawString";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    ASSERT(!strText.empty());
    if (strText.empty()) {
        return;
    }
    //ASSERT(!drawParam.textRect.IsEmpty());
    if (drawParam.textRect.IsEmpty()) {
        return;
    }
    ASSERT(drawParam.pFont != nullptr);
    if (drawParam.pFont == nullptr) {
        return;
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    // Text encoding
    const SkTextEncoding textEncoding = GetTextEncoding();
    
    // Get font interface
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(drawParam.pFont);
    ASSERT(pSkiaFont != nullptr);
    if (pSkiaFont == nullptr) {
        return;
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return;
    }

    // Draw property settings
    SkPaint skPaint = *m_pSkPaint;
    // Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
    const uint8_t uTextAlpha = (uint8_t)(((uint32_t)drawParam.dwTextColor.GetA() * (uint32_t)drawParam.uFade + 127) / 255);
    skPaint.setARGB(uTextAlpha,
                    drawParam.dwTextColor.GetR(),
                    drawParam.dwTextColor.GetG(),
                    drawParam.dwTextColor.GetB());

    // Drawing area
    SkIRect rcSkDestI = { drawParam.textRect.left, drawParam.textRect.top,
                          drawParam.textRect.right, drawParam.textRect.bottom };
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(*m_pSkPointOrg);

    // Set draw properties
    SkTextBox skTextBox;
    skTextBox.SetBox(rcSkDest);
    if (drawParam.uFormat & DrawStringFormat::TEXT_SINGLELINE) {
        // Single-line text
        skTextBox.SetLineMode(TextBoxLineMode::kOneLine_Mode);
    }

    // Set line spacing
    skTextBox.SetSpacing(drawParam.fSpacingMul, drawParam.fSpacingAdd);

    // Automatically draw an ellipsis at the end when the drawing area is insufficient
    bool bEndEllipsis = false;
    if (drawParam.uFormat & DrawStringFormat::TEXT_END_ELLIPSIS) {
        bEndEllipsis = true;
    }
    skTextBox.SetEndEllipsis(bEndEllipsis);

    bool bPathEllipsis = false;
    if (drawParam.uFormat & DrawStringFormat::TEXT_PATH_ELLIPSIS) {
        bPathEllipsis = true;
    }
    skTextBox.SetPathEllipsis(bPathEllipsis);

    // Do not use the clip region when drawing text (may cause text to draw beyond bounds)
    if (drawParam.uFormat & DrawStringFormat::TEXT_NOCLIP) {
        skTextBox.SetClipBox(false);
    }
    // Strikethrough
    skTextBox.SetStrikeOut(drawParam.pFont->IsStrikeOut());
    // Underline
    skTextBox.SetUnderline(drawParam.pFont->IsUnderline());

    if (drawParam.uFormat & DrawStringFormat::TEXT_HCENTER) {
        // Horizontal alignment: center
        skTextBox.SetTextAlign(SkTextBox::kCenter_Align);
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_RIGHT) {
        // Horizontal alignment: right
        skTextBox.SetTextAlign(SkTextBox::kRight_Align);
    }
    else {
        // Horizontal alignment: left
        skTextBox.SetTextAlign(SkTextBox::kLeft_Align);
    }

    if (drawParam.uFormat & DrawStringFormat::TEXT_VCENTER) {
        // Vertical alignment: center
        skTextBox.SetSpacingAlign(SkTextBox::kCenter_SpacingAlign);
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_BOTTOM) {
        // Vertical alignment: bottom
        skTextBox.SetSpacingAlign(SkTextBox::kEnd_SpacingAlign);
    }
    else {
        // Vertical alignment: top
        skTextBox.SetSpacingAlign(SkTextBox::kStart_SpacingAlign);
    }

    FallbackFontCreator fallbackFontCreator = [this, drawParam](SkUnichar unicodeChar, SkGlyphID* glyphId) {
        return DrawSkiaText::CreateFallbackFont(drawParam.pFont, unicodeChar, glyphId);
        };

    SkiaTextData textData((const char*)strText.c_str(), strText.size() * sizeof(std::string::value_type), textEncoding);
    skTextBox.Draw(skCanvas, textData, *pSkFont, skPaint, fallbackFontCreator);
}

UiRect Render_Skia::MeasureString(const std::string& strText, IFont* pFont, uint32_t uFormat)
{
    MeasureStringParam measureParam;
    measureParam.pFont = pFont;
    measureParam.uFormat = uFormat;
    return MeasureString(strText, measureParam);
}

UiRect Render_Skia::MeasureString(const std::string& strText, const MeasureStringParam& measureParam)
{
    // Text measurement depends only on the font and draw properties, not on canvas size, so GetWidth()/GetHeight() are not checked:
    // even without a created canvas (such as pure measurement scenarios without a window), correct measurements are still obtained.
    // The canvas is only passed as a constructor argument to the text utility class and is not used during measurement, so nullptr suffices when there is no canvas
    SkCanvas* skCanvas = nullptr;
    if ((GetWidth() > 0) && (GetHeight() > 0)) {
        skCanvas = GetSkCanvas();
    }
    if (measureParam.uFormat & TEXT_VERTICAL) {
        // Draw text vertically
        VerticalDrawText drawTextUtil(skCanvas, m_pSkPaint.get(), m_pSkPointOrg.get());
        return drawTextUtil.MeasureString(strText, measureParam);
    }
    else if ((measureParam.uFormat & TEXT_HJUSTIFY) || (measureParam.fLetterSpacing > 0.0001f)) {
        // For horizontal text with justified alignment or when letter spacing is set, use this implementation (modifying SkTextBox is difficult and hard to maintain)
        HorizontalDrawText drawTextUtil(skCanvas, m_pSkPaint.get(), m_pSkPointOrg.get());
        return drawTextUtil.MeasureString(strText, measureParam);
    }

#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "Render_Skia::MeasureString";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    ASSERT(!strText.empty());
    if (strText.empty()) {
        return UiRect();
    }
    ASSERT(measureParam.pFont != nullptr);
    if (measureParam.pFont == nullptr) {
        return UiRect();
    }

    // Note: a canvas is not required here (GetSkCanvas() may be nullptr); measurement does not use the canvas
    FallbackFontCreator fallbackFontCreator = [this, measureParam](SkUnichar unicodeChar, SkGlyphID* glyphId) {
        return DrawSkiaText::CreateFallbackFont(measureParam.pFont, unicodeChar, glyphId);
        };

    // Get font interface
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(measureParam.pFont);
    ASSERT(pSkiaFont != nullptr);
    if (pSkiaFont == nullptr) {
        return UiRect();
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return UiRect();
    }

    // Draw property settings
    SkPaint skPaint = *m_pSkPaint;

    bool bSingleLineMode = false;
    if (measureParam.uFormat & DrawStringFormat::TEXT_SINGLELINE) {
        bSingleLineMode = true;
    }
        
    // Compute line height
    SkFontMetrics fontMetrics;
    SkScalar fontHeight = pSkFont->getMetrics(&fontMetrics);

    MeasureTextTempData measureTempData;  // Internal temporary variable declared outside to improve execution speed

    if (bSingleLineMode) {
        // Single-line mode
        SkRect bounds; // For italic text, this width includes the overhang width
        SkScalar textWidth = DrawSkiaText::MeasureText(*pSkFont, strText.c_str(),
                                                       strText.size() * sizeof(std::string::value_type), GetTextEncoding(),
                                                       &bounds, &skPaint, fallbackFontCreator, measureTempData);
        textWidth = std::max(textWidth, bounds.width());
        int textIWidth = SkScalarTruncToInt(textWidth + 0.5f);
        if (textWidth > textIWidth) {
            textIWidth += 1;
        }
        if (textIWidth <= 0) {
            return UiRect();
        }
        UiRect rc;
        rc.left = 0;
        rc.right = textIWidth;
        rc.top = 0;
        rc.bottom = SkScalarTruncToInt(fontHeight + 0.5f);
        if (fontHeight > rc.bottom) {
            rc.bottom += 1;
        }
        return rc;
    }
    else {
        // Multi-line mode
        int32_t nRectWidth = measureParam.limitWidth;
        if (nRectWidth <= 0) {
            nRectWidth = INT32_MAX;
        }
        std::vector<size_t> lineLenList; // Length of each line's text data (bytes)
        std::vector<SkScalar> lineWidthList; // Width of each line of text (reuses glyph widths from line breaking)
        int32_t lineCount = DrawSkiaText::CountLines((const char*)strText.c_str(),
                                                     strText.size() * sizeof(std::string::value_type),
                                                     GetTextEncoding(),
                                                     *pSkFont, fallbackFontCreator,
                                                     skPaint,
                                                     SkScalar(nRectWidth),
                                                     TextBoxLineMode::kWordBreak_Mode,
                                                     &lineLenList,
                                                     &lineWidthList);
        // Compute required width
        int32_t textWidth = 0;
        ASSERT((int32_t)lineLenList.size() == lineCount);
        ASSERT(lineWidthList.size() == lineLenList.size());
        if (!lineWidthList.empty()) {
            // Non-italic text: glyph bounds do not exceed advance width; use line widths computed during line breaking directly, avoiding per-line re-measurement
            const bool bUseLayoutWidth = !measureParam.pFont->IsItalic();
            const std::string::value_type* pTextData = strText.c_str();
            size_t nTextPos = 0; // Byte offset of the current line in the text
            for (size_t nLineIndex = 0; nLineIndex < lineWidthList.size(); ++nLineIndex) {
                SkScalar lineTextLen = lineWidthList[nLineIndex];
                if (!bUseLayoutWidth) {
                    // Italic text: glyph bounds may exceed advance width; keep full per-line measurement
                    const size_t len = lineLenList[nLineIndex];
                    SkRect bounds;
                    lineTextLen = DrawSkiaText::MeasureText(*pSkFont,
                                                            (const char*)(pTextData + nTextPos / sizeof(std::string::value_type)),
                                                            len,
                                                            GetTextEncoding(), &bounds, &skPaint, fallbackFontCreator,
                                                            measureTempData);
                    lineTextLen = std::max(lineTextLen, bounds.width());
                }
                nTextPos += lineLenList[nLineIndex];
                int32_t lineTextIWidth = SkScalarTruncToInt(lineTextLen + 0.5f);
                if (lineTextLen > lineTextIWidth) {
                    lineTextIWidth += 1;
                }
                textWidth = std::max(textWidth, lineTextIWidth);
            }
        }
        // Line spacing: keep consistent with SkTextBox's calculation in DrawString
        // (in SkTextBox each line's spacing is font height × multiplier + extra, and total height accumulates by line count)
        const SkScalar scaledSpacing = fontHeight * measureParam.fSpacingMul + measureParam.fSpacingAdd;
        SkScalar textHeight = fontHeight;
        if (lineCount > 0) {
            textHeight += scaledSpacing * (lineCount - 1);
        }
        UiRect rc;
        rc.left = 0;
        rc.right = textWidth;
        rc.top = 0;
        rc.bottom = SkScalarTruncToInt(textHeight + 0.5f);
        if (textHeight > rc.bottom) {
            rc.bottom += 1;
        }
        return rc;
    }
}

UiRect Render_Skia::MeasureRichText(const UiRect& textRect,
                                   const UiSize& szScrollOffset,
                                   const RichTextDataList& richTextData,
                                   RichTextLineInfoParam* pLineInfoParam,
                                   std::shared_ptr<DrawRichTextCache>* spDrawRichTextCache,
                                   std::vector<std::vector<UiRect>>* pRichTextRects)
{
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    return drawRichText.InternalDrawRichText(textRect, szScrollOffset, m_pRenderFactory, richTextData, 255, true,
                                             pLineInfoParam, spDrawRichTextCache, pRichTextRects);
}

void Render_Skia::DrawRichText(const UiRect& textRect,
                               const UiSize& szScrollOffset,
                               const RichTextDataList& richTextData,
                               uint8_t uFade,
                               std::vector<std::vector<UiRect>>* pRichTextRects)
{
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    drawRichText.InternalDrawRichText(textRect, szScrollOffset, m_pRenderFactory, richTextData, uFade, false, nullptr, nullptr, pRichTextRects);
}

bool Render_Skia::CreateDrawRichTextCache(const UiRect& textRect,
                                          const UiSize& szScrollOffset,
                                          const RichTextDataList& richTextData,
                                          std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache)
{
    spDrawRichTextCache.reset();
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    drawRichText.InternalDrawRichText(textRect, szScrollOffset, m_pRenderFactory, richTextData, 255, true, nullptr, &spDrawRichTextCache, nullptr);
    return spDrawRichTextCache != nullptr;
}

bool Render_Skia::CreateDrawRichTextCacheInRange(const UiRect& textRect,
                                                 const UiSize& szScrollOffset,
                                                 const RichTextDataList& richTextData,
                                                 const RichTextDrawWindow& drawWindow,
                                                 std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache)
{
    spDrawRichTextCache.reset();
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    drawRichText.CreateDrawRichTextCacheInRange(textRect, szScrollOffset, m_pRenderFactory, richTextData, drawWindow, spDrawRichTextCache);
    return spDrawRichTextCache != nullptr;
}

bool Render_Skia::IsValidDrawRichTextCache(const UiRect& textRect,
                                           const RichTextDataList& richTextData,
                                           const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                           bool bCompareTextColor)
{
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    return drawRichText.IsValidDrawRichTextCache(textRect, richTextData, spDrawRichTextCache, bCompareTextColor);
}

bool Render_Skia::UpdateDrawRichTextCache(std::shared_ptr<DrawRichTextCache>& spOldDrawRichTextCache,
                                          const std::shared_ptr<DrawRichTextCache>& spUpdateDrawRichTextCache,
                                          RichTextDataList& richTextDataNew,
                                          size_t nStartLine,
                                          const std::vector<size_t>& modifiedLines,
                                          size_t nModifiedRows,
                                          const std::vector<size_t>& deletedLines,
                                          size_t nDeletedRows,
                                          const std::vector<int32_t>& rowRectTopList)
{
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    return drawRichText.UpdateDrawRichTextCache(spOldDrawRichTextCache,
                                                spUpdateDrawRichTextCache,
                                                richTextDataNew,
                                                nStartLine,
                                                modifiedLines,
                                                nModifiedRows,
                                                deletedLines,
                                                nDeletedRows,
                                                rowRectTopList);
}

bool Render_Skia::IsDrawRichTextCacheEqual(const DrawRichTextCache& first, const DrawRichTextCache& second) const
{
    ui::DrawRichText drawRichText(const_cast<Render_Skia*>(this), GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    return drawRichText.IsDrawRichTextCacheEqual(first, second);
}

void Render_Skia::DrawRichTextCacheData(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,                                       
                                        const UiRect& rcNewTextRect,
                                        const UiSize& szNewScrollOffset,
                                        const std::vector<int32_t>& rowXOffset,
                                        uint8_t uFade,
                                        std::vector<std::vector<UiRect>>* pRichTextRects,
                                        const std::vector<UiColor>* pTextColors)
{
    ui::DrawRichText drawRichText(this, GetSkCanvas(), m_pSkPaint.get(), m_pSkPointOrg.get());
    return drawRichText.DrawRichTextCacheData(spDrawRichTextCache,
                                              rcNewTextRect,
                                              szNewScrollOffset,
                                              rowXOffset,
                                              uFade,
                                              pRichTextRects,
                                              pTextColors);
}

void Render_Skia::DrawBoxShadow(const UiRect& rc,
                                const UiSize& roundSize, 
                                const UiPoint& cpOffset, 
                                int32_t nBlurRadius, 
                                int32_t nSpreadRadius,
                                UiColor dwColor,
                                uint8_t uAlpha)
{
    ASSERT((GetWidth() > 0) && (GetHeight() > 0));
    ASSERT(dwColor.GetARGB() != 0);
    if (nBlurRadius < 0) {
        nBlurRadius = 0;
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }

    // Shadow spread area
    ui::UiRect destRc = rc;    
    destRc.left -= nSpreadRadius;
    destRc.top -= nSpreadRadius;
    destRc.right += nSpreadRadius;
    destRc.bottom += nSpreadRadius;

    SkRect srcRc;
    srcRc.setXYWH((SkScalar)destRc.left, (SkScalar)destRc.top, (SkScalar)destRc.Width(), (SkScalar)destRc.Height());

    // Original area, used for clipping
    SkRect excludeRc;
    excludeRc.setXYWH((SkScalar)rc.left, (SkScalar)rc.top, (SkScalar)rc.Width(), (SkScalar)rc.Height());

    SkPathBuilder shadowPath;
    shadowPath.addRRect(SkRRect::MakeRectXY(srcRc, (SkScalar)roundSize.cx, (SkScalar)roundSize.cy));

    SkPathBuilder excludePath;
    excludePath.addRRect(SkRRect::MakeRectXY(excludeRc, (SkScalar)roundSize.cx, (SkScalar)roundSize.cy));

    SkPaint paint = *m_pSkPaint;
    paint.setColor(dwColor.GetARGB());
    paint.setStyle(SkPaint::kFill_Style);

    SkAutoCanvasRestore autoCanvasRestore(skCanvas, true);

    // Clip the middle area
    excludePath.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);
    skCanvas->clipPath(excludePath.snapshot(), SkClipOp::kDifference);

    shadowPath.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);

    // Set shadow drawing properties
    const SkScalar sigmaX = (SkScalar)nBlurRadius;
    const SkScalar sigmaY = (SkScalar)nBlurRadius;
    paint.setAntiAlias(true);
    paint.setStyle(SkPaint::kStrokeAndFill_Style);
    paint.setColor(dwColor.GetARGB());

    paint.setImageFilter(SkImageFilters::Blur(sigmaX, sigmaY, SkTileMode::kDecal, nullptr));

    // Set shadow draw offset
    const SkScalar offsetX = (SkScalar)cpOffset.x;
    const SkScalar offsetY = (SkScalar)cpOffset.y;
    SkMatrix mat;
    mat.postTranslate(offsetX, offsetY);
    shadowPath.transform(mat);
    if (uAlpha != 0xFF) {
        // Multiply the color's own alpha by the overlay opacity (uAlpha no longer overrides the color's alpha)
        paint.setAlpha((uint8_t)(((uint32_t)dwColor.GetA() * (uint32_t)uAlpha + 127) / 255));
    }
    skCanvas->drawPath(shadowPath.snapshot(), paint);
}

/** Determine whether a rectangle in client coordinates, after conversion to device coordinates via the viewport origin, lies entirely inside the canvas
*   Note: containers such as ScrollBox scroll by translating the viewport origin, so client coordinates may exceed the canvas size;
*         therefore boundary checks must use the converted device coordinates, not client coordinates directly.
*/
static bool IsRectInsideCanvas(const UiRect& rc, const SkPoint& ptOrg, int32_t nCanvasWidth, int32_t nCanvasHeight)
{
    const int32_t nLeft = rc.left + (int32_t)ptOrg.fX;
    const int32_t nTop = rc.top + (int32_t)ptOrg.fY;
    const int32_t nRight = nLeft + rc.Width();
    const int32_t nBottom = nTop + rc.Height();
    return (nLeft >= 0) && (nTop >= 0) && (nRight <= nCanvasWidth) && (nBottom <= nCanvasHeight);
}

bool Render_Skia::ReadPixels(const UiRect& rc, void* dstPixels, size_t dstPixelsLen)
{
    ASSERT(dstPixels != nullptr);
    if (dstPixels == nullptr) {
        return false;
    }
    ASSERT(!rc.IsEmpty());
    if (rc.IsEmpty()) {
        return false;
    }
    // Interface semantics: the read region must lie entirely inside the canvas, otherwise the destination buffer cannot be guaranteed complete; return failure
    // rc uses client coordinates and must be converted to device coordinates via the viewport origin before checking
    if (!IsRectInsideCanvas(rc, *m_pSkPointOrg, GetWidth(), GetHeight())) {
        return false;
    }
    // Fix: width * height may overflow int; uniformly promote to size_t for calculation
    const size_t needBytes = (size_t)rc.Width() * (size_t)rc.Height() * sizeof(uint32_t);
    ASSERT(dstPixelsLen >= needBytes);
    if (dstPixelsLen < needBytes) {
        return false;
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return false;
    }

    SkBitmap skBitmap;
    skBitmap.setInfo(SkImageInfo::Make(rc.Width(), rc.Height(), SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType));
    skBitmap.setPixels(dstPixels);
    bool bRet = skCanvas->readPixels(skBitmap, rc.left + (int32_t)m_pSkPointOrg->fX, rc.top + (int32_t)m_pSkPointOrg->fY);
    ASSERT_UNUSED_VARIABLE(bRet);
    return bRet;
}

bool Render_Skia::WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc)
{
    ASSERT(srcPixels != nullptr);
    if (srcPixels == nullptr) {
        return false;
    }
    ASSERT(!rc.IsEmpty());
    if (rc.IsEmpty()) {
        return false;
    }
    // Interface semantics: the write region must lie entirely inside the canvas, otherwise partial writes make semantics ambiguous; return failure
    // rc uses client coordinates and must be converted to device coordinates via the viewport origin before checking
    if (!IsRectInsideCanvas(rc, *m_pSkPointOrg, GetWidth(), GetHeight())) {
        return false;
    }
    // Fix: width * height may overflow int; uniformly promote to size_t for calculation
    const size_t needBytes = (size_t)rc.Width() * (size_t)rc.Height() * sizeof(uint32_t);
    ASSERT(srcPixelsLen == needBytes);
    if (srcPixelsLen != needBytes) {
        return false;
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return false;
    }

    SkBitmap skBitmap;
    skBitmap.setInfo(SkImageInfo::Make(rc.Width(), rc.Height(), SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType));
    // Skia APIs accept only non-const pointers; this is used only to read source data and does not modify it
    skBitmap.setPixels(const_cast<void*>(srcPixels));

    bool bRet = skCanvas->writePixels(skBitmap, rc.left + (int32_t)m_pSkPointOrg->fX, rc.top + (int32_t)m_pSkPointOrg->fY);
    ASSERT_UNUSED_VARIABLE(bRet);
    return bRet;
}

bool Render_Skia::WritePixels(const void* srcPixels, size_t srcPixelsLen, const UiRect& rc, const UiRect& rcPaint)
{
    if ((rc == rcPaint) && IsRectInsideCanvas(rc, *m_pSkPointOrg, GetWidth(), GetHeight())) {
        // Full-block write entirely inside the canvas takes the fast path
        return WritePixels(srcPixels, srcPixelsLen, rc);
    }
    ASSERT(srcPixels != nullptr);
    if (srcPixels == nullptr) {
        return false;
    }
    ASSERT(!rc.IsEmpty());
    if (rc.IsEmpty()) {
        return false;
    }
    // Fix: width * height may overflow int; uniformly promote to size_t for calculation
    const size_t needBytes = (size_t)rc.Width() * (size_t)rc.Height() * sizeof(uint32_t);
    ASSERT(srcPixelsLen == needBytes);
    if (srcPixelsLen != needBytes) {
        return false;
    }

    SkCanvas* skCanvas = GetSkCanvas();
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return false;
    }

    // Interface semantics: write only the dirty region that is the intersection of rcPaint and rc, so rc may lie partly outside the canvas
    // (for example, when ScrollBox scrolls by translating the viewport origin, a control may be only partially visible);
    // portions outside the canvas are clipped to the canvas bounds, consistent with Skia writePixels clipping semantics.
    const int32_t nOrgX = (int32_t)m_pSkPointOrg->fX;
    const int32_t nOrgY = (int32_t)m_pSkPointOrg->fY;
    UiRect updateRect = rc;
    updateRect.Intersect(rcPaint);
    // Convert the dirty region from client to device coordinates via the viewport origin, then clip to the canvas bounds
    int32_t nLeft = updateRect.left + nOrgX;
    int32_t nTop = updateRect.top + nOrgY;
    int32_t nRight = nLeft + updateRect.Width();
    int32_t nBottom = nTop + updateRect.Height();
    nLeft = std::max(nLeft, 0);
    nTop = std::max(nTop, 0);
    nRight = std::min(nRight, GetWidth());
    nBottom = std::min(nBottom, GetHeight());
    if ((nRight <= nLeft) || (nBottom <= nTop)) {
        // The dirty region lies entirely outside the canvas; nothing to write
        return true;
    }
    // Convert device coordinates to local coordinates in the source data (clipping only shrinks the region, never exceeding the source data)
    const int32_t nSrcLeft = nLeft - nOrgX - (int32_t)rc.left;
    const int32_t nSrcTop = nTop - nOrgY - (int32_t)rc.top;

    SkImageInfo skImageInfo = SkImageInfo::Make(rc.Width(), rc.Height(), SkColorType::kN32_SkColorType, SkAlphaType::kPremul_SkAlphaType);
    SkBitmap skBitmap;
    skBitmap.setInfo(skImageInfo);
    // Skia APIs accept only non-const pointers; this is used only to read source data and does not modify it
    skBitmap.setPixels(const_cast<void*>(srcPixels));

    SkBitmap dstDirtyBitmap;
    SkIRect dstRect = SkIRect::MakeXYWH(nSrcLeft, nSrcTop, nRight - nLeft, nBottom - nTop);
    bool bRet = skBitmap.extractSubset(&dstDirtyBitmap, dstRect);
    ASSERT(bRet);
    if(bRet) {
        // nLeft, nTop are already device coordinates
        bRet = skCanvas->writePixels(dstDirtyBitmap, nLeft, nTop);
        ASSERT_UNUSED_VARIABLE(bRet);
    }
    return bRet;    
}

RenderClipType Render_Skia::GetClipInfo(std::vector<UiRect>& clipRects) const
{
    RenderClipType clipType = RenderClipType::kEmpty;
    clipRects.clear();

    SkCanvas* skCanvas = GetSkCanvas();
    if (skCanvas != nullptr) {
        if (skCanvas->isClipEmpty()) {
            clipType = RenderClipType::kEmpty;
        }
        else if (skCanvas->isClipRect()) {
            clipType = RenderClipType::kRect;
            // Uniformly use clip bounds in device space: region clipping and rectangle clipping share the same coordinate space
            const SkIRect skClip = skCanvas->getDeviceClipBounds();
            clipRects.push_back(UiRect(skClip.fLeft, skClip.fTop, skClip.fRight, skClip.fBottom));
        }
        else {
            clipType = RenderClipType::kRegion;
            SkRegion rgn;
            skCanvas->temporary_internal_getRgnClip(&rgn);
            SkRegion::Iterator it(rgn);
            for (; !it.done(); it.next()) {
                const SkIRect skrc = it.rect();
                clipRects.push_back(UiRect(skrc.fLeft, skrc.fTop, skrc.fRight, skrc.fBottom));
            }
        }
    }
    if (clipRects.empty()) {
        clipType = RenderClipType::kEmpty;
    }
    else {
        // Convert coordinates to client coordinates
        for (UiRect& rc : clipRects) {
            rc.Offset(-(int32_t)m_pSkPointOrg->x(), -(int32_t)m_pSkPointOrg->y());
        }
    }
    return clipType;
}

UiRect Render_Skia::GetEffectivePaintRect(const UiRect& rcPaint) const
{
    if (!rcPaint.IsEmpty()) {
        return rcPaint;
    }
    // rcPaint empty: means no drawing area restriction; fall back to the current clip region.
    // Note: use the maximum clip bounds (device-coordinate clip bounds) here,
    // otherwise controls cannot obtain a valid drawing range when only part of the window is painted.
    UiRect rcClip;
    SkCanvas* skCanvas = GetSkCanvas();
    if (skCanvas != nullptr) {
        const SkIRect skClip = skCanvas->getDeviceClipBounds();
        rcClip = { skClip.fLeft, skClip.fTop, skClip.fRight, skClip.fBottom };
        // Convert coordinates to the caller's coordinate space (opposite of the WindowOrg offset used when drawing)
        rcClip.Offset(-(int32_t)m_pSkPointOrg->x(), -(int32_t)m_pSkPointOrg->y());
    }
    return rcClip;
}

bool Render_Skia::IsClipEmpty() const
{
    SkCanvas* skCanvas = GetSkCanvas();
    if ((skCanvas != nullptr) && (skCanvas->isClipEmpty())) {
        return true;
    }
    return false;
}

int32_t Render_Skia::BeginPaintRects(const std::vector<UiRect>& rcPaintList)
{
    m_paintRects = rcPaintList;
    // Record the current drawing origin: the dirty region list uses client coordinates, while the origin may be shifted during drawing
    // (such as scroll container scroll offset or control animation offset), requiring coordinate conversion for control-level culling
    m_ptPaintRectsOrg.x = SkScalarTruncToInt(m_pSkPointOrg->fX);
    m_ptPaintRectsOrg.y = SkScalarTruncToInt(m_pSkPointOrg->fY);
    if (rcPaintList.empty()) {
        return -1;
    }
    SkCanvas* skCanvas = GetSkCanvas();
    if (skCanvas == nullptr) {
        return -1;
    }

    // Build the union region of multiple dirty rectangles (device coordinates)
    SkRegion skRegion;
    UiRect rcUnion;
    for (const UiRect& rcPaint : rcPaintList) {
        if (rcPaint.IsEmpty()) {
            continue;
        }
        rcUnion.Union(rcPaint);
        SkIRect rcRect = { rcPaint.left, rcPaint.top, rcPaint.right, rcPaint.bottom };
        SkRect rcSk = SkRect::Make(rcRect);
        rcSk.offset(*m_pSkPointOrg);
        rcSk.roundOut(&rcRect);
        skRegion.op(rcRect, SkRegion::kUnion_Op);
    }
    if (rcUnion.IsEmpty() || skRegion.isEmpty()) {
        m_paintRects.clear();
        return -1;
    }

    // If the dirty region covers the whole canvas, no clip region is needed (clipping is slightly slower than not clipping)
    const SkImageInfo skImageInfo = skCanvas->imageInfo();
    if (skRegion.isRect() && (skRegion.getBounds() == SkIRect::MakeWH(skImageInfo.width(), skImageInfo.height()))) {
        return -1;
    }

    m_saveCount = skCanvas->save();
    if (skRegion.isRect()) {
        // Single rectangle: use rectangle clipping, taking Skia's fast path
        skCanvas->clipIRect(skRegion.getBounds());
    }
    else {
        // Multiple disjoint rectangles: use region clipping.
        // Measured: under the Raster backend, region clipping and union-rectangle clipping take comparable time (no difference for image drawing),
        // but region clipping avoids redrawing content between dirty regions, so it is preferred
        skCanvas->clipRegion(skRegion, SkClipOp::kIntersect);
    }
    return m_saveCount;
}

void Render_Skia::EndPaintRects(int32_t nClipState)
{
    m_paintRects.clear();
    m_ptPaintRectsOrg = UiPoint();
    if (nClipState >= 0) {
        RestoreClip(nClipState);
    }
}

bool Render_Skia::IntersectPaintRect(const UiRect& rcItem, const UiRect& rcPaint, UiRect& rcResult) const
{
    rcResult.Clear();
    if (rcItem.IsEmpty()) {
        return false;
    }
    if (m_paintRects.empty()) {
        // No dirty region list set: consistent with the original logic, use the passed rcPaint directly (already in the current drawing coordinate system)
        return UiRect::Intersect(rcResult, rcItem, rcPaint);
    }

    // Note: the dirty region list uses client coordinates from BeginPaintRects, while the origin may be shifted during drawing
    // (such as scroll container scroll offset or control animation offset); convert dirty regions to the current drawing coordinate system first,
    // otherwise controls are wrongly culled after scrolling, leaving blank content
    const int32_t nOffsetX = m_ptPaintRectsOrg.x - SkScalarTruncToInt(m_pSkPointOrg->fX);
    const int32_t nOffsetY = m_ptPaintRectsOrg.y - SkScalarTruncToInt(m_pSkPointOrg->fY);
    if (m_paintRects.size() == 1) {
        // Only one dirty rectangle (including full-draw cases): convert to the current drawing coordinate system before testing, avoiding extra overhead
        UiRect rcPaintArea = m_paintRects[0];
        if ((nOffsetX != 0) || (nOffsetY != 0)) {
            rcPaintArea.Offset(nOffsetX, nOffsetY);
        }
        return UiRect::Intersect(rcResult, rcItem, rcPaintArea);
    }

    // Multiple dirty rectangles: draw if intersecting any one of them; return the union bounds of all intersections
    bool bIntersect = false;
    UiRect rcTemp;
    UiRect rcPaintItem;
    for (const UiRect& rcPaintArea : m_paintRects) {
        rcPaintItem = rcPaintArea;
        if ((nOffsetX != 0) || (nOffsetY != 0)) {
            rcPaintItem.Offset(nOffsetX, nOffsetY);
        }
        if (UiRect::Intersect(rcTemp, rcItem, rcPaintItem)) {
            if (!bIntersect) {
                rcResult = rcTemp;
                bIntersect = true;
            }
            else {
                rcResult.Union(rcTemp);
            }
        }
    }
    return bIntersect;
}

bool Render_Skia::IsEmpty() const
{
    // Interface semantics: returns true when the drawing area is empty (width or height is 0, or no canvas is available)
    SkCanvas* skCanvas = GetSkCanvas();
    return (skCanvas == nullptr) || (GetWidth() <= 0) || (GetHeight() <= 0);
}

void Render_Skia::SetRenderDpi(const IRenderDpiPtr& spRenderDpi)
{
    m_spRenderDpi = spRenderDpi;
}

void Render_Skia::SetRenderFactory(IRenderFactory* pRenderFactory)
{
    m_pRenderFactory = pRenderFactory;
}

IRenderFactory* Render_Skia::GetRenderFactory() const
{
    return m_pRenderFactory;
}

void Render_Skia::SetImageSamplingQuality(ImageSamplingQuality quality)
{
    m_imageSamplingQuality = quality;
}

ImageSamplingQuality Render_Skia::GetImageSamplingQuality() const
{
    return m_imageSamplingQuality;
}

SkTextEncoding Render_Skia::GetTextEncoding() const
{
    constexpr const size_t nValueLen = sizeof(std::string::value_type);
    if constexpr (nValueLen == 1) {
        return SkTextEncoding::kUTF8;
    }
    else if constexpr (nValueLen == 2) {
        return SkTextEncoding::kUTF16;
    }
    else if constexpr (nValueLen == 4) {
        return SkTextEncoding::kUTF32;
    }
    else {
#ifdef DUI_UNICODE
        return SkTextEncoding::kUTF16;
#else
        return SkTextEncoding::kUTF8;
#endif
    }
}

} // namespace ui

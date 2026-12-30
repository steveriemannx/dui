#include "dui/RenderSkia/Bitmap_Skia.h"
#include "dui/Image/ImageUtil.h"
#include <cstdint>

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkImage.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui
{

namespace
{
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
        ASSERT(false);
        return SkAlphaType::kPremul_SkAlphaType;
    }
}

/** Converts Skia's alpha type to AlphaType
*/
AlphaType FromSkAlphaType(SkAlphaType alphaType)
{
    switch (alphaType) {
    case SkAlphaType::kUnknown_SkAlphaType:     return AlphaType::kUnknown;
    case SkAlphaType::kOpaque_SkAlphaType:      return AlphaType::kOpaque;
    case SkAlphaType::kPremul_SkAlphaType:      return AlphaType::kPremul;
    case SkAlphaType::kUnpremul_SkAlphaType:    return AlphaType::kUnpremul;
    default:
        ASSERT(false);
        return AlphaType::kPremul;
    }
}
} // namespace

Bitmap_Skia::Bitmap_Skia()
{
    m_pSkBitmap = std::make_unique<SkBitmap>();
}

Bitmap_Skia::~Bitmap_Skia()
{
    //Release the SkImage cache first, then the SkBitmap (although asImage clones pixels internally,
    //an explicit reset is clearer and avoids dependence on destruction order)
    m_pSkImageCache.reset();
    m_pSkBitmap.reset();
}

sk_sp<SkImage> Bitmap_Skia::GetSkImage() const
{
    //Lazy creation + cross-frame reuse:
    //  Bitmap_Skia holds mutable m_pSkImageCache; while content is stable, later calls return the same SkImage object directly;
    //  SkImage's uniqueID is the same on every DrawImage → Skia Ganesh texture cache hit → GPU texture uploaded only once
    if (m_pSkImageCache == nullptr) {
        if (m_pSkBitmap == nullptr || !m_pSkBitmap->readyToDraw()) {
            return nullptr;
        }
        //Create SkImage from SkBitmap with asImage() — it clones the pixel buffer internally,
        //ensuring SkImage does not depend on later SkBitmap pixel modifications; we reset the cache after SkBitmap content changes
        m_pSkImageCache = m_pSkBitmap->asImage();
    }
    return m_pSkImageCache;
}

void Bitmap_Skia::InvalidateSkImageCache()
{
    m_pSkImageCache.reset();
}

bool Bitmap_Skia::Init(uint32_t nWidth, uint32_t nHeight, const void* pPixelBits,
                       float fImageSizeScale, AlphaType alphaType)
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }
    //Bitmap content is about to be fully replaced; invalidate the SkImage cache first
    InvalidateSkImageCache();

    m_fImageSizeScale = fImageSizeScale;
    if (ImageUtil::NeedResizeImage(fImageSizeScale)) {
        //Resize image
        const uint32_t nNewWidth = ImageUtil::GetScaledImageSize(nWidth, fImageSizeScale);
        const uint32_t nNewHeight = ImageUtil::GetScaledImageSize(nHeight, fImageSizeScale);
        if (pPixelBits == nullptr) {
            //No image data
            return InitImage(nNewWidth, nNewHeight, nullptr, alphaType);
        }
        else {
            //Has image data; perform image resize (no extra data copy)
            // Safely compute buffer size (avoid uint32_t multiplication overflow)
            if (nHeight > 0 && nWidth > (SIZE_MAX / 4 / (size_t)nHeight)) {
                ASSERT(!"Bitmap_Skia::Init: source image too large");
                return false;
            }
            size_t nPixelBitsLen = (size_t)nWidth * (size_t)nHeight * 4;
            if (nNewHeight > 0 && nNewWidth > (SIZE_MAX / 4 / (size_t)nNewHeight)) {
                ASSERT(!"Bitmap_Skia::Init: target image too large");
                return false;
            }
            size_t nOutPixelBitsLen = (size_t)nNewWidth * (size_t)nNewHeight * 4;

            m_pSkBitmap->reset();
            m_pSkBitmap->setInfo(SkImageInfo::Make(nNewWidth, nNewHeight, kN32_SkColorType, ToSkAlphaType(alphaType)));
            m_pSkBitmap->allocPixels();

            void* pOutPixelBits = nullptr;
            SkPixmap pixmap;
            if (m_pSkBitmap->peekPixels(&pixmap)) {
                pOutPixelBits = pixmap.writable_addr();
            }
            ASSERT(pOutPixelBits != nullptr);
            if (pOutPixelBits == nullptr) {
                m_pSkBitmap->reset();
                return false;
            }
            bool bRet = ImageUtil::ResizeImageData((const uint8_t*)pPixelBits, nPixelBitsLen, nWidth, nHeight,
                                                   (uint8_t*)pOutPixelBits, nOutPixelBitsLen, nNewWidth, nNewHeight,
                                                   alphaType);
            if (!bRet) {
                m_pSkBitmap->reset();
                return false;
            }
            else {
                //Update the image's alpha channel data
                UpdateAlphaFlag((uint8_t*)pOutPixelBits);
                return true;
            }            
        }
    }
    else {
        return InitImage(nWidth, nHeight, pPixelBits, alphaType);
    }
}

bool Bitmap_Skia::InitImage(uint32_t nWidth, uint32_t nHeight, const void* pPixelBits, AlphaType alphaType)
{
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }

    //Bitmap content is about to be fully replaced; invalidate the SkImage cache first
    InvalidateSkImageCache();

    m_pSkBitmap->reset();
    m_pSkBitmap->setInfo(SkImageInfo::Make(nWidth, nHeight, kN32_SkColorType, ToSkAlphaType(alphaType)));
    m_pSkBitmap->allocPixels();

    void* pBits = nullptr;
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        pBits = pixmap.writable_addr();
    }
    ASSERT(pBits != nullptr);
    if (pBits == nullptr) {
        m_pSkBitmap->reset();
        return false;
    }
    //Copy image data into the bitmap
    if (pPixelBits != nullptr) {
        // Safely compute copy size (avoid uint32_t multiplication overflow)
        if (nHeight > 0 && nWidth > (SIZE_MAX / 4 / (size_t)nHeight)) {
            ASSERT(!"Bitmap_Skia::InitImage: image too large");
            m_pSkBitmap->reset();
            return false;
        }
        size_t copyLen = (size_t)nWidth * (size_t)nHeight * sizeof(uint32_t);
        ::memcpy(pBits, pPixelBits, copyLen);
    }
    
    //Update the image's alpha channel data
    UpdateAlphaFlag((uint8_t*)pBits);
    return true;
}

uint32_t Bitmap_Skia::GetWidth() const
{
    return (uint32_t)m_pSkBitmap->width();
}

uint32_t Bitmap_Skia::GetHeight() const
{
    return (uint32_t)m_pSkBitmap->height();
}

UiSize Bitmap_Skia::GetSize() const
{
    return UiSize(m_pSkBitmap->width(), m_pSkBitmap->height());
}

bool Bitmap_Skia::IsValid() const
{
    return (m_pSkBitmap != nullptr) && (m_pSkBitmap->width() > 0) && (m_pSkBitmap->height() > 0) && m_pSkBitmap->readyToDraw();
}

uint32_t Bitmap_Skia::GetRowBytes() const
{
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        return (uint32_t)pixmap.rowBytes();
    }
    return 0;
}

AlphaType Bitmap_Skia::GetAlphaType() const
{
    return FromSkAlphaType(m_pSkBitmap->info().alphaType());
}

float Bitmap_Skia::GetImageSizeScale() const
{
    return m_fImageSizeScale;
}

void* Bitmap_Skia::LockPixelBits()
{
    void* pPixelBits = nullptr;
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        pPixelBits = pixmap.writable_addr();
    }
    ASSERT(pPixelBits != nullptr);
    return pPixelBits;
}

const void* Bitmap_Skia::GetPixelBits() const
{
    const void* pPixelBits = nullptr;
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        pPixelBits = pixmap.addr();
    }
    return pPixelBits;
}

void Bitmap_Skia::UnLockPixelBits()
{
    void* pPixelBits = nullptr;
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        pPixelBits = pixmap.writable_addr();
    }
    ASSERT(pPixelBits != nullptr);
    if (pPixelBits != nullptr) {
        UpdateAlphaFlag((uint8_t*)pPixelBits);
    }
    //User pixel writes are complete; SkBitmap content may have changed, so invalidate the SkImage cache
    InvalidateSkImageCache();
}

std::unique_ptr<IBitmap> Bitmap_Skia::Clone() const
{
    uint32_t nWidth = GetWidth();
    uint32_t nHeight = GetHeight();
    if ((nWidth == 0) || (nHeight == 0)) {
        return nullptr;
    }

    const void* pPixelBits = nullptr;
    SkPixmap pixmap;
    if (m_pSkBitmap->peekPixels(&pixmap)) {
        pPixelBits = pixmap.addr();
    }
    ASSERT(pPixelBits != nullptr);
       
    std::unique_ptr<IBitmap> pBitmap = std::make_unique<Bitmap_Skia>();
    if (!pBitmap->Init(nWidth, nHeight, pPixelBits, 1.0f, FromSkAlphaType(m_pSkBitmap->info().alphaType()))) {
        pBitmap.reset();
    }
    return pBitmap;
}

void Bitmap_Skia::UpdateAlphaFlag(uint8_t* pPixelBits)
{
    if (pPixelBits == nullptr) {
        return;
    }
    const int32_t nWidth = m_pSkBitmap->width();
    const int32_t nHeight = m_pSkBitmap->height();
    if ((nWidth <= 0) || (nHeight <= 0)) {
        return;
    }
    if (m_pSkBitmap->info().alphaType() == SkAlphaType::kOpaque_SkAlphaType) {
        //Marked as an opaque image: fill the Alpha channel of all pixels with 255
        //Optimization: avoid repeated i*nWidth+j multiplication by using pointer increments
        //Also avoids index multiplication overflow in the inner loop
        const size_t totalPixels = (size_t)nWidth * (size_t)nHeight;
        //Overflow protection (4 bytes per pixel; total bytes = totalPixels * 4)
        if (totalPixels > (SIZE_MAX / 4)) {
            ASSERT(!"Bitmap_Skia::UpdateAlphaFlag: too many pixels");
            return;
        }
        constexpr uint32_t kOpaquePixel = 0xFF000000u; // ARGB format: A=0xFF
        uint32_t* pPixel = reinterpret_cast<uint32_t*>(pPixelBits);
        for (size_t i = 0; i < totalPixels; ++i) {
            // Set only the alpha channel (high byte), keeping RGB unchanged
            pPixel[i] |= kOpaquePixel;
        }
    }
}

const SkBitmap& Bitmap_Skia::GetSkBitmap() const
{
    ASSERT(m_pSkBitmap.get() != nullptr);
    return *m_pSkBitmap.get();
}

} // namespace ui

#ifndef UI_RENDER_SKIA_BITMAP_H_
#define UI_RENDER_SKIA_BITMAP_H_

#include "dui/Render/IRender.h"

// Skia header (requires full type definitions; sk_sp<SkImage> cannot be only forward-declared)
#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkImage.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

// Forward declarations of Skia-related classes
class SkBitmap;

namespace ui
{
/** Bitmap implementation: Skia rendering engine
*/
class Bitmap_Skia: public IBitmap
{
public:
    Bitmap_Skia();
    virtual ~Bitmap_Skia() override;

public:
    /** Initialize from data (ARGB format)
    @param [in] nWidth Width
    @param [in] nHeight Height
    @param [in] pPixelBits Bitmap data; if nullptr, means an empty bitmap; otherwise its data length is: nHeight * nWidth * 4
    @param [in] fImageSizeScale Image scale factor, 1.0f means original size
    @param [in] alphaType Bitmap alpha type
    */
    virtual bool Init(uint32_t nWidth, uint32_t nHeight,
                      const void* pPixelBits, float fImageSizeScale = 1.0f,
                      AlphaType alphaType = AlphaType::kPremul) override;

    /** Get the image width
    */
    virtual uint32_t GetWidth() const override;

    /** Get the image height
    */
    virtual uint32_t GetHeight() const override;

    /** Get the image size
    @return Image size
    */
    virtual UiSize GetSize() const override;

    /** Determine whether the bitmap is valid (successfully initialized)
    */
    virtual bool IsValid() const override;

    /** Get the number of bytes per row of pixel data
    */
    virtual uint32_t GetRowBytes() const override;

    /** Get the bitmap alpha type
    */
    virtual AlphaType GetAlphaType() const override;

    /** Get the image scale factor used when initializing the bitmap
    */
    virtual float GetImageSizeScale() const override;

    /** Lock bitmap data (read-write); data length = GetWidth() * GetHeight() * 4
    */
    virtual void* LockPixelBits() override;

    /** Release bitmap data
    */
    virtual void UnLockPixelBits() override;

    /** Get a read-only pointer to bitmap data; data length = GetWidth() * GetHeight() * 4
    * @return Read-only bitmap data; returns nullptr if the bitmap is invalid
    * @note This function does not lock; no need to call UnLockPixelBits() after calling it
    */
    virtual const void* GetPixelBits() const override;

    /** Clone into a new bitmap
    *@return Returns the newly created bitmap interface; the caller is responsible for releasing the resource
    */
    virtual std::unique_ptr<IBitmap> Clone() const override;

public:
    /** Get the Skia bitmap
    */
    const SkBitmap& GetSkBitmap() const;

    /** Get Skia Image (lazily created and cached; subsequent calls reuse it while the content is unchanged)
    *  Created from SkBitmap via asImage(), which internally clones a pixel copy so that SkImage does not depend on later SkBitmap modifications;
    *  therefore InvalidateSkImageCache() must be called after the SkBitmap content changes, so that it is rebuilt on the next DrawImage.
    */
    sk_sp<SkImage> GetSkImage() const;

    /** Force the SkImage cache to become invalid (call after SkBitmap pixel content has been modified)
    */
    void InvalidateSkImageCache();

private:
    /** Update the image's alpha channel flag
    */
    void UpdateAlphaFlag(uint8_t* pPixelBits);

    /** Perform data initialization
    */
    bool InitImage(uint32_t nWidth, uint32_t nHeight, const void* pPixelBits, AlphaType alphaType);

    /** Lazily create the SkImage cache from SkBitmap
    * Uses a mutable member to implement lazy loading in const GetSkImage()
    */
    mutable sk_sp<SkImage> m_pSkImageCache;

private:
    /** Skia bitmap
    */
    std::unique_ptr<SkBitmap> m_pSkBitmap;

    /** Image scale factor used when initializing the bitmap
    */
    float m_fImageSizeScale = 1.0f;
};

} // namespace ui

#endif // UI_RENDER_SKIA_BITMAP_H_

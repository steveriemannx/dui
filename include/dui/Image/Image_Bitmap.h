#ifndef UI_IMAGE_IMAGE_BITMAP_H_
#define UI_IMAGE_IMAGE_BITMAP_H_

#include "dui/Image/ImageDecoder.h"
#include "dui/Render/IRender.h"

namespace ui
{
/** Image data in bitmap format
*/
class Image_Bitmap: public IImage
{
public:
    /** Creates bitmap image data (ARGB format)
    @param [in] nWidth Width
    @param [in] nHeight Height
    @param [in] pPixelBits Bitmap data; nullptr means an empty bitmap; if non-null, its data length is nWidth*4*nHeight
    @param [in] fImageSizeScale Image scale factor; 1.0f means original size
    @param [in] alphaType Alpha type of the bitmap
    */
    static std::unique_ptr<IImage> MakeImage(uint32_t nWidth, uint32_t nHeight, const void* pPixelBits,
                                             float fImageSizeScale = 1.0f,
                                             AlphaType alphaType = AlphaType::kPremul);


    /** Creates bitmap image data (ARGB format)
    @param [in] pBitmap Existing bitmap
    @param [in] fImageSizeScale Image scale factor; 1.0f means original size
    */
    static std::unique_ptr<IImage> MakeImage(const std::shared_ptr<IBitmap>& pBitmap, float fImageSizeScale);

    /** Creates from a bitmap object that supports deferred decoding
    */
    static std::unique_ptr<IImage> MakeImage(const std::shared_ptr<IBitmapImage>& pBitmap);

    /** Creates from an animated image object that supports deferred decoding (takes the first frame)
    */
    static std::unique_ptr<IImage> MakeImage(const std::shared_ptr<IAnimationImage>& pAnimationImage);

public:
    Image_Bitmap();
    virtual ~Image_Bitmap() override;

    /** Gets the image width
    */
    virtual int32_t GetWidth() const override;

    /** Gets the image height
    */
    virtual int32_t GetHeight() const override;

    /** Width and height scale factor for loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Gets the image type
    */
    virtual ImageType GetImageType() const override;

    /** Gets the image data
    * @return Returns image data only when ImageType==ImageType::kImageBitmap
    */
    virtual std::shared_ptr<IBitmapImage> GetImageBitmap() const override;

private:
    /** Whether asynchronous decoding of image data is required
    * @return Returns true if decoding is required, false otherwise
    */
    virtual bool IsAsyncDecodeEnabled() const override;

    /** Whether asynchronous image decoding is complete
    * @return The asynchronous image decoding operation has completed
    */
    virtual bool IsAsyncDecodeFinished() const override;

    /** Gets the index of the image frame currently decoded (0-based)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Sets the async decode task ID
    * @param [in] nTaskId Task ID in the worker thread
    */
    virtual void SetAsyncDecodeTaskId(size_t nTaskId) override;

    /** Gets the async decode task ID
    */
    virtual size_t GetAsyncDecodeTaskId() const override;

    /** Asynchronously decodes image data (can be called from multiple threads)
    * @param [in] nMinFrameIndex Minimum frame to decode (frame index, 0-based)
    * @param [in] IsAborted Decode abort test function; returns true to abort, otherwise normal operation
    * @param [out] bDecodeError Returns true if an image decoding error occurred
    * @return Returns true on success, false if decoding failed or was aborted externally
    */
    virtual bool AsyncDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merges the results of asynchronous image decoding
    */
    virtual bool MergeAsyncDecodeData() override;

    /** Sets the async decode state (called by the UI thread before submitting the decode task)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

private:
    //Internal implementation of the IBitmapImage interface
    class BitmapImageImpl;

    /** Associated IBitmapImage pointer
    */
    std::shared_ptr<IBitmapImage> m_pBitmapImage;

    /** Async decode task ID
    */
    size_t m_nAsyncDecodeTaskId;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_BITMAP_H_

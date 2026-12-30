#ifndef UI_IMAGE_IMAGE_DELAY_BITMAP_H_
#define UI_IMAGE_IMAGE_DELAY_BITMAP_H_

#include "dui/Image/ImageDecoder.h"
#include <atomic>
#include <functional>

namespace ui
{
/** Delayed decoding implementation for single-frame bitmap images
*   The loading stage only parses basic information such as image width and height; pixel decoding is performed on an asynchronous decoding thread,
*   so that load-stage decoders (BMP/DIB, ICO, etc.) can also use the asynchronous decoding flow and avoid full decoding on the UI thread.
*/
class Image_DelayBitmap : public IBitmapImage
{
public:
    /** Callback that performs pixel decoding (executed on the decoding thread)
    * @param [out] imageData Returns the decoded image data
    * @return Returns true if decoding succeeds; otherwise false
    */
    using DecodeFunction = std::function<bool(UiImageData& imageData)>;

public:
    Image_DelayBitmap();
    virtual ~Image_DelayBitmap() override;

    /** Initialize image information (without performing pixel decoding)
    * @param [in] nWidth Original image width (parsed from the image file header, not scaled)
    * @param [in] nHeight Original image height (parsed from the image file header, not scaled)
    * @param [in] fImageSizeScale Scale factor applied when loading the original image
    * @param [in] bAsyncDecode Whether asynchronous thread decoding is supported
    * @param [in] decodeFunction Callback that performs pixel decoding
    * @return Returns true if initialization succeeds
    */
    bool InitImage(uint32_t nWidth, uint32_t nHeight, float fImageSizeScale,
                   bool bAsyncDecode, DecodeFunction decodeFunction);

public:
    /** Get the image width (drawing width after applying the scale factor)
    */
    virtual uint32_t GetWidth() const override;

    /** Get the image height (drawing height after applying the scale factor)
    */
    virtual uint32_t GetHeight() const override;

    /** Width and height scale factor applied when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Get the bitmap
    * @param [out] bDecodeError Returns whether an image decoding error occurred
    * @return Returns the bitmap interface pointer. If it returns nullptr and bDecodeError is false, the image has not finished decoding (in the multithreaded decoding case);
    *                           if it returns nullptr and bDecodeError is true, an image decoding error occurred.
    */
    virtual std::shared_ptr<IBitmap> GetBitmap(bool* bDecodeError) override;

public:
    /** Whether delayed data decoding is supported
    */
    virtual bool IsDelayDecodeEnabled() const override;

    /** Whether delayed decoding of the image data is complete
    */
    virtual bool IsDelayDecodeFinished() const override;

    /** Get the index of the image frame whose delayed decoding has completed (0-based)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Set the asynchronous decoding state
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

    /** Decode image data lazily (can be called from multiple threads)
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merge the results of delayed image data decoding
    */
    virtual bool MergeDelayDecodeData() override;

private:
    /** Perform pixel decoding and generate bitmap data (can be called from multiple threads)
    */
    std::shared_ptr<IBitmap> DecodeToBitmap();

private:
    /** Image drawing width (original width after applying the scale factor)
    */
    uint32_t m_nWidth;

    /** Image drawing height (original height after applying the scale factor)
    */
    uint32_t m_nHeight;

    /** Scale factor applied when loading the original image
    */
    float m_fImageSizeScale;

    /** Whether asynchronous thread decoding is supported
    */
    bool m_bAsyncDecode;

    /** Callback that performs pixel decoding
    */
    DecodeFunction m_decodeFunction;

    /** Whether a decoding error occurred (written by the worker thread; read by the UI thread only when not decoding)
    */
    std::atomic<bool> m_bDecodeError;

    /** Whether asynchronous decoding is in progress (set by the UI thread before submitting a task; cleared by the worker thread when it finishes)
    */
    std::atomic<bool> m_bAsyncDecoding;

    /** Whether delayed decoding has completed (set by the worker thread after writing m_pDelayBitmap, allowing the UI thread to safely check decoding status)
    */
    std::atomic<bool> m_bDelayDecoded;

    /** Bitmap data (accessed by the UI thread)
    */
    std::shared_ptr<IBitmap> m_pBitmap;

    /** Bitmap data (delayed decoding; written by the worker thread, read by the UI thread after m_bDelayDecoded is set)
    */
    std::shared_ptr<IBitmap> m_pDelayBitmap;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_DELAY_BITMAP_H_

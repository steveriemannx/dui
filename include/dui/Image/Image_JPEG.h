#ifndef UI_IMAGE_IMAGE_JPEG_H_
#define UI_IMAGE_IMAGE_JPEG_H_

#include "dui/Image/ImageDecoder.h"
#include "dui/Render/IRender.h"

#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO

namespace ui
{
/** JPEG format image data (the load stage only parses the file header; it does not read the full file or decode pixels)
*   Reading the full file data and pixel decoding are performed in the decode thread; in synchronous mode they are deferred until the bitmap is first requested
*/
class Image_JPEG: public IBitmapImage
{
public:
    /** Load image data
     * @param [in] fileData Image file data (if non-empty, the file data is used first)
     * @param [in] imageFilePath Image file path
     * @param [in] fImageSizeScale Image scale factor; 1.0f means original size
     * @param [in] bAsyncDecode Whether asynchronous thread decoding of image data is supported
     * @param [in] rcMaxDestRectSize Target area size, used to optimize loading performance
     * @param [in] bAssertEnabled Whether assertions are allowed when image data errors occur
     * @param [in] loadLimits Image load limits (to prevent image decompression bombs)
     * @param [out] bLimitExceeded Returns true if rejected for exceeding a load limit
     */
    bool LoadImageFile(std::vector<uint8_t>& fileData,
                       const FilePath& imageFilePath,
                       float fImageSizeScale,
                       bool bAsyncDecode,
                       const UiSize& rcMaxDestRectSize,
                       bool bAssertEnabled,
                       const ImageLoadLimits& loadLimits,
                       bool* bLimitExceeded = nullptr);

public:
    Image_JPEG();
    virtual ~Image_JPEG() override;

    /** Get image width
    */
    virtual uint32_t GetWidth() const override;

    /** Get image height
    */
    virtual uint32_t GetHeight() const override;

    /** Width and height scale factor of the original image loading (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Get the bitmap
    * @param [out] bDecodeError Returns whether an image decoding error occurred
    * @return Returns the bitmap interface pointer. Returning nullptr with bDecodeError false means the image has not finished decoding yet (in multi-threaded decoding cases).
    *                          Returning nullptr with bDecodeError true means an image decoding error occurred.
    */
    virtual std::shared_ptr<IBitmap> GetBitmap(bool* bDecodeError) override;

public:
    /** Whether delayed decoding of data is supported
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsDelayDecodeEnabled() const override;

    /** Whether delayed image data decoding is complete
    * @return The delayed image data decoding operation has completed
    */
    virtual bool IsDelayDecodeFinished() const override;

    /** Get the index of the image frame decoded so far by delayed decoding (numbered from 0)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Set the asynchronous decoding state (set by the UI thread before submitting the decode task and cleared when the decode task finishes)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

    /** Delay-decode image data (can be called from multiple threads)
    * @param [in] nMinFrameIndex The minimum frame that must be decoded (frame index, numbered from 0)
    * @param [in] IsAborted Decoding abort test function; returns true to abort, otherwise normal operation
    * @param [out] bDecodeError Returns true if an image decoding error occurred
    * @return Returns true on success, false on decoding failure or external abort
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merge the results of delayed image data decoding
    */
    virtual bool MergeDelayDecodeData() override;

private:
    /** Decode image data (can be called from multiple threads)
    */
    std::shared_ptr<IBitmap> DecodeBitmap();

    /** Prepare the data needed for decoding: file data and decode handle (can be called from multiple threads)
    *   For large files the load stage only records the file path; the file data and decode handle are filled in here
    * @return Returns true if the data was prepared successfully
    */
    bool PrepareDecodeData();

    /** Parse the JPEG file header to obtain the image width and height (uses only header data, no pixel decoding)
    * @param [in] headerData Header data of the file (usually the beginning of the file)
    * @param [out] nWidth Returns the image width
    * @param [out] nHeight Returns the image height
    * @return Returns true if parsing succeeded
    */
    static bool GetImageSizeFromHeader(const std::vector<uint8_t>& headerData, uint32_t& nWidth, uint32_t& nHeight);

    /** Calculate the decoded image width, height, and scale factor
    * @param [in] nWidth Original image width
    * @param [in] nHeight Original image height
    * @param [in] fImageSizeScale Desired image scale factor
    * @param [in] rcMaxDestRectSize Target area size, used to optimize loading performance
    */
    void CalcImageSize(int32_t nWidth, int32_t nHeight, float fImageSizeScale, const UiSize& rcMaxDestRectSize);

private:
    /** Private implementation data
    */
    struct TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} //namespace ui

#endif //DUI_IMAGE_SUPPORT_JPEG_TURBO
#endif //UI_IMAGE_IMAGE_JPEG_H_

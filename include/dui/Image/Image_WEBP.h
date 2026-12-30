#ifndef UI_IMAGE_IMAGE_WEBP_H_
#define UI_IMAGE_IMAGE_WEBP_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** WEBP format image data
*   For large files, only the file header is parsed during loading; the full file data is read in the decode thread;
*   Static images support direct downsampling during decoding; animated images are decoded asynchronously frame by frame
*/
class Image_WEBP: public IAnimationImage
{
public:
    Image_WEBP();
    virtual ~Image_WEBP() override;

public:
    /** Load image data
    * @param [in] fileData Image file data (if non-empty, the file data is used first)
    * @param [in] imageFilePath Image file path
    * @param [in] bLoadAllFrames Whether to load all frames; if false, load only the first frame; if true, load all frames
    * @param [in] bAsyncDecode Whether to support decoding image data in an async thread
    * @param [in] fImageSizeScale Image scaling percentage
    * @param [in] rcMaxDestRectSize Target area size, used to optimize loading performance
    * @param [in] bAssertEnabled Whether to allow assertions when image data errors occur
    * @param [in] loadLimits Image loading limits (to prevent image decompression bombs)
    * @param [out] bLimitExceeded Returns true if rejected because loading limits were exceeded
    */
    bool LoadImageFile(std::vector<uint8_t>& fileData,
                       const FilePath& imageFilePath,
                       bool bLoadAllFrames,
                       bool bAsyncDecode,
                       float fImageSizeScale,
                       const UiSize& rcMaxDestRectSize,
                       bool bAssertEnabled,
                       const ImageLoadLimits& loadLimits,
                       bool* bLimitExceeded = nullptr);

public:
    /** Get image width
    */
    virtual uint32_t GetWidth() const override;

    /** Get image height
    */
    virtual uint32_t GetHeight() const override;

    /** Width and height scaling ratio used when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Get the number of image frames
    */
    virtual int32_t GetFrameCount() const override;

    /** Get the number of loop iterations
    * @return Returns the number of loop iterations; -1 means play indefinitely
    */
    virtual int32_t GetLoopCount() const override;

    /** Query whether the image data for a frame is ready (in multithreaded decoding, frame data is decoded in a background thread)
    * @param [in] nFrameIndex Image frame index, zero-based, range: [0, GetFrameCount())
    */
    virtual bool IsFrameDataReady(uint32_t nFrameIndex) override;

    /** Get the playback duration of an image frame, in milliseconds
    * @param [in] nFrameIndex Image frame index, zero-based, range: [0, GetFrameCount())
    */
    virtual int32_t GetFrameDelayMs(uint32_t nFrameIndex) override;

    /** Read one frame of data
    * @param [in] nFrameIndex Image frame index, zero-based, range: [0, GetFrameCount())
    * @param [in] szDestRectSize Target area size, used for scaling vector graphics
    * @param [out] pAnimationFrame Returns the bitmap data for this frame
    * @return Returns true on success, false on failure
    */
    virtual bool ReadFrameData(int32_t nFrameIndex, const UiSize& szDestRectSize, AnimationFrame* pAnimationFrame) override;

public:
    /** Whether deferred data decoding is supported
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsDelayDecodeEnabled() const override;

    /** Whether deferred image data decoding is complete
    * @return True if the deferred image data decoding operation has completed
    */
    virtual bool IsDelayDecodeFinished() const override;

    /** Get the index of the frame completed by deferred decoding (zero-based)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Set the async decoding state (set on the UI thread before submitting a decode task; cleared when the decode task ends)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

    /** Decode image data lazily (can be called from multiple threads)
    * @param [in] nMinFrameIndex The minimum frame to decode to (frame index, zero-based)
    * @param [in] IsAborted Decode-abort test function; returning true means abort, otherwise normal operation
    * @param [out] bDecodeError Returns true if an image decoding error occurred
    * @return Returns true on success, false if decoding failed or was externally aborted
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merge the results of deferred image data decoding
    */
    virtual bool MergeDelayDecodeData() override;

private:
    /** Async decoding: during loading, only the file header is read to parse basic information for static images
    *   This method only supports static images (non-animated); animated images still require reading the full file data
    * @param [in] imageFilePath Image file path
    * @param [in] fImageSizeScale Image scaling percentage
    * @param [in] rcMaxDestRectSize Target area size, used to optimize loading performance
    * @param [in] bAssertEnabled Whether to allow assertions when image data errors occur
    * @param [in] loadLimits Image loading limits (to prevent image decompression bombs)
    * @param [out] bLimitExceeded Returns true if the image exceeds loading limits (must reject directly without falling back to reading the full file)
    * @return Returns true if parsing succeeded (full file data is read later in the decode thread), false if it needs to fall back to reading the full file
    */
    bool LoadImageInfoFromFileHeader(const FilePath& imageFilePath,
                                     float fImageSizeScale,
                                     const UiSize& rcMaxDestRectSize,
                                     bool bAssertEnabled,
                                     const ImageLoadLimits& loadLimits,
                                     bool& bLimitExceeded);

    /** Prepare data required for decoding: full file data and decode handle (can be called from multiple threads)
    *   During loading, only the file path is recorded for large files; file data and decode handle are completed here
    * @return Returns true if data preparation succeeded
    */
    bool PrepareDecodeData();

    /** Decode static images (supports direct downsampling during decoding; can be called from multiple threads)
    * @return Returns decoded frame data, or nullptr on failure
    */
    AnimationFramePtr DecodeStaticImage();

private:
    /** Private implementation data
    */
    struct TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_WEBP_H_

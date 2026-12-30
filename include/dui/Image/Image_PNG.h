#ifndef UI_IMAGE_IMAGE_PNG_H_
#define UI_IMAGE_IMAGE_PNG_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** PNG/APNG image data
*/
class Image_PNG: public IAnimationImage
{
public:
    Image_PNG();
    virtual ~Image_PNG() override;

public:
    /** Loads image data
    * @param [in] fileData Image file data (if non-empty, the file data is preferred)
    * @param [in] imageFilePath Path to the image file
    * @param [in] bLoadAllFrames Whether to load all frames; if false, only the first frame is loaded, if true all frames are loaded
    * @param [in] bAsyncDecode Whether to decode image data on asynchronous threads
    * @param [in] fImageSizeScale Image scaling percentage
    * @param [in] rcMaxDestRectSize Target area size, used to optimize loading performance
    * @param [in] bAssertEnabled Whether assertions are allowed when image data errors occur
    * @param [in] loadLimits Image loading limits (to prevent image decompression bombs)
    * @param [out] bLimitExceeded Returns true if loading was rejected because a loading limit was exceeded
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
    /** Gets the image width
    */
    virtual uint32_t GetWidth() const override;

    /** Gets the image height
    */
    virtual uint32_t GetHeight() const override;

    /** Width and height scaling ratio when loading the original image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Gets the number of image frames
    */
    virtual int32_t GetFrameCount() const override;

    /** Gets the loop count
    * @return The loop count; -1 means play forever
    */
    virtual int32_t GetLoopCount() const override;

    /** Checks whether the data for a frame is ready (with multi-threaded decoding, frame data is decoded on background threads)
    * @param [in] nFrameIndex Zero-based frame index, in the range [0, GetFrameCount())
    */
    virtual bool IsFrameDataReady(uint32_t nFrameIndex) override;

    /** Gets the playback duration of an image frame in milliseconds
    * @param [in] nFrameIndex Zero-based frame index, in the range [0, GetFrameCount())
    */
    virtual int32_t GetFrameDelayMs(uint32_t nFrameIndex) override;

    /** Reads the data of one frame
    * @param [in] nFrameIndex Zero-based frame index, in the range [0, GetFrameCount())
    * @param [in] szDestRectSize Target area size, used for scaling vector images
    * @param [out] pAnimationFrame Receives the bitmap data for that frame
    * @return true on success, false on failure
    */
    virtual bool ReadFrameData(int32_t nFrameIndex, const UiSize& szDestRectSize, AnimationFrame* pAnimationFrame) override;

public:
    /** Whether deferred data decoding is supported
    * @return Returns true if decoding is required, false if decoding is not required
    */
    virtual bool IsDelayDecodeEnabled() const override;

    /** Whether deferred decoding of image data is complete
    * @return Whether the deferred image data decoding operation has completed
    */
    virtual bool IsDelayDecodeFinished() const override;

    /** Gets the zero-based index of the image frame up to which deferred decoding has completed
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Sets the asynchronous decoding state (set on the UI thread before submitting a decoding task, cleared when the task ends)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

    /** Deferred decoding of image data (may be called from multiple threads)
    * @param [in] nMinFrameIndex Minimum frame to decode through (zero-based frame index)
    * @param [in] IsAborted Decoding abort test function; returns true to abort, otherwise normal operation continues
    * @param [out] bDecodeError Returns true if an image decoding error occurred
    * @return true on success, false if decoding failed or was aborted externally
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merges the results of deferred image data decoding
    */
    virtual bool MergeDelayDecodeData() override;

private:
    /** Decodes one frame of data
    * @return The decoded frame data
    */
    AnimationFramePtr DecodeImageFrame();

private:
    /** Private implementation data
    */
    struct TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_PNG_H_

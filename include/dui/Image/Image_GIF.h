#ifndef UI_IMAGE_IMAGE_GIF_H_
#define UI_IMAGE_IMAGE_GIF_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** Image data in GIF format
*/
class Image_GIF: public IAnimationImage
{
public:
    Image_GIF();
    virtual ~Image_GIF() override;

public:
    /** Loads image data
    * @param [in] fileData Image file data (if non-empty, the file data is used with priority)
    * @param [in] imageFilePath Image file path
    * @param [in] bLoadAllFrames Whether to load all frames; if false, only the first frame is loaded; if true, all frames are loaded
    * @param [in] bAsyncDecode Whether to support decoding image data on asynchronous threads
    * @param [in] fImageSizeScale Image scale percentage
    * @param [in] rcMaxDestRectSize Destination area size, used to optimize loading performance
    * @param [in] bAssertEnabled Whether to allow assertions when image data errors are encountered
    * @param [in] loadLimits Image loading limits (to prevent decompression bombs)
    * @param [out] bLimitExceeded Returns true to indicate rejection because a loading limit was exceeded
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

    /** Scale factor for the width and height of the source image (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Gets the number of frames in the image
    */
    virtual int32_t GetFrameCount() const override;

    /** Gets the number of loop iterations
    * @return Returns the number of loop iterations; -1 means loop indefinitely
    */
    virtual int32_t GetLoopCount() const override;

    /** Checks whether the image data for a frame is ready (with multithreaded decoding, frame data is decoded on background threads)
    * @param [in] nFrameIndex Image frame index, a 0-based subscript, valid range: [0, GetFrameCount())
    */
    virtual bool IsFrameDataReady(uint32_t nFrameIndex) override;

    /** Gets the playback duration of an image frame in milliseconds
    * @param [in] nFrameIndex Image frame index, a 0-based subscript, valid range: [0, GetFrameCount())
    */
    virtual int32_t GetFrameDelayMs(uint32_t nFrameIndex) override;

    /** Reads the data of one frame
    * @param [in] nFrameIndex Image frame index, a 0-based subscript, valid range: [0, GetFrameCount())
    * @param [in] szDestRectSize Destination area size, used for scaling vector images
    * @param [out] pAnimationFrame Returns the bitmap data of the frame
    * @return Returns true on success, false on failure
    */
    virtual bool ReadFrameData(int32_t nFrameIndex, const UiSize& szDestRectSize, AnimationFrame* pAnimationFrame) override;

public:
    /** Whether deferred decoding of data is supported
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsDelayDecodeEnabled() const override;

    /** Whether deferred decoding of image data is complete
    * @return The deferred image data decoding operation has completed
    */
    virtual bool IsDelayDecodeFinished() const override;

    /** Gets the index of the image frame currently completed by deferred decoding (0-based)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Sets the asynchronous decoding state (set by the UI thread before submitting a decoding task, cleared when the decoding task ends)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

    /** Deferred decoding of image data (may be called from multiple threads)
    * @param [in] nMinFrameIndex Minimum frame that must be decoded (frame index, 0-based)
    * @param [in] IsAborted Decode termination test function; returns true to abort, otherwise normal operation continues
    * @param [out] bDecodeError Returns true if an image decoding error was encountered
    * @return Returns true on success, false on decoding failure or external abort
    */
    virtual bool DelayDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merges the results of deferred image data decoding
    */
    virtual bool MergeDelayDecodeData() override;

private:
    /** Private implementation data
    */
    struct TImpl;
    std::unique_ptr<TImpl> m_impl;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_GIF_H_

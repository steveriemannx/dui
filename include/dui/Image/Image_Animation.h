#ifndef UI_IMAGE_IMAGE_ANIMATION_H_
#define UI_IMAGE_IMAGE_ANIMATION_H_

#include "dui/Image/ImageDecoder.h"

namespace ui
{
/** Animation format image data
*/
class DUI_API Image_Animation: public IImage
{
public:
    Image_Animation(const std::shared_ptr<IAnimationImage>& pAnimationImage);
    virtual ~Image_Animation() override;

    /** Get image width
    */
    virtual int32_t GetWidth() const override;

    /** Get image height
    */
    virtual int32_t GetHeight() const override;

    /** Width and height scale factor of the original image loading (1.0f means no scaling)
    */
    virtual float GetImageSizeScale() const override;

    /** Get the image type
    */
    virtual ImageType GetImageType() const override;

    /** Get image data
    * @return Returns image data only when ImageType==ImageType::kImageAnimation
    */
    virtual std::shared_ptr<IAnimationImage> GetImageAnimation() const override;

private:
    /** Whether image data needs to be decoded asynchronously
    * @return Returns true if decoding is needed, false if not
    */
    virtual bool IsAsyncDecodeEnabled() const override;

    /** Whether asynchronous image data decoding is complete
    * @return The asynchronous image data decoding operation has completed
    */
    virtual bool IsAsyncDecodeFinished() const override;

    /** Get the index of the image frame decoded so far asynchronously (numbered from 0)
    */
    virtual uint32_t GetDecodedFrameIndex() const override;

    /** Set the asynchronous decoding task ID
    * @param [in] nTaskId Task ID in the worker thread
    */
    virtual void SetAsyncDecodeTaskId(size_t nTaskId) override;

    /** Get the asynchronous decoding task ID
    */
    virtual size_t GetAsyncDecodeTaskId() const override;

    /** Asynchronously decode image data (can be called from multiple threads)
    * @param [in] nMinFrameIndex The minimum frame that must be decoded (frame index, numbered from 0)
    * @param [in] IsAborted Decoding abort test function; returns true to abort, otherwise normal operation
    * @param [out] bDecodeError Returns true if an image decoding error occurred
    * @return Returns true on success, false on decoding failure or external abort
    */
    virtual bool AsyncDecode(uint32_t nMinFrameIndex,
                             std::function<bool(void)> IsAborted,
                             bool* bDecodeError) override;

    /** Merge the results of asynchronous image data decoding
    */
    virtual bool MergeAsyncDecodeData() override;

    /** Set the asynchronous decoding state (called by the UI thread before submitting the decode task)
    */
    virtual void SetAsyncDecoding(bool bDecoding) override;

private:
    /** Animated image
    */
    std::shared_ptr<IAnimationImage> m_pAnimationImage;

    /** Asynchronous decode task ID
    */
    size_t m_nAsyncDecodeTaskId;
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_ANIMATION_H_

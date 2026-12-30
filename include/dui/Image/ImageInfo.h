#ifndef UI_IMAGE_IMAGE_INFO_H_
#define UI_IMAGE_IMAGE_INFO_H_

#include "dui/Render/IRender.h"
#include "dui/Core/UiTypes.h"
#include "dui/Image/ImageDecoder.h"
#include "dui/Image/ImageLoadParam.h"

namespace ui 
{
    class IRender;
    class Control;
    class DpiManager;
    class WeakFlag;

/** Image information
*/
class DUI_API ImageInfo
{
public:
    ImageInfo();
    ~ImageInfo();

    ImageInfo(const ImageInfo&) = delete;
    ImageInfo& operator = (const ImageInfo&) = delete;

public:
    /** Get the DPI UI scale factor at image load time (for example, 100 means 100% scaling, no scaling)
    */
    uint32_t GetLoadDpiScale() const;

    /** Get the DPI scale factor of a DPI-aware image (for example, for a DPI scale percentage of 120 (scaled to 120%), "image.png" corresponds to "image@120.png")
    */
    uint32_t GetImageFileDpiScale() const;

    /** Get the image width (note: this width is not necessarily equal to the bitmap width; this width is used to calculate layout width)
    *   Single-frame image/SVG image: this width matches the image width
    *   
    */
    int32_t GetWidth() const;

    /** Get the image height (note: this height is not necessarily equal to the bitmap height; this height is used to calculate layout height)
    */
    int32_t GetHeight() const;

    /** Scale factors for the width and height used when loading the original image (1.0f means no scaling)
    */
    float GetImageSizeScale() const;

public:
    /** Whether this is an SVG image
    */
    bool IsSvgImage() const;

    /** Get a bitmap of the SVG image, supporting vector scaling
    * @param [in] rcDest Destination drawing area
    * @param [in] rcSource Image source area
    * @param [in] pControl Interface of the control that manages this image
    */
    std::shared_ptr<IBitmap> GetSvgBitmap(const UiRect& rcDest, UiRect& rcSource, Control* pControl);

public:
    /** Get bitmap image data (single-frame image)
     * @param [out] bDecodeError Returns whether a decode error occurred
     * @param [in] pControl Interface of the control that manages this image
     * @return Returns the bitmap interface pointer; if nullptr is returned and bDecodeError is false, the image has not finished decoding (in the case of multi-threaded decoding),
     *         or a large image is being scaled on the image decode thread (a delayed redraw is triggered when done);
     *         if nullptr is returned and bDecodeError is true, an image decoding error occurred
     */
    std::shared_ptr<IBitmap> GetBitmap(bool* bDecodeError, Control* pControl);

public:
    /** Query whether the image data of a frame is ready (with multi-threaded decoding, frame data is decoded on a background thread)
    * @param [in] nFrameIndex Image frame index, a 0-based value in the range [0, GetFrameCount())
    */
    bool IsFrameDataReady(uint32_t nFrameIndex);

    /** Get image frame data
    * @param [in] nFrameIndex Image frame index, a 0-based value in the range [0, GetFrameCount())
    * @param [in] szDestRectSize Size of the destination area, used for scaling vector images
    */
    AnimationFramePtr GetFrame(uint32_t nFrameIndex, const UiSize& szDestRectSize);

    /** Get the playback duration of an image frame in milliseconds
    * @param [in] nFrameIndex Image frame index, a 0-based value in the range [0, GetFrameCount())
    */
    int32_t GetFrameDelayMs(uint32_t nFrameIndex);

    /** Get the number of frames in the image
    */
    uint32_t GetFrameCount() const;

    /** Whether this is a multi-frame image (such as GIF)
    */
    bool IsMultiFrameImage() const;

    /** Get the loop count (TODO: unused; the playback implementation source needs to be updated)
    *@return Return value: -1 means the animation loops continuously
    *              >= 0 means the specific number of times the animation loops
    */
    int32_t GetLoopCount() const;

public:
    /** Get the load KEY of the image
    */
    std::string GetLoadKey() const;

    /** Set the KEY of the actual image, used for image lifetime management
    * @param [in] imageKey KEY of the actual image
    */
    void SetImageKey(const std::string& imageKey);

    /** Get the KEY of the actual image
    */
    std::string GetImageKey() const;

    /** Set the original image data interface
    * @param [in] loadParam Load parameters
    * @param [in] pImageData Original image data interface
    * @param [in] bImageDpiScaleEnabled Whether the image supports DPI adaptation
    * @param [in] nImageFileDpiScale DPI scale factor of the DPI-aware image
    */
    bool SetImageData(const ImageLoadParam& loadParam,
                      const std::shared_ptr<IImage>& pImageData,
                      bool bImageDpiScaleEnabled,
                      uint32_t nImageFileDpiScale);

    /** Get the image data interface of the associated original image
    */
    std::shared_ptr<IImage> GetImageData() const;

    /** Validate, correct and apply DPI adaptation to the image source area and corner radius
    * @param [in] dpi DPI scaling interface
    * @param [in/out] rcSource Image area (input value is not DPI-scaled)
    * @param [in/out] rcSourceCorners Corner radius information of the image area (input value is not DPI-scaled)
    */
    void ScaleImageSourceRect(const DpiManager& dpi, UiRect& rcSource, UiRect& rcSourceCorners);
    void ScaleImageSourceRect(const DpiManager& dpi, UiRect& rcSource);

private:
    /** Release image resources (delayed release to allow sharing)
    */
    void ReleaseImage();

    /** Whether to perform scaling on the image decode thread when the bitmap size differs from the ImageInfo size
    *   When the size difference is small or the bitmap has few pixels, handling it directly on the UI thread is faster
    */
    bool NeedAsyncResizeBitmap(const std::shared_ptr<IBitmap>& pBitmap) const;

    /** Request scaling the bitmap to the ImageInfo size on the image decode thread (returns to the UI thread to update the cache and trigger redraw when done)
    * @return Returns true if the task was submitted (asynchronous execution); returns false if asynchronous execution is not possible and the caller must handle it synchronously
    */
    bool RequestAsyncResizeBitmap(const std::shared_ptr<IBitmap>& pBitmap);

    /** Processing after asynchronous bitmap scaling completes (called on the UI thread only)
    * @param [in] nRequestId Request ID, used to filter out stale results
    * @param [in] imageKey KEY of the image resource, used to trigger redraw of related UI
    * @param [in] pBitmap Scaled bitmap (nullptr means scaling failed)
    */
    void OnAsyncResizeBitmapFinished(uint32_t nRequestId,
                                     const std::string& imageKey,
                                     const std::shared_ptr<IBitmap>& pBitmap);

    /** Get the multi-frame image interface
    */
    std::shared_ptr<IAnimationImage> GetAnimationImage(uint32_t nFrameIndex) const;

    /** Calculate the ImageInfo size (this size may differ from the image's own size)
    */
    void CalcImageInfoSize(const ImageLoadParam& loadParam,
                           const std::shared_ptr<IImage>& pImageData,
                           bool bImageDpiScaleEnabled,
                           uint32_t nImageFileDpiScale,
                           int32_t& nImageInfoWidth,
                           int32_t& nImageInfoHeight) const;

    /** Get a bitmap of the SVG image, supporting vector scaling
    * @param [in] fImageSizeScale Image scaling ratio
    * @param [in] pControl Interface of the control that manages this image
    */
    std::shared_ptr<IBitmap> GetSvgBitmap(float fImageSizeScale, Control* pControl);


private:
    /** KEY of the actual image, used for image lifetime management (images at multiple DPIs may actually refer to the same file)
    */
    UiString m_imageKey;

    /** Image load parameters
    */
    ImageLoadParam m_loadParam;

    /** Whether a user-defined scale ratio is set / user-defined scale ratios in the X/Y directions
    *   These variables are used only for multi-frame images
    */
    bool m_bHasCustomSizeScale;
    float m_fCustomSizeScaleX;
    float m_fCustomSizeScaleY;

    /** Get the DPI scale factor of a DPI-aware image (for example, for a DPI scale percentage of 120 (scaled to 120%), "image.png" corresponds to "image@120.png")
    */
    uint32_t m_nImageFileDpiScale;

    /** Whether image DPI adaptation is supported
    */
    bool m_bEnableImageDpiScale;

private:
    /** Loop count (>= 0; if 0, the animation loops indefinitely; the APNG format supports setting the loop count)
    */
    int32_t m_nLoopCount;

    /** Total number of frames in the current image
    */
    uint32_t m_nFrameCount;

    /** Width of the image
    */
    int32_t m_nImageInfoWidth;

    /**Height of the image
    */
    int32_t m_nImageInfoHeight;

    /** Original image interface (decoded drawing data is extracted from the original image; once extraction is complete it is no longer used and can be released to reduce memory usage)
    *   After use, it is placed in ImageManager::m_delayReleaseImageMap for delayed release to enable sharing of original images
    */
    std::shared_ptr<IImage> m_pImageData;

private:
    /** Image type
    */
    ImageType m_imageType;

    /** Image data (single frame, cached; SVG images are not cached)
    */
    std::shared_ptr<IBitmap> m_pBitmap;

    /** Whether waiting for asynchronous bitmap scaling to complete (m_pBitmap is valid once complete)
    */
    bool m_bResizeBitmapPending;

    /** Whether asynchronous bitmap scaling failed
    */
    bool m_bResizeBitmapError;

    /** Request ID for asynchronous bitmap scaling (used to filter out stale asynchronous results)
    */
    uint32_t m_nResizeRequestId;

    /** Object lifetime marker: used to determine whether the ImageInfo object has been destroyed when an asynchronous scaling task returns to the UI thread
    */
    std::shared_ptr<WeakFlag> m_pWeakFlag;

    /** Most recently read animation frame (one frame is cached for reuse to avoid repeated frame reads)
    */
    AnimationFramePtr m_pLastFrame;

    /** Frame index of the most recently read animation frame
    */
    uint32_t m_nLastFrameIndex;

    /** Destination area size of the most recently read animation frame
    */
    UiSize m_lastFrameDestSize;

    /** Animation frame waiting for asynchronous decoding (the frame object is cached to avoid reallocation on every paint)
    */
    AnimationFramePtr m_pPendingFrame;

    /** Destination area size of the animation frame waiting for asynchronous decoding
    */
    UiSize m_pendingFrameDestSize;

    /** Scale factors for the width and height used when loading the original image (1.0f means no scaling)
    */
    float m_fImageSizeScale;
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_INFO_H_

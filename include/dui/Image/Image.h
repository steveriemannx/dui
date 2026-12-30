#ifndef UI_IMAGE_IMAGE_H_
#define UI_IMAGE_IMAGE_H_

#include "dui/Image/ImageInfo.h"
#include "dui/Image/ImageAttribute.h"
#include "dui/Image/ImageLoadParam.h"
#include "dui/Image/StateImageMap.h"

namespace ui 
{
class Control;
class ImagePlayer;
class DpiManager;

/** Image-related wrapper; supported file formats: SVG/PNG/GIF/JPG/BMP/APNG/WEBP/ICO/Lottie-JSON/PAG
*/
class DUI_API Image : public SupportWeakCallback
{
public:
    Image();
    virtual ~Image();
    Image(const Image&) = delete;
    Image& operator=(const Image&) = delete;

public:
    /** @name Image attributes
    * @{
    */
    /** Initializes image attributes
    */
    void InitImageAttribute();

    /** Sets and initializes image attributes
    * @param [in] strImageString Image attribute string
    * @param [in] dpi DPI scaling interface
    */
    void SetImageString(const std::string& strImageString, const DpiManager& dpi);

    /** Updates image attributes
    * @param [in] strImageString Image attribute string
    * @param [in] dpi DPI scaling interface
    */
    void UpdateImageAttribute(const std::string& strImageString, const DpiManager& dpi);

    /** Gets the image attributes (including file name, image settings, etc.)
    */
    std::string GetImageString() const;

    /** Determines whether image attributes are equal
    */
    bool EqualToImageString(const std::string& imageString) const;

    /** Gets the image file name (including relative path, excluding image attributes)
    */
    std::string GetImagePath() const;

    /** Gets the margin of the image attributes
    * @param [in] dpi DPI scaling manager
    * @return Returns padding data adapted to the passed DPI scaling manager
    */
    UiMargin GetImageMargin(const DpiManager& dpi) const;

    /** Sets the margin of the image attributes (no internal DPI adaptation)
    * @param [in] newMargin Padding to set
    * @param [in] bNeedDpiScale Whether to DPI-scale newMargin
    * @param [in] dpi DPI manager associated with newMargin data
    */
    void SetImageMargin(const UiMargin& newMargin, bool bNeedDpiScale, const DpiManager& dpi);

    /** Determines whether image drawing is disabled
    */
    bool IsImagePaintEnabled() const;

    /** Sets whether background image drawing is disabled
    */
    void SetImagePaintEnabled(bool bEnable);

    /** Sets image attribute: play count (only for multi-frame images)
    */
    void SetImagePlayCount(int32_t nPlayCount);

    /** Sets image attribute: opacity (only for multi-frame images)
    */
    void SetImageFade(uint8_t nFade);

    /** Gets image attributes (read-only)
    */
    const ImageAttribute& GetImageAttribute() const;

    /** Gets image load attributes
    */
    ImageLoadParam GetImageLoadParam() const;

    /** @} */

public:
    /** @name Image data (image data loaded externally)
    * @{
    */
    /** Gets the image info interface
    */
    const std::shared_ptr<ImageInfo>& GetImageInfo() const;

    /** Sets the image info interface
    *   Note: If the image changes, animation playback parameters are reinitialized;
    *         if the new image is not multi-frame, the internally created animation player is stopped and released
    */
    void SetImageInfo(const std::shared_ptr<ImageInfo>& imageInfo);

    /** Clears image info cache data and releases resources
    */
    void ClearImageCache();

public:
    /** Whether it is a multi-frame image (such as GIF)
    */
    bool IsMultiFrameImage() const;

    /** Sets the current image frame (only for multi-frame images)
    */
    void SetCurrentFrameIndex(uint32_t nCurrentFrame);

    /** Gets the current image frame index (only for multi-frame images)
    */
    uint32_t GetCurrentFrameIndex() const;

    /** Gets the frame count of the image
    */
    uint32_t GetFrameCount() const;

    /** Gets the loop playback count (TODO: unused; playback implementation source needs modification)
    *@return Return value: -1 means the animation loops continuously
    *              >= 0 means the specific loop count of the animation
    */
    int32_t GetLoopCount() const;

    /** Gets the image data of the current image frame (multi-frame images)
    * @param [in] rcDest Drawing destination area, used for scaling vector images
    * @param [in,out] rcSource Image source area; when scaling, the corresponding size of this area is modified synchronously
    * @param [in,out] rcSourceCorners Nine-slice corner attributes of the image
    */
    AnimationFramePtr GetCurrentFrame(const UiRect& rcDest,
                                      UiRect& rcSource,
                                      UiRect& rcSourceCorners) const;

public:
    /** Gets image data (single-frame images; for formats such as SVG, vector scaling is supported)
    * @param [in] bImageStretch Whether the image is stretched when drawn
    * @param [in] rcDest Drawing destination area, used for scaling vector images
    * @param [in,out] rcSource Image source area; when scaling, the corresponding size of this area is modified synchronously
    * @param [in,out] rcSourceCorners Nine-slice corner attributes of the image
    * @param [out] bDecodeError Returning true means an image decoding error was encountered
    * @return Returning nullptr with bDecodeError false means the image has not finished decoding,
    *         or a large single-frame image is being scaled in the image decoding thread (the UI will redraw when finished)
    */
    std::shared_ptr<IBitmap> GetCurrentBitmap(bool bImageStretch,
                                              const UiRect& rcDest,
                                              UiRect& rcSource,
                                              UiRect& rcSourceCorners,
                                              bool* bDecodeError) const;

    /** @} */

public:
    /** @name Image display
    * @{
    */
    /** Sets the associated control interface
    */
    void SetControl(Control* pControl);

    /** Sets the image display area (called before drawing)
    */
    void SetDrawDestRect(const UiRect& rcImageRect);

    /** Gets the image display area
    */
    const UiRect& GetDrawDestRect() const;

    /** Redraws the image (according to its display area)
    */
    void RedrawImage();

    /** Plays the animation
    */
    void CheckStartImageAnimation();

    /** Pauses the animation
     */
    void PauseImageAnimation();

    /** Notification: new image frame data has finished decoding
    *   Used to immediately advance animation playback waiting for data after an image frame is decoded asynchronously
    */
    void OnImageFrameDataReady();

    /** Plays the animation
     * @param [in] nStartFrame Frame from which to start playing; can be the first, current or last frame. See the AnimationImagePos enum
     * @param [in] nPlayCount Specifies the play count
                   -1: play continuously
                    0: no valid play count; use the image's default value (or preset value)
                   >0: specific play count; stops playing once the count is reached
     */
    bool StartImageAnimation(AnimationImagePos nStartFrame = AnimationImagePos::kFrameFirst,
                             int32_t nPlayCount = 0);

    /** Stops the animation
     * @param [in] nStopFrame Frame on which playback stops at the end; can be the first, current or last frame. See the AnimationImagePos enum
     * @param [in] bTriggerEvent Whether to notify subscribers of the stop event; see the AttachImageAnimationStop method
     */
    void StopImageAnimation(AnimationImagePos nStopFrame = AnimationImagePos::kFrameCurrent,
                            bool bTriggerEvent = false);
    /** @} */

public:
    /** Gets the image name (can be used as a unique ID for the image)
    */
    std::string GetImageName() const;

    /** Sets whether an error occurred while loading the image (after an error, the image is not loaded further)
    */
    void SetImageError(bool bImageError);

    /** Gets whether an error occurred while loading the image (after an error, the image is not loaded further)
    */
    bool HasImageError() const;

    /** Sets whether the image decoding completion event has been notified
    */
    void SetDecodeEventFired(bool bFired);

    /** Gets whether the image decoding completion event has been notified
    */
    bool IsDecodeEventFired() const;

private:
    /** Initializes the animation player
    */
    ImagePlayer* InitImagePlayer();

    /** Gets the image data of the current image frame (single-frame images)
    * @param [in,out] rcSource Image source area; when scaling, the corresponding size of this area is modified synchronously
    * @param [in,out] rcSourceCorners Nine-slice corner attributes of the image
    * @param [out] bDecodeError Returning true means an image decoding error was encountered
    */
    std::shared_ptr<IBitmap> GetBitmapData(UiRect& rcSource, UiRect& rcSourceCorners, bool* bDecodeError) const;

    /** Adjusts the drawing source area based on the bitmap size
    * @param [in] pBitmap Bitmap interface
    * @param [in,out] rcSource Image source area; when scaling, the corresponding size of this area is modified synchronously
    * @param [in,out] rcSourceCorners Nine-slice corner attributes of the image
    */
    void AdjustImageSourceRect(const std::shared_ptr<IBitmap>& pBitmap, UiRect& rcSource, UiRect& rcSourceCorners) const;

private:
    /** Associated control interface
    */
    Control* m_pControl;

    /** Multi-frame image playback implementation interface
    */
    std::unique_ptr<ImagePlayer> m_pImagePlayer;

    /** Image information
    */
    std::shared_ptr<ImageInfo> m_imageInfo;

    /** Drawing destination area of this image
    */
    UiRect m_rcDrawDestRect;

    /** Image attributes
    */
    ImageAttribute m_imageAttribute;

    /** Currently playing image frame (only for multi-frame images)
    */
    uint32_t m_nCurrentFrame;

    /** Whether an error occurred while loading the image (after an error, the image is not loaded further)
    */
    bool m_bImageError;

    /** Whether the image decoding completion event has been notified (avoid the event not firing when reusing the original image)
    */
    bool m_bDecodeEventFired;
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_H_

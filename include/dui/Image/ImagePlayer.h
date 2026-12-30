#ifndef UI_IMAGE_IMAGE_PLAYER_H_
#define UI_IMAGE_IMAGE_PLAYER_H_

#include "dui/Core/UiTypes.h"
#include "dui/Core/Callback.h"
#include "dui/Core/ControlPtrT.h"
#include <map>

namespace ui 
{
class Image;
class Control;

/** Encapsulates image animation playback logic for controls (supports GIF/WebP/APNG/Lottie-JSON/PAG animations)
*/
class DUI_API ImagePlayer: public SupportWeakCallback
{
public:
    ImagePlayer();
    virtual ~ImagePlayer();
    ImagePlayer(const ImagePlayer&) = delete;
    ImagePlayer& operator = (const ImagePlayer&) = delete;

public:
    /** Sets the associated control interface
    */
    void SetControl(Control* pControl);

    /** Sets the associated image interface
    */
    void SetImage(Image* pImage);

    /** Sets the animation display area (call before drawing)
    */
    void SetImageAnimationRect(const UiRect& rcImageRect);

    /** Plays the animation (checks on demand whether the image animation should autoplay; normally image animations play automatically)
     */
    void CheckStartImageAnimation();

    /** Plays the animation
     * @param [in] nStartFrame Frame at which to start playing; can be the first, current, or last frame. See the AnimationImagePos enum
     * @param [in] nPlayCount Number of times to play
                   -1: Play continuously
                    0: No explicit play count; use the image's default (or preset) value
                   >0: Specific play count; stops playing after reaching it
     */
    bool StartImageAnimation(AnimationImagePos nStartFrame, int32_t nPlayCount);

    /** Stops the animation
     * @param [in] nStopFrame Frame at which playback stops; can be the first, current, or last frame. See the AnimationImagePos enum
     * @param [in] bTriggerEvent Whether to notify subscribers of the stop event; see AttachImageAnimationStop
     */
    void StopImageAnimation(AnimationImagePos nStopFrame, bool bTriggerEvent);

    /** Whether the animation is playing
    */
    bool IsAnimationPlaying() const;

    /** Sets whether playback starts automatically
    */
    void SetAutoPlay(bool bAutoPlay);

    /** Gets whether playback starts automatically
    */
    bool IsAutoPlay() const;

    /** Notification: new image frame data has finished decoding
    *   If playback was waiting for frame data, advances playback immediately to avoid waiting another timer period
    */
    void OnImageFrameDataReady();

private:
    /** Gets the current animation frame index
    */
    uint32_t GetImageFrameIndex(AnimationImagePos frame) const;

    /** Timer callback for playing the animation
    */
    void PlayingImageAnimation();

    /** Redraws the image
    */
    void RedrawImage();

    /** Whether this is a multi-frame image
    */
    bool IsMultiFrameImage() const;

    /** Gets the playback state of the animated image
    */
    void GetImageAnimationStatus(ImageAnimationStatus& animStatus);

private:
    /** Cancellation mechanism for image animation playback
    */
    WeakCallbackFlag m_animWeakFlag;

    /** Associated Control object
    */
    ControlPtr m_pControl;

    /** Image interface
    */
    Image* m_pImage;

    /** Animation display area
    */
    UiRect m_rcImageAnimationRect;

    /** Number of times played
    */
    int32_t m_nCycledCount;

    /** Maximum play count
    */
    int32_t m_nMaxPlayCount;

    /** Whether the animated image is playing
    */
    bool m_bAnimationPlaying;

    /** Whether playback starts automatically
    */
    bool m_bAutoPlay;

    /** Whether waiting for the next frame's image data to finish decoding
    */
    bool m_bWaitingFrameData;
};

} // namespace ui

#endif // UI_IMAGE_IMAGE_PLAYER_H_

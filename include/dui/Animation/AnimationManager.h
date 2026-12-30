#ifndef UI_ANIMATION_ANIMATIONMANAGER_H_
#define UI_ANIMATION_ANIMATIONMANAGER_H_

#include "dui/Animation/AnimationPlayer.h"
#include <map>
#include <memory>

namespace ui
{
class Control;

/** Animation playback manager for a control
*/
class DUI_API AnimationManager
{
public:
    explicit AnimationManager(Control* pControl);
    AnimationManager(const AnimationManager& r) = delete;
    AnimationManager& operator=(const AnimationManager& r) = delete;

public:
/** Determine whether a playback interface exists for the specified animation type
    */
    bool HasAnimationPlayer(AnimationType animationType) const;

    /** Get the playback interface for the specified animation type
* @param [in] animationType Playback type
* @return Returns the animation player for the type, or nullptr if no match is found
    */
    AnimationPlayer* GetAnimationPlayer(AnimationType animationType) const;

public:
/** Set or clear a playback animation; animation type: kAnimationAlpha
* @param [in] bFadeVisible true to set the animation, false to clear it
* @param [in] nEndAlpha Alpha value at the end (used only when bFadeVisible is true)
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeAlpha(bool bFadeVisible, uint8_t nEndAlpha);

/** Set or clear a playback animation; animation type: kAnimationWidth
* @param [in] bFadeWidth true to set the animation, false to clear it
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeWidth(bool bFadeWidth);

/** Set or clear a playback animation; animation type: kAnimationHeight
* @param [in] bFadeHeight true to set the animation, false to clear it
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeHeight(bool bFadeHeight);

/** Set or clear a playback animation; animation type: kAnimationSize
* @param [in] bFadeSize true to set the animation, false to clear it
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeSize(bool bFadeSize);

/** Set or clear a playback animation
* @param [in] bFade true to set the animation, false to clear it
* @param [in] bIsFromRight true for an animation from the right side (kAnimationInoutXFromRight), false for an animation from the left side (kAnimationInoutXFromLeft)
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeInOutX(bool bFade, bool bIsFromRight);

/** Set or clear a playback animation
* @param [in] bFade true to set the animation, false to clear it
* @param [in] bIsFromBottom true for an animation from the bottom side (kAnimationInoutYFromBottom), false for an animation from the top side (kAnimationInoutYFromTop)
* @return Returns the animation player when set, or nullptr when cleared
    */
    AnimationPlayer* SetFadeInOutY(bool bFade, bool bIsFromBottom);

public:
/** Show the control using the configured animation
    */
    void Appear();

/** Hide the control using the configured animation
    */
    void Disappear();

/** Release all animation resources
    */
    void Clear(Control* control);

public:
/** Set the playback animation timer interval (milliseconds)
* @param [in] frameIntervalMillSeconds Playback animation timer interval (milliseconds)
    */
    void SetFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds);

/** Get the playback animation timer interval (milliseconds)
    */
    int32_t GetFrameIntervalMillSeconds() const;

/** Set the total animation playback duration (milliseconds)
* @param [in] totalMillSeconds Total animation playback duration (milliseconds)
    */
    void SetTotalMillSeconds(int32_t totalMillSeconds);

/** Get the total animation playback duration (milliseconds)
    */
    int32_t GetTotalMillSeconds() const;

/** Set the easing function type
*   Sets the easing function type for both enter and exit animations
    */
    void SetEasingFunctionType(EasingFunctionType easingFunctionType);

/** Set the easing function types for the enter and exit animations separately
* @param [in] easingInType Easing function type used by the enter animation (showing the control)
* @param [in] easingOutType Easing function type used by the exit animation (hiding the control)
    */
    void SetEasingFunctionType(EasingFunctionType easingInType, EasingFunctionType easingOutType);

/** Get the easing function type
    */
    EasingFunctionType GetEasingFunctionType() const;

private:
/** Create an animation instance and initialize its default properties
    */
    AnimationPlayer* CreateAnimationPlayer(AnimationType animationType) const;

/** Update the slide start values for enter/exit animations from the actual control layout size
*   The control size may be stretch/auto, so the actual size is unavailable when configuring the animation; it must be corrected from the actual layout size before playback
    */
    void UpdateInoutStartValue();

private:
/** Interface of the control that owns the animation
    */
    Control* m_pControl;

/** Timer interval for animation playback (milliseconds)
    */
    int32_t m_frameIntervalMillSeconds;

/** Total playback duration (milliseconds)
    */
    int32_t m_totalMillSeconds;

/** Easing function type (default used when enter and exit types are not set separately)
    */
    EasingFunctionType m_easingFunctionType;

/** Easing function type used by the enter animation
    */
    EasingFunctionType m_easingFunctionTypeIn;

/** Easing function type used by the exit animation
    */
    EasingFunctionType m_easingFunctionTypeOut;

/** Current visibility value
    */
    bool m_bControlVisible;

/** Whether the current visibility value has been initialized
    */
    bool m_bControlVisibleInited;

/** Animation player for each animation type
    */
    std::map<AnimationType, std::unique_ptr<AnimationPlayer>> m_animationMap;
};

/** "Unlimited size" used by EstimateSize, requesting the control's own maximum/original size
*   No control size exceeds this value, so it can serve as the maximum probe size for EstimateSize
*/
static constexpr int32_t kAnimationEstimateMaxSize = 999999;

} // namespace ui

#endif // UI_ANIMATION_ANIMATIONMANAGER_H_

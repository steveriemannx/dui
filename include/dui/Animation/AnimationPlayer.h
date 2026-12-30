#ifndef UI_ANIMATION_ANIMATIONPLAYER_H_
#define UI_ANIMATION_ANIMATIONPLAYER_H_

#include "dui/Animation/EasingFunctions.h"
#include "dui/Animation/PhysicsAnimation.h"
#include "dui/Core/Callback.h"

namespace ui 
{

typedef std::function<void (int32_t)> AnimationPlayCallback;     // Playback callback
typedef std::function<void (void)> AnimationCompleteCallback;    // Playback-complete callback

// Easing function implementation
class EasingFunctions;

// Animation scheduler
class AnimationScheduler;

/** Base interface of the control animation player
*/
class DUI_API AnimationPlayer : public SupportWeakCallback
{
public:
    AnimationPlayer();
    virtual ~AnimationPlayer();

    AnimationPlayer(const AnimationPlayer& r) = delete;
    AnimationPlayer& operator=(const AnimationPlayer& r) = delete;

public:
    /** Set animation type
    * @param [in] animationType Animation type
    */
    void SetAnimationType(AnimationType animationType) { m_animationType = animationType; }

    /** Get animation type
    */
    AnimationType GetAnimationType() const { return m_animationType; }

    /** Set easing function type
    */
    void SetEasingFunctionType(EasingFunctionType easingFunctionType) { m_easingFunctionType = easingFunctionType ; }

    /** Get easing function type
    */
    EasingFunctionType GetEasingFunctionType() const { return m_easingFunctionType; }

    /** Set physics animation type
    *   Physics animations are controlled by the global PhysicsAnimation switch: when off, playback follows the easing function;
    *   the default type is kNone (pure easing-function animation); physics animation is enabled only when explicitly set
    * @param [in] physicsType Physics animation type (spring/inertia/none)
    */
    void SetPhysicsType(AnimationPhysicsType physicsType) { m_physicsType = physicsType; }

    /** Get physics animation type
    */
    AnimationPhysicsType GetPhysicsType() const { return m_physicsType; }

    /** Set spring parameters (effective when the physics type is kSpring)
    *   Uses PhysicsAnimation default spring parameters when not set
    * @param [in] stiffness Stiffness; larger values rebound faster
    * @param [in] damping Damping; larger values rebound less easily
    * @param [in] mass Mass; larger values give stronger inertia
    */
    void SetSpringParameters(double stiffness, double damping, double mass);

    /** Set inertia animation parameters (effective when the physics type is kInertia)
    * @param [in] initialVelocity Initial velocity (pixels/second; sign indicates direction)
    * @param [in] friction Friction coefficient (1/second); larger values stop faster; uses global default when not set
    */
    void SetInertiaParameters(double initialVelocity, double friction = -1.0);

    /** Set the value range of inertia animation (ends automatically on reaching a boundary; the default DUI_NOSET_VALUE means unlimited)
    * @param [in] minValue Lower bound
    * @param [in] maxValue Upper bound
    */
    void SetInertiaValueRange(int32_t minValue, int32_t maxValue);

    /** Whether physics animation is currently active (global switch on and a physics type set on this player)
    */
    bool IsPhysicsEnabled() const;
    
    /** Set animation start value
    * @param [in] startValue Start value of the animation
    */
    void SetStartValue(int32_t startValue) { m_startValue = startValue; }

    /** Get animation start value
    */
    int32_t GetStartValue() const { return m_startValue; }

    /** Set animation end value
    *   If the animation is playing, continue from the current value as the new start to avoid jumping back
    * @param [in] endValue End value of the animation
    */
    void SetEndValue(int32_t endValue);

    /** Get animation end value
    */
    int32_t GetEndValue() const { return m_endValue; }

    /** Set the timer interval for playing the animation (milliseconds)
    * @param [in] frameIntervalMillSeconds Timer interval for playing the animation (milliseconds)
    */
    void SetFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds) { m_frameIntervalMillSeconds = frameIntervalMillSeconds; }

    /** Get the timer interval for playing the animation (milliseconds)
    */
    int32_t GetFrameIntervalMillSeconds() const { return m_frameIntervalMillSeconds; }

    /** Set the total animation playback time (milliseconds)
    * @param [in] totalMillSeconds Total animation playback time (milliseconds)
    */
    void SetTotalMillSeconds(int32_t totalMillSeconds) { m_totalMillSeconds = totalMillSeconds; }

    /** Get the total animation playback time (milliseconds)
    */
    int32_t GetTotalMillSeconds() const { return m_totalMillSeconds; }

public:
    /** Set playback callback
    */
    void SetPlayCallback(const AnimationPlayCallback& playCallback) { m_playCallback = playCallback; }

    /** Get playback callback
    */
    AnimationPlayCallback GetPlayCallback() const { return m_playCallback; }

    /** Set playback-complete callback
    */
    void SetCompleteCallback(const AnimationCompleteCallback& completeCallback) { m_completeCallback = completeCallback; }

    /** Get playback-complete callback
    */
    AnimationCompleteCallback GetCompleteCallback() const { return m_completeCallback; }

    /** Start the animation
    */
    void Start();

    /** Continue the animation (from start value to end value)
    */
    void Continue();

    /** Start the animation in reverse
    */
    void ReverseStart();

    /** Continue the animation in reverse (from end value to start value)
    */
    void ReverseContinue();

    /** End the animation
    */
    void Stop();

    /** Stop and clean up resources
    */
    void Clear();

public:
    /** Get the current animation value
    */
    int32_t GetCurrentValue() { return m_currentValue; }

    /** Whether the animation is playing
    */
    bool IsPlaying() const { return m_bPlaying; }

private:
    /** Initialize
    */
    void Init();

    /** Start the animation timer
    * @param [in] bContinueMode true for continue mode (do not restart; continue from the existing progress), false to restart
    * @param [in] bOldReversePlay Whether the original playback mode was reverse playback; valid only when bContinueMode is true
    */
    void StartTimer(bool bContinueMode, bool bOldReversePlay);

    /** Advance the animation by one frame (called by the animation scheduler from its timer)
    * @param [in] nNowMillSeconds Unified time base for this frame (milliseconds)
    */
    void OnTick(int64_t nNowMillSeconds);

    /** Modify the end value during playback: use the current value as the new start and continue with the remaining playback time to the new end value
    * @param [in] nNewEndValue New end value
    */
    void Retarget(int32_t nNewEndValue);

    /** Swap start value and end value
    */
    void ReverseAllValue();

    /** Complete the animation and trigger the playback-complete callback
    * @param [in] bSnapToEnd true snaps the current value to the end value (spring animation), false keeps the current value (inertia animation)
    */
    void Complete(bool bSnapToEnd = true);

    /** Whether a physics integrator (spring or inertia) is currently in use
    */
    bool HasPhysicsSimulation() const { return (m_pSpringSimulation != nullptr) || (m_pInertiaSimulation != nullptr); }

    /** Start the animation using a physics model (registered with the animation scheduler and driven by the unified time base)
    */
    void StartPhysics();

    /** Advance the physics animation by one frame (called by the animation scheduler from its timer)
    * @param [in] nNowMillSeconds Unified time base for this frame (milliseconds)
    */
    void OnTickPhysics(int64_t nNowMillSeconds);

private:
    friend class AnimationScheduler;

private:
    /** Start value
    */
    int32_t m_startValue;

    /** End value
    */
    int32_t m_endValue;

    /** Timer interval for playing the animation (milliseconds)
    */
    int32_t m_frameIntervalMillSeconds;

    /** Total playback time (milliseconds)
    */
    int32_t m_totalMillSeconds;

    /** Playback callback
    */
    AnimationPlayCallback m_playCallback;

    /** Playback-complete callback
    */
    AnimationCompleteCallback m_completeCallback;

private:
    /** Current value
    */
    int32_t m_currentValue;

    /** Current playback frame index
    */
    int32_t m_frameIndex;

    /** Current playback progress (float in [0.0, 1.0], used for precise handoff between reverse/continue playback)
    */
    double m_playProgress;

    /** Actual total duration used for this playback (milliseconds)
    */
    int32_t m_playTotalMillSeconds;

    /** Time corresponding to the playback start (milliseconds, in the animation scheduler's unified time base)
    */
    int64_t m_startTimeMillSeconds;

    /** Timer stop flag
    */
    WeakCallbackFlag m_weakFlagOwner;

    /** Easing function implementation
    */
    std::unique_ptr<EasingFunctions> m_pEasingFunctions;

    /** Animation type
    */
    AnimationType m_animationType;

    /** Easing function type
    */
    EasingFunctionType m_easingFunctionType;

    /** Physics animation type
    */
    AnimationPhysicsType m_physicsType;

    /** Spring parameters: stiffness, damping, mass (all-zero means use global defaults)
    */
    double m_springStiffness;
    double m_springDamping;
    double m_springMass;

    /** Initial velocity of inertia animation (pixels/second)
    */
    double m_inertiaVelocity;

    /** Friction coefficient of inertia animation (<0 means use global default)
    */
    double m_inertiaFriction;

    /** Lower bound of inertia animation
    */
    int32_t m_inertiaMinValue;

    /** Upper bound of inertia animation
    */
    int32_t m_inertiaMaxValue;

    /** Spring integrator (valid when physics type is kSpring)
    */
    std::unique_ptr<SpringSimulation> m_pSpringSimulation;

    /** Inertia integrator (valid when physics type is kInertia)
    */
    std::unique_ptr<InertiaSimulation> m_pInertiaSimulation;

    /** Time of the previous physics animation frame (milliseconds), used to compute the integration step
    */
    int64_t m_physicsLastTimeMillSeconds;

    /** Whether the animation is playing
    */
    bool m_bPlaying;

    /** Whether playback is in reverse
    */
    bool m_bReversePlay;
};

} // namespace ui

#endif // UI_ANIMATION_ANIMATIONPLAYER_H_

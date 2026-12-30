#include "dui/Animation/AnimationPlayer.h"
#include "dui/Animation/AnimationScheduler.h"
#include "dui/Animation/EasingFunctions.h"
#include <cmath>
#include <limits>

#define AP_NO_VALUE -1

namespace ui 
{
AnimationPlayer::AnimationPlayer():
    m_playCallback(nullptr),
    m_completeCallback(nullptr),
    m_animationType(AnimationType::kAnimationNone)
{
    Init();
}

AnimationPlayer::~AnimationPlayer()
{
    AnimationScheduler::Instance().Unregister(this);
}

void AnimationPlayer::Clear()
{
    AnimationScheduler::Instance().Unregister(this);
    m_weakFlagOwner.Cancel();
    m_bPlaying = false;
    m_playCallback = nullptr;
    m_completeCallback = nullptr;
    m_pEasingFunctions.reset();
    m_pSpringSimulation.reset();
    m_pInertiaSimulation.reset();
    m_playProgress = 0.0;
}

void AnimationPlayer::Init()
{
    m_startValue = 0;
    m_endValue = 0;
    m_currentValue = 0;
    m_totalMillSeconds = -1;
    m_frameIntervalMillSeconds = -1;
    m_bReversePlay = false;
    m_bPlaying = false;
    m_frameIndex = 0;
    m_playProgress = 0.0;
    m_playTotalMillSeconds = 0;
    m_startTimeMillSeconds = 0;
    m_pEasingFunctions.reset();
    m_easingFunctionType = EasingFunctionType::EaseInOutCubic;

    //Default parameters for physics animation (0/<0 means use PhysicsAnimation's global defaults)
    m_physicsType = AnimationPhysicsType::kNone;
    m_springStiffness = 0.0;
    m_springDamping = 0.0;
    m_springMass = 0.0;
    m_inertiaVelocity = 0.0;
    m_inertiaFriction = -1.0;
    m_inertiaMinValue = std::numeric_limits<int32_t>::min();
    m_inertiaMaxValue = std::numeric_limits<int32_t>::max();
    m_pSpringSimulation.reset();
    m_pInertiaSimulation.reset();
    m_physicsLastTimeMillSeconds = 0;
}

void AnimationPlayer::SetSpringParameters(double stiffness, double damping, double mass)
{
    m_springStiffness = (stiffness > 0.0) ? stiffness : 0.0;
    m_springDamping = (damping > 0.0) ? damping : 0.0;
    m_springMass = (mass > 0.0) ? mass : 0.0;
}

void AnimationPlayer::SetInertiaParameters(double initialVelocity, double friction)
{
    m_inertiaVelocity = initialVelocity;
    m_inertiaFriction = (friction > 0.0) ? friction : -1.0;
}

void AnimationPlayer::SetInertiaValueRange(int32_t minValue, int32_t maxValue)
{
    if (minValue > maxValue) {
        std::swap(minValue, maxValue);
    }
    m_inertiaMinValue = minValue;
    m_inertiaMaxValue = maxValue;
}

bool AnimationPlayer::IsPhysicsEnabled() const
{
    return (m_physicsType != AnimationPhysicsType::kNone) && PhysicsAnimation::IsEnabled();
}

void AnimationPlayer::SetEndValue(int32_t endValue)
{
    if (m_pSpringSimulation != nullptr) {
        //Spring animation is playing: modify the target value directly; it transitions smoothly from the current state without jumping back
        m_endValue = endValue;
        m_pSpringSimulation->SetTarget(static_cast<double>(endValue));
        return;
    }
    if (!m_bPlaying || (m_pEasingFunctions == nullptr) || m_bReversePlay) {
        //Not playing forward; update the end value directly
        m_endValue = endValue;
        return;
    }
    if (endValue == m_endValue) {
        return;
    }
    Retarget(endValue);
}

void AnimationPlayer::Retarget(int32_t nNewEndValue)
{
    //Calculate the current actual playback progress
    double nProgress = 1.0;
    if (m_playTotalMillSeconds > 0) {
        const double nElapsedMs = static_cast<double>(AnimationScheduler::GetTimeMillSeconds() - m_startTimeMillSeconds);
        nProgress = nElapsedMs / static_cast<double>(m_playTotalMillSeconds);
    }
    if (nProgress < 0.0) {
        nProgress = 0.0;
    }
    if (nProgress > 1.0) {
        nProgress = 1.0;
    }

    int32_t nFrameIntervalMs = m_frameIntervalMillSeconds;
    if (nFrameIntervalMs <= 0) {
        nFrameIntervalMs = 1000 / 60;
    }
    //Use the remaining playback time to play to the new end value
    int32_t nRemainMillSeconds = static_cast<int32_t>(std::llround((1.0 - nProgress) * static_cast<double>(m_playTotalMillSeconds)));
    if (nRemainMillSeconds <= nFrameIntervalMs) {
        nRemainMillSeconds = nFrameIntervalMs;
    }
    int32_t nFrameCount = nRemainMillSeconds / nFrameIntervalMs;
    if (nFrameCount < 1) {
        nFrameCount = 1;
    }

    //Use the current playback value as the new start point to avoid value jumps
    m_startValue = m_currentValue;
    m_endValue = nNewEndValue;
    m_playTotalMillSeconds = nRemainMillSeconds;
    m_playProgress = 0.0;
    m_frameIndex = 0;
    m_startTimeMillSeconds = AnimationScheduler::GetTimeMillSeconds();
    m_pEasingFunctions = std::make_unique<EasingFunctions>(m_startValue, m_endValue, nFrameCount, m_easingFunctionType);
}

void AnimationPlayer::Start()
{
    m_weakFlagOwner.Cancel();
    if (m_bReversePlay) {
        ReverseAllValue();
        m_bReversePlay = false;
    }
    StartTimer(false, false);
}

void AnimationPlayer::Stop()
{
    AnimationScheduler::Instance().Unregister(this);
    m_weakFlagOwner.Cancel();
    if (m_bReversePlay) {
        ReverseAllValue();
        m_bReversePlay = false;
    }
    m_pEasingFunctions.reset();
    m_pSpringSimulation.reset();
    m_pInertiaSimulation.reset();
    m_frameIndex = 0;
    m_playProgress = 0.0;
    m_currentValue = m_startValue;
    m_bPlaying = false;
}

void AnimationPlayer::Continue()
{
    const bool bContinueMode = IsPlaying();
    const bool bOldReversePlay = m_bReversePlay;
    m_weakFlagOwner.Cancel();
    if (m_bReversePlay) {
        ReverseAllValue();
        m_bReversePlay = false;
    }    
    StartTimer(bContinueMode, bOldReversePlay);
}

void AnimationPlayer::ReverseStart()
{
    m_weakFlagOwner.Cancel();
    if (!m_bReversePlay) {
        ReverseAllValue();
        m_bReversePlay = true;
    }
    StartTimer(false, false);
}

void AnimationPlayer::ReverseContinue()
{
    const bool bContinueMode = IsPlaying();
    const bool bOldReversePlay = m_bReversePlay;
    m_weakFlagOwner.Cancel();
    if (!m_bReversePlay) {
        ReverseAllValue();
        m_bReversePlay = true;
    }    
    StartTimer(bContinueMode, bOldReversePlay);
}

void AnimationPlayer::StartTimer(bool bContinueMode, bool bOldReversePlay)
{
    if (IsPhysicsEnabled()) {
        //Physics animation: inertia animation has no explicit target value, so it still needs to slide by initial velocity even when start and end values are equal
        StartPhysics();
        return;
    }
    if (m_endValue == m_startValue) {
        Complete();
        return;
    }

    int32_t timerIntervalMs = m_frameIntervalMillSeconds;
    if (timerIntervalMs <= 0) {
        timerIntervalMs = 1000 / 60;//Play at 60 frames per second by default
    }

    int32_t totalMillSeconds = m_totalMillSeconds;
    if (totalMillSeconds <= 0) {
        totalMillSeconds = 180; //Play with a default total animation duration of 180 milliseconds
    }

    //Calculate the frame count
    int32_t frameCount = totalMillSeconds / timerIntervalMs;
    if (frameCount < 1) {
        frameCount = 1;
    }

    //Check whether to continue (do not restart playback, but continue from where it left off)
    if (m_pEasingFunctions == nullptr) {
        bContinueMode = false;
    }
    if (bContinueMode && (m_pEasingFunctions != nullptr)) {
        int32_t nStartValue = m_startValue;
        int32_t nEndValue = m_endValue;
        if (bOldReversePlay != m_bReversePlay) {
            std::swap(nStartValue, nEndValue);
        }
        if ((m_pEasingFunctions->GetFrameCount() != frameCount) ||
            (m_pEasingFunctions->GetStartValue() != nStartValue) ||
            (m_pEasingFunctions->GetEndValue() != nEndValue)) {
            //Important parameters have changed; restart
            bContinueMode = false;
        }
    }
    m_bPlaying = true;
    m_playTotalMillSeconds = totalMillSeconds;
    m_pEasingFunctions = std::make_unique<EasingFunctions>(m_startValue, m_endValue, frameCount, m_easingFunctionType);
    if (bContinueMode) {
        //Continue the previous playback
        double nProgress = m_playProgress;
        if (bOldReversePlay != m_bReversePlay) {
            //When reversing playback direction, negate the progress (use floating-point progress to avoid value jumps caused by integer frame rounding)
            nProgress = 1.0 - nProgress;
        }
        if (nProgress < 0.0) {
            nProgress = 0.0;
        }
        if (nProgress > 1.0) {
            nProgress = 1.0;
        }
        m_playProgress = nProgress;
        m_frameIndex = static_cast<int32_t>(std::round(nProgress * static_cast<double>(frameCount)));
        if (m_frameIndex > frameCount) {
            m_frameIndex = frameCount;
        }
        m_currentValue = m_pEasingFunctions->GetEasingValue(nProgress);
        //Derive the playback start time from the elapsed progress to keep the remaining duration consistent with real time
        m_startTimeMillSeconds = AnimationScheduler::GetTimeMillSeconds() - static_cast<int64_t>(nProgress * totalMillSeconds);
    }
    else {
        //Restart
        m_frameIndex = 0;
        m_playProgress = 0.0;
        m_currentValue = m_startValue;
        m_startTimeMillSeconds = AnimationScheduler::GetTimeMillSeconds();
    }
    //Register with the animation scheduler, driven uniformly by the single global timer (all animations in the same frame share the same time base)
    AnimationScheduler::Instance().Register(this, m_weakFlagOwner.GetWeakFlag());

    //First call: initialize the current value (avoids errors caused by delayed calls, e.g. control size/position must be initialized or anomalies occur)
    if (m_playCallback) {
        m_playCallback(m_currentValue);
    }
}

void AnimationPlayer::StartPhysics()
{
    m_bPlaying = true;
    m_frameIndex = 0;
    m_playProgress = 0.0;
    m_currentValue = m_startValue;
    m_playTotalMillSeconds = m_totalMillSeconds;
    if (m_playTotalMillSeconds <= 0) {
        //Physics animation has no fixed duration; this is only a fallback upper limit (normally it comes to rest naturally first)
        m_playTotalMillSeconds = 3000;
    }
    m_startTimeMillSeconds = AnimationScheduler::GetTimeMillSeconds();
    m_physicsLastTimeMillSeconds = m_startTimeMillSeconds;
    m_pEasingFunctions.reset();
    m_pSpringSimulation.reset();
    m_pInertiaSimulation.reset();

    if (m_physicsType == AnimationPhysicsType::kSpring) {
        m_pSpringSimulation = std::make_unique<SpringSimulation>();
        if ((m_springStiffness > 0.0) && (m_springDamping > 0.0) && (m_springMass > 0.0)) {
            m_pSpringSimulation->SetParameters(m_springStiffness, m_springDamping, m_springMass);
        }
        else {
            double stiffness = 0.0;
            double damping = 0.0;
            double mass = 0.0;
            PhysicsAnimation::GetDefaultSpringParameters(stiffness, damping, mass);
            m_pSpringSimulation->SetParameters(stiffness, damping, mass);
        }
        m_pSpringSimulation->Reset(static_cast<double>(m_startValue), static_cast<double>(m_endValue));
    }
    else if (m_physicsType == AnimationPhysicsType::kInertia) {
        double friction = m_inertiaFriction;
        double minVelocity = 0.0;
        double defaultFriction = 0.0;
        PhysicsAnimation::GetDefaultInertiaParameters(defaultFriction, minVelocity);
        if (friction <= 0.0) {
            friction = defaultFriction;
        }
        m_pInertiaSimulation = std::make_unique<InertiaSimulation>();
        m_pInertiaSimulation->SetParameters(friction, minVelocity, m_playTotalMillSeconds);
        m_pInertiaSimulation->SetValueRange(static_cast<double>(m_inertiaMinValue),
                                            static_cast<double>(m_inertiaMaxValue));
        m_pInertiaSimulation->Reset(static_cast<double>(m_startValue), m_inertiaVelocity);
    }

    if (!HasPhysicsSimulation()) {
        //No physics integrator available; treat as normal animation completion
        Complete();
        return;
    }
    //Register with the animation scheduler, driven uniformly by the single global timer
    AnimationScheduler::Instance().Register(this, m_weakFlagOwner.GetWeakFlag());

    //First call: initialize the current value
    if (m_playCallback) {
        m_playCallback(m_currentValue);
    }
}

void AnimationPlayer::OnTickPhysics(int64_t nNowMillSeconds)
{
    double deltaSeconds = static_cast<double>(nNowMillSeconds - m_physicsLastTimeMillSeconds) / 1000.0;
    m_physicsLastTimeMillSeconds = nNowMillSeconds;
    if (deltaSeconds <= 0.0) {
        return;
    }
    //Limit the per-frame step when the UI thread stalls, avoiding excessive jumps in physics integration
    if (deltaSeconds > 0.1) {
        deltaSeconds = 0.1;
    }

    double dValue = static_cast<double>(m_currentValue);
    bool bFinished = false;
    if (m_pSpringSimulation != nullptr) {
        bFinished = !m_pSpringSimulation->Advance(deltaSeconds, dValue);
    }
    else if (m_pInertiaSimulation != nullptr) {
        bFinished = !m_pInertiaSimulation->Advance(deltaSeconds, dValue);
    }
    const int32_t newCurrentValue = static_cast<int32_t>(std::llround(dValue));

    //Copy of the callback and object-alive flag: the callback may destroy AnimationPlayer (control deleted),
    //so no member variables may be accessed directly after the callback returns; use only the local alive flag to determine whether the object is still valid
    const std::weak_ptr<WeakFlag> aliveFlag = m_weakFlagOwner.GetWeakFlag();
    const int64_t nStartTimeBefore = m_startTimeMillSeconds;
    SpringSimulation* pSpringBefore = m_pSpringSimulation.get();
    InertiaSimulation* pInertiaBefore = m_pInertiaSimulation.get();
    AnimationPlayCallback playCallback = m_playCallback;
    if (playCallback && (newCurrentValue != m_currentValue)) {
        playCallback(newCurrentValue);
        if (aliveFlag.expired()) {
            //During the callback the animation was cleared or stopped, or the object was destroyed; do not access member variables again
            return;
        }
        if ((m_pSpringSimulation.get() != pSpringBefore) ||
            (m_pInertiaSimulation.get() != pInertiaBefore) ||
            (m_startTimeMillSeconds != nStartTimeBefore)) {
            //The animation was restarted during the callback; this computation result is discarded
            return;
        }
    }
    if (!HasPhysicsSimulation()) {
        AnimationScheduler::Instance().Unregister(this);
        m_weakFlagOwner.Cancel();
        return;
    }
    if (!bFinished && (m_playTotalMillSeconds > 0) &&
        ((nNowMillSeconds - m_startTimeMillSeconds) >= static_cast<int64_t>(m_playTotalMillSeconds))) {
        //Fallback duration reached: with low damping, the spring may never satisfy the rest condition for a long time, so force- terminate here
        //to avoid the animation timer spinning for a long time (inertia animation already handles this duration inside the integrator)
        bFinished = true;
    }
    m_currentValue = newCurrentValue;
    //Record approximate progress (physics animation has no fixed duration; for external queries only)
    m_playProgress = (m_playTotalMillSeconds > 0) ?
        (static_cast<double>(nNowMillSeconds - m_startTimeMillSeconds) / static_cast<double>(m_playTotalMillSeconds)) : 0.0;
    if (m_playProgress > 1.0) {
        m_playProgress = 1.0;
    }
    if (bFinished) {
        //Align to the target value when spring animation ends; inertia animation keeps the actual value at stop (e.g. scrolling to the boundary)
        Complete(m_pSpringSimulation != nullptr);
    }
}

void AnimationPlayer::OnTick(int64_t nNowMillSeconds)
{
    if (HasPhysicsSimulation()) {
        OnTickPhysics(nNowMillSeconds);
        return;
    }
    if (m_pEasingFunctions == nullptr) {
        AnimationScheduler::Instance().Unregister(this);
        return;
    }
    const int32_t nFrameCount = m_pEasingFunctions->GetFrameCount();
    //Calculate playback progress from real time: when the timer fires late or the UI thread stalls, jump directly to the progress that should be current,
    //keeping the animation's total duration accurate (the original implementation only incremented the frame number each time, so stalls would slow the whole animation)
    double nProgress = 1.0;
    if (m_playTotalMillSeconds > 0) {
        const double nElapsedMs = static_cast<double>(nNowMillSeconds - m_startTimeMillSeconds);
        nProgress = nElapsedMs / static_cast<double>(m_playTotalMillSeconds);
    }
    if (nProgress < 0.0) {
        nProgress = 0.0;
    }
    if (nProgress > 1.0) {
        nProgress = 1.0;
    }
    //Record the current progress (the callback may trigger reverse/continue playback, which needs this progress for smooth transitions)
    m_playProgress = nProgress;
    //Sync the frame number for back-calculating progress during reverse/continue playback
    m_frameIndex = static_cast<int32_t>(std::round(nProgress * static_cast<double>(nFrameCount)));
    if (m_frameIndex > nFrameCount) {
        m_frameIndex = nFrameCount;
    }
    const int32_t newCurrentValue = m_pEasingFunctions->GetEasingValue(nProgress);

    // Copy of the callback and object-alive flag: the callback may destroy AnimationPlayer (control deleted),
    // so no member variables may be accessed directly after the callback returns; use only the local alive flag to determine whether the object is still valid
    const std::weak_ptr<WeakFlag> aliveFlag = m_weakFlagOwner.GetWeakFlag();
    //Record this playback state flag: the callback may restart the animation (continue/reverse playback),
    //in which case the progress calculated for this frame is stale and cannot be used with nProgress to determine completion
    const int64_t nStartTimeBefore = m_startTimeMillSeconds;
    const EasingFunctions* pEasingBefore = m_pEasingFunctions.get();
    AnimationPlayCallback playCallback = m_playCallback;
    if (playCallback && (newCurrentValue != m_currentValue)) {
        playCallback(newCurrentValue);
        if (aliveFlag.expired()) {
            // During the callback the animation was cleared or stopped, or the object was destroyed; do not access member variables again
            return;
        }
        if ((m_pEasingFunctions.get() != pEasingBefore) || (m_startTimeMillSeconds != nStartTimeBefore)) {
            //The animation was restarted during the callback; this progress is discarded; wait for the next frame to recalculate from the new start time
            return;
        }
    }
    if (m_pEasingFunctions == nullptr) {
        AnimationScheduler::Instance().Unregister(this);
        m_weakFlagOwner.Cancel();
        return;
    }
    m_currentValue = newCurrentValue;
    if (nProgress >= 1.0) {
        //Playback complete (judged by progress to ensure the exact end value is obtained at completion)
        Complete();
    }
}

void AnimationPlayer::ReverseAllValue()
{
    std::swap(m_startValue, m_endValue);
    m_currentValue = m_startValue;
}

void AnimationPlayer::Complete(bool bSnapToEnd)
{
    // Cache the callback first to avoid a dangling call if AnimationPlayer is destroyed during the callback
    AnimationCompleteCallback completeCallback = m_completeCallback;
    if (bSnapToEnd) {
        m_currentValue = m_endValue;
    }
    m_playProgress = 1.0;
    m_bPlaying = false;
    // Release the easing function and physics integrator resources first, so a callback restart can initialize correctly
    m_pEasingFunctions.reset();
    m_pSpringSimulation.reset();
    m_pInertiaSimulation.reset();
    AnimationScheduler::Instance().Unregister(this);
    m_weakFlagOwner.Cancel();
    if (completeCallback) {
        completeCallback();
    }
}

} //namespace ui

#include "dui/Animation/AnimationManager.h"
#include "dui/Animation/AnimationScheduler.h"
#include "dui/Core/Control.h"
#include "dui/Core/ControlPtrT.h"
#include <vector>

namespace ui 
{
namespace
{
/** List of animation types to trigger when showing/hiding
*   Static constant inside the function: initialized only once, and initialization is thread-safe
*/
const std::vector<AnimationType>& GetAppearAnimationList()
{
    static const std::vector<AnimationType> s_animationList =
    {
        AnimationType::kAnimationAlpha,
        AnimationType::kAnimationWidth,
        AnimationType::kAnimationHeight,
        AnimationType::kAnimationSize,
        AnimationType::kAnimationInoutXFromLeft,
        AnimationType::kAnimationInoutXFromRight,
        AnimationType::kAnimationInoutYFromTop,
        AnimationType::kAnimationInoutYFromBottom
    };
    return s_animationList;
}
} // namespace

AnimationManager::AnimationManager(Control* pControl) :
    m_pControl(pControl),
    m_frameIntervalMillSeconds(-1),
    m_totalMillSeconds(-1),
    m_easingFunctionType(EasingFunctionType::EaseInOutCubic),
    m_easingFunctionTypeIn(EasingFunctionType::EaseOutCubic),
    m_easingFunctionTypeOut(EasingFunctionType::EaseInCubic),
    m_bControlVisible(false),
    m_bControlVisibleInited(false)
{
}

bool AnimationManager::HasAnimationPlayer(AnimationType animationType) const
{
    auto it = m_animationMap.find(animationType);
    return (it != m_animationMap.end());
}

AnimationPlayer* AnimationManager::GetAnimationPlayer(AnimationType animationType) const
{
    auto it = m_animationMap.find(animationType);
    if (it != m_animationMap.end()) {
        return it->second.get();
    }
    else {
        return nullptr;
    }
}

AnimationPlayer* AnimationManager::SetFadeAlpha(bool bFadeVisible, uint8_t nEndAlpha)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    const AnimationType animationType = AnimationType::kAnimationAlpha;
    if (bFadeVisible) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetStartValue(0);
        pAnimationPlayer->SetEndValue((int32_t)nEndAlpha);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    if (nNewValue < 0) {
                        nNewValue = 0;
                    }
                    if (nNewValue > 255) {
                        nNewValue = 255;
                    }
                    pControl->SetAlpha(TruncateToUInt8(nNewValue));
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else {
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

AnimationPlayer* AnimationManager::SetFadeWidth(bool bFadeWidth)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    int32_t cx = 0;
    if (bFadeWidth) {
        // Use an oversized dimension to probe the control's natural width when "unconstrained"
        // This constant is defined in AnimationManager.h
        UiEstSize estSize = m_pControl->EstimateSize(UiSize(kAnimationEstimateMaxSize, kAnimationEstimateMaxSize));
        cx = estSize.cx.GetInt32();
        ASSERT(cx > 0);
    }
    const AnimationType animationType = AnimationType::kAnimationWidth;
    if (bFadeWidth && (cx > 0)) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetStartValue(0);
        pAnimationPlayer->SetEndValue(cx);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    if (nNewValue < 0) {
                        nNewValue = 0;
                    }
                    // The animation scheduler performs a single arrange for this frame (multiple size animations in the same frame only arrange once)
                    pControl->SetFixedWidth(UiFixedInt(nNewValue), false, false);
                    AnimationScheduler::Instance().RequestArrange(pControl);
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else {
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

AnimationPlayer* AnimationManager::SetFadeHeight(bool bFadeHeight)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    int32_t cy = 0;
    if (bFadeHeight) {
        // Use an oversized dimension to probe the control's natural height when "unconstrained"
        UiEstSize estSize = m_pControl->EstimateSize(UiSize(kAnimationEstimateMaxSize, kAnimationEstimateMaxSize));
        cy = estSize.cy.GetInt32();
        ASSERT(cy > 0);
    }
    const AnimationType animationType = AnimationType::kAnimationHeight;
    if (bFadeHeight && (cy > 0)) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetStartValue(0);
        pAnimationPlayer->SetEndValue(cy);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    if (nNewValue < 0) {
                        nNewValue = 0;
                    }
                    // The animation scheduler performs a single arrange for this frame (multiple size animations in the same frame only arrange once)
                    pControl->SetFixedHeight(UiFixedInt(nNewValue), false, false);
                    AnimationScheduler::Instance().RequestArrange(pControl);
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else {
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

AnimationPlayer* AnimationManager::SetFadeSize(bool bFadeSize)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    int32_t cx = 0;
    int32_t cy = 0;
    if (bFadeSize) {
        // Use an oversized dimension to probe the control's natural size when "unconstrained"
        // This constant is defined in AnimationManager.h
        UiEstSize estSize = m_pControl->EstimateSize(UiSize(kAnimationEstimateMaxSize, kAnimationEstimateMaxSize));
        cx = estSize.cx.GetInt32();
        cy = estSize.cy.GetInt32();
        ASSERT(cy > 0);
        ASSERT(cx > 0);
    }
    const AnimationType animationType = AnimationType::kAnimationSize;
    if (bFadeSize && (cx > 0) && (cy > 0)) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetStartValue(0);
        pAnimationPlayer->SetEndValue(100);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl, cx, cy](int32_t nNewValue) {
            if (pControl != nullptr) {
                if (nNewValue > 0) {
                    int32_t cxNow = TruncateToInt32((int64_t)cx * nNewValue / 100);
                    int32_t cyNow = TruncateToInt32((int64_t)cy * nNewValue / 100);
                    // Width and height must be updated together; set the size first (without arranging), then let the animation scheduler perform a single arrange for this frame
                    pControl->SetFixedWidth(UiFixedInt(cxNow), false, false);
                    pControl->SetFixedHeight(UiFixedInt(cyNow), false, false);
                    AnimationScheduler::Instance().RequestArrange(pControl);
                }
            }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else {
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

AnimationPlayer* AnimationManager::SetFadeInOutX(bool bFade, bool bIsFromRight)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    int32_t cx = 0;
    if (bFade) {
        // Use an oversized dimension to probe the control's natural width when "unconstrained"
        UiEstSize estSize = m_pControl->EstimateSize(UiSize(kAnimationEstimateMaxSize, kAnimationEstimateMaxSize));
        cx = estSize.cx.GetInt32();
        if (cx <= 0) {
            cx = 100;
        }
    }
    const AnimationType animationType = bIsFromRight ? AnimationType::kAnimationInoutXFromRight : AnimationType::kAnimationInoutXFromLeft;
    if (bFade) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetEndValue(0);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    pControl->SetRenderOffsetX(nNewValue);
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);

        if (bIsFromRight) {
            pAnimationPlayer->SetStartValue(-cx);            
        }
        else {
            pAnimationPlayer->SetStartValue(cx);
        }
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else{
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

AnimationPlayer* AnimationManager::SetFadeInOutY(bool bFade, bool bIsFromBottom)
{
    AnimationPlayer* pAnimationPlayer = nullptr;
    int32_t cy = 0;
    if (bFade) {
        // Use an oversized dimension to probe the control's natural height when "unconstrained"
        UiEstSize estSize = m_pControl->EstimateSize(UiSize(kAnimationEstimateMaxSize, kAnimationEstimateMaxSize));
        cy = estSize.cy.GetInt32();
        if (cy <= 0) {
            cy = 100;
        }
    }
    const AnimationType animationType = bIsFromBottom ? AnimationType::kAnimationInoutYFromBottom : AnimationType::kAnimationInoutYFromTop;
    if (bFade) {
        pAnimationPlayer = CreateAnimationPlayer(animationType);
        pAnimationPlayer->SetEndValue(0);
        ControlPtr pControl(m_pControl);
        AnimationPlayCallback playCallback = [pControl](int32_t nNewValue) {
                if (pControl != nullptr) {
                    pControl->SetRenderOffsetY(nNewValue);
                }
            };
        pAnimationPlayer->SetPlayCallback(playCallback);

        if (bIsFromBottom) {
            pAnimationPlayer->SetStartValue(-cy);
        }
        else {
            pAnimationPlayer->SetStartValue(cy);
        }
        m_animationMap[animationType].reset(pAnimationPlayer);
    }
    else{
        m_animationMap.erase(animationType);
    }

    return pAnimationPlayer;
}

void AnimationManager::UpdateInoutStartValue()
{
    if (m_pControl == nullptr) {
        return;
    }
    // The control's actual arranged size (the control size may be stretch/auto, so the size obtained when configuring the animation is not accurate)
    const int32_t cx = m_pControl->GetRect().Width();
    const int32_t cy = m_pControl->GetRect().Height();

    // (Animation type, slide start value)
    const AnimationType inoutTypes[] =
    {
        AnimationType::kAnimationInoutXFromLeft,
        AnimationType::kAnimationInoutXFromRight,
        AnimationType::kAnimationInoutYFromTop,
        AnimationType::kAnimationInoutYFromBottom
    };
    for (AnimationType animationType : inoutTypes) {
        AnimationPlayer* pAnimationPlayer = GetAnimationPlayer(animationType);
        if ((pAnimationPlayer == nullptr) || pAnimationPlayer->IsPlaying()) {
            // Do not modify animations that are playing, to avoid interrupting current playback
            continue;
        }
        int32_t nStartValue = 0;
        switch (animationType) {
        case AnimationType::kAnimationInoutXFromLeft:
            nStartValue = cx;
            break;
        case AnimationType::kAnimationInoutXFromRight:
            nStartValue = -cx;
            break;
        case AnimationType::kAnimationInoutYFromTop:
            nStartValue = cy;
            break;
        case AnimationType::kAnimationInoutYFromBottom:
            nStartValue = -cy;
            break;
        default:
            continue;
        }
        if (nStartValue == 0) {
            // The control has not been arranged to its actual size yet; keep the estimated value from when the animation was configured
            continue;
        }
        // First restore to the forward playback state (during reverse playback the start value is stored in the end value, so swap it back here)
        pAnimationPlayer->Stop();
        pAnimationPlayer->SetStartValue(nStartValue);
    }
}

void AnimationManager::Appear()
{
    // Trigger control animations only when the visible property changes
    ASSERT(m_pControl != nullptr);
    if (m_pControl == nullptr) {
        return;
    }
    const bool bOldVisible = m_bControlVisible;
    const bool bOldVisibleInited = m_bControlVisibleInited;
    const bool bNewVisible = true;

    m_pControl->SetVisible(true);

    // Correct the slide start values of enter/exit animations based on the control's actual arranged size
    UpdateInoutStartValue();

    // Whether the visible property changed
    const bool bVisibleChanged = !bOldVisibleInited || (bOldVisible != bNewVisible);
    for (AnimationType animationType : GetAppearAnimationList()) {
        AnimationPlayer* pAnimationPlayer = GetAnimationPlayer(animationType);
        if (pAnimationPlayer == nullptr) {
            continue;
        }
        pAnimationPlayer->SetCompleteCallback(AnimationCompleteCallback());
        // Enter animations use the enter easing curve
        pAnimationPlayer->SetEasingFunctionType(m_easingFunctionTypeIn);
        if (bVisibleChanged) {
            // The visible property changed
            if (pAnimationPlayer->IsPlaying()) {
                pAnimationPlayer->Continue();
            }
            else {
                pAnimationPlayer->Start();
            }
        }
        else {
            // The visible property did not change
            if (pAnimationPlayer->IsPlaying()) {
                pAnimationPlayer->Continue();
            }
            else {
                pAnimationPlayer->Stop();
            }
        }
    }

    m_bControlVisibleInited = true;
    m_bControlVisible = true;
}

void AnimationManager::Disappear()
{
    ASSERT(m_pControl != nullptr);
    if (m_pControl == nullptr) {
        return;
    }
    // Trigger control animations only when the visible property changes
    const bool bOldVisible = m_bControlVisible;
    const bool bOldVisibleInited = m_bControlVisibleInited;
    const bool bNewVisible = false;

    bool handled = false;
    AnimationCompleteCallback completeCallback = UiBind(&Control::SetVisible, m_pControl, false);

    // Correct the slide start values of enter/exit animations based on the control's actual arranged size
    UpdateInoutStartValue();

    // Whether the visible property changed
    const bool bVisibleChanged = !bOldVisibleInited || (bOldVisible != bNewVisible);
    for (AnimationType animationType : GetAppearAnimationList()) {
        AnimationPlayer* pAnimationPlayer = GetAnimationPlayer(animationType);
        if (pAnimationPlayer == nullptr) {
            continue;
        }
        pAnimationPlayer->SetCompleteCallback(completeCallback);
        // Exit animations use the exit easing curve
        pAnimationPlayer->SetEasingFunctionType(m_easingFunctionTypeOut);
        if (bVisibleChanged) {
            // The visible property changed
            if (pAnimationPlayer->IsPlaying()) {
                pAnimationPlayer->ReverseContinue();
            }
            else {
                pAnimationPlayer->ReverseStart();
            }
        }
        else {
            // The visible property did not change
            if (pAnimationPlayer->IsPlaying()) {
                pAnimationPlayer->ReverseContinue();
            }
            else {
                pAnimationPlayer->Stop();
            }
        }
        handled = true;
    }

    if (!handled) {
        m_pControl->SetVisible(false);
    }
    m_bControlVisibleInited = true;
    m_bControlVisible = false;
}

void AnimationManager::Clear(Control* control)
{
    if (m_pControl != nullptr) {
        ASSERT_UNUSED_VARIABLE(control == m_pControl);
    }

    for (auto& iter : m_animationMap) {
        if (iter.second != nullptr) {
            iter.second->Clear();
        }
    }

    m_pControl = nullptr;
    m_animationMap.clear();
}

AnimationPlayer* AnimationManager::CreateAnimationPlayer(AnimationType animationType) const
{
    // Callers immediately adopt the returned player into m_animationMap (which owns it).
    // The private declaration returns a raw pointer to preserve the current header contract;
    // once the header is updated, return std::unique_ptr<AnimationPlayer> directly.
    std::unique_ptr<AnimationPlayer> pAnimationPlayer = std::make_unique<AnimationPlayer>();
    pAnimationPlayer->SetAnimationType(animationType);
    pAnimationPlayer->SetFrameIntervalMillSeconds(GetFrameIntervalMillSeconds());
    pAnimationPlayer->SetTotalMillSeconds(GetTotalMillSeconds());
    pAnimationPlayer->SetEasingFunctionType(GetEasingFunctionType());
    return pAnimationPlayer.release();
}

void AnimationManager::SetFrameIntervalMillSeconds(int32_t frameIntervalMillSeconds)
{
    m_frameIntervalMillSeconds = frameIntervalMillSeconds;
    for (auto& iter : m_animationMap) {
        if (iter.second != nullptr) {
            iter.second->SetFrameIntervalMillSeconds(frameIntervalMillSeconds);
        }
    }
}

int32_t AnimationManager::GetFrameIntervalMillSeconds() const
{
    return m_frameIntervalMillSeconds;
}

void AnimationManager::SetTotalMillSeconds(int32_t totalMillSeconds)
{
    m_totalMillSeconds = totalMillSeconds;
    for (auto& iter : m_animationMap) {
        if (iter.second != nullptr) {
            iter.second->SetTotalMillSeconds(totalMillSeconds);
        }
    }
}

int32_t AnimationManager::GetTotalMillSeconds() const
{
    return m_totalMillSeconds;
}

void AnimationManager::SetEasingFunctionType(EasingFunctionType easingFunctionType)
{
    SetEasingFunctionType(easingFunctionType, easingFunctionType);
}

void AnimationManager::SetEasingFunctionType(EasingFunctionType easingInType, EasingFunctionType easingOutType)
{
    m_easingFunctionType = easingInType;
    m_easingFunctionTypeIn = easingInType;
    m_easingFunctionTypeOut = easingOutType;
    for (auto& iter : m_animationMap) {
        if (iter.second != nullptr) {
            iter.second->SetEasingFunctionType(easingInType);
        }
    }
}

EasingFunctionType AnimationManager::GetEasingFunctionType() const
{
    return m_easingFunctionType;
}

}

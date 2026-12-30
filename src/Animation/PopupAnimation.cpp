#include "dui/Animation/PopupAnimation.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/WindowBase.h"

namespace ui
{

namespace
{
    //Master switch for popup animation (enabled by default; when disabled, popups revert to instant display)
    bool g_bPopupAnimationEnabled = true;

    //Fade-in duration (milliseconds)
    int32_t g_nPopupAnimationTotalMillSeconds = 120;

    //Easing function used for fade-in
    EasingFunctionType g_popupAnimationEasing = EaseOutCubic;
}//namespace

void PopupAnimation::SetEnabled(bool bEnabled)
{
    g_bPopupAnimationEnabled = bEnabled;
}

bool PopupAnimation::IsEnabled()
{
    return g_bPopupAnimationEnabled;
}

void PopupAnimation::SetTotalMillSeconds(int32_t nTotalMillSeconds)
{
    g_nPopupAnimationTotalMillSeconds = nTotalMillSeconds;
}

int32_t PopupAnimation::GetTotalMillSeconds()
{
    return g_nPopupAnimationTotalMillSeconds;
}

void PopupAnimation::SetEasingFunctionType(EasingFunctionType easingFunctionType)
{
    g_popupAnimationEasing = easingFunctionType;
}

EasingFunctionType PopupAnimation::GetEasingFunctionType()
{
    return g_popupAnimationEasing;
}

void PopupAnimation::PlayFadeIn(WindowBase* pWindow, std::unique_ptr<AnimationPlayer>& pPlayer)
{
    //Target Alpha: If the previous fade-in has not finished playing (the window was hidden/closed early), the window's current Alpha is only
    //an intermediate value of the animation, or may even be stuck at 0; in this case, use the previous animation's end value as the target value,
    //otherwise the window would become translucent or even completely invisible when shown again
    const bool bHasPreviousPlayer = (pPlayer != nullptr);
    int32_t nTargetAlpha = 0;
    if (bHasPreviousPlayer) {
        nTargetAlpha = pPlayer->GetEndValue();
        pPlayer->Stop();
        pPlayer.reset();
    }
    if (pWindow == nullptr) {
        return;
    }
    if (!bHasPreviousPlayer) {
        nTargetAlpha = pWindow->GetLayeredWindowAlpha();
    }
    if (nTargetAlpha < 0) {
        nTargetAlpha = 0;
    }
    else if (nTargetAlpha > 255) {
        nTargetAlpha = 255;
    }

    const int32_t nTotalMillSeconds = GetTotalMillSeconds();
    if (!IsEnabled() || (nTotalMillSeconds <= 0) || !pWindow->IsLayeredWindow() || (nTargetAlpha <= 0)) {
        //Do not play the animation: directly set the window's target Alpha (supports the alpha attribute in XML)
        pWindow->SetLayeredWindowAlpha(nTargetAlpha);
        return;
    }

    //First set the window Alpha to 0 to avoid a single fully opaque frame flicker when showing
    pWindow->SetLayeredWindowAlpha(0);

    std::weak_ptr<WeakFlag> weakFlag = pWindow->GetWeakFlag();
    std::unique_ptr<AnimationPlayer> pNewPlayer = std::make_unique<AnimationPlayer>();
    pNewPlayer->SetAnimationType(AnimationType::kAnimationNone);
    pNewPlayer->SetStartValue(0);
    pNewPlayer->SetEndValue(nTargetAlpha);
    pNewPlayer->SetTotalMillSeconds(nTotalMillSeconds);
    pNewPlayer->SetFrameIntervalMillSeconds(16); //Approximately 60 frames per second
    pNewPlayer->SetEasingFunctionType(GetEasingFunctionType());
    pNewPlayer->SetPlayCallback([pWindow, weakFlag](int32_t nValue) {
        if (!weakFlag.expired()) {
            pWindow->SetLayeredWindowAlpha(nValue);
        }
    });
    pNewPlayer->SetCompleteCallback([pWindow, weakFlag, nTargetAlpha]() {
        if (!weakFlag.expired()) {
            pWindow->SetLayeredWindowAlpha(nTargetAlpha);
        }
    });
    pNewPlayer->Start();
    pPlayer = std::move(pNewPlayer);
}

} // namespace ui

#include "dui/Animation/AnimationScheduler.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/Control.h"
#include "dui/Core/Window.h"
#include "dui/Core/GlobalManager.h"
#include <chrono>
#include <functional>

namespace ui 
{

namespace
{
    /** Animation refresh interval (milliseconds), about 60 fps
    */
    const uint32_t kAnimationTimerIntervalMs = 16;
}

AnimationScheduler& AnimationScheduler::Instance()
{
    static AnimationScheduler s_animationScheduler;
    return s_animationScheduler;
}

AnimationScheduler::AnimationScheduler():
    m_nVirtualTimeMillSeconds(GetRealTimeMillSeconds()),
    m_nLastRealTimeMillSeconds(m_nVirtualTimeMillSeconds)
{
}

AnimationScheduler::~AnimationScheduler()
{
    m_timerFlag.Cancel();
    m_players.clear();
    m_arrangeList.clear();
}

int64_t AnimationScheduler::GetTimeMillSeconds()
{
    return Instance().m_nVirtualTimeMillSeconds;
}

int64_t AnimationScheduler::GetRealTimeMillSeconds()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

bool AnimationScheduler::IsAnimationPaused()
{
    const std::vector<WindowPtr> windowList = GlobalManager::Instance().Windows().GetAllWindowList();
    if (windowList.empty()) {
        // Do not pause when there are no windows; otherwise animations can never advance
        return false;
    }
    for (const WindowPtr& pWindow : windowList) {
        Window* pRawWindow = pWindow.get();
        if ((pRawWindow != nullptr) && pRawWindow->IsWindowVisible() && !pRawWindow->IsWindowMinimized()) {
            // A visible, non-minimized window exists; animations advance normally
            return false;
        }
    }
    // All windows are minimized or invisible; pause animations
    return true;
}

void AnimationScheduler::Register(AnimationPlayer* pPlayer, const std::weak_ptr<WeakFlag>& weakFlag)
{
    if (pPlayer == nullptr) {
        return;
    }
    for (TPlayerItem& playerItem : m_players) {
        if (playerItem.pPlayer == pPlayer) {
            playerItem.weakFlag = weakFlag;
            return;
        }
    }
    TPlayerItem playerItem;
    playerItem.pPlayer = pPlayer;
    playerItem.weakFlag = weakFlag;
    m_players.push_back(playerItem);

    if (!m_bTimerStarted) {
        m_bTimerStarted = true;
        // Reset the real-time baseline to avoid animation jumps from the elapsed time while the timer was stopped
        m_nLastRealTimeMillSeconds = GetRealTimeMillSeconds();
        TimerCallback timerCallback = std::bind(&AnimationScheduler::OnTimer, this);
        GlobalManager::Instance().Timer().AddTimer(m_timerFlag.GetWeakFlag(), timerCallback, kAnimationTimerIntervalMs);
    }
}

void AnimationScheduler::Unregister(AnimationPlayer* pPlayer)
{
    if (pPlayer == nullptr) {
        return;
    }
    for (auto iter = m_players.begin(); iter != m_players.end(); ++iter) {
        if (iter->pPlayer == pPlayer) {
            m_players.erase(iter);
            break;
        }
    }
    if (m_players.empty() && m_bTimerStarted) {
        // No animations are playing; stop the timer to avoid idle spinning
        m_bTimerStarted = false;
        m_timerFlag.Cancel();
    }
}

void AnimationScheduler::RequestArrange(const ControlPtr& pControl)
{
    if (pControl == nullptr) {
        return;
    }
    for (const ControlPtr& arrangeControl : m_arrangeList) {
        if (arrangeControl == pControl) {
            // Already requested in this frame; deduplicate
            return;
        }
    }
    m_arrangeList.push_back(pControl);
    if (!m_bInTick) {
        // Not in an animation refresh; arrange immediately
        FlushArrange();
    }
}

void AnimationScheduler::OnTimer()
{
    const int64_t nRealNowMillSeconds = GetRealTimeMillSeconds();
    const int64_t nElapsedMillSeconds = nRealNowMillSeconds - m_nLastRealTimeMillSeconds;
    m_nLastRealTimeMillSeconds = nRealNowMillSeconds;

    if (IsAnimationPaused()) {
        // All windows are minimized or invisible: do not advance the time base, effectively pausing all animations
        return;
    }
    if (nElapsedMillSeconds > 0) {
        m_nVirtualTimeMillSeconds += nElapsedMillSeconds;
    }

    m_bInTick = true;
    Tick(m_nVirtualTimeMillSeconds);
    m_bInTick = false;

    // After the animation refresh, run all control arrangements collected in this frame (each control at most once per frame)
    FlushArrange();
}

void AnimationScheduler::Tick(int64_t nNowMillSeconds)
{
    if (m_players.empty()) {
        return;
    }
    // First remove invalid animations (animation player destroyed)
    for (auto iter = m_players.begin(); iter != m_players.end(); ) {
        if (iter->weakFlag.expired() || (iter->pPlayer == nullptr)) {
            iter = m_players.erase(iter);
        }
        else {
            ++iter;
        }
    }
    if (m_players.empty()) {
        if (m_bTimerStarted) {
            // All animations have ended (e.g. player destroyed without unregistering); stop the timer to avoid idle spinning
            m_bTimerStarted = false;
            m_timerFlag.Cancel();
        }
        return;
    }

    // Copy the list before iterating: animation callbacks may register/unregister other animations or even destroy controls
    const std::vector<TPlayerItem> tickList = m_players;
    for (const TPlayerItem& playerItem : tickList) {
        if ((playerItem.pPlayer != nullptr) && !playerItem.weakFlag.expired()) {
            playerItem.pPlayer->OnTick(nNowMillSeconds);
        }
    }
}

void AnimationScheduler::FlushArrange()
{
    if (m_arrangeList.empty()) {
        return;
    }
    const std::vector<ControlPtr> arrangeList = m_arrangeList;
    m_arrangeList.clear();
    for (const ControlPtr& pControl : arrangeList) {
        Control* pRawControl = pControl.get();
        if (pRawControl != nullptr) {
            pRawControl->ArrangeAncestor();
        }
    }
}

} // namespace ui

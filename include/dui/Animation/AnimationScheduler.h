#ifndef UI_ANIMATION_ANIMATION_SCHEDULER_H_
#define UI_ANIMATION_ANIMATION_SCHEDULER_H_

#include "dui/Core/Callback.h"
#include "dui/Core/ControlPtrT.h"
#include <vector>
#include <memory>

namespace ui 
{

class AnimationPlayer;

/** Animation scheduler (globally unique)
*
*  All AnimationPlayer instances in the playing state register with this scheduler and are driven by the same timer:
*  1. All animations in the same frame use the same time base, ensuring strict synchronization of property animations;
*  2. The number of timer messages drops from "animation count × frame rate" to "frame rate", avoiding message queue congestion;
*  3. Multiple control re-layout requests within the same frame are merged into one per frame;
*  4. The timer stops automatically when no animation is playing, consuming no CPU;
*  5. When all windows are minimized or invisible, advancing the time base is paused to save CPU.
*/
class DUI_API AnimationScheduler final
{
public:
    /** Gets the globally unique animation scheduler
    */
    static AnimationScheduler& Instance();

    AnimationScheduler(const AnimationScheduler&) = delete;
    AnimationScheduler& operator=(const AnimationScheduler&) = delete;

public:
    /** Registers an animation that is currently playing
    * @param [in] pPlayer Animation player
    * @param [in] weakFlag Liveness flag of the animation player; automatically unregisters when expired() is true
    */
    void Register(AnimationPlayer* pPlayer, const std::weak_ptr<WeakFlag>& weakFlag);

    /** Unregisters an animation
    * @param [in] pPlayer Animation player
    */
    void Unregister(AnimationPlayer* pPlayer);

    /** Requests a unified control re-layout at the end of the current animation refresh (the same control is laid out at most once per frame)
    *   If not currently in an animation refresh, re-layout is performed immediately.
    * @param [in] pControl Control to re-layout (weak reference; automatically ignored after the control is destroyed)
    */
    void RequestArrange(const ControlPtr& pControl);

    /** Gets the current time (milliseconds), used as the unified time base for all animation playback progress
    *   This time advances only while an animation is playing and a window is visible; it does not advance while windows are minimized/invisible (equivalent to pausing animations)
    */
    static int64_t GetTimeMillSeconds();

private:
    AnimationScheduler();
    ~AnimationScheduler();

    /** Gets the current real time (milliseconds), unaffected by pausing
    */
    static int64_t GetRealTimeMillSeconds();

    /** Whether animation advancement should be paused (returns true when all windows are minimized or invisible)
    */
    static bool IsAnimationPaused();

    /** Timer callback function that drives all currently playing animations
    */
    void OnTimer();

    /** Performs one animation refresh
    * @param [in] nNowMillSeconds Unified time base for this frame
    */
    void Tick(int64_t nNowMillSeconds);

    /** Executes the control re-layouts accumulated during this frame
    */
    void FlushArrange();

private:
    /** Registered animation information
    */
    struct TPlayerItem
    {
        /** Animation player
        */
        AnimationPlayer* pPlayer = nullptr;

        /** Liveness flag of the animation player
        */
        std::weak_ptr<WeakFlag> weakFlag;
    };

    /** List of animations in the playing state
    */
    std::vector<TPlayerItem> m_players;

    /** List of controls that need to be re-laid out in this frame
    */
    std::vector<ControlPtr> m_arrangeList;

    /** Cancellation flag for the animation refresh timer
    */
    WeakCallbackFlag m_timerFlag;

    /** Unified time base for animations (milliseconds): advances only while playing and a window is visible
    */
    int64_t m_nVirtualTimeMillSeconds;

    /** Real time at the previous refresh (milliseconds), used to compute the time base increment
    */
    int64_t m_nLastRealTimeMillSeconds;

    /** Whether the timer has been started
    */
    bool m_bTimerStarted = false;

    /** Whether an animation refresh is currently in progress (used to merge control re-layouts)
    */
    bool m_bInTick = false;
};

} // namespace ui

#endif // UI_ANIMATION_ANIMATION_SCHEDULER_H_

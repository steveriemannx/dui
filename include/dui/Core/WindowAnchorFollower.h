#ifndef DUI_WINDOW_ANCHOR_FOLLOWER_H_
#define DUI_WINDOW_ANCHOR_FOLLOWER_H_

#include <functional>
#include <cstddef>
#include <utility>
#include "dui/Core/UiTypes.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{
/** Anchor follower for popup layer windows
*
*   Purpose: windows such as dropdowns and popups need to follow the host control while open:
*       1. When the host window moves, the host control's screen position changes.
*       2. When the scroll container holding the host control scrolls, the control's screen position changes.
*   Neither case triggers existing event notifications, so the anchor's screen rectangle is checked at a fixed interval;
*   when a position change is detected, the callback is invoked to re-layout the popup window.
*/
class WindowAnchorFollower
{
public:
    /** Function that gets the anchor's current screen rectangle
    */
    using AnchorRectGetter = std::function<UiRect()>;

    /** Function that updates the popup window position when the anchor position changes
    */
    using PositionUpdater = std::function<void()>;

public:
    WindowAnchorFollower() = default;
    ~WindowAnchorFollower() { Stop(); }

    WindowAnchorFollower(const WindowAnchorFollower&) = delete;
    WindowAnchorFollower& operator=(const WindowAnchorFollower&) = delete;

    /** Starts following the anchor
    * @param [in] getAnchorRect Function that gets the anchor's screen rectangle
    * @param [in] updatePosition Function that updates the popup window position when the anchor position changes
    */
    void Start(AnchorRectGetter getAnchorRect, PositionUpdater updatePosition)
    {
        Stop();
        m_getAnchorRect = std::move(getAnchorRect);
        m_updatePosition = std::move(updatePosition);
        m_rcAnchorLast = m_getAnchorRect();
        m_bRunning = true;
        ScheduleNext();
    }

    /** Stops following the anchor
    */
    void Stop()
    {
        m_bRunning = false;
        if (m_nTaskId != 0) {
            GlobalManager::Instance().Thread().CancelTask(m_nTaskId);
            m_nTaskId = 0;
        }
        m_getAnchorRect = nullptr;
        m_updatePosition = nullptr;
    }

private:
    /** Registers the next check task
    */
    void ScheduleNext()
    {
        m_nTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
            kThreadUI,
            [this]() {
                m_nTaskId = 0;
                if (!m_bRunning || !m_getAnchorRect || !m_updatePosition) {
                    return;
                }
                UiRect rcAnchorNow = m_getAnchorRect();
                if (rcAnchorNow != m_rcAnchorLast) {
                    m_rcAnchorLast = rcAnchorNow;
                    m_updatePosition();
                }
                if (m_bRunning) {
                    ScheduleNext();
                }
            },
            50);
    }

private:
    // Function that gets the anchor's screen rectangle
    AnchorRectGetter m_getAnchorRect;

    // Function that updates the popup window position
    PositionUpdater m_updatePosition;

    // Last recorded anchor screen rectangle
    UiRect m_rcAnchorLast;

    // Whether currently following
    bool m_bRunning = false;

    // ID of the periodic check task
    std::size_t m_nTaskId = 0;
};

} // namespace ui

#endif // DUI_WINDOW_ANCHOR_FOLLOWER_H_

#ifndef UI_CONTROL_CAROUSEL_H_
#define UI_CONTROL_CAROUSEL_H_

#include "dui/Core/Control.h"
#include "dui/Image/StateImage.h"
#include "dui/Core/Callback.h"
#include "dui/Animation/EasingFunctions.h"
#include <vector>
#include <memory>

namespace ui {

/** Carousel index change data (used for the kEventValueChanged event; pEventData points to this struct)
*/
struct CarouselValue
{
    int32_t index = 0;      // New current index
    int32_t oldIndex = 0;   // Index before the change
};

/** Carousel image carousel control (inherits Control, image-driven)
 *
 *  Used for home page banners, ad slots, image galleries, etc., showing slides one by one (one visible at a time).
 *  The appearance is entirely driven by SVG images (no custom graphics drawing): slides, left/right navigation buttons, and bottom page indicators
 *  are all carried as images; colors are mapped from placeholder colors to theme semantic colors via `svg_replace_colors`, taking effect automatically on theme switch.
 *
 *  Features:
 *  - Left/right navigation buttons + clickable bottom page indicator dots (current page highlighted)
 *  - `loop` infinite looping (last connects to first)
 *  - `auto_play` + `interval` auto play, `hover_pause` pause on mouse hover
 *  - `transition_ms` horizontal slide transition animation (0 = switch immediately)
 *  - Hold and drag left/right with the mouse to switch
 *
 *  XML attributes:
 *  - item_image: slide images, a `|`-separated list of image attribute strings, each such as "file='.../slide1.png'"
 *  - current_index: current index, default 0, clamped to [0, count-1]
 *  - loop: whether to loop, default true
 *  - auto_play: whether to auto play, default false
 *  - interval: auto play interval (milliseconds), default 3000
 *  - hover_pause: pause auto play on mouse hover, default true
 *  - transition_ms: transition animation duration (milliseconds), default 300, 0 means switch immediately
 *  - transition_easing: easing curve name for the transition animation (matches EasingFunctionType enum names), default EaseLinear
 *  - show_indicator: whether to show page indicator dots, default true
 *  - indicator_normal_image / indicator_active_image: indicator dot normal / current page images
 *  - indicator_size: indicator dot size (pixels, DPI-scaled), default 8
 *  - indicator_gap: indicator dot spacing (pixels, DPI-scaled), default 8
 *  - indicator_bottom: distance from indicator dots to the bottom edge of the content area (pixels, DPI-scaled), default 10
 *  - show_nav_button: whether to show left/right navigation buttons, default true
 *  - btn_prev_image / btn_next_image: previous / next button images
 *  - btn_prev_hovered_image / btn_next_hovered_image: button hover state images (optional)
 *  - btn_prev_pressed_image / btn_next_pressed_image: button pressed state images (optional; falls back to hovered / normal)
 *  - btn_size: navigation button size (pixels, DPI-scaled), default 32
 *  - btn_margin: distance from navigation buttons to the content area edge (pixels, DPI-scaled), default 12
 */
class DUI_API Carousel : public Control
{
    typedef Control BaseClass;

public:
    explicit Carousel(Window* pWindow);
    Carousel(const Carousel& r) = delete;
    Carousel& operator=(const Carousel& r) = delete;
    ~Carousel() override;

    /** Get the control type
    */
    std::string GetType() const override;

    /** Set XML attributes
    */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Draw slides / navigation buttons / page indicator dots
    */
    void PaintStateImages(IRender* pRender) override;

    /** Left mouse button down: hit a navigation button / indicator dot, or start dragging
    */
    bool ButtonDown(const EventArgs& msg) override;

    /** Left mouse button up: end dragging and snap to the target page
    */
    bool ButtonUp(const EventArgs& msg) override;

    /** Mouse move: drag to switch / update button hover state
    */
    bool MouseMove(const EventArgs& msg) override;

    /** Mouse enters control: hover pauses auto play
    */
    bool MouseEnter(const EventArgs& msg) override;

    /** Mouse leaves control: resume auto play and clear interaction state
    */
    bool MouseLeave(const EventArgs& msg) override;

    /** Window association changed: clean up timers
    */
    void SetWindow(Window* pWindow) override;

    /** Clear image cache
    */
    void ClearImageCache() override;

public:
    /** Get the current index (-1 when there are no slides)
    */
    int32_t GetCurrentIndex() const { return m_nCurrentIndex; }

    /** Set the current index (clamped to the valid range; dispatches kEventValueChanged when changed)
    */
    void SetCurrentIndex(int32_t nIndex);

    /** Set the current index (does not trigger events)
    */
    void SetCurrentIndexNoEvent(int32_t nIndex);

    /** Get the number of slides
    */
    int32_t GetItemCount() const { return static_cast<int32_t>(m_itemImages.size()); }

    /** Append a slide (image attribute string)
    */
    void AddItem(const std::string& strImage);

    /** Insert a slide at the specified position
    */
    void InsertItem(int32_t nIndex, const std::string& strImage);

    /** Remove the slide at the specified position
    */
    bool RemoveItem(int32_t nIndex);

    /** Clear all slides
    */
    void ClearItems();

    /** Set slides in bulk (replace all)
    */
    void SetItems(const std::vector<std::string>& items);

    /** Get the image attribute string of the specified slide
    */
    std::string GetItem(int32_t nIndex) const;

    /** Advance one slide (wraps to 0 when loop is enabled; otherwise returns false when out of range), dispatches events on change
    */
    bool Next();

    /** Go back one slide (wraps to the last slide when loop is enabled; otherwise returns false when out of range), dispatches events on change
    */
    bool Prev();

    /** Jump to the specified index (returns false when out of range), dispatches events on change
    */
    bool GoTo(int32_t nIndex);

    /** Advance one slide (does not trigger events)
    */
    bool NextNoEvent();

    /** Go back one slide (does not trigger events)
    */
    bool PrevNoEvent();

    /** Jump to the specified index (does not trigger events)
    */
    bool GoToNoEvent(int32_t nIndex);

    /** Whether looping is enabled
    */
    bool IsLoop() const { return m_bLoop; }

    /** Set whether looping is enabled
    */
    void SetLoop(bool bLoop);

    /** Whether auto play is enabled
    */
    bool IsAutoPlay() const { return m_bAutoPlay; }

    /** Set whether auto play is enabled
    */
    void SetAutoPlay(bool bAutoPlay);

    /** Get the auto play interval (milliseconds)
    */
    int32_t GetInterval() const { return m_nInterval; }

    /** Set the auto play interval (milliseconds)
    */
    void SetInterval(int32_t nIntervalMs);

    /** Whether hovering pauses auto play
    */
    bool IsHoverPause() const { return m_bHoverPause; }

    /** Set whether hovering pauses auto play
    */
    void SetHoverPause(bool bHoverPause);

    /** Get the transition animation duration (milliseconds)
    */
    int32_t GetTransitionMs() const { return m_nTransitionMs; }

    /** Set the transition animation duration (milliseconds, 0 = switch immediately)
    */
    void SetTransitionMs(int32_t nMs);

    /** Set the easing function used by the transition animation (default EaseLinear, consistent with the previous behavior)
    */
    void SetTransitionEasingFunctionType(EasingFunctionType easingFunctionType);

    /** Get the easing function used by the transition animation
    */
    EasingFunctionType GetTransitionEasingFunctionType() const { return m_transitionEasing; }

    /** Listen for current index change events
    * @param [in] callback Callback invoked after the index changes
    * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
    * Parameter description:
    *   wParam: 0
    *   lParam: 0
    *   pEventData: points to CarouselValue (containing index / oldIndex);
    *               valid only during this callback dispatch; do not store the pointer
    */
    void AttachCarouselChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

private:
    /** Dispatch the index change event (not dispatched when m_bMuteEvent is true)
    */
    void EmitValueChanged(int32_t nOldIndex);

    /** Clamp the current index to [0, count-1] (-1 when there are no slides)
    */
    void ClampCurrentIndex();

    /** Rebuild the slide image cache (count synchronized with m_itemImages)
    */
    void RebuildSlideImages();

    /** Set the image attribute string of the specified slide
    */
    void SetSlideImageAt(int32_t nIndex, const std::string& strImage);

    /** Get the image interface of the specified slide
    */
    Image* GetSlideImagePtr(int32_t nIndex) const;

    /** Compute the content rectangle (excluding padding)
    */
    UiRect GetContentRect() const;

    /** Compute the previous / next button rectangle (control coordinates)
    */
    UiRect GetNavButtonRect(bool bNext) const;

    /** Compute the rectangle of the Nth indicator dot (control coordinates)
    */
    UiRect GetIndicatorRect(int32_t nIndex) const;

    /** Hit test navigation buttons: returns -1 = previous, 1 = next, 0 = no hit
    */
    int32_t HitTestNavButton(const UiPoint& ptMouse) const;

    /** Hit test indicator dots: returns the indicator dot index, or -1 if no hit
    */
    int32_t HitTestIndicator(const UiPoint& ptMouse) const;

    /** Draw a single image (with optional opacity)
    */
    void PaintImageAt(IRender* pRender, Image* pImage, const UiRect& rcDest, int32_t nFade) const;

    /** Draw one slide (target area in control coordinates)
    */
    void PaintSlide(IRender* pRender, int32_t nIndex, int32_t nOffsetX, const UiRect& rcContent, int32_t nFade);

    /** Draw navigation buttons
    */
    void PaintNavButton(IRender* pRender, bool bNext, int32_t nFade);

    /** Draw page indicator dots
    */
    void PaintIndicators(IRender* pRender, int32_t nFade);

    /** Common handling after an index change (commit the new index, start animation, update auto play)
    */
    void ApplyIndexChange(int32_t nNewIndex);

    // ---- Transition animation ----
    /** Start the transition animation from the currently displayed position to the target index
    */
    void StartAnimation(int32_t nFromIndex, int32_t nToIndex);

    /** Stop the transition animation and reset animation state
    */
    void StopAnimation();

    /** Animation timer callback
    */
    void OnAnimationTick();

    /** Whether the transition animation is in progress
    */
    bool IsAnimating() const { return m_bAnimating; }

    /** Current animation progress [0,1]
    */
    float GetAnimProgress() const;

    // ---- Auto play ----
    /** Update the auto play timer (start / stop according to the current configuration and state)
    */
    void UpdateAutoPlayTimer();

    /** Auto play timer callback
    */
    void OnAutoPlayTick();

    /** Whether auto play should currently be paused
    */
    bool IsAutoPlayPaused() const;

    /** Stop all timers (on destruction / window change)
    */
    void StopAllTimers();

private:
    /** List of slide image attribute strings
    */
    std::vector<std::string> m_itemImages;

    /** Slide image cache (one-to-one with m_itemImages)
    */
    std::vector<std::unique_ptr<StateImage>> m_slideImages;

    /** Previous / next button images (normal state stored in kControlStateNormal; hover / pressed states stored in their respective states)
    */
    StateImage m_prevImage;
    StateImage m_nextImage;

    /** Page indicator dot normal / current page images
    */
    StateImage m_indicatorNormalImage;
    StateImage m_indicatorActiveImage;

    /** Current index (-1 when there are no slides)
    */
    int32_t m_nCurrentIndex;

    /** Whether looping is enabled
    */
    bool m_bLoop;

    /** Whether auto play is enabled
    */
    bool m_bAutoPlay;

    /** Auto play interval (milliseconds)
    */
    int32_t m_nInterval;

    /** Whether hovering pauses auto play
    */
    bool m_bHoverPause;

    /** Transition animation duration (milliseconds, 0 = switch immediately)
    */
    int32_t m_nTransitionMs;

    /** Easing function used by the transition animation
    */
    EasingFunctionType m_transitionEasing;

    /** Whether to show page indicator dots
    */
    bool m_bShowIndicator;

    /** Whether to show left/right navigation buttons
    */
    bool m_bShowNavButton;

    /** Indicator dot size / spacing / bottom distance (raw values before DPI scaling)
    */
    int32_t m_nIndicatorSize;
    int32_t m_nIndicatorGap;
    int32_t m_nIndicatorBottom;

    /** Navigation button size / edge margin (raw values before DPI scaling)
    */
    int32_t m_nBtnSize;
    int32_t m_nBtnMargin;

    /** Transition animation state
    */
    bool m_bAnimating;
    int32_t m_nAnimFromIndex;   // Animation start index
    int32_t m_nAnimToIndex;     // Animation target index
    int32_t m_nAnimDir;         // Animation direction: +1 forward, -1 backward
    int32_t m_nAnimElapsed;     // Elapsed milliseconds
    bool m_bAnimTimerStarted;   // Whether the animation timer has started
    size_t m_nAnimTimerId;      // Animation timer ID

    /** Auto play timer
    */
    bool m_bAutoTimerStarted;   // Whether the auto play timer has started
    size_t m_nAutoTimerId;      // Auto play timer ID

    /** Animation timer cancel flag
    */
    WeakCallbackFlag m_animFlag;

    /** Auto play timer cancel flag
    */
    WeakCallbackFlag m_autoFlag;

    /** Whether the mouse is hovering
    */
    bool m_bHovering;

    /** Hovered navigation button: -1 = previous, 1 = next, 0 = none
    */
    int32_t m_nHoverBtn;

    /** Pressed navigation button: -1 = previous, 1 = next, 0 = none
    */
    int32_t m_nPressedBtn;

    /** Whether dragging is in progress
    */
    bool m_bDragging;

    /** Whether dragging has produced a valid displacement
    */
    bool m_bDragMoved;

    /** Drag start point (mouse position)
    */
    UiPoint m_ptDragStart;

    /** Horizontal drag displacement (pixels, positive to the right)
    */
    int32_t m_nDragOffset;

    /** Whether event dispatch is suppressed (true during NoEvent)
    */
    bool m_bMuteEvent;
};

} // namespace ui

#endif // UI_CONTROL_CAROUSEL_H_

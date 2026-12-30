#ifndef UI_BOX_SCROLLBOX_H_
#define UI_BOX_SCROLLBOX_H_

#include "dui/Layout/HLayout.h"
#include "dui/Layout/VLayout.h"
#include "dui/Layout/HFlowLayout.h"
#include "dui/Layout/VFlowLayout.h"
#include "dui/Layout/HTileLayout.h"
#include "dui/Layout/VTileLayout.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Core/Box.h"

namespace ui 
{

class AnimationPlayer;

 /** Container with vertical or horizontal scroll bars, allowing the container to hold more content
 *   Through different layouts, forms six subclasses: HScrollBox/VScrollBox/HFlowScrollBox/VFlowScrollBox/HTileScrollBox/VTileScrollBox
 *
 *   XML attributes (inertia scrolling related; automatically disabled when the global physics animation switch is off):
 *     inertia_scroll    Whether to enable inertia scrolling: true/false, default false
 *     inertia_friction  Friction coefficient for inertia scrolling (1/second); larger values stop faster, default 5.0
 *     inertia_gain      Inertia gain: ratio of extra gliding distance to wheel scroll distance, default 0.6
 */
class DUI_API ScrollBox : public Box
{
    typedef Box BaseClass;
public:
    explicit ScrollBox(Window* pWindow, Layout* pLayout = new Layout);
    ScrollBox(const ScrollBox& r) = delete;
    ScrollBox& operator=(const ScrollBox& r) = delete;
    virtual ~ScrollBox() override;

    /// Override base class methods for customized behavior; see the base class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void SetPos(UiRect rc) override;
    virtual void HandleEvent(const EventArgs& msg) override;
    virtual bool MouseEnter(const EventArgs& msg) override;
    virtual bool MouseLeave(const EventArgs& msg) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void SetParent(Box* pParent) override;
    virtual void SetWindow(Window* pWindow) override;
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData,
                                 uint32_t uFlags, const UiPoint& ptMouse,
                                 const UiPoint& scrollPos = UiPoint()) override;
    virtual void ClearImageCache() override;

    /** Called when DPI changes; update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, consistent with the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Get the real scroll offset, expressed as a 32-bit integer (virtual scrolling boxes use the virtual scroll bar position)
    *   If ScrollVirtualOffset is set, this function subtracts that virtual offset from the scroll bar position;
    *   If ScrollVirtualOffset is not set, this function returns the same result as UiSize64 GetScrollPos(), but checks for out-of-bounds;
    *   This function exists to support virtual tables with large data sets (VirtualScrollBox) and avoid UiRect out-of-bounds.
    *   This is a virtual function: subclasses may adjust its return value for specific hit-testing contexts (e.g., when hit-testing frozen columns, horizontal scroll amount is treated as 0).
    */
    virtual UiSize GetScrollOffset() const;

    /** Get the scroll offset of the coordinate space that a child control (including descendants) belongs to
    *   Default implementation: returns GetScrollOffset(), i.e. the child control's coordinates are translated by this container's scroll amount;
    *   Subclasses may override to return a different offset for specific child controls (e.g., ListCtrl's frozen column area is fixed and
    *   does not move with horizontal scrolling; horizontal offsets of child controls inside it must be treated as 0 to avoid hit-test misalignment after horizontal scrolling)
    * @param [in] pChild Child control whose coordinates are to be translated (may be a descendant, not necessarily a direct child)
    * @return Returns the scroll offset corresponding to that child control's coordinate space
    */
    virtual UiSize GetScrollOffsetForChild(const PlaceHolder* pChild) const;

    /** Get the scroll offset of the coordinate space that a child control (including descendants) belongs to (64-bit version)
    *   Default implementation: returns GetScrollOffset64(), i.e. the child control's coordinates are translated by this container's scroll amount;
    *   Subclasses overriding GetScrollOffsetForChild should override this function as well, keeping the 32-bit and 64-bit
    *   coordinate translation paths consistent (e.g., ListCtrl's frozen column area horizontal offset is treated as 0)
    * @param [in] pChild Child control whose coordinates are to be translated (may be a descendant, not necessarily a direct child)
    * @return Returns the scroll offset corresponding to that child control's coordinate space
    */
    virtual UiSize64 GetScrollOffset64ForChild(const PlaceHolder* pChild) const;

    /** Whether this is a scroll container (overrides the PlaceHolder interface to avoid dynamic_cast on hot paths)
    */
    virtual bool IsScrollBox() const override { return true; }

    /** Get the real scroll offset, expressed as a 64-bit integer (virtual scrolling boxes use the virtual scroll bar position)
    *   If ScrollVirtualOffset is set, this function subtracts that virtual offset from the scroll bar position;
    *   If ScrollVirtualOffset is not set, this function returns the same result as UiSize64 GetScrollPos(), but checks for out-of-bounds;
    *   This function exists to support virtual tables with large data sets (VirtualScrollBox) and avoid UiRect out-of-bounds.
    *   This is a virtual function: subclasses may adjust its return value for specific hit-testing contexts (e.g., when hit-testing frozen columns, horizontal scroll amount is treated as 0).
    */
    virtual UiSize64 GetScrollOffset64() const;

    /** ScrollOffset value change notification interface
    * @param [in] oldScrollOffset Old value
    * @param [in] newScrollOffset New value
    */
    virtual void OnScrollOffsetChanged(const UiSize& /*oldScrollOffset*/, const UiSize& /*newScrollOffset*/) {}

    /** Get scroll bar position (cx is the horizontal scroll bar position, cy is the vertical scroll bar position)
     */
    virtual UiSize64 GetScrollPos() const;

    /** Get scroll bar range (cx is the horizontal scroll bar range, cy is the vertical scroll bar range)
     */
    virtual UiSize64 GetScrollRange() const;

    /** Set scroll bar position
     * @param[in] szPos Position data to set (cx is the horizontal scroll bar position, cy is the vertical scroll bar position)
     */
    virtual void SetScrollPos(UiSize64 szPos);

    /** Set the scroll bar Y-axis coordinate
     * @param[in] y Y-axis coordinate value to set
     */
    virtual void SetScrollPosY(int64_t y);
    
    /** Set the scroll bar X-axis coordinate
     * @param[in] x X-axis coordinate value to set
     */
    virtual void SetScrollPosX(int64_t x);
    
    /** Scroll the scroll bar up
     * @param[in] deltaValue Scroll distance, defaults to DUI_NOSET_VALUE
     */
    virtual void LineUp(int32_t deltaValue = DUI_NOSET_VALUE);
    
    /** Scroll the scroll bar down
     * @param[in] deltaValue Scroll distance, defaults to DUI_NOSET_VALUE
     */
    virtual void LineDown(int32_t deltaValue = DUI_NOSET_VALUE);
    
    /** Scroll the scroll bar left
     * @param[in] deltaValue Scroll distance, defaults to DUI_NOSET_VALUE
     */
    virtual void LineLeft(int32_t deltaValue = DUI_NOSET_VALUE);
    
    /** Scroll the scroll bar right
     * @param[in] deltaValue Scroll distance, defaults to DUI_NOSET_VALUE
     */
    virtual void LineRight(int32_t deltaValue = DUI_NOSET_VALUE);
    
    /** Scroll up by one page
     */
    virtual void PageUp();

    /** Scroll down by one page
     */
    virtual void PageDown();

    /** Return to the very top of the scroll bar
     */
    virtual void HomeUp();

    /** Scroll to the very bottom
     * @param[in] arrange Whether to reset the scroll bar position, defaults to true
     */
    virtual void EndDown(bool arrange = true);

    /** Scroll left by one page
     */
    virtual void PageLeft();

    /** Scroll right by one page
     */
    virtual void PageRight();

    /** Scroll to the far left
     */
    virtual void HomeLeft();

    /** Scroll to the far right
     */
    virtual void EndRight();

    /** Touch scroll up (responds to WM_TOUCH messages)
     * @param[in] deltaValue Scroll distance
     */
    virtual void TouchUp(int32_t deltaValue);

    /** Touch scroll down (responds to WM_TOUCH messages)
     * @param[in] deltaValue Scroll distance
     */
    virtual void TouchDown(int32_t deltaValue);

    /** Enable scroll bars
     * @param[in] bEnableVertical Whether to enable the vertical scroll bar, defaults to true
     * @param[in] bEnableHorizontal Whether to enable the horizontal scroll bar, defaults to false
     */
    virtual void EnableScrollBar(bool bEnableVertical = true, bool bEnableHorizontal = false);

    /** Get pointer to the vertical scroll bar object
     */
    ScrollBar* GetVScrollBar() const;

    /** Get pointer to the horizontal scroll bar object
     */
    ScrollBar* GetHScrollBar() const;

    /** Check whether the vertical scroll bar is valid
     */
    bool IsVScrollBarValid() const;

    /** Check whether the horizontal scroll bar is valid
     */
    bool IsHScrollBarValid() const;

    /** Whether already at the bottom
     */
    bool IsAtEnd() const;

    /** Whether locked to the bottom
     */
    bool IsHoldEnd() const;

    /** Set whether the scroll bar is always locked to the bottom position
     * @param[in] bHoldEnd Set true to lock, false to unlock
     */
    void SetHoldEnd(bool bHoldEnd);
    
    /** Get vertical scroll bar step size
     */
    int32_t GetVerScrollUnitPixels() const;

    /** Set vertical scroll bar step size
     * @param [in] nUnitPixels Step size to set
     * @param [in] bNeedDpiScale Whether DPI scaling is needed
     */
    void SetVerScrollUnitPixels(int32_t nUnitPixels, bool bNeedDpiScale);

    /** Get horizontal scroll bar step size
    */
    int32_t GetHorScrollUnitPixels() const;

    /** Set horizontal scroll bar step size
    * @param [in] nUnitPixels Step size to set
    * @param [in] bNeedDpiScale Whether DPI scaling is needed
    */
    void SetHorScrollUnitPixels(int32_t nUnitPixels, bool bNeedDpiScale);

    /** Whether inertia scrolling is enabled (continues gliding by inertia after wheel scrolling ends)
    *   Only takes effect when the global physics animation switch (PhysicsAnimation::SetEnabled) is on
    */
    void SetInertiaScrollEnabled(bool bEnabled);

    /** Whether inertia scrolling is enabled
    */
    bool IsInertiaScrollEnabled() const;

    /** Set inertia scrolling parameters
    * @param [in] friction Friction coefficient (1/second); larger values stop faster
    * @param [in] gain Inertia gain: ratio of extra gliding distance to wheel scroll distance (0 means no extra gliding)
    */
    void SetInertiaScrollParameters(double friction, double gain);

    /** Get whether the container's scroll bar floats over child controls
     * @return Returns true if floating over the scroll bar, otherwise false
     */
    bool GetScrollBarFloat() const;

    /** Set whether the container's scroll bar floats over child controls
     * @param[in] bScrollBarFloat true means floating over the scroll bar, false means not floating over controls
     */
    void SetScrollBarFloat(bool bScrollBarFloat);

    /** Get whether the container's scroll bar is displayed on the left
     * @return Returns true if on the left, false if on the right
     */
    bool IsVScrollBarAtLeft() const;

    /** Set whether the container's scroll bar is displayed on the left
    * @param[in] bAtLeft true means on the left, false means on the right
    */
    void SetVScrollBarAtLeft(bool bAtLeft);

    /** Get the outer margin of the scroll bar
     */
    const UiPadding& GetScrollBarPadding() const;

    /** Set the outer margin of the scroll bar so it does not fill the entire container
     * @param [in] rcScrollBarPadding Margin to set
     * @param [in] bNeedDpiScale Whether DPI scaling is supported
     */
    void SetScrollBarPadding(UiPadding rcScrollBarPadding, bool bNeedDpiScale);

    /** Listen for scroll bar position change events
     * @param [in] callback Callback invoked when the position changes
     * @param [in] callbackID ID corresponding to the callback (used to remove the callback)
     */
    void AttachScrollPosChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventScrollPosChanged, callback, callbackID); }

public:
    /** Get scroll bar virtual offset (cx is the horizontal scroll bar virtual offset, cy is the vertical scroll bar virtual offset)
     */
    const UiSize64& GetScrollVirtualOffset() const;

    /** Set scroll bar virtual offset
     * @param[in] szOffset Position data to set (cx is the horizontal scroll bar virtual offset, cy is the vertical scroll bar virtual offset)
     */
    void SetScrollVirtualOffset(const UiSize64& szOffset);

    /** Set scroll bar Y-axis virtual offset
     */
    void SetScrollVirtualOffsetY(int64_t yOffset);

    /** Set scroll bar X-axis virtual offset
     */
    void SetScrollVirtualOffsetX(int64_t xOffset);

protected:
    /** Adjust/estimate child control positions and sizes
     * @param [in] rc Current position information; for external calls, there is no need to subtract padding
     * @param [in] bEstimateOnly true means only estimate without adjusting control positions, false means adjust control positions
     * @return Returns required size, including the ScrollBox's own padding but excluding its margin
     */
    virtual UiSize64 CalcRequiredSize(const UiRect& rc, bool bEstimateOnly);

    /** Set mouse availability state event
    * @param [in] bChanged true means the state changed, false means the state did not change
    */
    virtual void OnSetMouseEnabled(bool bChanged) override;

    /** When inside a ScrollBox, whether to calculate the actual area size first and then lay out child controls according to the actual area size
     *  For some layouts, when inside a ScrollBox, layout must use the actual area size rather than the display area size (affected by whether there are stretchable child controls, horizontal and vertical alignment)
     * @return Returns true if, when inside a ScrollBox, the actual area size is calculated first and child controls are laid out according to it;
     *         returns false if no special handling is needed when inside a ScrollBox and child controls are laid out directly
     */
    virtual bool IsScrollBoxLayoutByActualAreaSize() const;

private:
    /** Set position and size
    * @param [in] rcRectangle range passed in from outside
    * @param [in] bScrollProcess true means internal recursive call, false means external call
    */
    void DoSetPos(UiRect rc, bool bScrollProcess);

    /** Set position and size (internal implementation)
    * @param [in] rcRectangle range passed in from outside
    * @param [in] bScrollProcess true means internal recursive call, false means external call
    */
    void SetPosInternally(const UiRect& rc, bool bScrollProcess);

    /** Adjust/estimate child control positions and sizes
     * @param [in] rc Current position information; for external calls, there is no need to subtract padding
     * @param [in] bEstimateOnly true means only estimate without adjusting control positions, false means adjust control positions
     * @return Returns required size, including the ScrollBox's own padding but excluding its margin
     */
    UiSize64 DoArrangeChildren(const UiRect& rc, bool bEstimateOnly);

    /** Set vertical scroll bar position
    */
    void ProcessVScrollBar(UiRect rcScrollBarPos, int64_t nScrollRange, bool bShowHScrollBar, bool& bNeedResetPos);

    /** Set horizontal scroll bar position
     */
    void ProcessHScrollBar(UiRect rcScrollBarPos, int64_t nScrollRange, bool bShowVScrollBar, bool& bNeedResetPos);

    /** Check whether the horizontal scroll bar is shown
    */
    bool NeedShowHScrollBar(UiRect rcBox, int64_t cxRequired,
                            UiRect& rcScrollBarPos, int64_t& nScrollRange) const;

    /** Check whether the vertical scroll bar is shown
    */
    bool NeedShowVScrollBar(UiRect rcBox, int64_t cyRequired,
                            UiRect& rcScrollBarPos, int64_t& nScrollRange) const;

    /** Start inertia scrolling (gliding added after wheel scrolling)
    * @param [in] nDirection Direction: <0 scroll up, >0 scroll down
    * @param [in] nWheelDistance Distance of this wheel scroll (pixels), used to compute the initial glide velocity
    */
    void StartInertiaScroll(int32_t nDirection, int32_t nWheelDistance);

    /** Stop inertia scrolling
    */
    void StopInertiaScroll();

private:
    // Vertical scroll bar interface
    std::unique_ptr<ScrollBar> m_pVScrollBar;

    // Horizontal scroll bar interface
    std::unique_ptr<ScrollBar> m_pHScrollBar;

    // Virtual offset of the scroll bars
    UiSize64 m_scrollVirtualOffset;

private:
    // Outer margin of the scroll bars
    UiPadding m_rcScrollBarPadding;

    // Vertical scroll bar step size
    int32_t m_nVScrollUnitPixels;

    // Horizontal scroll bar step size
    int32_t m_nHScrollUnitPixels;

    // Whether locked to the bottom
    bool m_bHoldEnd;

    // Whether the container scroll bars float over child controls
    bool m_bScrollBarFloat;

    // Whether the container scroll bars are shown on the left
    bool m_bVScrollBarAtLeft;

    // Whether inertia scrolling is enabled
    bool m_bInertiaScroll;

    // Friction coefficient for inertia scrolling (1/second)
    double m_inertiaFriction;

    // Inertia gain (ratio of extra gliding distance to wheel scroll distance)
    double m_inertiaGain;

    // Animation player used for inertia scrolling (created lazily, registered with the global animation scheduler)
    std::unique_ptr<AnimationPlayer> m_pInertiaPlayer;

    // Whether inertia scrolling is currently being applied (prevents SetScrollPos from stopping itself)
    bool m_bInertiaScrolling;
};

/** ScrollBox with horizontal layout
*/
class DUI_API HScrollBox : public ScrollBox
{
public:
    explicit HScrollBox(Window* pWindow) :
        ScrollBox(pWindow, new HLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_HSCROLLBOX; }
};

/** ScrollBox with vertical layout
*/
class DUI_API VScrollBox : public ScrollBox
{
public:
    explicit VScrollBox(Window* pWindow) :
        ScrollBox(pWindow, new VLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_VSCROLLBOX; }
};

/** ScrollBox with horizontal flow layout
*/
class DUI_API HFlowScrollBox : public ScrollBox
{
public:
    explicit HFlowScrollBox(Window* pWindow):
        ScrollBox(pWindow, new HFlowLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_HFLOW_SCROLLBOX; }
};

/** ScrollBox with vertical flow layout
*/
class DUI_API VFlowScrollBox : public ScrollBox
{
public:
    explicit VFlowScrollBox(Window* pWindow):
        ScrollBox(pWindow, new VFlowLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_VFLOW_SCROLLBOX; }
};

/** ScrollBox with tile layout (horizontal layout)
*/
class DUI_API HTileScrollBox : public ScrollBox
{
public:
    explicit HTileScrollBox(Window* pWindow) :
        ScrollBox(pWindow, new HTileLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_HTILE_SCROLLBOX; }
};

/** ScrollBox with tile layout (vertical layout)
*/
class DUI_API VTileScrollBox : public ScrollBox
{
public:
    explicit VTileScrollBox(Window* pWindow) :
        ScrollBox(pWindow, new VTileLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_VTILE_SCROLLBOX; }
};

} // namespace ui

#endif // UI_BOX_SCROLLBOX_H_

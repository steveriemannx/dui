#ifndef UI_CONTROL_GROUPBOX_H_
#define UI_CONTROL_GROUPBOX_H_

#include "dui/Control/Label.h"
#include "dui/Box/HBox.h"
#include "dui/Box/VBox.h"
#include "dui/Image/Image.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/ControlPtrT.h"

#include <memory>

namespace ui
{

/** Group container
*/
template<typename InheritType>
class GroupBoxTemplate : public LabelTemplate<InheritType>
{
    typedef LabelTemplate<InheritType> BaseClass;
public:
    explicit GroupBoxTemplate(Window* pWindow);
    virtual ~GroupBoxTemplate() override;
        
    /// Override base class methods for customized behavior; see the base class declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual UiEstSize EstimateSize(UiSize szAvailable) override;
    virtual void SetPos(UiRect rc) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void PaintText(IRender* pRender) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual Control* FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                 const UiPoint& ptMouse, const UiPoint& scrollPos) override;
    virtual void ClearImageCache() override;

    /** Called when DPI changes; update control size and layout
    * @param [in] nOldDpiScale Old DPI scale percentage
    * @param [in] nNewDpiScale New DPI scale percentage, consistent with the value of Dpi().GetScale()
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

    /** Set corner radius
     */
    void SetCornerSize(UiSize cxyRound, bool bNeedDpiScale);

    /** Get corner radius
    */
    const UiSize& GetCornerSize() const;

    /** Set line width
    */
    void SetLineWidth(float fLineWidth, bool bNeedDpiScale);

    /** Get line width
    */
    float GetLineWidth() const;

    /** Set line color
    */
    void SetLineColor(const std::string& lineColor);

    /** Get line color
    */
    const UiString& GetLineColor() const;

    /** Set the gap between the title text and the border line (this gap is reserved on each side)
     * @param [in] nTextGap Gap value (pixels)
     * @param [in] bNeedDpiScale Whether DPI scaling is needed
     */
    void SetTextGap(int32_t nTextGap, bool bNeedDpiScale);

    /** Get the gap between the title text and the border line
    */
    int32_t GetTextGap() const;

    /** Set whether collapsing is allowed (click the title area to collapse/expand), disabled by default
     * @param [in] bCollapsible true means collapsing is allowed, false means it is not allowed
     */
    void SetCollapsible(bool bCollapsible);

    /** Whether collapsing is allowed
    */
    bool IsCollapsible() const;

    /** Set the collapsed state (takes effect only when collapsing is allowed)
     * @param [in] bCollapsed true means collapsed, false means expanded
     */
    void SetCollapsed(bool bCollapsed);

    /** Whether currently collapsed
    */
    bool IsCollapsed() const;

    /** Toggle collapsed/expanded state
    */
    void ToggleCollapsed();

    /** Set the icon displayed in the expanded state
     * @param [in] imageString Image resource string (supports SVG/PNG etc.; uses the same syntax as the image attribute in XML)
     */
    void SetCollapseIconExpanded(const std::string& imageString);

    /** Get the icon displayed in the expanded state
    */
    std::string GetCollapseIconExpanded() const;

    /** Set the icon displayed in the collapsed state
     * @param [in] imageString Image resource string (supports SVG/PNG etc.; uses the same syntax as the image attribute in XML)
     */
    void SetCollapseIconCollapsed(const std::string& imageString);

    /** Get the icon displayed in the collapsed state
    */
    std::string GetCollapseIconCollapsed() const;

    /** Set the duration of the collapse/expand animation
     * @param [in] nMillSeconds Animation duration (milliseconds); 0 means no animation
     */
    void SetCollapseAnimMillSeconds(int32_t nMillSeconds);

    /** Get the duration of the collapse/expand animation (milliseconds); 0 means no animation
    */
    int32_t GetCollapseAnimMillSeconds() const;

private:
    /** Get a color with the specified opacity
    */
    UiColor GetFadeColor(UiColor color, uint8_t nFade) const;

    /** Apply the collapsed/expanded state
     * @param [in] bCollapsed true means collapsed, false means expanded
     * @param [in] bPlayAnim Whether to play the animation
     */
    void ApplyCollapsed(bool bCollapsed, bool bPlayAnim);

    /** Calculate the height of the title area (the title area is the region above the first child control)
    */
    int32_t CalcTitleHeight() const;

    /** Estimate the height in the expanded state
     * @param [in] nFallbackHeight Fallback height used when estimation is not possible
     */
    int32_t EstimateExpandedHeight(int32_t nFallbackHeight);

    /** Whether the mouse Y coordinate is within the title area
    */
    bool IsInTitleArea(int32_t nMouseY) const;

    /** Whether in the resting state after collapsing (excluding the collapse/expand animation)
    */
    bool IsCollapsedStatic() const;

    /** Start the collapse/expand animation
     * @param [in] bCollapse true means collapsed, false means expanded
     */
    void StartCollapseAnim(bool bCollapse);

    /** Stop the collapse/expand animation
    */
    void StopCollapseAnim();

    /** Handle height changes during the animation
    */
    void OnCollapseAnimHeight(int32_t nHeight);

    /** Handle the end of the collapse/expand animation
    */
    void OnCollapseAnimFinished();

    /** Draw the collapse icon (draws a simple arrow when no icon is configured)
    */
    void PaintCollapseIcon(IRender* pRender, const UiRect& rcIcon, UiColor lineColor) const;

private:
    //Line width
    float m_fLineWidth;

    //Corner radius (defaults to square corners, no rounding)
    UiSize m_cornerSize;

    //Line color
    UiString m_lineColor;

    //Gap between the title text and the border line (keeps the line from touching the text)
    int32_t m_nTextGap;

    //Whether collapsing is allowed (click the title area to collapse/expand)
    bool m_bCollapsible;

    //Whether currently collapsed
    bool m_bCollapsed;

    //Duration of the collapse/expand animation (milliseconds); 0 means no animation
    int32_t m_nCollapseAnimMs;

    //Current height during animation (-1 means no animation is active)
    int32_t m_nAnimHeight;

    //Height at the most recent fully expanded state (fallback when the expanded height cannot be estimated)
    int32_t m_nExpandedHeight;

    //Title area height measured during expanded layout (0 means not measured yet)
    int32_t m_nTitleHeight;

    //Collapse/expand animation object
    std::unique_ptr<AnimationPlayer> m_pCollapseAnimPlayer;

    // Icon displayed in the expanded state
    std::unique_ptr<Image> m_pCollapseIconExpanded;

    // Icon displayed in the collapsed state
    std::unique_ptr<Image> m_pCollapseIconCollapsed;
};

template<typename InheritType>
GroupBoxTemplate<InheritType>::GroupBoxTemplate(Window* pWindow):
    LabelTemplate<InheritType>(pWindow),
    m_fLineWidth(0),
    m_nTextGap(0),
    m_bCollapsible(false),
    m_bCollapsed(false),
    m_nCollapseAnimMs(200),
    m_nAnimHeight(-1),
    m_nExpandedHeight(0),
    m_nTitleHeight(0)
{
    SetAttribute("text_align", "top,left");
    SetAttribute("text_padding", "8,0,0,0");
    //Default gap on both sides of the title text to keep the border line from touching the text
    SetTextGap(4, true);
}

template<typename InheritType>
GroupBoxTemplate<InheritType>::~GroupBoxTemplate()
{
    //Stop the animation timer before destruction to prevent timer callbacks from accessing a destroyed object (the callback itself has weak-reference protection)
    StopCollapseAnim();
}

template<typename InheritType>
inline std::string GroupBoxTemplate<InheritType>::GetType() const { return "GroupBoxTemplate"; }

template<>
inline std::string GroupBoxTemplate<Box>::GetType() const { return DUI_CTR_GROUP_BOX; }

template<>
inline std::string GroupBoxTemplate<HBox>::GetType() const { return DUI_CTR_GROUP_HBOX; }

template<>
inline std::string GroupBoxTemplate<VBox>::GetType() const { return DUI_CTR_GROUP_VBOX; }

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCornerSize(UiSize cxyRound, bool bNeedDpiScale)
{
    int32_t cx = cxyRound.cx;
    int32_t cy = cxyRound.cy;
    ASSERT(cx >= 0);
    ASSERT(cy >= 0);
    if ((cx < 0) || (cy < 0)) {
        return;
    }
    //Either both parameters equal 0 or both are greater than 0; otherwise the parameters are invalid
    ASSERT(((cx > 0) && (cy > 0)) || ((cx == 0) && (cy == 0)));
    if (cx == 0) {
        if (cy != 0) {
            return;
        }
    }
    else {
        if (cy == 0) {
            return;
        }
    }
    if (bNeedDpiScale) {
        this->Dpi().ScaleSize(cxyRound);
    }
    if (m_cornerSize != cxyRound) {
        m_cornerSize = cxyRound;
        this->Invalidate();
    }
}

template<typename InheritType>
const UiSize& GroupBoxTemplate<InheritType>::GetCornerSize() const
{
    return m_cornerSize;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetLineWidth(float fLineWidth, bool bNeedDpiScale)
{
    if (fLineWidth < 0) {
        fLineWidth = 0;
    }
    if (bNeedDpiScale) {
        fLineWidth = this->Dpi().GetScaleFloat(fLineWidth);
    }
    if (m_fLineWidth != fLineWidth) {
        m_fLineWidth = fLineWidth;
        this->Invalidate();
    }
}

template<typename InheritType>
float GroupBoxTemplate<InheritType>::GetLineWidth() const
{
    return m_fLineWidth;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetLineColor(const std::string& lineColor)
{
    if (m_lineColor != lineColor) {
        m_lineColor = lineColor;
        this->Invalidate();
    }
}

template<typename InheritType>
const UiString& GroupBoxTemplate<InheritType>::GetLineColor() const
{
    return m_lineColor;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetTextGap(int32_t nTextGap, bool bNeedDpiScale)
{
    if (nTextGap < 0) {
        nTextGap = 0;
    }
    if (bNeedDpiScale) {
        nTextGap = this->Dpi().GetScaleInt(nTextGap);
    }
    if (m_nTextGap != nTextGap) {
        m_nTextGap = nTextGap;
        this->Invalidate();
    }
}

template<typename InheritType>
int32_t GroupBoxTemplate<InheritType>::GetTextGap() const
{
    return m_nTextGap;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCollapsible(bool bCollapsible)
{
    if (m_bCollapsible == bCollapsible) {
        return;
    }
    m_bCollapsible = bCollapsible;
    //Terminate any running animation when toggling collapsibility to avoid inconsistency between the animation and the final state
    StopCollapseAnim();
    //Re-layout after toggling: if collapsed=true was previously recorded, directly present the collapsed state when enabled; restore the expanded state when disabled
    this->ArrangeAncestor();
    this->Invalidate();
}

template<typename InheritType>
bool GroupBoxTemplate<InheritType>::IsCollapsible() const
{
    return m_bCollapsible;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCollapsed(bool bCollapsed)
{
    if (m_bCollapsed == bCollapsed) {
        //Ignore if the target state is the same (regardless of whether an animation is playing)
        return;
    }
    if (!m_bCollapsible) {
        //Allows recording the initial collapsed state before setting collapsible (independent of the XML attribute order)
        m_bCollapsed = bCollapsed;
        return;
    }
    ApplyCollapsed(bCollapsed, true);
}

template<typename InheritType>
bool GroupBoxTemplate<InheritType>::IsCollapsed() const
{
    return m_bCollapsed;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::ToggleCollapsed()
{
    SetCollapsed(!m_bCollapsed);
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCollapseAnimMillSeconds(int32_t nMillSeconds)
{
    if (nMillSeconds < 0) {
        nMillSeconds = 0;
    }
    m_nCollapseAnimMs = nMillSeconds;
}

template<typename InheritType>
int32_t GroupBoxTemplate<InheritType>::GetCollapseAnimMillSeconds() const
{
    return m_nCollapseAnimMs;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCollapseIconExpanded(const std::string& imageString)
{
    if (m_pCollapseIconExpanded == nullptr) {
        if (imageString.empty()) {
            return;
        }
        m_pCollapseIconExpanded = std::make_unique<Image>();
    }
    if (m_pCollapseIconExpanded->GetImageString() != imageString) {
        m_pCollapseIconExpanded->ClearImageCache();
        m_pCollapseIconExpanded->SetImageString(imageString, this->Dpi());
        this->Invalidate();
    }
}

template<typename InheritType>
std::string GroupBoxTemplate<InheritType>::GetCollapseIconExpanded() const
{
    return (m_pCollapseIconExpanded != nullptr) ? m_pCollapseIconExpanded->GetImageString() : std::string();
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetCollapseIconCollapsed(const std::string& imageString)
{
    if (m_pCollapseIconCollapsed == nullptr) {
        if (imageString.empty()) {
            return;
        }
        m_pCollapseIconCollapsed = std::make_unique<Image>();
    }
    if (m_pCollapseIconCollapsed->GetImageString() != imageString) {
        m_pCollapseIconCollapsed->ClearImageCache();
        m_pCollapseIconCollapsed->SetImageString(imageString, this->Dpi());
        this->Invalidate();
    }
}

template<typename InheritType>
std::string GroupBoxTemplate<InheritType>::GetCollapseIconCollapsed() const
{
    return (m_pCollapseIconCollapsed != nullptr) ? m_pCollapseIconCollapsed->GetImageString() : std::string();
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::ApplyCollapsed(bool bCollapsed, bool bPlayAnim)
{
    m_bCollapsed = bCollapsed;
    if (!bPlayAnim || (m_nCollapseAnimMs <= 0)) {
        //No animation: switch immediately
        StopCollapseAnim();
        this->ArrangeAncestor();
        this->Invalidate();
        return;
    }
    StartCollapseAnim(bCollapsed);
}

template<typename InheritType>
bool GroupBoxTemplate<InheritType>::IsCollapsedStatic() const
{
    return m_bCollapsible && m_bCollapsed && (m_nAnimHeight < 0);
}

template<typename InheritType>
int32_t GroupBoxTemplate<InheritType>::CalcTitleHeight() const
{
    //Prefer the title area height measured during expanded layout (child controls are compressed after collapsing, so it cannot be derived from them)
    int32_t nTitleHeight = m_nTitleHeight;
    if (nTitleHeight <= 0) {
        Control* pFirstChild = this->GetItemAt(0);
        if (pFirstChild != nullptr) {
            //The title area is the region above the first child control
            nTitleHeight = pFirstChild->GetPos().top - this->GetPos().top;
            if (nTitleHeight <= 0) {
                //When the control has not been laid out yet, estimate using the top margin of the first child control
                nTitleHeight = this->GetControlPadding().top + pFirstChild->GetMargin().top;
            }
        }
    }
    //Fallback value: ensures the title area can accommodate the title text and collapse icon
    const int32_t nMinHeight = this->Dpi().GetScaleInt(32);
    if (nTitleHeight < nMinHeight) {
        nTitleHeight = nMinHeight;
    }
    return nTitleHeight;
}

template<typename InheritType>
int32_t GroupBoxTemplate<InheritType>::EstimateExpandedHeight(int32_t nFallbackHeight)
{
    const int32_t nTitleHeight = CalcTitleHeight();
    //Perform an expanded-state measurement constrained by the current width with ample available height
    int32_t nWidth = this->GetRect().Width();
    if (nWidth <= 0) {
        nWidth = INT32_MAX / 2;
    }
    UiEstSize estSize = BaseClass::EstimateSize(UiSize(nWidth, INT32_MAX / 2));
    if (estSize.cy.IsInt32()) {
        const int32_t nHeight = estSize.cy.GetInt32();
        if (nHeight >= nTitleHeight) {
            return nHeight;
        }
    }
    //When estimation is not possible, use the most recent expanded height or the fallback height
    if (nFallbackHeight > nTitleHeight) {
        return nFallbackHeight;
    }
    return nTitleHeight;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::StartCollapseAnim(bool bCollapse)
{
    const int32_t nTitleHeight = CalcTitleHeight();
    //Start from the current presented height (supports reversing mid-animation)
    int32_t nFromHeight = (m_nAnimHeight >= 0) ? m_nAnimHeight : this->GetRect().Height();
    if (nFromHeight <= 0) {
        nFromHeight = bCollapse ? ((m_nExpandedHeight > nTitleHeight) ? m_nExpandedHeight : nTitleHeight)
                                : nTitleHeight;
    }
    int32_t nToHeight = bCollapse ? nTitleHeight : EstimateExpandedHeight(m_nExpandedHeight);
    if (nToHeight < nTitleHeight) {
        nToHeight = nTitleHeight;
    }
    if (nFromHeight == nToHeight) {
        //Start and end heights are the same; no animation is needed, jump directly to the final state
        StopCollapseAnim();
        this->ArrangeAncestor();
        this->Invalidate();
        return;
    }

    //Stop any existing animation and hold the starting height to avoid a height jump before the first timer tick
    StopCollapseAnim();
    m_nAnimHeight = nFromHeight;
    this->ArrangeAncestor();

    m_pCollapseAnimPlayer = std::make_unique<AnimationPlayer>();
    AnimationPlayer* pAnimationPlayer = m_pCollapseAnimPlayer.get();
    pAnimationPlayer->SetAnimationType(AnimationType::kAnimationNone);
    //Use ease-in for collapsing (faster as it closes) and ease-out for expanding (slower as it opens), matching common motion feel
    pAnimationPlayer->SetEasingFunctionType(bCollapse ? EaseInCubic : EaseOutCubic);
    pAnimationPlayer->SetTotalMillSeconds(m_nCollapseAnimMs);
    pAnimationPlayer->SetFrameIntervalMillSeconds(16); //About 60 frames/second
    pAnimationPlayer->SetStartValue(nFromHeight);
    pAnimationPlayer->SetEndValue(nToHeight);

    ControlPtrT<GroupBoxTemplate> pGroupBox(this);
    AnimationPlayCallback playCallback = [pGroupBox](int32_t nNewValue) {
        if (pGroupBox == nullptr) {
            return;
        }
        pGroupBox->OnCollapseAnimHeight(nNewValue);
    };
    pAnimationPlayer->SetPlayCallback(playCallback);

    AnimationCompleteCallback completeCallback = [pGroupBox]() {
        if (pGroupBox == nullptr) {
            return;
        }
        pGroupBox->OnCollapseAnimFinished();
    };
    pAnimationPlayer->SetCompleteCallback(completeCallback);
    pAnimationPlayer->Start();
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::StopCollapseAnim()
{
    if (m_pCollapseAnimPlayer != nullptr) {
        m_pCollapseAnimPlayer->SetCompleteCallback(nullptr);
        m_pCollapseAnimPlayer->SetPlayCallback(nullptr);
        m_pCollapseAnimPlayer->Stop();
        m_pCollapseAnimPlayer.reset();
    }
    m_nAnimHeight = -1;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::OnCollapseAnimHeight(int32_t nHeight)
{
    m_nAnimHeight = nHeight;
    //Request the parent to re-layout: EstimateSize returns the current animation height so the control smoothly collapses/expands
    this->ArrangeAncestor();
    this->Invalidate();
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::OnCollapseAnimFinished()
{
    m_nAnimHeight = -1;
    m_pCollapseAnimPlayer.reset();
    //Perform a final layout after the animation ends to restore natural measurement results for auto/fixed and other height modes
    this->ArrangeAncestor();
    this->Invalidate();
}

template<typename InheritType>
UiEstSize GroupBoxTemplate<InheritType>::EstimateSize(UiSize szAvailable)
{
    UiEstSize estSize = BaseClass::EstimateSize(szAvailable);
    if (m_nAnimHeight >= 0) {
        //Animation in progress: height is the current animation height
        estSize.cy.SetInt32(m_nAnimHeight);
    }
    else if (m_bCollapsible && m_bCollapsed) {
        //When collapsed, height is fixed to the title area height and shrinks naturally via the layout system
        estSize.cy.SetInt32(CalcTitleHeight());
    }
    return estSize;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetPos(UiRect rc)
{
    if (m_nAnimHeight >= 0) {
        //Animation in progress: presented height is the current animation height
        rc.bottom = rc.top + m_nAnimHeight;
    }
    else if (m_bCollapsible && m_bCollapsed) {
        //When collapsed, occupies only the title area height regardless of the height allocated by the parent
        rc.bottom = rc.top + CalcTitleHeight();
    }
    BaseClass::SetPos(rc);

    //Record the actual height at the most recent fully expanded state as the fallback target for subsequent expand animations
    if ((m_nAnimHeight < 0) && !(m_bCollapsible && m_bCollapsed)) {
        const int32_t nHeight = rc.Height();
        if (nHeight > CalcTitleHeight()) {
            m_nExpandedHeight = nHeight;
        }
        //Record the title area height under expanded layout (the region above the first child control); use this height when collapsed
        Control* pFirstChild = this->GetItemAt(0);
        if (pFirstChild != nullptr) {
            const int32_t nTitleHeight = pFirstChild->GetPos().top - rc.top;
            if (nTitleHeight > 0) {
                m_nTitleHeight = nTitleHeight;
            }
        }
    }
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    if (m_bCollapsible && m_bCollapsed && (m_nAnimHeight < 0)) {
        //Collapsed resting state: do not draw child controls
        return;
    }
    if (m_nAnimHeight >= 0) {
        //Animation in progress: child controls are still laid out at full positions and clipped to the control's current rectangle to create a height-expanding/collapsing effect
        int32_t nClipState = pRender->ClipRect(this->GetRect(), true);
        BaseClass::PaintChild(pRender, rcPaint);
        pRender->RestoreClip(nClipState);
        return;
    }
    BaseClass::PaintChild(pRender, rcPaint);
}

template<typename InheritType>
Control* GroupBoxTemplate<InheritType>::FindControl(FINDCONTROLPROC Proc, void* pProcData, uint32_t uFlags,
                                                    const UiPoint& ptMouse, const UiPoint& scrollPos)
{
    if (m_bCollapsible && m_bCollapsed && ((uFlags & UIFIND_HITTEST) != 0)) {
        //Hit testing when collapsed (including during collapse animation): body child controls do not receive mouse events; only the control itself is matched
        return Control::FindControl(Proc, pProcData, uFlags, ptMouse, scrollPos);
    }
    return BaseClass::FindControl(Proc, pProcData, uFlags, ptMouse, scrollPos);
}

template<typename InheritType>
bool GroupBoxTemplate<InheritType>::IsInTitleArea(int32_t nMouseY) const
{
    if (IsCollapsedStatic()) {
        //When collapsed, the entire control is the title area
        return true;
    }
    return (nMouseY >= 0) && (nMouseY < CalcTitleHeight());
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::PaintCollapseIcon(IRender* pRender, const UiRect& rcIcon, UiColor lineColor) const
{
    //When no icon is configured, draw a simple arrow to provide a usable indication for the collapse feature
    const int32_t cx = rcIcon.CenterX();
    const int32_t cy = rcIcon.CenterY();
    const int32_t nSize = (std::max)(2, (std::min)(rcIcon.Width(), rcIcon.Height()) / 2);
    const float fPenWidth = (std::max)(1.0f, this->Dpi().GetScaleFloat(1.2f));
    UiPointF pt1;
    UiPointF pt2;
    UiPointF pt3;
    //Keep the expanded-state icon during the collapse/expand animation and switch to the collapsed-state icon after the animation ends
    if (IsCollapsedStatic()) {
        pt1 = UiPointF((float)(cx - nSize / 2), (float)(cy - nSize));
        pt2 = UiPointF((float)(cx + nSize / 2), (float)cy);
        pt3 = UiPointF((float)(cx - nSize / 2), (float)(cy + nSize));
    }
    else {
        //Show a downward arrow when expanded
        pt1 = UiPointF((float)(cx - nSize), (float)(cy - nSize / 2));
        pt2 = UiPointF((float)cx, (float)(cy + nSize / 2));
        pt3 = UiPointF((float)(cx + nSize), (float)(cy - nSize / 2));
    }
    pRender->DrawLine(pt1, pt2, lineColor, fPenWidth);
    pRender->DrawLine(pt2, pt3, lineColor, fPenWidth);
}

template<typename InheritType>
bool GroupBoxTemplate<InheritType>::ButtonUp(const EventArgs& msg)
{
    bool bHandled = BaseClass::ButtonUp(msg);
    if (!m_bCollapsible || !this->IsEnabled()) {
        return bHandled;
    }
    //Only clicking the title area collapses/expands; clicks on controls inside the group are not handled
    UiPoint ptLayout;
    if (!this->MousePosToLayoutPos(msg.ptMouse, ptLayout)) {
        return bHandled;
    }
    if (IsInTitleArea(ptLayout.y)) {
        ToggleCollapsed();
        return true;
    }
    return bHandled;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pCollapseIconExpanded != nullptr) {
        m_pCollapseIconExpanded->ClearImageCache();
    }
    if (m_pCollapseIconCollapsed != nullptr) {
        m_pCollapseIconCollapsed->ClearImageCache();
    }
}

template<typename InheritType>
UiColor GroupBoxTemplate<InheritType>::GetFadeColor(UiColor color, uint8_t nFade) const
{
    //Adjust only opacity while keeping RGB components unchanged, avoiding the color turning gray when darkened
    color = UiColor(nFade, color.GetR(), color.GetG(), color.GetB());
    return color;
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = this->GetExpandVarStrings(strValue2);
    if (strName == "corner_size") {
        //Corner radius
        UiSize cxyRound;
        AttributeUtil::ParseSizeValue(strValue.c_str(), cxyRound);
        this->SetCornerSize(cxyRound, true);
    }
    else if (strName == "line_width") {
        //Line width
        ASSERT(StringUtil::StringToFloat(strValue.c_str(), nullptr) >= 0);
        this->SetLineWidth(StringUtil::StringToFloat(strValue.c_str(), nullptr), true);
    }
    else if (strName == "line_color") {
        //Line color
        this->SetLineColor(strValue);
    }
    else if (strName == "text_gap") {
        //Gap between the title text and the border line
        this->SetTextGap(StringUtil::StringToInt32(strValue), true);
    }
    else if (strName == "collapsible") {
        //Whether collapsing is allowed
        this->SetCollapsible(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "collapsed") {
        //Initial collapsed state: takes effect directly during XML parsing without animation
        const bool bCollapsed = StringUtil::IsValueTrue(strValue);
        if (m_bCollapsible) {
            ApplyCollapsed(bCollapsed, false);
        }
        else {
            m_bCollapsed = bCollapsed;
        }
    }
    else if (strName == "collapse_anim") {
        //Collapse/expand animation duration (milliseconds, 0 means no animation)
        this->SetCollapseAnimMillSeconds(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "collapse_icon_expanded") {
        // Icon displayed in the expanded state
        this->SetCollapseIconExpanded(strValue);
    }
    else if (strName == "collapse_icon_collapsed") {
        // Icon displayed in the collapsed state
        this->SetCollapseIconCollapsed(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!this->Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiSize cxyRound = this->GetCornerSize();
    cxyRound = this->Dpi().GetScaleSize(cxyRound, nOldDpiScale);
    this->SetCornerSize(cxyRound, false);

    float fValue = this->GetLineWidth();
    fValue = this->Dpi().GetScaleFloat(fValue, nOldDpiScale);
    this->SetLineWidth(fValue, false);

    int32_t nTextGap = this->GetTextGap();
    nTextGap = this->Dpi().GetScaleInt(nTextGap, nOldDpiScale);
    this->SetTextGap(nTextGap, false);

    //Cached title area height also needs DPI scaling to avoid distorted height in the collapsed state
    if (m_nTitleHeight > 0) {
        m_nTitleHeight = this->Dpi().GetScaleInt(m_nTitleHeight, nOldDpiScale);
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

template<typename InheritType>
void GroupBoxTemplate<InheritType>::PaintText(IRender* pRender)
{
    //Draw text first
    BaseClass::PaintText(pRender);

    if (pRender == nullptr) {
        return;
    }

    UiPadding rcPadding = this->GetControlPadding();
    std::string textValue = this->GetText();//Text content
    UiRect drawTextRect;//Text drawing area
    int32_t nTextWidth = 0;
    int32_t nTextHeight = 0;
    int32_t nTextLeft = 0;
    int32_t nClipState = -1;
    if (!textValue.empty()) {
        MeasureStringParam measureParam;
        measureParam.pFont = this->GetIFontById(this->GetFontId());
        UiRect textRect = pRender->MeasureString(textValue, measureParam);
        drawTextRect = this->GetRect();
        drawTextRect.Deflate(rcPadding);
        drawTextRect.Deflate(this->GetTextPadding());

        nTextWidth = textRect.Width();
        nTextHeight = textRect.Height();
        nTextLeft = drawTextRect.left;
        int32_t nTextRight = drawTextRect.left + nTextWidth;
        int32_t nTextBottom = drawTextRect.top + nTextHeight;

        drawTextRect.right = std::min(drawTextRect.right, nTextRight);
        drawTextRect.bottom = std::min(drawTextRect.bottom, nTextBottom);

        //Reserve a gap on both sides of the title text so the border line does not touch the text (more breathable and consistent with group box visuals)
        if (m_nTextGap > 0) {
            const UiRect rcControl = this->GetRect();
            drawTextRect.left = std::max(drawTextRect.left - m_nTextGap, rcControl.left);
            drawTextRect.right = std::min(drawTextRect.right + m_nTextGap, rcControl.right);
        }
    }

    //Collapse icon: calculate the drawing area (to the right of the title text, vertically centered with the text)
    const bool bShowCollapseIcon = m_bCollapsible && !this->GetRect().IsEmpty();
    Image* pCollapseIcon = nullptr;
    int32_t nIconWidth = 0;
    int32_t nIconHeight = 0;
    if (bShowCollapseIcon) {
        pCollapseIcon = IsCollapsedStatic() ? m_pCollapseIconCollapsed.get() : m_pCollapseIconExpanded.get();
        if (pCollapseIcon != nullptr) {
            this->LoadImageInfo(*pCollapseIcon);
            const std::shared_ptr<ImageInfo>& pImageInfo = pCollapseIcon->GetImageInfo();
            if ((pImageInfo != nullptr) && (pImageInfo->GetWidth() > 0) && (pImageInfo->GetHeight() > 0)) {
                nIconWidth = pImageInfo->GetWidth();
                nIconHeight = pImageInfo->GetHeight();
            }
            else {
                pCollapseIcon = nullptr;
            }
        }
        if (nIconWidth <= 0) {
            //When no icon is configured, draw the arrow in code
            nIconWidth = this->Dpi().GetScaleInt(10);
            nIconHeight = nIconWidth;
        }
    }

    UiRect iconRect;
    if (bShowCollapseIcon) {
        const UiRect rcControl = this->GetRect();
        int32_t nIconGap = (m_nTextGap > 0) ? m_nTextGap : this->Dpi().GetScaleInt(4);
        iconRect.left = nTextLeft + nTextWidth + ((nTextWidth > 0) ? nIconGap : 0);
        if (nTextHeight > 0) {
            //Vertically centered with the title text
            iconRect.top = drawTextRect.top + (nTextHeight - nIconHeight) / 2;
        }
        else {
            //When there is no title text, vertically center within the title area
            iconRect.top = rcControl.top + (CalcTitleHeight() - nIconHeight) / 2;
        }
        iconRect.right = iconRect.left + nIconWidth;
        iconRect.bottom = iconRect.top + nIconHeight;
        //Prevent the icon from exceeding the control bounds
        if (iconRect.right > rcControl.right) {
            iconRect.Offset(rcControl.right - iconRect.right, 0);
        }
        if (iconRect.left < rcControl.left) {
            iconRect.Offset(rcControl.left - iconRect.left, 0);
        }
    }

    //Set the clipping region: do not draw the border line in the title text and collapse icon area
    UiRect rcClip = drawTextRect;
    if (bShowCollapseIcon) {
        rcClip.Union(iconRect);
    }
    if (!rcClip.IsEmpty()) {
        nClipState = pRender->ClipRect(rcClip, false);
    }

    //Draw the border at the bottom of the text
    float fLineWidth = m_fLineWidth;
    if (fLineWidth <= 0) {
        fLineWidth = this->Dpi().GetScaleFloat(1.0f);
    }
    UiSize cornerSize = m_cornerSize;
    UiColor lineColor;
    if (!m_lineColor.empty()) {
        lineColor = this->GetUiColor(m_lineColor.c_str());
    }
    if (lineColor.IsEmpty()) {
        if ((this->GetWindow() != nullptr) && this->GetWindow()->IsColorThemeDarkMode()) {
            //Dark theme
            lineColor = GetFadeColor(UiColor(UiColors::White), 96);
        }
        else {
            //Light theme
            lineColor = GetFadeColor(UiColor(UiColors::Gray), 96);
        }        
    }

    //Shadow offset (scaled with DPI to keep edges soft even at high DPI)
    int32_t nShadowOffset = (int32_t)std::round(this->Dpi().GetScaleFloat(1.0f));
    if (nShadowOffset < 1) {
        nShadowOffset = 1;
    }
    UiRect rc = this->GetRect();
    rc.Deflate(rcPadding);

    int32_t nLineWidthHalf = (int32_t)(std::round(fLineWidth / 2));
    rc.Deflate(nLineWidthHalf + nShadowOffset, nLineWidthHalf + nShadowOffset);

    if (drawTextRect.Height() > 0) {
        //Place the line in the middle of the text
        rc.top += (drawTextRect.Height() / 2 - nLineWidthHalf);
    }

    if ((cornerSize.cx > 0) && (cornerSize.cy > 0)) {
        //Draw a shadow effect first
        if (nShadowOffset > 0) {
            UiColor fadeColor = GetFadeColor(lineColor, 24);
            UiRect fadeRect = rc;
            fadeRect.Inflate(nShadowOffset, nShadowOffset);
            pRender->DrawRoundRect(UiRectF::MakeFromRect(fadeRect), (float)cornerSize.cx, (float)cornerSize.cy, fadeColor, fLineWidth);
        }
        //Draw a rounded rectangle border
        pRender->DrawRoundRect(UiRectF::MakeFromRect(rc), (float)cornerSize.cx, (float)cornerSize.cy, lineColor, fLineWidth);
    }
    else {
        //Draw a shadow effect first
        if (nShadowOffset > 0) {
            UiColor fadeColor = GetFadeColor(lineColor, 24);
            UiRect fadeRect = rc;
            fadeRect.Inflate(nShadowOffset, nShadowOffset);
            pRender->DrawRect(UiRectF::MakeFromRect(fadeRect), fadeColor, fLineWidth);
        }
        //Draw a rectangle border
        pRender->DrawRect(UiRectF::MakeFromRect(rc), lineColor, fLineWidth);
    }

    if (nClipState >= 0) {
        //Restore the clipping region
        pRender->RestoreClip(nClipState);
    }

    if (bShowCollapseIcon) {
        if (pCollapseIcon != nullptr) {
            //Use the dest attribute to precisely specify the drawing position (relative to the control's top-left corner)
            UiRect imageRect = iconRect;
            imageRect.Offset(-this->GetRect().left, -this->GetRect().top);
            //Icon is fully visible on mouse hover; otherwise displayed semi-transparently
            int32_t nFade = this->IsHoveredState() ? DUI_NOSET_VALUE : 200;
            std::string imageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'",
                imageRect.left, imageRect.top, imageRect.right, imageRect.bottom);
            this->PaintImage(pRender, pCollapseIcon, imageModify, nFade);
        }
        else {
            PaintCollapseIcon(pRender, iconRect, lineColor);
        }
    }
}

/** Group container / vertical group container / horizontal group container
*/
typedef GroupBoxTemplate<Box>  GroupBox;
typedef GroupBoxTemplate<HBox> GroupHBox;
typedef GroupBoxTemplate<VBox> GroupVBox;

}

#endif // UI_CONTROL_GROUPBOX_H_

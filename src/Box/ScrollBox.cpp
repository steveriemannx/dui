#include "dui/Box/ScrollBox.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Animation/PhysicsAnimation.h"
#include "dui/Core/ControlPtrT.h"
#include "dui/Render/IRender.h"
#include "dui/Render/AutoClip.h"
#include "dui/Core/Window.h"
#include "dui/Core/Keyboard.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/StringUtil.h"

#include <memory>

namespace ui
{
ScrollBox::ScrollBox(Window* pWindow, Layout* pLayout) :
    Box(pWindow, pLayout),
    m_pVScrollBar(),
    m_pHScrollBar(),
    m_scrollVirtualOffset(),
    m_rcScrollBarPadding(),
    m_nVScrollUnitPixels(0),
    m_nHScrollUnitPixels(0),
    m_bHoldEnd(false),
    m_bScrollBarFloat(true),
    m_bVScrollBarAtLeft(false),
    m_bInertiaScroll(true),
    m_inertiaFriction(5.0),
    m_inertiaGain(0.6),
    m_pInertiaPlayer(),
    m_bInertiaScrolling(false)
{
    SetVerScrollUnitPixels(30, true);
    SetHorScrollUnitPixels(30, true);
}

ScrollBox::~ScrollBox()
{
}

std::string ScrollBox::GetType() const { return DUI_CTR_SCROLLBOX; }//ScrollBox

void ScrollBox::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "vscrollbar") {
        EnableScrollBar(StringUtil::IsValueTrue(strValue), GetHScrollBar() != nullptr);
    }
    else if ((strName == "vscrollbar_style") || (strName == "vscrollbarstyle")) {
        EnableScrollBar(true, GetHScrollBar() != nullptr);
        if (GetVScrollBar() != nullptr) {
            GetVScrollBar()->ApplyAttributeList(strValue);
        }
    }
    else if (strName == "vscrollbar_class") {
        EnableScrollBar(true, GetHScrollBar() != nullptr);
        if (GetVScrollBar() != nullptr) {
            GetVScrollBar()->SetClass(strValue);
        }
    }
    else if (strName == "hscrollbar") {
        EnableScrollBar(GetVScrollBar() != nullptr, StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "hscrollbar_style") || (strName == "hscrollbarstyle")) {
        EnableScrollBar(GetVScrollBar() != nullptr, true);
        if (GetHScrollBar() != nullptr) {
            GetHScrollBar()->ApplyAttributeList(strValue);
        }
    }
    else if (strName == "hscrollbar_class") {
        EnableScrollBar(GetVScrollBar() != nullptr, true);
        if (GetHScrollBar() != nullptr) {
            GetHScrollBar()->SetClass(strValue);
        }
    }
    else if ((strName == "scrollbar_padding") || (strName == "scrollbarpadding")) {
        UiPadding rcScrollbarPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcScrollbarPadding);
        SetScrollBarPadding(rcScrollbarPadding, true);
    }
    else if ((strName == "vscroll_unit") || (strName == "vscrollunit")) {
        int32_t iValue = StringUtil::StringToInt32(strValue);
        SetVerScrollUnitPixels(iValue, true);
    }
    else if ((strName == "hscroll_unit") || (strName == "hscrollunit")) {
        int32_t iValue = StringUtil::StringToInt32(strValue);
        SetHorScrollUnitPixels(iValue, true);
    }
    else if ((strName == "scrollbar_float") || (strName == "scrollbarfloat")) {
        SetScrollBarFloat(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "vscrollbar_left") || (strName == "vscrollbarleft")) {
        SetVScrollBarAtLeft(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "hold_end") || (strName == "holdend")) {
        SetHoldEnd(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "inertia_scroll") || (strName == "inertiascroll")) {
        // Whether inertia scrolling is enabled
        SetInertiaScrollEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "inertia_friction") || (strName == "inertiafriction")) {
        // Friction coefficient of inertia scrolling
        SetInertiaScrollParameters(StringUtil::StringToDouble(strValue), m_inertiaGain);
    }
    else if ((strName == "inertia_gain") || (strName == "inertiagain")) {
        // Inertia gain (ratio of extra glide distance)
        SetInertiaScrollParameters(m_inertiaFriction, StringUtil::StringToDouble(strValue));
    }
    else {
        Box::SetAttribute(strName, strValue);
    }
}

void ScrollBox::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiPadding rcScrollbarPadding = GetScrollBarPadding();
    rcScrollbarPadding = Dpi().GetScalePadding(rcScrollbarPadding, nOldDpiScale);
    SetScrollBarPadding(rcScrollbarPadding, false);

    int32_t iValue = GetVerScrollUnitPixels();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetVerScrollUnitPixels(iValue, false);

    iValue = GetHorScrollUnitPixels();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetHorScrollUnitPixels(iValue, false);

    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    }
    if (m_pHScrollBar != nullptr) {
        m_pHScrollBar->ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void ScrollBox::SetPos(UiRect rc)
{
    DoSetPos(rc, false);
}

void ScrollBox::DoSetPos(UiRect rc, bool bScrollProcess)
{
    // Prevent repeated scroll bar state changes under complex layouts from causing excessively deep recursion
    // In normal operation there is at most 1 recursion (internal SetPosInternally does not recurse when bScrollProcess==true);
    // This serves as a safety net, actively aborting when the depth limit is exceeded to avoid stack overflow
    constexpr int32_t kMaxDoSetPosDepth = 8;
    thread_local int32_t s_recursionDepth = 0;
    if (++s_recursionDepth > kMaxDoSetPosDepth) {
        ASSERT(!"ScrollBox::DoSetPos recursion depth exceeded, possible layout loop");
        --s_recursionDepth;
        return;
    }
    struct DepthGuard {
        DepthGuard(int32_t& depth) : m_depth(depth) {}
        ~DepthGuard() { --m_depth; }

        int32_t& m_depth;
    } guard(s_recursionDepth);

    UiSize oldScrollOffset = GetScrollOffset();
    bool bEndDown = false;
    if (IsHoldEnd() && IsVScrollBarValid() && GetScrollRange().cy - GetScrollPos().cy == 0) {
        bEndDown = true;
    }
    SetPosInternally(rc, bScrollProcess);
    if (bEndDown && IsVScrollBarValid()) {
        EndDown(false);
    }

    UiSize newScrollOffset = GetScrollOffset();
    if (newScrollOffset != oldScrollOffset) {
        OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    }
}

bool ScrollBox::IsScrollBoxLayoutByActualAreaSize() const
{
    Layout* pLayout = GetLayout();
    ASSERT(pLayout != nullptr);
    if (pLayout == nullptr) {
        return false;
    }
    return pLayout->LayoutByActualAreaSize();
}

void ScrollBox::SetPosInternally(const UiRect& rc, bool bScrollProcess)
{
    Control::SetPos(rc);    
    bool bArrangedChildren = false;
    UiSize64 requiredSize;
    if (IsScrollBoxLayoutByActualAreaSize()) {
        // In containers that support scroll bars, the layout of stretch-type child controls depends on the target area size; the target area size must be calculated in advance
        requiredSize = CalcRequiredSize(rc, true);// Only calculate the size and position of child controls, without applying them
        if ((requiredSize.cx > 0) && (requiredSize.cy > 0)) {
            int32_t cx = TruncateToInt32(requiredSize.cx);
            int32_t cy = TruncateToInt32(requiredSize.cy);
            if (cx < rc.Width()) {
                cx = rc.Width();
            }
            if (cy < rc.Height()) {
                cy = rc.Height();
            }
            UiRect realRect(rc.left, rc.top, rc.left + cx, rc.top + cy);
            if ((realRect.Width() != rc.Width()) || (realRect.Height() != rc.Height())) {
                requiredSize = CalcRequiredSize(realRect, false); // Calculate and apply the size and position of child controls
                bArrangedChildren = true;
            }
        }
    }
    if (!bArrangedChildren) {
        requiredSize = CalcRequiredSize(rc, false);// Calculate and apply the size and position of child controls
    }

    // requiredSize must subtract padding, consistent with the logic in ProcessVScrollBar/ProcessHScrollBar
    UiPadding rcPadding = GetPadding();
    requiredSize.cy -= ((int64_t)rcPadding.top + rcPadding.bottom);
    requiredSize.cx -= ((int64_t)rcPadding.left + rcPadding.right);
    if (requiredSize.cx < 0) {
        requiredSize.cx = 0;
    }
    if (requiredSize.cy < 0) {
        requiredSize.cy = 0;
    }

    UiRect rcScrollBarPosY;
    int64_t nScrollRangeY = 0;
    bool bShowVScrollBar = NeedShowVScrollBar(rc, requiredSize.cy, rcScrollBarPosY, nScrollRangeY);

    UiRect rcScrollBarPosX;
    int64_t nScrollRangeX = 0;
    bool bShowHScrollBar = NeedShowHScrollBar(rc, requiredSize.cx, rcScrollBarPosX, nScrollRangeX);

    // Determine whether the control position needs to be reset (required when the scroll bar state changes)
    bool bNeedResetPos = false;
    if (m_pVScrollBar != nullptr) {
        if (m_pVScrollBar->IsValid()) {
            if (!bShowVScrollBar) {
                // Scroll bar change: from shown to hidden
                m_pVScrollBar->SetScrollPos(0);
                m_pVScrollBar->SetScrollRange(0);
                bNeedResetPos = true;
            }
        }
        else {
            if (bShowVScrollBar) {
                // Scroll bar change: from hidden to shown
                ASSERT(nScrollRangeY > 0);
                m_pVScrollBar->SetScrollRange(nScrollRangeY);
                m_pVScrollBar->SetScrollPos(0);
                bNeedResetPos = true;
            }
        }
    }
    if (m_pHScrollBar != nullptr) {
        if (m_pHScrollBar->IsValid()) {
            if (!bShowHScrollBar) {
                // Scroll bar change: from shown to hidden
                m_pHScrollBar->SetScrollPos(0);
                m_pHScrollBar->SetScrollRange(0);
                bNeedResetPos = true;
            }
        }
        else {
            if (bShowHScrollBar) {
                // Scroll bar change: from hidden to shown
                ASSERT(nScrollRangeX > 0);
                m_pHScrollBar->SetScrollRange(nScrollRangeX);
                m_pHScrollBar->SetScrollPos(0);
                bNeedResetPos = true;
            }
        }
    }
    if (bNeedResetPos) {
        ASSERT(!bScrollProcess);
    }
    if (bNeedResetPos && !bScrollProcess) {
        // Need to reset the position and size (the actual content area changed because the scroll bar visibility changed)
        DoSetPos(rc, true);
    }
    else {
        bNeedResetPos = false;
        ProcessVScrollBar(rcScrollBarPosY, nScrollRangeY, bShowHScrollBar, bNeedResetPos);
        ProcessHScrollBar(rcScrollBarPosX, nScrollRangeX, bShowVScrollBar, bNeedResetPos);
        if (bNeedResetPos) {
            ASSERT(!bScrollProcess);
        }
        if (bNeedResetPos && !bScrollProcess) {
            DoSetPos(rc, true);
        }
    }
}

UiSize64 ScrollBox::CalcRequiredSize(const UiRect& rc, bool bEstimateOnly)
{
    return DoArrangeChildren(rc, bEstimateOnly);
}

UiSize64 ScrollBox::DoArrangeChildren(const UiRect& rc, bool bEstimateOnly)
{
    UiSize64 requiredSize;
    if (m_items.empty()) {
        return requiredSize;
    }
    UiRect childSize = rc;
    if (!m_bScrollBarFloat && (m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid()) {
        // Subtract the vertical scroll bar width from the target area
        if (m_bVScrollBarAtLeft) {
            ASSERT(m_pVScrollBar->GetFixedWidth().GetInt32() > 0);
            childSize.left += m_pVScrollBar->GetFixedWidth().GetInt32();
        }
        else {
            ASSERT(m_pVScrollBar->GetFixedWidth().GetInt32() > 0);
            childSize.right -= m_pVScrollBar->GetFixedWidth().GetInt32();
        }
    }
    if (!m_bScrollBarFloat && (m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid()) {
        // Subtract the horizontal scroll bar height from the target area
        ASSERT(m_pHScrollBar->GetFixedHeight().GetInt32() > 0);
        childSize.bottom -= m_pHScrollBar->GetFixedHeight().GetInt32();
    }
    childSize.Validate();

    // Lay out child controls within the target area (adjusting their positions and sizes)
    requiredSize = GetLayout()->ArrangeChildren(m_items, childSize, bEstimateOnly);
    return requiredSize;
}

bool ScrollBox::NeedShowVScrollBar(UiRect rcBox, int64_t cyRequired,
                                   UiRect& rcScrollBarPos, int64_t& nScrollRange) const
{
    rcScrollBarPos.Clear();
    nScrollRange = 0;
    if (m_pVScrollBar == nullptr) {
        return false;
    }

    rcScrollBarPos = rcBox;
    rcScrollBarPos.Deflate(m_rcScrollBarPadding);
    rcBox.Deflate(GetPadding());
    rcBox.Validate();

    int32_t nHeight = rcBox.Height();
    const int64_t cyScroll = std::max(cyRequired - nHeight, (int64_t)0);
    if (cyScroll > 0) {
        nScrollRange = cyScroll;
    }
    return nScrollRange > 0;
}

void ScrollBox::ProcessVScrollBar(UiRect rcScrollBarPos, int64_t nScrollRange, bool bShowHScrollBar, bool& bNeedResetPos)
{
    if ((m_pVScrollBar == nullptr) || !m_pVScrollBar->IsValid() || (nScrollRange <= 0)) {
        return;
    }

    int32_t nHScrollbarHeight = 0; // Height of the horizontal scroll bar
    if ((m_pHScrollBar != nullptr) && bShowHScrollBar) {
        // The bottom of the vertical scroll bar must reach the bottom of the container
        nHScrollbarHeight = m_pHScrollBar->GetFixedHeight().GetInt32();
    }
    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->SetHScrollbarHeight(nHScrollbarHeight);
    }

    if (m_bVScrollBarAtLeft) {
        ASSERT(m_pVScrollBar->GetFixedWidth().GetInt32() > 0);
        UiRect rcVerScrollBarPos(rcScrollBarPos.left, 
                                 rcScrollBarPos.top, 
                                 rcScrollBarPos.left + m_pVScrollBar->GetFixedWidth().GetInt32(),
                                 rcScrollBarPos.bottom);
        m_pVScrollBar->SetPos(rcVerScrollBarPos);
    }
    else {
        ASSERT(m_pVScrollBar->GetFixedWidth().GetInt32() > 0);
        UiRect rcVerScrollBarPos(rcScrollBarPos.right - m_pVScrollBar->GetFixedWidth().GetInt32(),
                                    rcScrollBarPos.top, 
                                    rcScrollBarPos.right, 
                                    rcScrollBarPos.bottom);
        m_pVScrollBar->SetPos(rcVerScrollBarPos);
    }

    if( m_pVScrollBar->GetScrollRange() != nScrollRange) {
        int64_t iScrollPos = m_pVScrollBar->GetScrollPos();
        m_pVScrollBar->SetScrollRange(nScrollRange);
        if( !m_pVScrollBar->IsValid() ) {
            m_pVScrollBar->SetScrollPos(0);
        }

        if( iScrollPos > m_pVScrollBar->GetScrollPos() ) {
            bNeedResetPos = true;
        }
    }
}

bool ScrollBox::NeedShowHScrollBar(UiRect rcBox, int64_t cxRequired,
                                   UiRect& rcScrollBarPos, int64_t& nScrollRange) const
{
    rcScrollBarPos.Clear();
    nScrollRange = 0;
    if (m_pHScrollBar == nullptr) {
        return false;
    }
    rcScrollBarPos = rcBox;
    rcScrollBarPos.Deflate(m_rcScrollBarPadding);
    rcBox.Deflate(GetPadding());
    rcBox.Validate();

    int32_t nWidth = rcBox.Width();
    const int64_t cxScroll = std::max(cxRequired - nWidth, (int64_t)0);
    if (cxScroll > 0) {
        nScrollRange = cxScroll;
    }
    return nScrollRange > 0;
}

void ScrollBox::ProcessHScrollBar(UiRect rcScrollBarPos, int64_t nScrollRange, bool bShowVScrollBar, bool& bNeedResetPos)
{
    if ((m_pHScrollBar == nullptr) || !m_pHScrollBar->IsValid() || (nScrollRange <= 0)) {
        return;
    }

    // Vertical scroll bar position: the horizontal scroll bar must not overlap the vertical scroll bar
    if ((m_pVScrollBar != nullptr) && bShowVScrollBar) {
        int32_t nVScrollBarWidth = m_pVScrollBar->GetFixedWidth().GetInt32();
        if (nVScrollBarWidth > 0) {
            if (m_bVScrollBarAtLeft) {
                rcScrollBarPos.left += nVScrollBarWidth;
            }
            else {
                rcScrollBarPos.right -= nVScrollBarWidth;
            }
            rcScrollBarPos.Validate();
        }
    }
    
    ASSERT(m_pHScrollBar->GetFixedHeight().GetInt32() > 0);
    UiRect rcVerScrollBarPos(rcScrollBarPos.left, 
                             rcScrollBarPos.bottom - m_pHScrollBar->GetFixedHeight().GetInt32(),
                             rcScrollBarPos.right, 
                             rcScrollBarPos.bottom);
    m_pHScrollBar->SetPos(rcVerScrollBarPos);

    if (m_pHScrollBar->GetScrollRange() != nScrollRange) {
        int64_t iScrollPos = m_pHScrollBar->GetScrollPos();
        m_pHScrollBar->SetScrollRange(nScrollRange);
        if (!m_pHScrollBar->IsValid()) {
            m_pHScrollBar->SetScrollPos(0);
        }

        if (iScrollPos > m_pHScrollBar->GetScrollPos()) {
            bNeedResetPos = true;
        }
    }
}

void ScrollBox::HandleEvent(const EventArgs& msg)
{
    if (IsDisabledEvents(msg)) {
        // If it is a mouse or keyboard message and the control is disabled, forward it to the parent control
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }
    if( (m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid() && m_pVScrollBar->IsEnabled() ) {
        if(msg.eventType == kEventKeyDown ) {
            switch(msg.vkCode ) {
            case kVK_DOWN:
                LineDown();
                return;
            case kVK_UP:
                LineUp();
                return;
            case kVK_NEXT:
                PageDown();
                return;
            case kVK_PRIOR:
                PageUp();
                return;
            case kVK_HOME:
                HomeUp();
                return;
            case kVK_END:
                EndDown();
                return;
            default:
                break;
            }
        }
        else if(msg.eventType == kEventMouseWheel ) {
            int32_t deltaValue = msg.eventData;
            if (msg.lParam != 0) {
                // Normal scrolling
                if (m_bInertiaScroll && PhysicsAnimation::IsEnabled()) {
                    // Inertia scrolling: first scroll by the wheel distance, then add a glide that decays with friction
                    const int32_t nWheelDistance = abs(deltaValue);
                    if (deltaValue > 0) {
                        LineUp(nWheelDistance);
                    }
                    else {
                        LineDown(nWheelDistance);
                    }
                    StartInertiaScroll((deltaValue > 0) ? -1 : 1, nWheelDistance);
                }
                else if (deltaValue > 0) {
                    LineUp(abs(deltaValue));
                }
                else {
                    LineDown(abs(deltaValue));
                }
            }
            else {
                // Scroll strictly according to the passed-in value
                if (deltaValue > 0) {
                    TouchUp(abs(deltaValue));
                }
                else {
                    TouchDown(abs(deltaValue));
                }
            }
            return;
        }        
    }
    else if( (m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid() && m_pHScrollBar->IsEnabled() ) {
        if(msg.eventType == kEventKeyDown ) {
            switch(msg.vkCode ) {
            case kVK_DOWN:
                LineRight();
                return;
            case kVK_UP:
                LineLeft();
                return;
            case kVK_NEXT:
                PageRight();
                return;
            case kVK_PRIOR:
                PageLeft();
                return;
            case kVK_HOME:
                HomeLeft();
                return;
            case kVK_END:
                EndRight();
                return;
            default:
                break;
            }
        }
        else if(msg.eventType == kEventMouseWheel )    {
            int32_t deltaValue = msg.eventData;
            if (deltaValue > 0 ) {
                LineLeft();
                return;
            }
            else {
                LineRight();
                return;
            }
        }
    }
        
    Box::HandleEvent(msg);
}

bool ScrollBox::MouseEnter(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseEnter(msg);
    if (IsHotState() && (m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid() && m_pVScrollBar->IsEnabled()) {
        if (m_pVScrollBar->IsAutoHideScroll()) {
            m_pVScrollBar->SetFadeVisible(true);
        }
    }
    if (IsHotState() && (m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid() && m_pHScrollBar->IsEnabled()) {
        if (m_pHScrollBar->IsAutoHideScroll()) {
            m_pHScrollBar->SetFadeVisible(true);
        }
    }
    return bRet;
}

bool ScrollBox::MouseLeave(const EventArgs& msg)
{
    bool bRet = BaseClass::MouseLeave(msg);
    if (!IsHotState() && (m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid() && m_pVScrollBar->IsEnabled()) {
        if ((m_pVScrollBar->GetThumbState() == kControlStateNormal) && 
             m_pVScrollBar->IsAutoHideScroll()) {
            Control* pNewHover = nullptr;
            if (GetWindow() != nullptr) {
                pNewHover = GetWindow()->GetHoverControl();
            }
            if (pNewHover != m_pVScrollBar.get()) {
                m_pVScrollBar->SetFadeVisible(false);
            }
        }
    }
    if (!IsHotState() && (m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid() && m_pHScrollBar->IsEnabled()) {
        if ((m_pHScrollBar->GetThumbState() == kControlStateNormal) && 
             m_pHScrollBar->IsAutoHideScroll()) {
            Control* pNewHover = nullptr;
            if (GetWindow() != nullptr) {
                pNewHover = GetWindow()->GetHoverControl();
            }
            if (pNewHover != m_pHScrollBar.get()) {
                m_pHScrollBar->SetFadeVisible(false);
            }
        }
    }
    return bRet;
}

void ScrollBox::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    std::vector<Control*> delayItems;
    // These values do not change during painting; hoist them out of the loop to avoid recomputing for each child control
    const UiSize scrollPos = GetScrollOffset();
    const UiRect rcBoxPaint = GetPosWithoutPadding();
    const UiPoint renderOffset = GetRenderOffset();
    for (Control* pControl : m_items) {
        if (pControl == nullptr) {
            continue;
        }
        if (!pControl->IsVisible()) {
            continue;
        }
        if (pControl->GetPaintOrder() != 0) {
            // A paint order is set, add to the deferred paint list
            delayItems.push_back(pControl);
            continue;
        }
        UiRect rcNewPaint = rcBoxPaint;
        AutoClip alphaClip(pRender, rcNewPaint, IsClip());
        rcNewPaint.Offset(scrollPos.cx, scrollPos.cy);
        rcNewPaint.Offset(renderOffset.x, renderOffset.y);

        UiPoint ptOffset(scrollPos.cx, scrollPos.cy);
        UiPoint ptOldOrg = pRender->OffsetWindowOrg(ptOffset);
        pControl->AlphaPaint(pRender, rcNewPaint);
        pRender->SetWindowOrg(ptOldOrg);
    }

    if (!delayItems.empty()) {
        std::sort(delayItems.begin(), delayItems.end(), [](const Control* a, const Control* b) {
            return a->GetPaintOrder() < b->GetPaintOrder();
            });
        // Paint the deferred controls
        for (auto pControl : delayItems) {
            if (pControl == nullptr) {
                continue;
            }
            UiRect rcNewPaint = rcBoxPaint;
            AutoClip alphaClip(pRender, rcNewPaint, IsClip());
            rcNewPaint.Offset(scrollPos.cx, scrollPos.cy);
            rcNewPaint.Offset(renderOffset.x, renderOffset.y);

            UiPoint ptOffset(scrollPos.cx, scrollPos.cy);
            UiPoint ptOldOrg = pRender->OffsetWindowOrg(ptOffset);
            pControl->AlphaPaint(pRender, rcNewPaint);
            pRender->SetWindowOrg(ptOldOrg);
        }
    }

    if( (m_pHScrollBar != nullptr) && m_pHScrollBar->IsVisible()) {
        m_pHScrollBar->AlphaPaint(pRender, rcPaint);
    }
        
    if( (m_pVScrollBar != nullptr) && m_pVScrollBar->IsVisible()) {
        m_pVScrollBar->AlphaPaint(pRender, rcPaint);
    }
}

void ScrollBox::OnSetMouseEnabled(bool bChanged)
{
    BaseClass::OnSetMouseEnabled(bChanged);
    bool bEnabled = IsEnabled();
    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->SetMouseEnabled(bEnabled);
    }
    if (m_pHScrollBar != nullptr) {
        m_pHScrollBar->SetMouseEnabled(bEnabled);
    }
}

void ScrollBox::SetParent(Box* pParent)
{
    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->SetParent(this);
    }
    if (m_pHScrollBar != nullptr) {
        m_pHScrollBar->SetParent(this);
    }
    Box::SetParent(pParent);
}

void ScrollBox::SetWindow(Window* pWindow)
{
    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->SetWindow(pWindow);
    }
    if (m_pHScrollBar != nullptr) {
        m_pHScrollBar->SetWindow(pWindow);
    }
    Box::SetWindow(pWindow);
}

Control* ScrollBox::FindControl(FINDCONTROLPROC Proc, void* pProcData,
                                uint32_t uFlags, const UiPoint& ptMouse,
                                const UiPoint& scrollPos)
{
    // ptMouse: coordinates already adapted to the container itself
    // scrollPos: the current container's scroll bar offset
    if ((uFlags & UIFIND_VISIBLE) != 0 && !IsVisible()) {
        return nullptr;
    }
    if ((uFlags & UIFIND_ENABLED) != 0 && !IsEnabled()) {
        return nullptr;
    }
    UiPoint boxPt(ptMouse);
    boxPt.Offset(scrollPos);
#ifdef _DEBUG
    if (((uFlags & UIFIND_HITTEST) != 0) && ((uFlags & UIFIND_DRAG_DROP) == 0) && (pProcData != nullptr)) {
        if (!IsFloat()) {
            UiPoint ptOrg(*(UiPoint*)pProcData);
            ptOrg.Offset(GetScrollOffsetInScrollBox());
            ASSERT(ptOrg == boxPt);
        }
    }
#endif // _DEBUG
    if ((uFlags & UIFIND_HITTEST) != 0) {
        if (!GetRect().ContainsPt(boxPt)) {
            return nullptr;
        }
        if (!IsMouseChildEnabled() && ((uFlags & UIFIND_TOOLTIP) == 0)) {
            Control* pResult = nullptr;
            if (m_pVScrollBar != nullptr) {
                pResult = m_pVScrollBar->FindControl(Proc, pProcData, uFlags, boxPt);
            }
            if ((pResult == nullptr) && (m_pHScrollBar != nullptr)) {
                pResult = m_pHScrollBar->FindControl(Proc, pProcData, uFlags, boxPt);
            }
            if (pResult == nullptr) {
                pResult = Control::FindControl(Proc, pProcData, uFlags, boxPt);
            }
            return pResult;
        }
    }

    Control* pResult = nullptr;
    if (m_pVScrollBar != nullptr) {
        pResult = m_pVScrollBar->FindControl(Proc, pProcData, uFlags, boxPt);
    }
    if ((pResult == nullptr) && (m_pHScrollBar != nullptr)) {
        pResult = m_pHScrollBar->FindControl(Proc, pProcData, uFlags, boxPt);
    }
    if (pResult != nullptr) {
        return pResult;
    }

    UiSize boxScrollOffset = GetScrollOffset();
    UiPoint boxScrollPos(boxScrollOffset.cx, boxScrollOffset.cy);
    return FindControlInItems(m_items, Proc, pProcData, uFlags, boxPt, boxScrollPos);
}

UiSize64 ScrollBox::GetScrollPos() const
{
    UiSize64 sz;
    if ((m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid()) {
        sz.cy = m_pVScrollBar->GetScrollPos();
    }
    if ((m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid()) {
        sz.cx = m_pHScrollBar->GetScrollPos();
    }
    return sz;
}

UiSize64 ScrollBox::GetScrollRange() const
{
    UiSize64 sz;
    if ((m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid()) {
        sz.cy = m_pVScrollBar->GetScrollRange();
    }
    if ((m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid()) {
        sz.cx = m_pHScrollBar->GetScrollRange();
    }
    return sz;
}

void ScrollBox::SetScrollPos(UiSize64 szPos)
{
    if (!m_bInertiaScrolling) {
        // When the scroll position is changed externally, stop any ongoing inertia scrolling first to avoid competing with it
        StopInertiaScroll();
    }
    UiSize oldScrollOffset = GetScrollOffset();
    if (szPos.cy < 0) {
        szPos.cy = 0;     
    }
    else if (szPos.cy > GetScrollRange().cy) {
        szPos.cy = GetScrollRange().cy;
    }

    int64_t cxOffset = 0;
    int64_t cyOffset = 0;
    if( (m_pVScrollBar != nullptr) && m_pVScrollBar->IsValid() ) {
        int64_t iLastScrollPos = m_pVScrollBar->GetScrollPos();
        m_pVScrollBar->SetScrollPos(szPos.cy);
        cyOffset = m_pVScrollBar->GetScrollPos() - iLastScrollPos;
    }

    if( (m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid() ) {
        int64_t iLastScrollPos = m_pHScrollBar->GetScrollPos();
        m_pHScrollBar->SetScrollPos(szPos.cx);
        cxOffset = m_pHScrollBar->GetScrollPos() - iLastScrollPos;
    }

    if (cxOffset == 0 && cyOffset == 0) {
        return;
    }
    UiSize newScrollOffset = GetScrollOffset();
    if (newScrollOffset != oldScrollOffset) {
        OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    }

    Invalidate();
    SendEvent(kEventScrollPosChanged, (cyOffset == 0) ? 0 : 1, (cxOffset == 0) ? 0 : 1);
}

void ScrollBox::SetScrollPosY(int64_t y)
{
    UiSize64 scrollPos = GetScrollPos();
    scrollPos.cy = y;
    SetScrollPos(scrollPos);
}

void ScrollBox::SetScrollPosX(int64_t x)
{
    UiSize64 scrollPos = GetScrollPos();
    scrollPos.cx = x;
    SetScrollPos(scrollPos);
}

void ScrollBox::LineUp(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cy <= 0) {
        return;
    }
    if (deltaValue <= 0) {
        deltaValue = DUI_NOSET_VALUE;
    }

    int32_t cyLine = GetVerScrollUnitPixels();
    if (deltaValue != DUI_NOSET_VALUE) {
        cyLine = deltaValue;
    }
    scrollPos.cy -= cyLine;
    if (scrollPos.cy < 0) {
        scrollPos.cy = 0;
    }
    SetScrollPos(scrollPos);
}

void ScrollBox::LineDown(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cy >= GetScrollRange().cy) {
        return;
    }
    if (deltaValue <= 0) {
        deltaValue = DUI_NOSET_VALUE;
    }

    int32_t cyLine = GetVerScrollUnitPixels();
    if (deltaValue != DUI_NOSET_VALUE) {
        cyLine = deltaValue;
    }

    scrollPos.cy += cyLine;
    if (scrollPos.cy < 0) {
        scrollPos.cy = 0;
    }
    SetScrollPos(scrollPos);
}

void ScrollBox::LineLeft(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cx <= 0) {
        return;
    }
    if (deltaValue <= 0) {
        deltaValue = DUI_NOSET_VALUE;
    }

    int32_t cxLine = GetHorScrollUnitPixels();
    if (deltaValue != DUI_NOSET_VALUE) {
        cxLine = deltaValue;
    }
    scrollPos.cx -= cxLine;
    if (scrollPos.cx < 0) {
        scrollPos.cx = 0;
    }
    SetScrollPos(scrollPos);
}

void ScrollBox::LineRight(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cx >= GetScrollRange().cx) {
        return;
    }
    if (deltaValue <= 0) {
        deltaValue = DUI_NOSET_VALUE;
    }

    int32_t cxLine = GetHorScrollUnitPixels();
    if (deltaValue != DUI_NOSET_VALUE) {
        cxLine = deltaValue;
    }

    scrollPos.cx += cxLine;
    if (scrollPos.cx > GetScrollRange().cx) {
        scrollPos.cx = GetScrollRange().cx;
    }
    SetScrollPos(scrollPos);
}

void ScrollBox::PageUp()
{
    UiPadding rcPadding = GetPadding();
    UiSize64 sz = GetScrollPos();
    int iOffset = GetRect().bottom - GetRect().top - rcPadding.top - rcPadding.bottom;
    if (m_pHScrollBar && m_pHScrollBar->IsValid()) {
        ASSERT(m_pHScrollBar->GetFixedHeight().GetInt32() > 0);
        iOffset -= m_pHScrollBar->GetFixedHeight().GetInt32();
    }
    sz.cy -= iOffset;
    SetScrollPos(sz);
}

void ScrollBox::PageDown()
{
    UiPadding rcPadding = GetPadding();
    UiSize64 sz = GetScrollPos();
    int iOffset = GetRect().bottom - GetRect().top - rcPadding.top - rcPadding.bottom;
    if ((m_pHScrollBar != nullptr) && m_pHScrollBar->IsValid()) {
        ASSERT(m_pHScrollBar->GetFixedHeight().GetInt32() > 0);
        iOffset -= m_pHScrollBar->GetFixedHeight().GetInt32();
    }
    sz.cy += iOffset;
    SetScrollPos(sz);
}

void ScrollBox::HomeUp()
{
    UiSize64 sz = GetScrollPos();
    sz.cy = 0;
    SetScrollPos(sz);
}

void ScrollBox::EndDown(bool arrange)
{
    if (arrange) {
        SetPosInternally(GetPos(), false);
    }
    UiSize64 sz = GetScrollPos();
    sz.cy = GetScrollRange().cy;
    SetScrollPos(sz);
}

void ScrollBox::PageLeft()
{
    UiPadding rcPadding = GetPadding();
    UiSize64 sz = GetScrollPos();
    int iOffset = GetRect().right - GetRect().left - rcPadding.left - rcPadding.right;
    //if( m_pVScrollBar && m_pVScrollBar->IsValid() ) iOffset -= m_pVScrollBar->GetFixedWidth();
    sz.cx -= iOffset;
    SetScrollPos(sz);
}

void ScrollBox::PageRight()
{
    UiPadding rcPadding = GetPadding();
    UiSize64 sz = GetScrollPos();
    int iOffset = GetRect().right - GetRect().left - rcPadding.left - rcPadding.right;
    //if( m_pVScrollBar && m_pVScrollBar->IsValid() ) iOffset -= m_pVScrollBar->GetFixedWidth();
    sz.cx += iOffset;
    SetScrollPos(sz);
}

void ScrollBox::HomeLeft()
{
    UiSize64 sz = GetScrollPos();
    sz.cx = 0;
    SetScrollPos(sz);
}

void ScrollBox::EndRight()
{
    UiSize64 sz = GetScrollPos();
    sz.cx = GetScrollRange().cx;
    SetScrollPos(sz);
}

void ScrollBox::TouchUp(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cy <= 0) {
        return;
    }

    scrollPos.cy = scrollPos.cy - deltaValue;
    SetScrollPos(scrollPos);
}

void ScrollBox::TouchDown(int32_t deltaValue)
{
    UiSize64 scrollPos = GetScrollPos();
    if (scrollPos.cy >= GetScrollRange().cy) {
        return;
    }

    scrollPos.cy = scrollPos.cy + deltaValue;
    SetScrollPos(scrollPos);
}

void ScrollBox::EnableScrollBar(bool bEnableVertical, bool bEnableHorizontal)
{
    if( bEnableVertical && (m_pVScrollBar == nullptr) ) {
        m_pVScrollBar = std::make_unique<ScrollBar>(GetWindow());
        m_pVScrollBar->SetVisible(false);
        m_pVScrollBar->SetScrollRange(0);
        m_pVScrollBar->SetOwner(this);
        m_pVScrollBar->SetClass("vscrollbar");
    }
    else if( !bEnableVertical && (m_pVScrollBar != nullptr) ) {
        m_pVScrollBar.reset();
    }

    if( bEnableHorizontal && (m_pHScrollBar == nullptr)) {
        m_pHScrollBar = std::make_unique<ScrollBar>(GetWindow());
        m_pHScrollBar->SetVisible(false);
        m_pHScrollBar->SetScrollRange(0);
        m_pHScrollBar->SetHorizontal(true);
        m_pHScrollBar->SetOwner(this);
        m_pHScrollBar->SetClass("hscrollbar");
    }
    else if( !bEnableHorizontal && (m_pHScrollBar != nullptr)) {
        m_pHScrollBar.reset();
    }

    Arrange();
}

ScrollBar* ScrollBox::GetVScrollBar() const
{
    return m_pVScrollBar.get();
}

ScrollBar* ScrollBox::GetHScrollBar() const
{
    return m_pHScrollBar.get();
}

bool ScrollBox::IsVScrollBarValid() const
{
    if (m_pVScrollBar != nullptr) {
        return m_pVScrollBar->IsValid();
    }
    return false;
}

bool ScrollBox::IsHScrollBarValid() const
{
    if (m_pHScrollBar != nullptr) {
        return m_pHScrollBar->IsValid();
    }
    return false;
}

bool ScrollBox::IsAtEnd() const
{
    return GetScrollRange().cy <= GetScrollPos().cy;
}

bool ScrollBox::IsHoldEnd() const
{
    return m_bHoldEnd;
}

void ScrollBox::SetHoldEnd(bool bHoldEnd)
{
    m_bHoldEnd = bHoldEnd;
}

int32_t ScrollBox::GetVerScrollUnitPixels() const
{
    return m_nVScrollUnitPixels;
}

void ScrollBox::SetVerScrollUnitPixels(int32_t nUnitPixels, bool bNeedDpiScale)
{
    if (nUnitPixels < 0) {
        nUnitPixels = 30;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nUnitPixels);
    }
    m_nVScrollUnitPixels = nUnitPixels;
}

int32_t ScrollBox::GetHorScrollUnitPixels() const
{
    return m_nHScrollUnitPixels;
}

void ScrollBox::SetHorScrollUnitPixels(int32_t nUnitPixels, bool bNeedDpiScale)
{
    if (nUnitPixels < 0) {
        nUnitPixels = 30;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nUnitPixels);
    }
    m_nHScrollUnitPixels = nUnitPixels;
}

void ScrollBox::SetInertiaScrollEnabled(bool bEnabled)
{
    if (m_bInertiaScroll == bEnabled) {
        return;
    }
    m_bInertiaScroll = bEnabled;
    if (!m_bInertiaScroll) {
        StopInertiaScroll();
    }
}

bool ScrollBox::IsInertiaScrollEnabled() const
{
    return m_bInertiaScroll;
}

void ScrollBox::SetInertiaScrollParameters(double friction, double gain)
{
    m_inertiaFriction = (friction > 0.0) ? friction : m_inertiaFriction;
    m_inertiaGain = (gain >= 0.0) ? gain : m_inertiaGain;
}

void ScrollBox::StartInertiaScroll(int32_t nDirection, int32_t nWheelDistance)
{
    if (!m_bInertiaScroll || !PhysicsAnimation::IsEnabled()) {
        return;
    }
    const int64_t nScrollRange = GetScrollRange().cy;
    if (nScrollRange <= 0) {
        return;
    }
    if (nScrollRange > INT32_MAX) {
        // The inertia animation player uses int32_t values; disable inertia scrolling when the scroll range exceeds it to avoid overflow
        return;
    }
    const int64_t nCurrentPos = GetScrollPos().cy;
    if ((nDirection < 0) && (nCurrentPos <= 0)) {
        // Already at the top, no need to glide upward
        return;
    }
    if ((nDirection > 0) && (nCurrentPos >= nScrollRange)) {
        // Already at the bottom, no need to glide downward
        return;
    }
    // Extra glide distance = wheel distance * inertia gain; total inertia distance = initial velocity / friction coefficient
    double nExtraDistance = static_cast<double>(nWheelDistance) * m_inertiaGain;
    if (nExtraDistance < 1.0) {
        nExtraDistance = 1.0;
    }
    double nVelocity = nExtraDistance * m_inertiaFriction;
    if (nDirection < 0) {
        nVelocity = -nVelocity;
    }

    if (m_pInertiaPlayer == nullptr) {
        m_pInertiaPlayer = std::make_unique<AnimationPlayer>();
        m_pInertiaPlayer->SetAnimationType(AnimationType::kAnimationNone);
        m_pInertiaPlayer->SetPhysicsType(AnimationPhysicsType::kInertia);
        m_pInertiaPlayer->SetFrameIntervalMillSeconds(16);
        ControlPtrT<ScrollBox> pScrollBox(this);
        m_pInertiaPlayer->SetPlayCallback([pScrollBox](int32_t nNewValue) {
            if (pScrollBox == nullptr) {
                return;
            }
            // Do not stop the animation itself while applying inertia scrolling
            pScrollBox->m_bInertiaScrolling = true;
            pScrollBox->SetScrollPosY(static_cast<int64_t>(nNewValue));
            pScrollBox->m_bInertiaScrolling = false;
        });
    }
    // Restart the glide from the current position on every wheel event (the latest velocity wins during continuous scrolling)
    m_pInertiaPlayer->Stop();
    m_pInertiaPlayer->SetStartValue(static_cast<int32_t>(nCurrentPos));
    m_pInertiaPlayer->SetEndValue(static_cast<int32_t>(nCurrentPos));
    m_pInertiaPlayer->SetInertiaParameters(nVelocity, m_inertiaFriction);
    m_pInertiaPlayer->SetInertiaValueRange(0, static_cast<int32_t>(nScrollRange));
    m_pInertiaPlayer->SetTotalMillSeconds(1200);
    m_pInertiaPlayer->Start();
}

void ScrollBox::StopInertiaScroll()
{
    if (m_pInertiaPlayer != nullptr) {
        m_pInertiaPlayer->Stop();
    }
}

bool ScrollBox::GetScrollBarFloat() const
{
    return m_bScrollBarFloat;
}

void ScrollBox::SetScrollBarFloat(bool bScrollBarFloat)
{
    m_bScrollBarFloat = bScrollBarFloat;
}

bool ScrollBox::IsVScrollBarAtLeft() const
{
    return m_bVScrollBarAtLeft;
}

void ScrollBox::SetVScrollBarAtLeft(bool bAtLeft)
{
    m_bVScrollBarAtLeft = bAtLeft;
}

const UiPadding& ScrollBox::GetScrollBarPadding() const
{
    return m_rcScrollBarPadding;
}

void ScrollBox::SetScrollBarPadding(UiPadding rcScrollBarPadding, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScalePadding(rcScrollBarPadding);
    }
    m_rcScrollBarPadding = rcScrollBarPadding;
}

void ScrollBox::ClearImageCache()
{
    BaseClass::ClearImageCache();

    if (m_pHScrollBar != nullptr) {
        m_pHScrollBar->ClearImageCache();
    }
    if (m_pVScrollBar != nullptr) {
        m_pVScrollBar->ClearImageCache();
    }
}

UiSize ScrollBox::GetScrollOffsetForChild(const PlaceHolder* /*pChild*/) const
{
    // Default: the coordinate space of all child controls is translated by this container's scroll offset
    return GetScrollOffset();
}

UiSize64 ScrollBox::GetScrollOffset64ForChild(const PlaceHolder* /*pChild*/) const
{
    // Default: the coordinate space of all child controls is translated by this container's scroll offset
    return GetScrollOffset64();
}

UiSize ScrollBox::GetScrollOffset() const
{
    // The virtual scroll position was introduced because UiRect uses 32-bit integers and cannot support very large virtual lists (tens of millions of items or more)
    UiSize64 scrollPos = GetScrollPos();
    UiSize64 scrollVirtualOffset = GetScrollVirtualOffset();
    int64_t scrollPosX = scrollPos.cx - scrollVirtualOffset.cx;
    int64_t scrollPosY = scrollPos.cy - scrollVirtualOffset.cy;

    UiSize realcrollPos;
    realcrollPos.cx = TruncateToInt32(scrollPosX);
    realcrollPos.cy = TruncateToInt32(scrollPosY);
    return realcrollPos;
}

UiSize64 ScrollBox::GetScrollOffset64() const
{
    // The virtual scroll position was introduced because UiRect uses 32-bit integers and cannot support very large virtual lists (tens of millions of items or more)
    UiSize64 scrollPos = GetScrollPos();
    UiSize64 scrollVirtualOffset = GetScrollVirtualOffset();
    scrollPos.cx -= scrollVirtualOffset.cx;
    scrollPos.cy -= scrollVirtualOffset.cy;
    return scrollPos;
}

const UiSize64& ScrollBox::GetScrollVirtualOffset() const
{
    return m_scrollVirtualOffset;
}

void ScrollBox::SetScrollVirtualOffset(const UiSize64& szOffset)
{
    UiSize oldScrollOffset = GetScrollOffset();
    ASSERT(szOffset.cx >= 0);
    ASSERT(szOffset.cy >= 0);
    if ((szOffset.cx >= 0) && (szOffset.cy >= 0)) {
        m_scrollVirtualOffset = szOffset;
    }
    UiSize newScrollOffset = GetScrollOffset();
    if (newScrollOffset != oldScrollOffset) {
        OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    }
}

void ScrollBox::SetScrollVirtualOffsetY(int64_t yOffset)
{
    UiSize oldScrollOffset = GetScrollOffset();
    ASSERT(yOffset >= 0);
    if (yOffset >= 0) {
        m_scrollVirtualOffset.cy = yOffset;
    }
    UiSize newScrollOffset = GetScrollOffset();
    if (newScrollOffset != oldScrollOffset) {
        OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    }
}

void ScrollBox::SetScrollVirtualOffsetX(int64_t xOffset)
{
    UiSize oldScrollOffset = GetScrollOffset();
    ASSERT(xOffset >= 0);
    if (xOffset >= 0) {
        m_scrollVirtualOffset.cx = xOffset;
    }
    UiSize newScrollOffset = GetScrollOffset();
    if (newScrollOffset != oldScrollOffset) {
        OnScrollOffsetChanged(oldScrollOffset, newScrollOffset);
    }
}

} // namespace ui

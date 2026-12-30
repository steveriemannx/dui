#include "dui/Core/ScrollBar.h"
#include "dui/Box/ScrollBox.h"
#include "dui/Core/Window.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{

ScrollBar::ScrollBar(Window* pWindow) :
    Control(pWindow),
    m_bHorizontal(false),
    m_bShowButton1(true),
    m_bShowButton2(true),
    m_bAutoHide(true),
    m_nRange(100),
    m_nScrollPos(0),
    m_nLineSize(8),
    m_nThumbMinLength(30),
    m_nLastScrollPos(0),
    m_nLastScrollOffset(0),
    m_nScrollRepeatDelay(0),
    m_nHScrollbarHeight(0),
    m_pOwner(nullptr),
    m_ptLastMouse({ 0, 0 }),
    m_rcButton1(0, 0, 0, 0),
    m_rcButton2(0, 0, 0, 0),
    m_rcThumb(0, 0, 0, 0),
    m_uButton1State(kControlStateNormal),
    m_uButton2State(kControlStateNormal),
    m_uThumbState(kControlStateNormal),
    m_sImageModify(),
    m_bkStateImage(),
    m_button1StateImage(),
    m_button2StateImage(),
    m_thumbStateImage(),
    m_railStateImage(),
    m_weakFlagOwner()
{
    m_bkStateImage = std::make_unique<StateImage>();
    m_button1StateImage = std::make_unique<StateImage>();
    m_button2StateImage = std::make_unique<StateImage>();
    m_thumbStateImage = std::make_unique<StateImage>();
    m_railStateImage = std::make_unique<StateImage>();

    m_bkStateImage->SetControl(this);
    m_thumbStateImage->SetControl(this);

    SetFixedWidth(UiFixedInt(DEFAULT_SCROLLBAR_SIZE), false, false);
    SetFixedHeight(UiFixedInt(0), true, false);
    m_ptLastMouse.x = 0;
    m_ptLastMouse.y = 0;
    SetFloat(true);
}

ScrollBox* ScrollBar::GetOwner() const
{
    return m_pOwner;
}

void ScrollBar::SetOwner(ScrollBox* pOwner)
{
    m_pOwner = pOwner;
}

std::string ScrollBar::GetType() const { return DUI_CTR_SCROLLBAR; }

void ScrollBar::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if ((strName == "button1_normal_image") || (strName == "button1normalimage")) {
        SetButton1StateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "button1_hot_image") || (strName == "button1hotimage")) {
        SetButton1StateImage(kControlStateHot, strValue);
    }
    else if ((strName == "button1_pushed_image") || (strName == "button1pushedimage")) {
        SetButton1StateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "button1_disabled_image") || (strName == "button1disabledimage")) {
        SetButton1StateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "button2_normal_image") || (strName == "button2normalimage")) {
        SetButton2StateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "button2_hot_image") || (strName == "button2hotimage")) {
        SetButton2StateImage(kControlStateHot, strValue);
    }
    else if ((strName == "button2_pushed_image") || (strName == "button2pushedimage")) {
        SetButton2StateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "button2_disabled_image") || (strName == "button2disabledimage")) {
        SetButton2StateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "thumb_normal_image") || (strName == "thumbnormalimage")) {
        SetThumbStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "thumb_hot_image") || (strName == "thumbhotimage")) {
        SetThumbStateImage(kControlStateHot, strValue);
    }
    else if ((strName == "thumb_pushed_image") || (strName == "thumbpushedimage")) {
        SetThumbStateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "thumb_disabled_image") || (strName == "thumbdisabledimage")) {
        SetThumbStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "rail_normal_image") || (strName == "railnormalimage")) {
        SetRailStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "rail_hot_image") || (strName == "railhotimage")) {
        SetRailStateImage(kControlStateHot, strValue);
    }
    else if ((strName == "rail_pushed_image") || (strName == "railpushedimage")) {
        SetRailStateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "rail_disabled_image") || (strName == "raildisabledimage")) {
        SetRailStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "bk_normal_image") || (strName == "bknormalimage")) {
        SetBkStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "bk_hot_image") || (strName == "bkhotimage")) {
        SetBkStateImage(kControlStateHot, strValue);
    }
    else if ((strName == "bk_pushed_image") || (strName == "bkpushedimage")) {
        SetBkStateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "bk_disabled_image") || (strName == "bkdisabledimage")) {
        SetBkStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "horizontal") || (strName == "hor")) {
        SetHorizontal(strValue == "true");
    }
    else if ((strName == "line_size") || (strName == "linesize")) {
        SetLineSize(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == "thumb_min_length") || (strName == "thumbminlength")) {
        SetThumbMinLength(StringUtil::StringToInt32(strValue), true);
    }
    else if (strName == "range") {
        SetScrollRange(StringUtil::StringToInt32(strValue));
    }
    else if (strName == "value") {
        SetScrollPos(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "show_button1") || (strName == "showbutton1")) {
        SetShowButton1(strValue == "true");
    }
    else if ((strName == "show_button2") || (strName == "showbutton2")) {
        SetShowButton2(strValue == "true");
    }
    else if ((strName == "auto_hide_scroll") || (strName == "autohidescroll")) {
        SetAutoHideScroll(strValue == "true");
    }
    else {
        Control::SetAttribute(strName, strValue);
    }
}

void ScrollBar::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    int32_t iValue = GetLineSize();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetLineSize(iValue, false);

    iValue = GetThumbMinLength();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetThumbMinLength(iValue, false);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void ScrollBar::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    if (bChanged) {
        ArrangeSelf();
    }
}

void ScrollBar::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    if(IsEnabled()) {
        m_uButton1State = kControlStateNormal;
        m_uButton2State = kControlStateNormal;
        m_uThumbState = kControlStateNormal;
    }
    else {
        m_uButton1State = kControlStateDisabled;
        m_uButton2State = kControlStateDisabled;
        m_uThumbState = kControlStateDisabled;
    }
    Invalidate();
}

void ScrollBar::SetFocus()
{
    if (m_pOwner != nullptr) {
        m_pOwner->SetFocus();
    }
    else {
        Control::SetFocus();
    }
}

bool ScrollBar::ButtonUp(const EventArgs& msg)
{
    if (msg.IsSenderExpired()) {
        return false;
    }
    UiPoint pt(msg.ptMouse);
    pt.Offset(GetScrollOffsetInScrollBox());
    bool ret = false;
    if( IsMouseFocused() ) {
        SetMouseFocused(false);
        Invalidate();
        UiRect pos = GetPos();
        if (pos.ContainsPt(pt)) {
            SetState(kControlStateHot);
            ret = true;
        }
        else {
            SetState(kControlStateNormal);
        }
    }

    if ((m_pOwner != nullptr) && m_bAutoHide) {
        UiRect ownerPos = m_pOwner->GetPos();
        if (!ownerPos.ContainsPt(pt)) {
            SetFadeVisible(false);
        }
    }

    return ret;
}

bool ScrollBar::HasHotState()
{
    return true;
}

bool ScrollBar::MouseEnter(const EventArgs& msg)
{
    bool ret = BaseClass::MouseEnter(msg);
    if (IsHotState() && !msg.IsSenderExpired()) {
        m_uButton1State = kControlStateHot;
        m_uButton2State = kControlStateHot;
        m_uThumbState = kControlStateHot;
    }
    return ret;
}

bool ScrollBar::MouseLeave(const EventArgs& msg)
{
    bool ret = BaseClass::MouseLeave(msg);
    if (!IsHotState() && !msg.IsSenderExpired()) {
        m_uButton1State = kControlStateNormal;
        m_uButton2State = kControlStateNormal;
        m_uThumbState = kControlStateNormal;
    }
    return ret;
}

void ScrollBar::SetPos(UiRect rc)
{
    Control::SetPos(rc);
    rc = GetRect();

    if (m_bHorizontal) {
        // Horizontal scroll bar
        ASSERT(GetFixedHeight().GetInt32() > 0);
        int cx = rc.Width();
        if (m_bShowButton1) {            
            cx -= GetFixedHeight().GetInt32();
        }
        if (m_bShowButton2) {
            cx -= GetFixedHeight().GetInt32();
        }
        if (cx > GetFixedHeight().GetInt32()) {
            m_rcButton1.left = rc.left;
            m_rcButton1.top = rc.top;
            if (m_bShowButton1) {
                m_rcButton1.right = rc.left + GetFixedHeight().GetInt32();
                m_rcButton1.bottom = rc.top + GetFixedHeight().GetInt32();
            }
            else {
                m_rcButton1.right = m_rcButton1.left;
                m_rcButton1.bottom = m_rcButton1.top;
            }

            m_rcButton2.top = rc.top;
            m_rcButton2.right = rc.right;
            if (m_bShowButton2) {
                m_rcButton2.left = rc.right - GetFixedHeight().GetInt32();
                m_rcButton2.bottom = rc.top + GetFixedHeight().GetInt32();
            }
            else {
                m_rcButton2.left = m_rcButton2.right;
                m_rcButton2.bottom = m_rcButton2.top;
            }

            m_rcThumb.top = rc.top;
            m_rcThumb.bottom = rc.top + GetFixedHeight().GetInt32();
            if (m_nRange > 0) {
                int64_t cxThumb = (int64_t)cx * ((int64_t)rc.right - rc.left) / (m_nRange + rc.right - rc.left);
                if (cxThumb < m_nThumbMinLength) {
                    cxThumb = m_nThumbMinLength;
                }

                m_rcThumb.left = static_cast<int32_t>(m_nScrollPos * (cx - cxThumb) / m_nRange + m_rcButton1.right);
                m_rcThumb.right = static_cast<int32_t>(m_rcThumb.left + cxThumb);
                if (m_rcThumb.right > m_rcButton2.left) {
                    m_rcThumb.left = static_cast<int32_t>(m_rcButton2.left - cxThumb);
                    m_rcThumb.right = m_rcButton2.left;
                }
            }
            else {
                m_rcThumb.left = m_rcButton1.right;
                m_rcThumb.right = m_rcButton2.left;
            }
        }
        else {
            int cxButton = (rc.right - rc.left) / 2;
            if (cxButton > GetFixedHeight().GetInt32()) {
                cxButton = GetFixedHeight().GetInt32();
            }
            m_rcButton1.left = rc.left;
            m_rcButton1.top = rc.top;
            if (m_bShowButton1) {
                m_rcButton1.right = rc.left + cxButton;
                m_rcButton1.bottom = rc.top + GetFixedHeight().GetInt32();
            }
            else {
                m_rcButton1.right = m_rcButton1.left;
                m_rcButton1.bottom = m_rcButton1.top;
            }

            m_rcButton2.top = rc.top;
            m_rcButton2.right = rc.right;
            if (m_bShowButton2) {
                m_rcButton2.left = rc.right - cxButton;
                m_rcButton2.bottom = rc.top + GetFixedHeight().GetInt32();
            }
            else {
                m_rcButton2.left = m_rcButton2.right;
                m_rcButton2.bottom = m_rcButton2.top;
            }

            m_rcThumb.Clear();
        }
    }
    else {
        // Vertical scroll bar
        ASSERT(GetFixedWidth().GetInt32() > 0);
        int cy = rc.Height();
        if (m_bShowButton1) {
            cy -= GetFixedWidth().GetInt32();
        }
        if (m_bShowButton2) {
            cy -= GetFixedWidth().GetInt32();
        }
        cy -= m_nHScrollbarHeight;// Reserve the height of the horizontal scroll bar to avoid being able to slide to the bottom of the control

        if (cy > GetFixedWidth().GetInt32()) {
            m_rcButton1.left = rc.left;
            m_rcButton1.top = rc.top;
            if (m_bShowButton1) {
                m_rcButton1.right = rc.left + GetFixedWidth().GetInt32();
                m_rcButton1.bottom = rc.top + GetFixedWidth().GetInt32();
            }
            else {
                m_rcButton1.right = m_rcButton1.left;
                m_rcButton1.bottom = m_rcButton1.top;
            }

            m_rcButton2.left = rc.left;
            m_rcButton2.bottom = rc.bottom;
            if (m_bShowButton2) {
                m_rcButton2.top = rc.bottom - GetFixedWidth().GetInt32();
                m_rcButton2.right = rc.left + GetFixedWidth().GetInt32();
            }
            else {
                m_rcButton2.top = m_rcButton2.bottom;
                m_rcButton2.right = m_rcButton2.left;
            }

            m_rcThumb.left = rc.left;
            m_rcThumb.right = rc.left + GetFixedWidth().GetInt32();
            if (m_nRange > 0) {
                int64_t cyThumb = (int64_t)cy * ((int64_t)rc.bottom - rc.top) / (m_nRange + rc.bottom - rc.top);
                if (cyThumb < m_nThumbMinLength) cyThumb = m_nThumbMinLength;

                m_rcThumb.top = static_cast<int32_t>(m_nScrollPos * (cy - cyThumb) / m_nRange + m_rcButton1.bottom);
                m_rcThumb.bottom = static_cast<int32_t>(m_rcThumb.top + cyThumb);
                if (m_rcThumb.bottom > m_rcButton2.top) {
                    m_rcThumb.top = static_cast<int32_t>(m_rcButton2.top - cyThumb);
                    m_rcThumb.bottom = m_rcButton2.top;
                }
            }
            else {
                m_rcThumb.top = m_rcButton1.bottom;
                m_rcThumb.bottom = m_rcButton2.top;
            }
        }
        else {
            int cyButton = (rc.bottom - rc.top) / 2;
            if (cyButton > GetFixedWidth().GetInt32()) {
                cyButton = GetFixedWidth().GetInt32();
            }
            m_rcButton1.left = rc.left;
            m_rcButton1.top = rc.top;
            if (m_bShowButton1) {
                m_rcButton1.right = rc.left + GetFixedWidth().GetInt32();
                m_rcButton1.bottom = rc.top + cyButton;
            }
            else {
                m_rcButton1.right = m_rcButton1.left;
                m_rcButton1.bottom = m_rcButton1.top;
            }

            m_rcButton2.left = rc.left;
            m_rcButton2.bottom = rc.bottom;
            if (m_bShowButton2) {
                m_rcButton2.top = rc.bottom - cyButton;
                m_rcButton2.right = rc.left + GetFixedWidth().GetInt32();
            }
            else {
                m_rcButton2.top = m_rcButton2.bottom;
                m_rcButton2.right = m_rcButton2.left;
            }

            m_rcThumb.Clear();
        }
    }

    if (!m_bHorizontal && m_bShowButton2 && (m_nHScrollbarHeight > 0)) {
        // Vertical scroll bar: reserve space for the horizontal scroll bar, to avoid the bottom button being aligned with the bottom of the container
        m_rcButton2.Offset(0, -m_nHScrollbarHeight);
    }
}

void ScrollBar::SetHScrollbarHeight(int32_t nHScrollbarHeight)
{
    if (nHScrollbarHeight < 0) {
        nHScrollbarHeight = 0;
    }
    m_nHScrollbarHeight = nHScrollbarHeight;
}

void ScrollBar::HandleEvent(const EventArgs& msg)
{
    if (IsDisabledEvents(msg)) {
        // If it is a mouse or keyboard message and the control is Disabled, forward it to the Owner control
        if (m_pOwner != nullptr) {
            m_pOwner->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }

    UiPoint pt(msg.ptMouse);
    pt.Offset(GetScrollOffsetInScrollBox());
    if ((msg.eventType == kEventMouseButtonDown) || (msg.eventType == kEventMouseDoubleClick)) {
        m_nLastScrollOffset = 0;
        m_nScrollRepeatDelay = 0;

        auto callback = UiBind(&ScrollBar::ScrollTimeHandle, this);
        GlobalManager::Instance().Timer().AddTimer(m_weakFlagOwner.GetWeakFlag(), callback, 50);

        if (m_rcButton1.ContainsPt(pt)) {
            // Mouse position: [upper button] (vertical scroll bar) or [left button] (horizontal scroll bar)
            m_uButton1State = kControlStatePushed;
            if (!m_bHorizontal) {
                // Vertical scroll bar
                if (m_pOwner != nullptr) {
                    m_pOwner->LineUp();
                }
                else {
                    SetScrollPos(m_nScrollPos - m_nLineSize);
                }
            }
            else {
                // Horizontal scroll bar
                if (m_pOwner != nullptr) {
                    m_pOwner->LineLeft();
                }
                else {
                    SetScrollPos(m_nScrollPos - m_nLineSize);
                }
            }
        }
        else if (m_rcButton2.ContainsPt(pt)) {
            // Mouse position: [lower button] (vertical scroll bar) or [right button] (horizontal scroll bar)
            m_uButton2State = kControlStatePushed;
            if (!m_bHorizontal) {
                // Vertical scroll bar
                if (m_pOwner != nullptr) {
                    m_pOwner->LineDown();
                }
                else {
                    SetScrollPos(m_nScrollPos + m_nLineSize);
                }
            }
            else {
                // Horizontal scroll bar
                if (m_pOwner != nullptr) {
                    m_pOwner->LineRight();
                }
                else {
                    SetScrollPos(m_nScrollPos + m_nLineSize);
                }
            }
        }
        else if (m_rcThumb.ContainsPt(pt)) {
            // Mouse position: on the thumb button of the scroll bar
            m_uThumbState = kControlStatePushed;
            SetMouseFocused(true);
            m_ptLastMouse = pt;
            m_nLastScrollPos = m_nScrollPos;
        }
        else {
            m_uButton1State = kControlStateNormal;
            m_uButton2State = kControlStateNormal;
            m_uThumbState = kControlStateNormal;

            // Mouse position: non-button area of the scroll bar
            if (!m_bHorizontal) {
                // Vertical scroll bar
                if (pt.y < m_rcThumb.top) {
                    if (m_pOwner != nullptr) {
                        m_pOwner->PageUp();
                    }
                    else {
                        SetScrollPos(m_nScrollPos + GetRect().top - GetRect().bottom);
                    }
                }
                else if (pt.y > m_rcThumb.bottom){
                    if (m_pOwner != nullptr) {
                        m_pOwner->PageDown();
                    }
                    else {
                        SetScrollPos(m_nScrollPos - GetRect().top + GetRect().bottom);
                    }
                }
            }
            else {
                // Horizontal scroll bar
                if (pt.x < m_rcThumb.left) {
                    if (m_pOwner != nullptr) {
                        m_pOwner->PageLeft();
                    }
                    else {
                        SetScrollPos(m_nScrollPos + GetRect().left - GetRect().right);
                    }
                }
                else if (pt.x > m_rcThumb.right){
                    if (m_pOwner != nullptr) {
                        m_pOwner->PageRight();
                    }
                    else {
                        SetScrollPos(m_nScrollPos - GetRect().left + GetRect().right);
                    }
                }
            }
        }

        BaseClass::HandleEvent(msg);
        return;
    }
    else if ((msg.eventType == kEventMouseButtonUp) || (msg.eventType == kEventWindowKillFocus) ){
        m_nScrollRepeatDelay = 0;
        m_nLastScrollOffset = 0;

        m_weakFlagOwner.Cancel();

        if (IsMouseFocused()) {
            if (GetRect().ContainsPt(pt)) {
                m_uThumbState = kControlStateHot;
            }
            else {
                m_uThumbState = kControlStateNormal;
            }
        }
        if (m_rcButton1.ContainsPt(pt)) {
            if (m_uButton1State != kControlStateHot) {
                m_uButton1State = kControlStateHot;
                Invalidate();
            }
        }
        else {
            if (m_uButton1State != kControlStateNormal) {
                m_uButton1State = kControlStateNormal;
                Invalidate();
            }
        }
        if (m_rcButton2.ContainsPt(pt)) {
            if (m_uButton2State != kControlStateHot) {
                m_uButton2State = kControlStateHot;
                Invalidate();
            }
        }
        else {
            if (m_uButton2State != kControlStateNormal) {
                m_uButton2State = kControlStateNormal;
                Invalidate();
            }
        }
        BaseClass::HandleEvent(msg);
        return;
    }
    else if (msg.eventType == kEventMouseEnter) {
        MouseEnter(msg);
    }
    else if (msg.eventType == kEventMouseLeave) {
        MouseLeave(msg);
    }
    else if (msg.eventType == kEventMouseMove) {
        if (IsMouseFocused()) {
            if (!m_bHorizontal) {
                // Vertical scroll bar
                int vRange = GetRect().Height() - m_rcThumb.Height();
                if (m_bShowButton1) {
                    vRange -= GetFixedWidth().GetInt32();
                }
                if (m_bShowButton2) {
                    vRange -= GetFixedWidth().GetInt32();
                }

                if (vRange != 0) {
                    m_nLastScrollOffset = ((int64_t)pt.y - m_ptLastMouse.y) * m_nRange / vRange;
                }
            }
            else {
                // Horizontal scroll bar
                int hRange = GetRect().Width() - m_rcThumb.Width();
                if (m_bShowButton1) {
                    hRange -= GetFixedHeight().GetInt32();
                }
                if (m_bShowButton2) {
                    hRange -= GetFixedHeight().GetInt32();
                }

                if (hRange != 0) {
                    m_nLastScrollOffset = ((int64_t)pt.x - m_ptLastMouse.x) * m_nRange / hRange;
                }
            }
        }

        return;
    }
    else if (msg.eventType == kEventSetCursor) {
        if (GetCursorType() == CursorType::kCursorHand) {
            SetCursor(CursorType::kCursorHand);
            return;
        }
        else if (GetCursorType() == CursorType::kCursorArrow){
            SetCursor(CursorType::kCursorArrow);
            return;
        }
        else {
            ASSERT(0);
        }
    }

    if (m_pOwner != nullptr) {
        m_pOwner->SendEventMsg(msg);
    }
}

void ScrollBar::Paint(IRender* pRender, const UiRect& rcPaint)
{
    UiRect paintRect = GetPaintRect();
    if (!UiRect::Intersect(paintRect, rcPaint, GetRect())) {
        return;
    }
    SetPaintRect(paintRect);

    PaintBk(pRender);
    PaintButton1(pRender);
    PaintButton2(pRender);
    PaintThumb(pRender);
    PaintRail(pRender);
}

void ScrollBar::ClearImageCache()
{
    BaseClass::ClearImageCache();
    m_bkStateImage->ClearImageCache();
    m_button1StateImage->ClearImageCache();
    m_button2StateImage->ClearImageCache();
    m_thumbStateImage->ClearImageCache();
    m_railStateImage->ClearImageCache();
}

bool ScrollBar::IsHorizontal()
{
    return m_bHorizontal;
}

void ScrollBar::SetHorizontal(bool bHorizontal)
{
    if (m_bHorizontal == bHorizontal) {
        return;
    }

    m_bHorizontal = bHorizontal;
    if( m_bHorizontal ) {
        if(GetFixedHeight().GetInt32() == 0 ) {
            SetFixedWidth(UiFixedInt(0), false, false);
            SetFixedHeight(UiFixedInt(DEFAULT_SCROLLBAR_SIZE), true, false);
        }
    }
    else {
        if(GetFixedWidth().GetInt32() == 0) {
            SetFixedWidth(UiFixedInt(DEFAULT_SCROLLBAR_SIZE), false, false);
            SetFixedHeight(UiFixedInt(0), true, false);
        }
    }

    if (m_pOwner != nullptr) {
        m_pOwner->Arrange();
    }        
    else {
        ArrangeAncestor();
    }
}

int64_t ScrollBar::GetScrollRange() const
{
    return m_nRange;
}

void ScrollBar::SetScrollRange(int64_t nRange)
{
    if (m_nRange == nRange) {
        return;
    }
    ASSERT(nRange >= 0);
    m_nRange = nRange;
    if (m_nRange < 0) {
        m_nRange = 0;
    }
    if (m_nScrollPos > m_nRange) {
        m_nScrollPos = m_nRange;
    }

    if (m_nRange == 0) {
        SetVisible(false);
    }
    else if (!m_bAutoHide && !IsVisible()) {
        SetFadeVisible(true);
    }
    SetPos(GetRect());
}

int64_t ScrollBar::GetScrollPos() const
{
    return m_nScrollPos;
}

void ScrollBar::SetScrollPos(int64_t nPos)
{
    if (nPos < 0) {
        nPos = 0;
    }
    if (nPos > m_nRange) {
        nPos = m_nRange;
    }
    if (m_nScrollPos == nPos) {
        return;
    }
    m_nScrollPos = nPos;    
    SetPos(GetRect());
}

int ScrollBar::GetLineSize() const
{
    return m_nLineSize;
}

void ScrollBar::SetLineSize(int nSize, bool bNeedDpiScale)
{
    ASSERT(nSize > 0);
    if (nSize > 0) {
        if (bNeedDpiScale) {
            Dpi().ScaleInt(nSize);
        }
        m_nLineSize = nSize;
    }    
}

int ScrollBar::GetThumbMinLength() const
{
    return m_nThumbMinLength;
}

void ScrollBar::SetThumbMinLength(int nThumbMinLength, bool bNeedDpiScale)
{
    ASSERT(nThumbMinLength > 0);
    if (nThumbMinLength > 0) {
        if (bNeedDpiScale) {
            Dpi().ScaleInt(nThumbMinLength);
        }
        m_nThumbMinLength = nThumbMinLength;
    }
}

bool ScrollBar::IsShowButton1()
{
    return m_bShowButton1;
}

void ScrollBar::SetShowButton1(bool bShow)
{
    m_bShowButton1 = bShow;
    SetPos(GetRect());
}

std::string ScrollBar::GetButton1StateImage(ControlStateType stateType)
{
    return (*m_button1StateImage).GetImageString(stateType);
}

void ScrollBar::SetButton1StateImage(ControlStateType stateType, const std::string& pStrImage)
{
    (*m_button1StateImage).SetImageString(stateType, pStrImage, Dpi());
    Invalidate();
}

bool ScrollBar::IsShowButton2()
{
    return m_bShowButton2;
}

void ScrollBar::SetShowButton2(bool bShow)
{
    m_bShowButton2 = bShow;
    SetPos(GetRect());
}

std::string ScrollBar::GetButton2StateImage(ControlStateType stateType)
{
    return (*m_button2StateImage).GetImageString(stateType);
}

void ScrollBar::SetButton2StateImage(ControlStateType stateType, const std::string& pStrImage)
{
    (*m_button2StateImage).SetImageString(stateType, pStrImage, Dpi());
    Invalidate();
}

std::string ScrollBar::GetThumbStateImage(ControlStateType stateType)
{
    return (*m_thumbStateImage).GetImageString(stateType);
}

void ScrollBar::SetThumbStateImage(ControlStateType stateType, const std::string& pStrImage)
{
    (*m_thumbStateImage).SetImageString(stateType, pStrImage, Dpi());
    Invalidate();
}

std::string ScrollBar::GetRailStateImage(ControlStateType stateType)
{
    return (*m_railStateImage).GetImageString(stateType);
}

void ScrollBar::SetRailStateImage(ControlStateType stateType, const std::string& pStrImage)
{
    (*m_railStateImage).SetImageString(stateType, pStrImage, Dpi());
    Invalidate();
}

std::string ScrollBar::GetBkStateImage(ControlStateType stateType)
{
    return (*m_bkStateImage).GetImageString(stateType);
}

void ScrollBar::SetBkStateImage(ControlStateType stateType, const std::string& pStrImage)
{
    (*m_bkStateImage).SetImageString(stateType, pStrImage, Dpi());
    Invalidate();
}

void ScrollBar::SetAutoHideScroll(bool hide)
{
    m_bAutoHide = hide;
}

void ScrollBar::ScrollTimeHandle()
{
    ++m_nScrollRepeatDelay;
    if(m_uThumbState == kControlStatePushed) {
        // Mouse position: on the thumb
        if( !m_bHorizontal ) {
            // Vertical scroll bar
            if (m_pOwner != nullptr) {
                //Must use 64-bit integers here; otherwise extremely large scroll ranges (over INT32_MAX) are truncated, making it impossible to drag to the bottom
                m_pOwner->SetScrollPos(UiSize64(m_pOwner->GetScrollPos().cx,
                                              m_nLastScrollPos + m_nLastScrollOffset));
            }
            else {
                SetScrollPos(m_nLastScrollPos + m_nLastScrollOffset);
            }
        }
        else {
            // Horizontal scroll bar
            if (m_pOwner != nullptr) {
                //Must use 64-bit integers here; otherwise extremely large scroll ranges (over INT32_MAX) are truncated, making it impossible to drag to the right edge
                m_pOwner->SetScrollPos(UiSize64(m_nLastScrollPos + m_nLastScrollOffset,
                                              m_pOwner->GetScrollPos().cy));
            }
            else {
                SetScrollPos(m_nLastScrollPos + m_nLastScrollOffset);
            }
        }
    }
    else if( m_uButton1State == kControlStatePushed ) {
        // Mouse position: [upper button] (vertical scroll bar) or [left button] (horizontal scroll bar)
        if (m_nScrollRepeatDelay <= 5) {
            return;
        }
        if( !m_bHorizontal ) {
            if (m_pOwner != nullptr) {
                m_pOwner->LineUp();
            }
            else {
                SetScrollPos(m_nScrollPos - m_nLineSize);
            }
        }
        else {
            if (m_pOwner != nullptr) {
                m_pOwner->LineLeft();
            }
            else {
                SetScrollPos(m_nScrollPos - m_nLineSize);
            }
        }
    }
    else if( m_uButton2State == kControlStatePushed ) {
        // Mouse position: [lower button] (vertical scroll bar) or [right button] (horizontal scroll bar)
        if (m_nScrollRepeatDelay <= 5) {
            return;
        }
        if( !m_bHorizontal ) {
            if (m_pOwner != nullptr) {
                m_pOwner->LineDown();
            }
            else {
                SetScrollPos(m_nScrollPos + m_nLineSize);
            }
        }
        else {
            if (m_pOwner != nullptr) {
                m_pOwner->LineRight();
            }
            else {
                SetScrollPos(m_nScrollPos + m_nLineSize);
            }
        }
    }
    else {
        // Mouse position: non-button area of the scroll bar
        if (m_nScrollRepeatDelay <= 5) {
            return;
        }
        UiPoint pt;
        GetWindow()->GetCursorPos(pt);
        GetWindow()->ScreenToClient(pt);
        pt.Offset(GetScrollOffsetInScrollBox());
        if( !m_bHorizontal ) {
            // Vertical scroll bar
            if( pt.y < m_rcThumb.top ) {
                if (m_pOwner != nullptr) {
                    // Do the processing to avoid the scroll bar moving very slowly when there is a large amount of data, failing to reach the mouse position
                    int64_t nScrollOffset = CalcFastScrollOffset(m_rcThumb.top - pt.y);                    
                    if (nScrollOffset > GetRect().Height()) {
                        UiSize64 sz = m_pOwner->GetScrollPos();
                        sz.cy -= nScrollOffset;
                        m_pOwner->SetScrollPos(sz);
                    }
                    else {
                        m_pOwner->PageUp();
                    }
                }
                else {
                    SetScrollPos(m_nScrollPos + GetRect().top - GetRect().bottom);
                }
            }
            else if ( pt.y > m_rcThumb.bottom ){
                if (m_pOwner != nullptr) {
                    int64_t nScrollOffset = CalcFastScrollOffset(pt.y - m_rcThumb.bottom);
                    if (nScrollOffset > GetRect().Height()) {
                        UiSize64 sz = m_pOwner->GetScrollPos();
                        sz.cy += nScrollOffset;
                        m_pOwner->SetScrollPos(sz);
                    }
                    else {
                        m_pOwner->PageDown();
                    }
                }
                else {
                    SetScrollPos(m_nScrollPos - GetRect().top + GetRect().bottom);
                }
            }
        }
        else {
            // Horizontal scroll bar
            if( pt.x < m_rcThumb.left ) {
                if (m_pOwner != nullptr) {
                    int64_t nScrollOffset = CalcFastScrollOffset(m_rcThumb.left - pt.x);
                    if (nScrollOffset > GetRect().Width()) {
                        UiSize64 sz = m_pOwner->GetScrollPos();
                        sz.cx -= nScrollOffset;
                        m_pOwner->SetScrollPos(sz);
                    }
                    else {
                        m_pOwner->PageLeft();
                    }
                }
                else {
                    SetScrollPos(m_nScrollPos + GetRect().left - GetRect().right);
                }
            }
            else if ( pt.x > m_rcThumb.right ){
                if (m_pOwner != nullptr) {
                    int64_t nScrollOffset = CalcFastScrollOffset(pt.x - m_rcThumb.right);
                    if (nScrollOffset > GetRect().Width()) {
                        UiSize64 sz = m_pOwner->GetScrollPos();
                        sz.cx += nScrollOffset;
                        m_pOwner->SetScrollPos(sz);
                    }
                    else {
                        m_pOwner->PageRight();
                    }
                }
                else {
                    SetScrollPos(m_nScrollPos - GetRect().left + GetRect().right);
                }
            }
        }
    }
    return;
}

int64_t ScrollBar::CalcFastScrollOffset(int32_t posOffset) const
{
    ASSERT(posOffset > 0);
    if (posOffset <= 0) {
        return m_bHorizontal ? GetRect().Width() : GetRect().Height();
    }
    // Do the processing to avoid the scroll bar moving very slowly when there is a large amount of data, failing to reach the mouse position
    int64_t nScrollOffset = 0;
    int vRange = 0;
    if (m_bHorizontal) {
        //Horizontal scrollbar: compute by width
        vRange = GetRect().Width() - m_rcThumb.Width();
        if (m_bShowButton1) {
            vRange -= GetFixedWidth().GetInt32();
        }
        if (m_bShowButton2) {
            vRange -= GetFixedWidth().GetInt32();
        }
    }
    else {
        //Vertical scrollbar: compute by height
        vRange = GetRect().Height() - m_rcThumb.Height();
        if (m_bShowButton1) {
            vRange -= GetFixedHeight().GetInt32();
        }
        if (m_bShowButton2) {
            vRange -= GetFixedHeight().GetInt32();
        }
    }
    if (vRange != 0) {
        nScrollOffset = posOffset * m_nRange / vRange;
        // Calculate based on reaching the mouse position in 5 scrolls
        nScrollOffset /= 5;
    }
    return nScrollOffset;
}

void ScrollBar::PaintBk(IRender* pRender)
{
    m_bkStateImage->PaintStateImage(pRender, GetState());
}

void ScrollBar::PaintButton1(IRender* pRender)
{
    if (!m_bShowButton1) {
        return;
    }

    m_sImageModify.clear();
    m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", m_rcButton1.left - GetRect().left, \
        m_rcButton1.top - GetRect().top, m_rcButton1.right - GetRect().left, m_rcButton1.bottom - GetRect().top);

    if (m_uButton1State == kControlStateDisabled) {
        if (PaintImage(pRender, (*m_button1StateImage).GetStateImage(kControlStateDisabled), m_sImageModify)) {
            return;
        }
    }
    else if (m_uButton1State == kControlStatePushed) {
        if (PaintImage(pRender, (*m_button1StateImage).GetStateImage(kControlStatePushed), m_sImageModify)) {
            return;
        }
        else if (PaintImage(pRender, (*m_button1StateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
            return;
        }
    }
    else if (m_uButton1State == kControlStateHot || m_uThumbState == kControlStatePushed) {
        if (PaintImage(pRender, (*m_button1StateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
            return;
        }
    }
    // If drawing fails for each state, draw the image of the Normal state by default
    PaintImage(pRender, (*m_button1StateImage).GetStateImage(kControlStateNormal), m_sImageModify);
}

void ScrollBar::PaintButton2(IRender* pRender)
{
    if (!m_bShowButton2) {
        return;
    }
    m_sImageModify.clear();
    m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", m_rcButton2.left - GetRect().left, \
        m_rcButton2.top - GetRect().top, m_rcButton2.right - GetRect().left, m_rcButton2.bottom - GetRect().top);

    if (m_uButton2State == kControlStateDisabled) {
        if (PaintImage(pRender, (*m_button2StateImage).GetStateImage(kControlStateDisabled), m_sImageModify)) {
            return;
        }
    }
    else if (m_uButton2State == kControlStatePushed) {
        if (PaintImage(pRender, (*m_button2StateImage).GetStateImage(kControlStatePushed), m_sImageModify)) {
            if (PaintImage(pRender, (*m_button2StateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
                return;
            }
        }
    }
    else if (m_uButton2State == kControlStateHot || m_uThumbState == kControlStatePushed) {
        if (PaintImage(pRender, (*m_button2StateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
            return;
        }
    }
    // If drawing fails for each state, draw the image of the Normal state by default
    PaintImage(pRender, (*m_button2StateImage).GetStateImage(kControlStateNormal), m_sImageModify);
}

void ScrollBar::PaintThumb(IRender* pRender)
{
    if (m_rcThumb.left == 0 && m_rcThumb.top == 0 && m_rcThumb.right == 0 && m_rcThumb.bottom == 0) {
        return;
    }

    m_sImageModify.clear();
    m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", 
                                          m_rcThumb.left - GetRect().left, 
                                          m_rcThumb.top - GetRect().top, 
                                          m_rcThumb.right - GetRect().left, 
                                          m_rcThumb.bottom - GetRect().top);
    m_thumbStateImage->PaintStateImage(pRender, m_uThumbState, m_sImageModify);
}

void ScrollBar::PaintRail(IRender* pRender)
{
    if (m_rcThumb.left == 0 && m_rcThumb.top == 0 && m_rcThumb.right == 0 && m_rcThumb.bottom == 0) {
        return;
    }

    m_sImageModify.clear();
    if (!m_bHorizontal) {
        m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", m_rcThumb.left - GetRect().left, \
            (m_rcThumb.top + m_rcThumb.bottom) / 2 - GetRect().top - GetFixedWidth().GetInt32() / 2, \
            m_rcThumb.right - GetRect().left, \
            (m_rcThumb.top + m_rcThumb.bottom) / 2 - GetRect().top + GetFixedWidth().GetInt32() - GetFixedWidth().GetInt32() / 2);
    }
    else {
        m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", \
            (m_rcThumb.left + m_rcThumb.right) / 2 - GetRect().left - GetFixedHeight().GetInt32() / 2, \
            m_rcThumb.top - GetRect().top, \
            (m_rcThumb.left + m_rcThumb.right) / 2 - GetRect().left + GetFixedHeight().GetInt32() - GetFixedHeight().GetInt32() / 2, \
            m_rcThumb.bottom - GetRect().top);
    }

    if (m_uThumbState == kControlStateDisabled) {
        if (PaintImage(pRender, (*m_railStateImage).GetStateImage(kControlStateDisabled), m_sImageModify)) {
            return;
        }
    }
    else if (m_uThumbState == kControlStatePushed) {
        if (PaintImage(pRender, (*m_railStateImage).GetStateImage(kControlStatePushed), m_sImageModify)) {
            if (PaintImage(pRender, (*m_railStateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
                return;
            }
        }
    }
    else if (m_uThumbState == kControlStateHot) {
        if (PaintImage(pRender, (*m_railStateImage).GetStateImage(kControlStateHot), m_sImageModify)) {
            return;
        }
    }
    // Draw the image of the Normal state
    PaintImage(pRender, (*m_railStateImage).GetStateImage(kControlStateNormal), m_sImageModify);
}

}//namespace ui

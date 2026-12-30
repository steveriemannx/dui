#include "dui/Control/RangeSlider.h"
#include <algorithm>
#include <array>
#include <cmath>
#include "dui/Utils/AttributeUtil.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Render/IRender.h"

namespace ui
{

RangeSlider::RangeSlider(Window* pWindow) :
    Progress(pWindow),
    m_fLowValue(0),
    m_fMinRange(0),
    m_szThumb(0, 0),
    m_thumbStateImage(),
    m_highThumbStateImage(),
    m_strRangeColor(),
    m_nRangeRadius(0),
    m_bClickToJump(true),
    m_bMuteRangeEvent(false),
    m_bHighValueSet(false),
    m_dragThumb(kThumbNone),
    m_hoverThumb(kThumbNone),
    m_bTooltipOpen(false),
    m_keepTooltipThumb(kThumbNone),
    m_nTooltipHideTaskId(0),
    m_bTooltipSuppressed(false),
    m_strTooltipFormat(),
    m_strTooltipFormatId(),
    m_strTooltipBkColor("bg_tooltip"),
    m_strTooltipTextColor("text_tooltip"),
    m_marks(),
    m_strMarkColor("text_disabled"),
    m_strMarkLabelColor("text_muted"),
    m_nMarkDotSize(6),
    m_nMarkLabelGap(6),
    m_bSnapToMarks(false),
    m_bIncluded(true),
    m_sImageModify()
{
    SetTextStyle(TEXT_SINGLELINE | TEXT_HCENTER, false);

    //Thumb dragging needs immediate response; disable the value change animation by default (enabled by default in Progress)
    SetAnimationEnabled(false);
}

RangeSlider::~RangeSlider()
{
    CancelTooltipHideTask();
}

std::string RangeSlider::GetType() const { return DUI_CTR_RANGE_SLIDER; }

void RangeSlider::SetMinRange(double fMinRange)
{
    if (fMinRange < 0) {
        fMinRange = 0;
    }
    if (m_fMinRange == fMinRange) {
        return;
    }
    m_fMinRange = fMinRange;

    //After the minimum distance grows the low value may be out of range and has to be clamped again
    const double fOldLow = m_fLowValue;
    ClampLowValue();
    InvalidateExtras();
    if (m_fLowValue != fOldLow) {
        EmitRangeChanged();
    }
}

void RangeSlider::SetLowValue(double fValue)
{
    const double fOldLow = m_fLowValue;

    if (m_bSnapToMarks) {
        fValue = SnapValueToMark(fValue);
    }

    const int32_t nMin = GetMinValue();
    const int32_t nMax = GetMaxValue();
    if (fValue < (double)nMin) {
        fValue = (double)nMin;
    }
    if (fValue > (double)nMax) {
        fValue = (double)nMax;
    }
    //The low value must not exceed the high value (the minimum distance is preserved)
    //While the high value has not been set yet, the low value is only constrained by [min, max], so the initialization is not blocked by the default high value
    double fLowMax = (double)nMax;
    if (m_bHighValueSet) {
        fLowMax = GetHighValue() - m_fMinRange;
        if (fLowMax < (double)nMin) {
            fLowMax = (double)nMin;
        }
    }
    if (fValue > fLowMax) {
        fValue = fLowMax;
    }

    if (fValue == fOldLow) {
        return;
    }
    m_fLowValue = fValue;
    InvalidateExtras();
    EmitRangeChanged();
}

void RangeSlider::SetLowValueNoEvent(double fValue)
{
    const bool bOldMute = m_bMuteRangeEvent;
    m_bMuteRangeEvent = true;
    SetLowValue(fValue);
    m_bMuteRangeEvent = bOldMute;
}

void RangeSlider::SetHighValue(double fValue)
{
    const double fOldHigh = GetHighValue();

    if (m_bSnapToMarks) {
        fValue = SnapValueToMark(fValue);
    }

    const int32_t nMin = GetMinValue();
    const int32_t nMax = GetMaxValue();
    double fHighMin = GetLowValue() + m_fMinRange;
    if (fHighMin < (double)nMin) {
        fHighMin = (double)nMin;
    }
    if (fValue < fHighMin) {
        fValue = fHighMin;
    }
    if (fValue > (double)nMax) {
        fValue = (double)nMax;
    }

    m_bHighValueSet = true;
    if (fValue == fOldHigh) {
        return;
    }
    //Use the silent setter of the base class to suppress its own kEventValueChanged; this control dispatches the range event itself
    Progress::SetValueNoEvent(fValue);
    InvalidateExtras();
    EmitRangeChanged();
}

void RangeSlider::SetHighValueNoEvent(double fValue)
{
    const bool bOldMute = m_bMuteRangeEvent;
    m_bMuteRangeEvent = true;
    SetHighValue(fValue);
    m_bMuteRangeEvent = bOldMute;
}

void RangeSlider::SetRange(double fLowValue, double fHighValue)
{
    const double fOldLow = GetLowValue();
    const double fOldHigh = GetHighValue();

    //Set the low value first and then the high value (the low value is ready then and can constrain the high value correctly)
    const bool bOldMute = m_bMuteRangeEvent;
    m_bMuteRangeEvent = true;
    SetLowValue(fLowValue);
    SetHighValue(fHighValue);
    ClampLowValue();
    m_bMuteRangeEvent = bOldMute;

    if ((GetLowValue() != fOldLow) || (GetHighValue() != fOldHigh)) {
        EmitRangeChanged();
    }
}

void RangeSlider::SetRangeNoEvent(double fLowValue, double fHighValue)
{
    const bool bOldMute = m_bMuteRangeEvent;
    m_bMuteRangeEvent = true;
    SetRange(fLowValue, fHighValue);
    m_bMuteRangeEvent = bOldMute;
}

void RangeSlider::ClampLowValue()
{
    const double fMin = (double)GetMinValue();
    const double fMax = (double)GetMaxValue();

    double fLowMax = fMax;
    if (m_bHighValueSet) {
        fLowMax = GetHighValue() - m_fMinRange;
        if (fLowMax < fMin) {
            fLowMax = fMin;
        }
    }

    double fLow = m_fLowValue;
    if (fLow < fMin) {
        fLow = fMin;
    }
    if (fLow > fLowMax) {
        fLow = fLowMax;
    }
    if (fLow > fMax) {
        fLow = fMax;
    }
    m_fLowValue = fLow;
}

void RangeSlider::EmitRangeChanged()
{
    if (m_bMuteRangeEvent) {
        return;
    }
    //The range value is carried through pEventData (a temporary object on the stack, valid only while this synchronous dispatch runs)
    RangeValue range;
    range.lowValue = GetLowValue();
    range.highValue = GetHighValue();
    SendEvent(kEventValueChanged, (WPARAM)1, 0, static_cast<void*>(&range));
}

void RangeSlider::SetThumbSize(UiSize szXY, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        Dpi().ScaleSize(szXY);
    }
    m_szThumb = szXY;
}

UiSize RangeSlider::GetThumbSize() const
{
    UiSize szThumb = m_szThumb;
    if (szThumb.IsEmpty()) {
        szThumb = { 10, 10 };
        Dpi().ScaleSize(szThumb);
    }
    return szThumb;
}

std::string RangeSlider::GetThumbStateImage(ControlStateType stateType) const
{
    return m_thumbStateImage.GetImageString(stateType);
}

void RangeSlider::SetThumbStateImage(ControlStateType stateType, const std::string& strImage)
{
    m_thumbStateImage.SetImageString(stateType, strImage, Dpi());
    Invalidate();
}

std::string RangeSlider::GetHighThumbStateImage(ControlStateType stateType) const
{
    return m_highThumbStateImage.GetImageString(stateType);
}

void RangeSlider::SetHighThumbStateImage(ControlStateType stateType, const std::string& strImage)
{
    m_highThumbStateImage.SetImageString(stateType, strImage, Dpi());
    Invalidate();
}

void RangeSlider::SetRangeColor(const std::string& strColor)
{
    if (m_strRangeColor != strColor) {
        m_strRangeColor = strColor;
        Invalidate();
    }
}

void RangeSlider::SetRangeRadius(int32_t nRadius)
{
    if (nRadius < 0) {
        nRadius = 0;
    }
    if (m_nRangeRadius != nRadius) {
        m_nRangeRadius = nRadius;
        Invalidate();
    }
}

void RangeSlider::SetClickToJump(bool bEnable)
{
    m_bClickToJump = bEnable;
}

void RangeSlider::SetTooltipOpen(bool bOpen)
{
    if (m_bTooltipOpen != bOpen) {
        m_bTooltipOpen = bOpen;
        InvalidateExtras();
    }
}

void RangeSlider::SetTooltipFormat(const std::string& strFormat)
{
    if (m_strTooltipFormat != strFormat) {
        m_strTooltipFormat = strFormat;
        InvalidateExtras();
    }
}

void RangeSlider::SetTooltipFormatId(const std::string& strFormatId)
{
    if (m_strTooltipFormatId != strFormatId) {
        m_strTooltipFormatId = strFormatId;
        InvalidateExtras();
    }
}

void RangeSlider::SetTooltipBkColor(const std::string& strColor)
{
    if (m_strTooltipBkColor != strColor) {
        m_strTooltipBkColor = strColor;
        InvalidateExtras();
    }
}

void RangeSlider::SetTooltipTextColor(const std::string& strColor)
{
    if (m_strTooltipTextColor != strColor) {
        m_strTooltipTextColor = strColor;
        InvalidateExtras();
    }
}

void RangeSlider::SetMarks(const std::vector<SliderMark>& marks)
{
    m_marks = marks;
    std::sort(m_marks.begin(), m_marks.end(), [](const SliderMark& a, const SliderMark& b) {
        return a.value < b.value;
    });
    InvalidateExtras();
}

void RangeSlider::SetMarks(const std::string& strMarks)
{
    std::vector<SliderMark> marks;
    const std::vector<std::string> items = StringUtil::Split(strMarks, "|");
    for (const std::string& item : items) {
        std::string strItem = item;
        StringUtil::Trim(strItem);
        if (strItem.empty()) {
            continue;
        }
        SliderMark mark;
        const size_t nValuePos = strItem.find('=');
        std::string strValue;
        std::string strLabel;
        if (nValuePos == std::string::npos) {
            //Only a value, no label
            strValue = strItem;
        }
        else {
            strValue = strItem.substr(0, nValuePos);
            strLabel = strItem.substr(nValuePos + 1);
        }
        StringUtil::Trim(strValue);
        StringUtil::Trim(strLabel);
        if (strValue.empty()) {
            continue;
        }
        mark.value = StringUtil::StringToDouble(strValue);

        //Label color: "label@color"
        const size_t nColorPos = strLabel.find('@');
        if (nColorPos != std::string::npos) {
            mark.labelColor = strLabel.substr(nColorPos + 1);
            strLabel = strLabel.substr(0, nColorPos);
            StringUtil::Trim(mark.labelColor);
            StringUtil::Trim(strLabel);
        }
        mark.label = strLabel;
        marks.push_back(mark);
    }
    SetMarks(marks);
}

void RangeSlider::SetMarkColor(const std::string& strColor)
{
    if (m_strMarkColor != strColor) {
        m_strMarkColor = strColor;
        InvalidateExtras();
    }
}

void RangeSlider::SetMarkLabelColor(const std::string& strColor)
{
    if (m_strMarkLabelColor != strColor) {
        m_strMarkLabelColor = strColor;
        InvalidateExtras();
    }
}

void RangeSlider::SetMarkDotSize(int32_t nSize, bool bNeedDpiScale)
{
    if (nSize < 1) {
        nSize = 1;
    }
    if (bNeedDpiScale) {
        nSize = Dpi().GetScaleInt(nSize);
    }
    if (m_nMarkDotSize != nSize) {
        m_nMarkDotSize = nSize;
        InvalidateExtras();
    }
}

void RangeSlider::SetMarkLabelGap(int32_t nGap, bool bNeedDpiScale)
{
    if (nGap < 0) {
        nGap = 0;
    }
    if (bNeedDpiScale) {
        nGap = Dpi().GetScaleInt(nGap);
    }
    if (m_nMarkLabelGap != nGap) {
        m_nMarkLabelGap = nGap;
        InvalidateExtras();
    }
}

void RangeSlider::SetSnapToMarks(bool bSnap)
{
    if (m_bSnapToMarks == bSnap) {
        return;
    }
    m_bSnapToMarks = bSnap;
    if (!m_bSnapToMarks || m_marks.empty()) {
        InvalidateExtras();
        return;
    }

    //After enabling snapping, snap the current values to the nearest marks as well
    const double fOldLow = GetLowValue();
    const double fOldHigh = GetHighValue();
    const bool bOldMute = m_bMuteRangeEvent;
    m_bMuteRangeEvent = true;
    SetLowValue(fOldLow);
    SetHighValue(fOldHigh);
    ClampLowValue();
    m_bMuteRangeEvent = bOldMute;
    InvalidateExtras();
    if ((GetLowValue() != fOldLow) || (GetHighValue() != fOldHigh)) {
        EmitRangeChanged();
    }
}

void RangeSlider::SetIncluded(bool bIncluded)
{
    if (m_bIncluded != bIncluded) {
        m_bIncluded = bIncluded;
        InvalidateExtras();
    }
}

void RangeSlider::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    if (!m_strTooltipFormatId.empty()) {
        //The value tooltip text comes from multilingual resources and must be refreshed
        InvalidateExtras();
    }
}

UiRect RangeSlider::ThumbRectFromValue(double fValue) const
{
    int32_t nMax = GetMaxValue();
    int32_t nMin = GetMinValue();
    if (nMax <= nMin) {
        nMax = nMin + 1;
    }
    if (fValue > (double)nMax) {
        fValue = (double)nMax;
    }
    if (fValue < (double)nMin) {
        fValue = (double)nMin;
    }

    const UiSize szThumb = GetThumbSize();
    const UiRect& rc = GetRect();
    if (IsHorizontal()) {
        int32_t left = (int32_t)(rc.left + (double)(rc.right - rc.left - szThumb.cx) * (fValue - nMin) / (nMax - nMin) + 0.5);
        int32_t top = (rc.bottom + rc.top - szThumb.cy) / 2;
        return UiRect(left, top, left + szThumb.cx, top + szThumb.cy);
    }
    else {
        int32_t left = (rc.right + rc.left - szThumb.cx) / 2;
        int32_t top = (int32_t)(rc.bottom - szThumb.cy - (double)(rc.bottom - rc.top - szThumb.cy) * (fValue - nMin) / (nMax - nMin) + 0.5);
        return UiRect(left, top, left + szThumb.cx, top + szThumb.cy);
    }
}

UiRect RangeSlider::CalcRangeRect(double fValue) const
{
    int32_t nMax = GetMaxValue();
    int32_t nMin = GetMinValue();
    if (nMax <= nMin) {
        nMax = nMin + 1;
    }
    if (fValue > (double)nMax) {
        fValue = (double)nMax;
    }
    if (fValue < (double)nMin) {
        fValue = (double)nMin;
    }
    double fRatio = (fValue - nMin) / (double)(nMax - nMin);
    fRatio = std::clamp(fRatio, 0.0, 1.0);

    UiRect rc;
    if (IsHorizontal()) {
        rc.right = (int32_t)std::ceil(fRatio * (GetRect().right - GetRect().left));
        rc.bottom = GetRect().bottom - GetRect().top;
    }
    else {
        rc.top = (int32_t)std::ceil((1.0 - fRatio) * (GetRect().bottom - GetRect().top));
        rc.bottom = GetRect().bottom - GetRect().top;
        rc.right = GetRect().right - GetRect().left;
    }
    return rc;
}

double RangeSlider::ValueFromMousePt(const UiPoint& ptMouse) const
{
    const int32_t nMin = GetMinValue();
    const int32_t nMax = GetMaxValue();
    const UiSize szThumb = GetThumbSize();
    const UiRect& rc = GetRect();
    if (IsHorizontal()) {
        if (ptMouse.x >= rc.right - szThumb.cx / 2) {
            return (double)nMax;
        }
        if (ptMouse.x <= rc.left + szThumb.cx / 2) {
            return (double)nMin;
        }
        return nMin + (double)((nMax - nMin) * (ptMouse.x - rc.left - szThumb.cx / 2)) /
            (double)(rc.right - rc.left - szThumb.cx);
    }
    else {
        if (ptMouse.y >= rc.bottom - szThumb.cy / 2) {
            return (double)nMin;
        }
        if (ptMouse.y <= rc.top + szThumb.cy / 2) {
            return (double)nMax;
        }
        return nMin + (double)((nMax - nMin) * (rc.bottom - ptMouse.y - szThumb.cy / 2)) /
            (double)(rc.bottom - rc.top - szThumb.cy);
    }
}

double RangeSlider::SnapValueToMark(double fValue) const
{
    if (m_marks.empty()) {
        return fValue;
    }
    double fBestValue = m_marks[0].value;
    double fBestDistance = std::fabs(fValue - fBestValue);
    for (const SliderMark& mark : m_marks) {
        const double fDistance = std::fabs(fValue - mark.value);
        if (fDistance < fBestDistance) {
            fBestDistance = fDistance;
            fBestValue = mark.value;
        }
    }
    return fBestValue;
}

int32_t RangeSlider::MarkPosFromValue(double fValue) const
{
    const UiSize szThumb = GetThumbSize();
    const UiRect& rc = GetRect();
    int32_t nMin = GetMinValue();
    int32_t nMax = GetMaxValue();
    if (nMax <= nMin) {
        nMax = nMin + 1;
    }
    fValue = std::clamp(fValue, (double)nMin, (double)nMax);
    const double fRatio = (fValue - nMin) / (double)(nMax - nMin);
    if (IsHorizontal()) {
        //Horizontal position relative to the control's top-left corner (tick dot center)
        return (int32_t)((double)(rc.Width() - szThumb.cx) * fRatio + 0.5) + szThumb.cx / 2;
    }
    //Vertical position relative to the control's top-left corner (tick dot center)
    return (int32_t)((double)(rc.Height() - szThumb.cy) * (1.0 - fRatio) + 0.5) + szThumb.cy / 2;
}

std::string RangeSlider::AutoFormatValue(double fValue) const
{
    if (std::fabs(fValue - std::round(fValue)) < 0.0001) {
        return StringUtil::Printf("%lld", (long long)std::llround(fValue));
    }
    std::string strValue = StringUtil::Printf("%.2f", fValue);
    const size_t nPos = strValue.find('.');
    if (nPos != std::string::npos) {
        while (!strValue.empty() && (strValue.back() == '0')) {
            strValue.pop_back();
        }
        if (!strValue.empty() && (strValue.back() == '.')) {
            strValue.pop_back();
        }
    }
    return strValue;
}

std::string RangeSlider::GetTooltipText(double fValue) const
{
    std::string strFormat;
    if (!m_strTooltipFormatId.empty()) {
        strFormat = GlobalManager::Instance().Lang().GetStringByID(m_strTooltipFormatId.c_str());
    }
    if (strFormat.empty()) {
        strFormat = m_strTooltipFormat;
    }
    if (!strFormat.empty()) {
        return StringUtil::Printf(strFormat.c_str(), fValue);
    }
    return AutoFormatValue(fValue);
}

void RangeSlider::PaintMarks(IRender* pRender)
{
    if ((pRender == nullptr) || m_marks.empty()) {
        return;
    }
    const UiRect& rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    const int32_t nMin = GetMinValue();
    const int32_t nMax = GetMaxValue();
    const int32_t nDotSize = std::max(1, m_nMarkDotSize);
    const int32_t nGap = m_nMarkLabelGap;
    const UiColor dotColor = GetUiColor(m_strMarkColor);
    IFont* pFont = GetIFontById(GetFontId());
    const int32_t nFontHeight = (pFont != nullptr) ? pFont->FontSize() : Dpi().GetScaleInt(12);

    for (const SliderMark& mark : m_marks) {
        if ((mark.value < (double)nMin) || (mark.value > (double)nMax)) {
            //Do not draw marks outside the value range
            continue;
        }
        const int32_t nPos = MarkPosFromValue(mark.value);

        //Tick dot
        if (dotColor.GetARGB() != 0) {
            UiPointF centerPt;
            if (IsHorizontal()) {
                centerPt = UiPointF((float)(rc.left + nPos), (float)((rc.top + rc.bottom) / 2));
            }
            else {
                centerPt = UiPointF((float)((rc.left + rc.right) / 2), (float)(rc.top + nPos));
            }
            pRender->FillCircle(centerPt, (float)nDotSize / 2.0f, dotColor, GetAlpha());
        }

        if (mark.label.empty()) {
            continue;
        }

        //Tick label
        MeasureStringParam measureParam;
        measureParam.pFont = pFont;
        measureParam.uFormat = TEXT_SINGLELINE;
        const int32_t nTextWidth = pRender->MeasureString(mark.label, measureParam).Width();

        UiColor labelColor = GetUiColor(mark.labelColor.empty() ? m_strMarkLabelColor : mark.labelColor);
        if (labelColor.GetARGB() == 0) {
            labelColor = GetUiColor(m_strMarkLabelColor);
        }

        UiRect rcLabel;
        uint32_t uFormat = TEXT_SINGLELINE | TEXT_VCENTER | TEXT_HCENTER;
        if (IsHorizontal()) {
            //Labels are below the track
            int32_t nLeft = 0;
            const int32_t nCenter = rc.left + nPos;
            if (mark.value <= (double)nMin) {
                //Minimum value: left-aligned to avoid exceeding the left side of the control
                nLeft = rc.left;
            }
            else if (mark.value >= (double)nMax) {
                //Maximum value: right-aligned to avoid exceeding the right side of the control
                nLeft = rc.right - nTextWidth;
            }
            else {
                nLeft = nCenter - nTextWidth / 2;
                nLeft = std::clamp(nLeft, rc.left, std::max(rc.left, rc.right - nTextWidth));
            }
            rcLabel = UiRect(nLeft, rc.bottom + nGap, nLeft + nTextWidth, rc.bottom + nGap + nFontHeight);
        }
        else {
            //Labels are to the right of the track
            int32_t nTop = 0;
            const int32_t nCenter = rc.top + nPos;
            if (mark.value >= (double)nMax) {
                nTop = rc.top;
            }
            else if (mark.value <= (double)nMin) {
                nTop = rc.bottom - nFontHeight;
            }
            else {
                nTop = nCenter - nFontHeight / 2;
                nTop = std::clamp(nTop, rc.top, std::max(rc.top, rc.bottom - nFontHeight));
            }
            rcLabel = UiRect(rc.right + nGap, nTop, rc.right + nGap + nTextWidth, nTop + nFontHeight);
            uFormat = TEXT_SINGLELINE | TEXT_VCENTER | TEXT_LEFT;
        }

        DrawStringParam drawParam;
        drawParam.textRect = rcLabel;
        drawParam.dwTextColor = labelColor;
        drawParam.pFont = pFont;
        drawParam.uFormat = uFormat;
        drawParam.uFade = GetAlpha();
        pRender->DrawString(mark.label, drawParam);
    }
}

void RangeSlider::PaintTooltips(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    if (m_bTooltipOpen) {
        PaintTooltip(pRender, kThumbLow);
        PaintTooltip(pRender, kThumbHigh);
        return;
    }
    //When not always shown: show the dragged thumb's tooltip while dragging; keep showing it during the delay after dragging ends; otherwise show the hovered thumb's tooltip
    if (m_dragThumb != kThumbNone) {
        PaintTooltip(pRender, m_dragThumb);
    }
    else if (m_keepTooltipThumb != kThumbNone) {
        PaintTooltip(pRender, m_keepTooltipThumb);
    }
    else if (!m_bTooltipSuppressed && (m_hoverThumb != kThumbNone)) {
        PaintTooltip(pRender, m_hoverThumb);
    }
}

void RangeSlider::PaintTooltip(IRender* pRender, ThumbPart part)
{
    if ((pRender == nullptr) || (part == kThumbNone)) {
        return;
    }
    const double fValue = (part == kThumbLow) ? GetLowValue() : GetHighValue();
    const std::string strText = GetTooltipText(fValue);
    if (strText.empty()) {
        return;
    }

    IFont* pFont = GetIFontById(GetFontId());
    MeasureStringParam measureParam;
    measureParam.pFont = pFont;
    measureParam.uFormat = TEXT_SINGLELINE;
    const UiRect rcMeasure = pRender->MeasureString(strText, measureParam);

    const int32_t nPaddingX = Dpi().GetScaleInt(8);
    const int32_t nPaddingY = Dpi().GetScaleInt(4);
    const int32_t nArrow = Dpi().GetScaleInt(5);
    const int32_t nGap = Dpi().GetScaleInt(4);
    const int32_t nRadius = Dpi().GetScaleInt(4);
    const int32_t nBubbleWidth = std::max(Dpi().GetScaleInt(20), rcMeasure.Width() + nPaddingX * 2);
    const int32_t nBubbleHeight = std::max(Dpi().GetScaleInt(20), rcMeasure.Height() + nPaddingY * 2);

    const UiRect rcThumb = (part == kThumbLow) ? GetLowThumbRect() : GetHighThumbRect();
    UiRect rcBubble;
    if (IsHorizontal()) {
        //Horizontal: the tooltip is centered above the thumb with the small arrow pointing down
        rcBubble.left = (rcThumb.left + rcThumb.right - nBubbleWidth) / 2;
        rcBubble.top = rcThumb.top - nArrow - nGap - nBubbleHeight;
        rcBubble.right = rcBubble.left + nBubbleWidth;
        rcBubble.bottom = rcBubble.top + nBubbleHeight;
    }
    else {
        //Vertical: the tooltip is centered to the left of the thumb with the small arrow pointing right (the right side is reserved for tick labels)
        rcBubble.right = rcThumb.left - nArrow - nGap;
        rcBubble.top = (rcThumb.top + rcThumb.bottom - nBubbleHeight) / 2;
        rcBubble.left = rcBubble.right - nBubbleWidth;
        rcBubble.bottom = rcBubble.top + nBubbleHeight;
    }

    const UiColor bkColor = GetUiColor(m_strTooltipBkColor);
    if (bkColor.GetARGB() != 0) {
        //Tooltip background
        pRender->FillRoundRect(UiRectF::MakeFromRect(rcBubble), (float)nRadius, (float)nRadius, bkColor, GetAlpha());

        //Small arrow
        IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
        if (pRenderFactory != nullptr) {
            std::unique_ptr<IPath> path(pRenderFactory->CreatePath());
            if (path != nullptr) {
                std::array<UiPointF, 3> pts;
                if (IsHorizontal()) {
                    const float fCenterX = (float)(rcBubble.left + rcBubble.right) / 2.0f;
                    pts = std::array<UiPointF, 3>{{
                        UiPointF(fCenterX - (float)nArrow, (float)rcBubble.bottom),
                        UiPointF(fCenterX + (float)nArrow, (float)rcBubble.bottom),
                        UiPointF(fCenterX, (float)rcBubble.bottom + (float)nArrow),
                    }};
                }
                else {
                    const float fCenterY = (float)(rcBubble.top + rcBubble.bottom) / 2.0f;
                    pts = std::array<UiPointF, 3>{{
                        UiPointF((float)rcBubble.right, fCenterY - (float)nArrow),
                        UiPointF((float)rcBubble.right, fCenterY + (float)nArrow),
                        UiPointF((float)rcBubble.right + (float)nArrow, fCenterY),
                    }};
                }
                path->AddPolygon(pts.data(), static_cast<int32_t>(pts.size()));
                path->Close();
                std::unique_ptr<IBrush> brush(pRenderFactory->CreateBrush(bkColor));
                if (brush != nullptr) {
                    pRender->FillPath(path.get(), brush.get());
                }
            }
        }
    }

    //Tooltip text
    UiColor textColor = GetUiColor(m_strTooltipTextColor);
    if (textColor.GetARGB() == 0) {
        textColor = UiColor(0xFFFFFFFF);
    }
    DrawStringParam drawParam;
    drawParam.textRect = rcBubble;
    drawParam.dwTextColor = textColor;
    drawParam.pFont = pFont;
    drawParam.uFormat = TEXT_SINGLELINE | TEXT_HCENTER | TEXT_VCENTER;
    drawParam.uFade = GetAlpha();
    pRender->DrawString(strText, drawParam);
}

void RangeSlider::InvalidateExtras()
{
    if (!IsVisible()) {
        return;
    }
    UiRect rc = GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    //Value tooltips and tick labels may be drawn outside the control rectangle, so the invalidated area needs to be expanded accordingly
    IFont* pFont = GetIFontById(GetFontId());
    const int32_t nFontHeight = (pFont != nullptr) ? pFont->FontSize() : Dpi().GetScaleInt(12);
    //Keep consistent with PaintTooltip geometry: tooltip height = text line height + top/bottom padding, plus the small arrow and thumb gap
    const int32_t nArrow = Dpi().GetScaleInt(5);
    const int32_t nGapToThumb = Dpi().GetScaleInt(4);
    const int32_t nBubbleHeight = std::max(Dpi().GetScaleInt(20), nFontHeight + Dpi().GetScaleInt(8));
    if (IsHorizontal()) {
        //Top: tooltip + small arrow + gap (with extra margin); bottom: tick labels
        rc.top -= nBubbleHeight + nArrow + nGapToThumb + Dpi().GetScaleInt(8);
        rc.bottom += nFontHeight + m_nMarkLabelGap + Dpi().GetScaleInt(4);
        //The tooltip is centered on the thumb and may exceed the control's left/right boundaries
        rc.left -= Dpi().GetScaleInt(120);
        rc.right += Dpi().GetScaleInt(120);
    }
    else {
        //Left: value tooltip; right: tick labels (width expanded by an empirical amount)
        rc.left -= Dpi().GetScaleInt(120);
        rc.right += Dpi().GetScaleInt(160);
    }
    const UiPoint scrollBoxOffset = GetScrollOffsetInScrollBox();
    rc.Offset(-scrollBoxOffset.x, -scrollBoxOffset.y);
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        pWindow->Invalidate(rc);
    }
}

void RangeSlider::CancelTooltipHideTask()
{
    if (m_nTooltipHideTaskId != 0) {
        GlobalManager::Instance().Thread().CancelTask(m_nTooltipHideTaskId);
        m_nTooltipHideTaskId = 0;
    }
}

void RangeSlider::KeepTooltip(ThumbPart part)
{
    CancelTooltipHideTask();
    m_bTooltipSuppressed = false;
    if (m_keepTooltipThumb != part) {
        m_keepTooltipThumb = part;
        InvalidateExtras();
    }
}

void RangeSlider::ScheduleTooltipHide()
{
    CancelTooltipHideTask();
    if (m_keepTooltipThumb == kThumbNone) {
        return;
    }
    //Keep showing for a while after dragging ends, then hide automatically
    constexpr int32_t kTooltipHideDelayMs = 1000;
    m_nTooltipHideTaskId = GlobalManager::Instance().Thread().PostDelayedTask(
        kThreadUI,
        [this]() {
            m_nTooltipHideTaskId = 0;
            m_keepTooltipThumb = kThumbNone;
            //Suppress hover display so the tooltip is not immediately redrawn while the mouse is still over the thumb
            m_bTooltipSuppressed = true;
            InvalidateExtras();
        },
        kTooltipHideDelayMs);
}

void RangeSlider::HandleEvent(const EventArgs& msg)
{
    if (IsDisabledEvents(msg)) {
        //For mouse/keyboard messages, a disabled control forwards them to the parent control
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        else {
            BaseClass::HandleEvent(msg);
        }
        return;
    }

    if ((msg.eventType == kEventMouseButtonDown) || (msg.eventType == kEventMouseDoubleClick)) {
        UiPoint newPtMouse(msg.ptMouse);
        newPtMouse.Offset(GetScrollOffsetInScrollBox());
        if (GetLowThumbRect().ContainsPt(newPtMouse)) {
            m_dragThumb = kThumbLow;
            SetMouseFocused(true);
            KeepTooltip(m_dragThumb);
            InvalidateExtras();
            return;
        }
        if (GetHighThumbRect().ContainsPt(newPtMouse)) {
            m_dragThumb = kThumbHigh;
            SetMouseFocused(true);
            KeepTooltip(m_dragThumb);
            InvalidateExtras();
            return;
        }
        //Click on the track: by default the value jumps immediately and a drag starts (moving whichever thumb is closer to the click position)
        if (m_bClickToJump && IsEnabled() && IsMouseEnabled()) {
            const double fValue = ValueFromMousePt(newPtMouse);
            const double fDistLow = std::fabs(fValue - GetLowValue());
            const double fDistHigh = std::fabs(fValue - GetHighValue());
            //When the two thumbs overlap, prefer the thumb that can move toward the clicked value,
            //to avoid selecting a thumb blocked by the other one that cannot move.
            const bool bCanMoveLow = (fValue <= GetHighValue() - m_fMinRange + 0.0001);
            const bool bCanMoveHigh = (fValue >= GetLowValue() + m_fMinRange - 0.0001);
            bool bDragLow = (fDistLow <= fDistHigh);
            if (bDragLow && !bCanMoveLow && bCanMoveHigh) {
                bDragLow = false;
            }
            else if (!bDragLow && !bCanMoveHigh && bCanMoveLow) {
                bDragLow = true;
            }
            if (bDragLow) {
                m_dragThumb = kThumbLow;
                SetLowValue(fValue);
            }
            else {
                m_dragThumb = kThumbHigh;
                SetHighValue(fValue);
            }
            SetMouseFocused(true);
            KeepTooltip(m_dragThumb);
        }
        return;
    }

    if (msg.eventType == kEventMouseButtonUp) {
        if (IsMouseFocused()) {
            //When click-to-jump is disabled, the value jumps only after the mouse button is released
            if (!m_bClickToJump) {
                UiPoint ptMouse(msg.ptMouse);
                ptMouse.Offset(GetScrollOffsetInScrollBox());
                const double fValue = ValueFromMousePt(ptMouse);
                if (m_dragThumb == kThumbLow) {
                    if ((fValue > GetLowValue()) && (GetLowValue() + 0.0001 >= GetHighValue() - m_fMinRange)) {
                        SetHighValue(fValue);
                    }
                    else {
                        SetLowValue(fValue);
                    }
                }
                else if (m_dragThumb == kThumbHigh) {
                    if ((fValue < GetHighValue()) && (GetHighValue() - 0.0001 <= GetLowValue() + m_fMinRange)) {
                        SetLowValue(fValue);
                    }
                    else {
                        SetHighValue(fValue);
                    }
                }
            }
            m_dragThumb = kThumbNone;
            SetMouseFocused(false);
            //After releasing the mouse, keep the tooltip for a while, then let it disappear automatically
            ScheduleTooltipHide();
            InvalidateExtras();
        }
        return;
    }

    if (msg.eventType == kEventMouseMove) {
        UiPoint ptMouse(msg.ptMouse);
        ptMouse.Offset(GetScrollOffsetInScrollBox());

        //Update the thumb the mouse hovers over (used to paint the hovered state image)
        const ThumbPart oldHover = m_hoverThumb;
        if (GetLowThumbRect().ContainsPt(ptMouse)) {
            m_hoverThumb = kThumbLow;
        }
        else if (GetHighThumbRect().ContainsPt(ptMouse)) {
            m_hoverThumb = kThumbHigh;
        }
        else {
            m_hoverThumb = kThumbNone;
        }
        if (oldHover != m_hoverThumb) {
            InvalidateExtras();
        }

        if (IsMouseFocused()) {
            const double fValue = ValueFromMousePt(ptMouse);
            if (m_dragThumb == kThumbLow) {
                if ((fValue > GetLowValue()) && (GetLowValue() + 0.0001 >= GetHighValue() - m_fMinRange)) {
                    //Low thumb blocked by high thumb: drag the high thumb instead, so it can keep moving up (right) even when both thumbs overlap
                    m_dragThumb = kThumbHigh;
                    SetHighValue(fValue);
                }
                else {
                    SetLowValue(fValue);
                }
            }
            else if (m_dragThumb == kThumbHigh) {
                if ((fValue < GetHighValue()) && (GetHighValue() - 0.0001 <= GetLowValue() + m_fMinRange)) {
                    //High thumb blocked by low thumb: drag the low thumb instead, so it can keep moving down (left) even when both thumbs overlap
                    m_dragThumb = kThumbLow;
                    SetLowValue(fValue);
                }
                else {
                    SetHighValue(fValue);
                }
            }
            KeepTooltip(m_dragThumb);
            return;
        }
        return;
    }

    if (msg.eventType == kEventMouseEnter) {
        //After the mouse re-enters the control, restore the "show tooltip on hover" behavior
        if (m_bTooltipSuppressed) {
            m_bTooltipSuppressed = false;
            InvalidateExtras();
        }
    }

    if (msg.eventType == kEventMouseLeave) {
        if (m_hoverThumb != kThumbNone) {
            m_hoverThumb = kThumbNone;
            m_bTooltipSuppressed = false;
            InvalidateExtras();
        }
        if (!IsMouseFocused()) {
            //Mouse left and not dragging: hide the tooltip immediately
            CancelTooltipHideTask();
            m_keepTooltipThumb = kThumbNone;
            m_bTooltipSuppressed = false;
            InvalidateExtras();
        }
    }

    Progress::HandleEvent(msg);
}

void RangeSlider::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    //dui does not support variable expansion in attribute values, so the value is used as is
    const std::string& strValue = strValue2;
    if ((strName == "low_value") || (strName == "lowvalue")) {
        SetLowValue(StringUtil::StringToDouble(strValue));
    }
    else if ((strName == "high_value") || (strName == "highvalue")) {
        SetHighValue(StringUtil::StringToDouble(strValue));
    }
    else if (strName == "value") {
        //High value (same semantics as the single-thumb slider controls)
        SetHighValue(StringUtil::StringToDouble(strValue));
    }
    else if ((strName == "min_range") || (strName == "minrange")) {
        SetMinRange(StringUtil::StringToDouble(strValue));
    }
    else if ((strName == "range_color") || (strName == "rangecolor")) {
        SetRangeColor(strValue);
    }
    else if ((strName == "range_radius") || (strName == "rangeradius")) {
        SetRangeRadius(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "click_to_jump") || (strName == "clicktojump")) {
        //dui has no StringUtil::IsValueTrue; booleans are compared against "true", as in the other dui controls
        SetClickToJump(strValue == "true");
    }
    else if ((strName == "thumb_size") || (strName == "thumbsize")) {
        UiSize szXY;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szXY);
        SetThumbSize(szXY, true);
    }
    else if ((strName == "thumb_normal_image") || (strName == "thumbnormalimage")) {
        SetThumbStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "thumb_hovered_image") || (strName == "thumb_hot_image") || (strName == "thumbhotimage")) {
        SetThumbStateImage(kControlStateHot, strValue);
    }
    else if ((strName == "thumb_pressed_image") || (strName == "thumb_pushed_image") || (strName == "thumbpushedimage")) {
        SetThumbStateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "thumb_disabled_image") || (strName == "thumbdisabledimage")) {
        SetThumbStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "high_thumb_normal_image") || (strName == "highthumbnormalimage")) {
        SetHighThumbStateImage(kControlStateNormal, strValue);
    }
    else if ((strName == "high_thumb_hovered_image") || (strName == "high_thumb_hot_image") || (strName == "highthumbhotimage")) {
        SetHighThumbStateImage(kControlStateHot, strValue);
    }
    else if ((strName == "high_thumb_pressed_image") || (strName == "high_thumb_pushed_image") || (strName == "highthumbpushedimage")) {
        SetHighThumbStateImage(kControlStatePushed, strValue);
    }
    else if ((strName == "high_thumb_disabled_image") || (strName == "highthumbdisabledimage")) {
        SetHighThumbStateImage(kControlStateDisabled, strValue);
    }
    else if ((strName == "tooltip_open") || (strName == "tooltipopen")) {
        SetTooltipOpen(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "tooltip_format") || (strName == "tooltipformat")) {
        SetTooltipFormat(strValue);
    }
    else if ((strName == "tooltip_format_id") || (strName == "tooltipformatid")) {
        SetTooltipFormatId(strValue);
    }
    else if ((strName == "tooltip_bkcolor") || (strName == "tooltip_bg_color") ||
             (strName == "tooltipbkcolor") || (strName == "tooltipbgcolor")) {
        SetTooltipBkColor(strValue);
    }
    else if ((strName == "tooltip_text_color") || (strName == "tooltiptextcolor")) {
        SetTooltipTextColor(strValue);
    }
    else if (strName == "marks") {
        SetMarks(strValue);
    }
    else if ((strName == "mark_color") || (strName == "mark_dot_color") ||
             (strName == "markcolor") || (strName == "markdotcolor")) {
        SetMarkColor(strValue);
    }
    else if ((strName == "mark_label_color") || (strName == "marklabelcolor")) {
        SetMarkLabelColor(strValue);
    }
    else if ((strName == "mark_dot_size") || (strName == "markdotsize")) {
        SetMarkDotSize(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == "mark_label_gap") || (strName == "marklabelgap")) {
        SetMarkLabelGap(StringUtil::StringToInt32(strValue), true);
    }
    else if ((strName == "snap_to_marks") || (strName == "snaptomarks")) {
        SetSnapToMarks(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "included") {
        SetIncluded(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "min") || (strName == "max")) {
        BaseClass::SetAttribute(strName, strValue);
        //After a boundary change the low value may be out of range and has to be clamped again
        ClampLowValue();
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void RangeSlider::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiSize szThumbSize = GetThumbSize();
    szThumbSize = Dpi().GetScaleSize(szThumbSize, nOldDpiScale);
    SetThumbSize(szThumbSize, false);

    m_nMarkDotSize = Dpi().GetScaleInt(m_nMarkDotSize, nOldDpiScale);
    m_nMarkLabelGap = Dpi().GetScaleInt(m_nMarkLabelGap, nOldDpiScale);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void RangeSlider::PaintStateImages(IRender* pRender)
{
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        return;
    }

    //Highlighted range (falls back to progress_color when the color is not configured)
    const std::string strRangeColor = m_strRangeColor.empty() ? GetProgressColor() : m_strRangeColor;
    const UiColor rangeColor = GetUiColor(strRangeColor);
    const UiRect& rc = GetRect();
    if (rangeColor.GetARGB() != 0) {
        const UiRect rcLow = CalcRangeRect(GetLowValue());
        const UiRect rcHigh = CalcRangeRect(GetHighValue());

        int32_t nRadius = 0;
        auto PaintBand = [&](int32_t nLeft, int32_t nTop, int32_t nRight, int32_t nBottom) {
            UiRect rcBand(nLeft, nTop, nRight, nBottom);
            if (rcBand.IsEmpty()) {
                return;
            }
            if (nRadius > 0) {
                const int32_t nMaxRadius = std::min(rcBand.Width(), rcBand.Height()) / 2;
                const int32_t nUseRadius = std::min(nRadius, nMaxRadius);
                pRender->FillRoundRect(UiRectF::MakeFromRect(rcBand), (float)nUseRadius, (float)nUseRadius, rangeColor, GetAlpha());
            }
            else {
                pRender->FillRect(UiRectF::MakeFromRect(rcBand), rangeColor, GetAlpha());
            }
        };

        nRadius = Dpi().GetScaleInt(m_nRangeRadius);
        if (IsHorizontal()) {
            if (m_bIncluded) {
                //Highlight between the two thumbs
                PaintBand(rc.left + rcLow.right, rc.top, rc.left + rcHigh.right, rc.bottom);
            }
            else {
                //Highlight the two segments outside the thumbs
                PaintBand(rc.left, rc.top, rc.left + rcLow.right, rc.bottom);
                PaintBand(rc.left + rcHigh.right, rc.top, rc.right, rc.bottom);
            }
        }
        else {
            if (m_bIncluded) {
                PaintBand(rc.left, rc.top + rcHigh.top, rc.right, rc.top + rcLow.top);
            }
            else {
                PaintBand(rc.left, rc.top, rc.right, rc.top + rcHigh.top);
                PaintBand(rc.left, rc.top + rcLow.top, rc.right, rc.bottom);
            }
        }
    }

    //Tick dots and tick labels
    PaintMarks(pRender);

    //Two thumbs
    PaintThumb(pRender, kThumbLow);
    PaintThumb(pRender, kThumbHigh);

    //Value tooltips (drawn on top)
    PaintTooltips(pRender);
}

void RangeSlider::PaintThumb(IRender* pRender, ThumbPart part)
{
    UiRect rcThumb = (part == kThumbLow) ? GetLowThumbRect() : GetHighThumbRect();
    rcThumb.left -= GetRect().left;
    rcThumb.top -= GetRect().top;
    rcThumb.right -= GetRect().left;
    rcThumb.bottom -= GetRect().top;

    //Choose the image set: use the images configured for the high thumb when present, otherwise fall back to the low thumb images
    const StateImage* pStateImage = &m_thumbStateImage;
    if ((part == kThumbHigh) && m_highThumbStateImage.HasImage()) {
        pStateImage = &m_highThumbStateImage;
    }

    //State priority: disabled > dragging (pressed) > hovered > normal
    ControlStateType stateType = kControlStateNormal;
    if (!IsEnabled()) {
        stateType = kControlStateDisabled;
    }
    else if ((m_dragThumb == part) && IsMouseFocused()) {
        stateType = kControlStatePushed;
    }
    else if ((GetState() == kControlStateHot) && (m_hoverThumb == part)) {
        stateType = kControlStateHot;
    }

    Image* pThumbImage = pStateImage->GetStateImage(stateType);
    if ((pThumbImage == nullptr) && (stateType != kControlStateNormal)) {
        //Fall back to the normal state image
        pThumbImage = pStateImage->GetStateImage(kControlStateNormal);
    }
    if (pThumbImage == nullptr) {
        return;
    }

    m_sImageModify.clear();
    m_sImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", rcThumb.left, rcThumb.top, rcThumb.right, rcThumb.bottom);
    PaintImage(pRender, pThumbImage, m_sImageModify.c_str());
}

void RangeSlider::ClearImageCache()
{
    BaseClass::ClearImageCache();
    m_thumbStateImage.ClearImageCache();
    m_highThumbStateImage.ClearImageCache();
}

} // namespace ui

#include "dui/Control/Switch.h"
#include "dui/Core/GlobalManager.h"
#include <algorithm>
#include <cmath>

namespace ui
{

Switch::Switch(Window* pWindow) :
    BaseClass(pWindow),
    m_nAnimationMs(160),
    m_nAnimValue(0),
    m_strTrackOffColor("bg_switch_track_off"),
    m_strTrackOnColor("bg_switch_track_on"),
    m_strThumbOffColor("bg_switch_thumb_off"),
    m_strThumbOnColor("bg_switch_thumb_on"),
    m_strTextOnColor("bg_switch_thumb_on"),
    m_strTextOffColor("text_default"),
    m_strTrackDisabledColor("bg_switch_track_off"),
    m_strThumbDisabledColor("bg_switch_thumb_on"),
    m_strLoadingColor("color_accent"),
    m_nThumbPadding(0),
    m_bLoading(false),
    m_nLoadingAngle(0)
{
}

Switch::~Switch()
{
    m_loadingTimer.Cancel();
}

std::string Switch::GetType() const
{
    return DUI_CTR_SWITCH;
}

void Switch::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    // Attributes such as image paths may contain ${VAR} variables; expand them before parsing
    std::string strValue = GetExpandVarStrings(strValue2);
    if ((strName == "switch_animation_ms") || (strName == "animation_ms")) {
        SetAnimationDuration(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "track_off_color") || (strName == "trackoffcolor")) {
        SetTrackOffColor(strValue);
    }
    else if ((strName == "track_on_color") || (strName == "trackoncolor")) {
        SetTrackOnColor(strValue);
    }
    else if ((strName == "thumb_off_color") || (strName == "thumboffcolor")) {
        SetThumbOffColor(strValue);
    }
    else if ((strName == "thumb_on_color") || (strName == "thumboncolor")) {
        SetThumbOnColor(strValue);
    }
    else if ((strName == "track_off_image") || (strName == "trackoffimage")) {
        SetTrackOffImage(strValue);
    }
    else if ((strName == "track_on_image") || (strName == "trackonimage")) {
        SetTrackOnImage(strValue);
    }
    else if ((strName == "thumb_off_image") || (strName == "thumboffimage")) {
        SetThumbOffImage(strValue);
    }
    else if ((strName == "thumb_on_image") || (strName == "thumbonimage")) {
        SetThumbOnImage(strValue);
    }
    else if (strName == "thumb_padding") {
        SetThumbPadding(StringUtil::StringToInt32(strValue));
    }
    else if ((strName == "switch_text_on") || (strName == "switchtexton")) {
        SetTextOn(strValue);
    }
    else if ((strName == "switch_text_off") || (strName == "switchtextoff")) {
        SetTextOff(strValue);
    }
    else if ((strName == "switch_text_on_color") || (strName == "switchtextoncolor")) {
        SetTextOnColor(strValue);
    }
    else if ((strName == "switch_text_off_color") || (strName == "switchtextoffcolor")) {
        SetTextOffColor(strValue);
    }
    else if ((strName == "switch_image_on") || (strName == "switchimageon")) {
        SetImageOn(strValue);
    }
    else if ((strName == "switch_image_off") || (strName == "switchimageoff")) {
        SetImageOff(strValue);
    }
    else if ((strName == "switch_loading") || (strName == "switchloading")) {
        SetLoading(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "switch_loading_color") || (strName == "switchloadingcolor")) {
        SetLoadingColor(strValue);
    }
    else if ((strName == "track_disabled_color") || (strName == "trackdisabledcolor")) {
        SetTrackDisabledColor(strValue);
    }
    else if ((strName == "thumb_disabled_color") || (strName == "thumbdisabledcolor")) {
        SetThumbDisabledColor(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void Switch::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    m_nThumbPadding = Dpi().GetScaleInt(m_nThumbPadding, nOldDpiScale);

    //The image attributes have to be re-parsed with the new DPI
    UpdateSwitchImage(m_pTrackOffImage, m_strTrackOffImage);
    UpdateSwitchImage(m_pTrackOnImage, m_strTrackOnImage);
    UpdateSwitchImage(m_pThumbOffImage, m_strThumbOffImage);
    UpdateSwitchImage(m_pThumbOnImage, m_strThumbOnImage);
    UpdateSwitchImage(m_pImageOn, m_strImageOn);
    UpdateSwitchImage(m_pImageOff, m_strImageOff);
}

void Switch::SetAnimationDuration(int32_t nMs)
{
    m_nAnimationMs = nMs;
    if (m_nAnimationMs < 0) {
        m_nAnimationMs = 0;
    }
}

void Switch::SetTrackOffColor(const std::string& strColor)
{
    m_strTrackOffColor = strColor;
    Invalidate();
}

void Switch::SetTrackOnColor(const std::string& strColor)
{
    m_strTrackOnColor = strColor;
    Invalidate();
}

void Switch::SetThumbOffColor(const std::string& strColor)
{
    m_strThumbOffColor = strColor;
    Invalidate();
}

void Switch::SetThumbOnColor(const std::string& strColor)
{
    m_strThumbOnColor = strColor;
    Invalidate();
}

void Switch::UpdateSwitchImage(std::unique_ptr<Image>& pImage, const std::string& strImage)
{
    if (strImage.empty()) {
        pImage.reset();
        return;
    }
    if (pImage == nullptr) {
        pImage = std::make_unique<Image>();
        pImage->SetControl(this);
    }
    pImage->SetImageString(strImage, Dpi());
}

void Switch::SetTrackOffImage(const std::string& strImage)
{
    m_strTrackOffImage = strImage;
    UpdateSwitchImage(m_pTrackOffImage, strImage);
    Invalidate();
}

void Switch::SetTrackOnImage(const std::string& strImage)
{
    m_strTrackOnImage = strImage;
    UpdateSwitchImage(m_pTrackOnImage, strImage);
    Invalidate();
}

void Switch::SetThumbOffImage(const std::string& strImage)
{
    m_strThumbOffImage = strImage;
    UpdateSwitchImage(m_pThumbOffImage, strImage);
    Invalidate();
}

void Switch::SetThumbOnImage(const std::string& strImage)
{
    m_strThumbOnImage = strImage;
    UpdateSwitchImage(m_pThumbOnImage, strImage);
    Invalidate();
}

void Switch::SetThumbPadding(int32_t nPadding, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        nPadding = Dpi().GetScaleInt(nPadding);
    }
    if (nPadding < 0) {
        nPadding = 0;
    }
    m_nThumbPadding = nPadding;
    Invalidate();
}

void Switch::SetTextOn(const std::string& strText)
{
    m_strTextOn = strText;
    Invalidate();
}

void Switch::SetTextOff(const std::string& strText)
{
    m_strTextOff = strText;
    Invalidate();
}

void Switch::SetTextOnColor(const std::string& strColor)
{
    m_strTextOnColor = strColor;
    Invalidate();
}

void Switch::SetTextOffColor(const std::string& strColor)
{
    m_strTextOffColor = strColor;
    Invalidate();
}

void Switch::SetImageOn(const std::string& strImage)
{
    m_strImageOn = strImage;
    UpdateSwitchImage(m_pImageOn, strImage);
    Invalidate();
}

void Switch::SetImageOff(const std::string& strImage)
{
    m_strImageOff = strImage;
    UpdateSwitchImage(m_pImageOff, strImage);
    Invalidate();
}

void Switch::SetLoading(bool bLoading)
{
    if (m_bLoading == bLoading) {
        return;
    }
    m_bLoading = bLoading;
    m_nLoadingAngle = 0;

    if (m_bLoading) {
        auto playCallback = UiBind(&Switch::OnLoadingTimer, this);
        GlobalManager::Instance().Timer().AddTimer(m_loadingTimer.GetWeakFlag(), playCallback, 60);
    }
    else {
        m_loadingTimer.Cancel();
    }
    Invalidate();
}

void Switch::SetLoadingColor(const std::string& strColor)
{
    m_strLoadingColor = strColor;
    Invalidate();
}

void Switch::SetTrackDisabledColor(const std::string& strColor)
{
    m_strTrackDisabledColor = strColor;
    Invalidate();
}

void Switch::SetThumbDisabledColor(const std::string& strColor)
{
    m_strThumbDisabledColor = strColor;
    Invalidate();
}

void Switch::OnLoadingTimer()
{
    if (!m_bLoading) {
        m_loadingTimer.Cancel();
        return;
    }
    m_nLoadingAngle = (m_nLoadingAngle + 30) % 360;
    Invalidate();
}

bool Switch::HasTrackImages() const
{
    return (m_pTrackOffImage != nullptr) && !m_pTrackOffImage->GetImagePath().empty() &&
           (m_pTrackOnImage != nullptr) && !m_pTrackOnImage->GetImagePath().empty();
}

bool Switch::HasThumbImages() const
{
    return (m_pThumbOffImage != nullptr) && !m_pThumbOffImage->GetImagePath().empty() &&
           (m_pThumbOnImage != nullptr) && !m_pThumbOnImage->GetImagePath().empty();
}

void Switch::DrawSwitchImage(IRender* pRender, Image* pImage, const UiRect& rcDest, uint8_t nAlpha) const
{
    if ((pRender == nullptr) || (pImage == nullptr) || (nAlpha == 0)) {
        return;
    }
    PaintImage(pRender, pImage, "", static_cast<int32_t>(nAlpha), nullptr, &rcDest, nullptr);
}

UiColor Switch::LerpColor(UiColor colorFrom, UiColor colorTo, double t)
{
    auto lerp = [t](uint8_t from, uint8_t to) -> uint8_t {
        return (uint8_t)(from + (to - from) * t);
    };
    return UiColor(UiColor::MakeARGB(lerp(colorFrom.GetA(), colorTo.GetA()),
                                     lerp(colorFrom.GetR(), colorTo.GetR()),
                                     lerp(colorFrom.GetG(), colorTo.GetG()),
                                     lerp(colorFrom.GetB(), colorTo.GetB())));
}

int32_t Switch::GetEffectiveAnimValue() const
{
    if (!IsEnabled()) {
        // No animation transition when disabled; use the target value directly
        return IsSelected() ? 100 : 0;
    }
    return m_nAnimValue;
}

UiRect Switch::GetThumbRect() const
{
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);

    //The side length of the square thumb image box equals the track height (shadows and other padding are drawn inside the image)
    const int32_t nSize = rc.Height();
    const int32_t nCenterY = rc.CenterY();

    // The center x of the thumb square frame slides with animation progress
    const int32_t nAnimValue = GetEffectiveAnimValue();
    const int32_t nMinX = rc.left + m_nThumbPadding + nSize / 2;
    const int32_t nMaxX = rc.right - m_nThumbPadding - nSize / 2;
    int32_t nCenterX = nMinX;
    if (nMaxX > nMinX) {
        nCenterX = nMinX + (nMaxX - nMinX) * nAnimValue / 100;
    }

    UiRect thumbRect;
    thumbRect.left = nCenterX - nSize / 2;
    thumbRect.right = nCenterX + nSize / 2;
    thumbRect.top = nCenterY - nSize / 2;
    thumbRect.bottom = nCenterY + nSize / 2;
    return thumbRect;
}

void Switch::PaintStateColors(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }

    const bool bEnabled = IsEnabled();
    const double t = GetEffectiveAnimValue() / 100.0;

    //Track image: the off/on images cross-fade according to the progress
    if (HasTrackImages()) {
        if (bEnabled) {
            DrawSwitchImage(pRender, m_pTrackOffImage.get(), rc,
                            static_cast<uint8_t>((1.0 - t) * 255.0));
            DrawSwitchImage(pRender, m_pTrackOnImage.get(), rc,
                            static_cast<uint8_t>(t * 255.0));
        }
        else {
            // Disabled state always uses the unselected track image
            DrawSwitchImage(pRender, m_pTrackOffImage.get(), rc, 255);
        }
        return;
    }

    //Without images, paint the track with the semantic color (corner radius = half of the height), interpolating the color by progress
    const float fRound = (float)rc.Height() / 2.0f;
    UiColor trackColor;
    if (bEnabled) {
        trackColor = LerpColor(GetUiColor(m_strTrackOffColor), GetUiColor(m_strTrackOnColor), t);
    }
    else {
        trackColor = GetUiColor(m_strTrackDisabledColor.empty() ? m_strTrackOffColor : m_strTrackDisabledColor);
    }
    pRender->FillRoundRect(UiRectF((float)rc.left, (float)rc.top, (float)rc.right, (float)rc.bottom), fRound, fRound, trackColor, GetAlpha());
}

void Switch::PaintStateImages(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }

    const bool bEnabled = IsEnabled();
    const double t = GetEffectiveAnimValue() / 100.0;

    //Thumb image: the square box slides along the track and the off/on images cross-fade according to the progress
    if (HasThumbImages()) {
        UiRect thumbRect = GetThumbRect();
        if ((thumbRect.Width() > 0) && (thumbRect.Height() > 0)) {
            if (bEnabled) {
                DrawSwitchImage(pRender, m_pThumbOffImage.get(), thumbRect,
                                static_cast<uint8_t>((1.0 - t) * 255.0));
                DrawSwitchImage(pRender, m_pThumbOnImage.get(), thumbRect,
                                static_cast<uint8_t>(t * 255.0));
            }
            else {
                // Disabled state always uses the thumb image corresponding to the current selected state
                DrawSwitchImage(pRender, IsSelected() ? m_pThumbOnImage.get() : m_pThumbOffImage.get(), thumbRect, 255);
            }
            if (m_bLoading) {
                PaintLoadingIndicator(pRender, thumbRect);
            }
        }
        return;
    }

    //Without images, paint the round thumb with the semantic color (diameter = track height - 2 * padding), interpolating the color by progress
    UiRect rc = GetRect();
    UiPadding rcPadding = GetControlPadding();
    rc.Deflate(rcPadding);
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }
    const int32_t nThumbMargin = Dpi().GetScaleInt(2);
    const int32_t nThumbSize = rc.Height() - nThumbMargin * 2;
    if (nThumbSize <= 0) {
        return;
    }
    const int32_t nAnimValue = GetEffectiveAnimValue();
    const int32_t nMinX = rc.left + nThumbMargin + nThumbSize / 2;
    const int32_t nMaxX = rc.right - nThumbMargin - nThumbSize / 2;
    int32_t nCenterX = nMinX;
    if (nMaxX > nMinX) {
        nCenterX = nMinX + (nMaxX - nMinX) * nAnimValue / 100;
    }
    UiRect thumbRect;
    thumbRect.left = nCenterX - nThumbSize / 2;
    thumbRect.right = nCenterX + nThumbSize / 2;
    thumbRect.top = rc.CenterY() - nThumbSize / 2;
    thumbRect.bottom = rc.CenterY() + nThumbSize / 2;

    const float fRound = (float)thumbRect.Height() / 2.0f;
    UiColor thumbColor;
    if (bEnabled) {
        thumbColor = LerpColor(GetUiColor(m_strThumbOffColor), GetUiColor(m_strThumbOnColor), t);
    }
    else {
        thumbColor = GetUiColor(m_strThumbDisabledColor.empty() ? m_strThumbOffColor : m_strThumbDisabledColor);
    }
    pRender->FillRoundRect(UiRectF((float)thumbRect.left, (float)thumbRect.top, (float)thumbRect.right, (float)thumbRect.bottom), fRound, fRound, thumbColor, GetAlpha());

    if (m_bLoading) {
        PaintLoadingIndicator(pRender, thumbRect);
    }
}

void Switch::PaintText(IRender* pRender)
{
    BaseClass::PaintText(pRender);
    if (pRender == nullptr) {
        return;
    }
    if (m_strTextOn.empty() && m_strTextOff.empty() && (m_pImageOn == nullptr) && (m_pImageOff == nullptr)) {
        return;
    }

    UiRect rc = GetRect();
    rc.Deflate(GetControlPadding());
    if ((rc.Width() <= 0) || (rc.Height() <= 0)) {
        return;
    }

    const UiRect thumbRect = GetThumbRect();
    const int32_t nTextPadding = std::max<int32_t>(2, rc.Height() / 8);
    const int32_t nGap = std::max<int32_t>(2, rc.Height() / 10);

    // Selected text is on the left of the thumb; unselected text is on the right of the thumb
    const UiRect rcOn(rc.left + nTextPadding, rc.top, thumbRect.left - nGap, rc.bottom);
    const UiRect rcOff(thumbRect.right + nGap, rc.top, rc.right - nTextPadding, rc.bottom);
    if ((rcOn.Width() <= 0) && (rcOff.Width() <= 0)) {
        return;
    }

    const bool bEnabled = IsEnabled();
    const double t = GetEffectiveAnimValue() / 100.0;
    const uint8_t nOnAlpha = static_cast<uint8_t>(t * 255.0);
    const uint8_t nOffAlpha = static_cast<uint8_t>((1.0 - t) * 255.0);
    const UiColor onColor = GetUiColor(bEnabled ? m_strTextOnColor : "text_disabled");
    const UiColor offColor = GetUiColor(bEnabled ? m_strTextOffColor : "text_disabled");

    PaintSwitchContent(pRender, rcOn, m_strTextOn, m_pImageOn.get(), onColor, nOnAlpha);
    PaintSwitchContent(pRender, rcOff, m_strTextOff, m_pImageOff.get(), offColor, nOffAlpha);
}

void Switch::PaintSwitchContent(IRender* pRender, const UiRect& rcContent, const std::string& strText,
                                Image* pImage, UiColor textColor, uint8_t nAlpha) const
{
    if ((pRender == nullptr) || (nAlpha == 0) || rcContent.IsEmpty()) {
        return;
    }
    if (strText.empty() && (pImage == nullptr)) {
        return;
    }

    DrawStringParam drawParam = GetDrawParam();
    drawParam.dwTextColor = textColor;
    drawParam.uFade = nAlpha;
    drawParam.uFormat = TEXT_LEFT | TEXT_VCENTER | TEXT_SINGLELINE;

    int32_t nTextWidth = 0;
    if (!strText.empty()) {
        MeasureStringParam measureParam;
        measureParam.pFont = drawParam.pFont;
        measureParam.uFormat = TEXT_SINGLELINE;
        nTextWidth = pRender->MeasureString(strText, measureParam).Width();
    }

    const bool bHasImage = (pImage != nullptr);
    const int32_t nIconSize = std::max<int32_t>(8, rcContent.Height() / 2);
    const int32_t nIconGap = 2;
    const int32_t nGap = (bHasImage && !strText.empty()) ? nIconGap : 0;
    const int32_t nTotalWidth = (bHasImage ? nIconSize : 0) + nGap + nTextWidth;

    int32_t nStartX = rcContent.CenterX() - nTotalWidth / 2;
    if (bHasImage) {
        const int32_t nIconTop = rcContent.CenterY() - nIconSize / 2;
        const uint8_t nImageAlpha = IsEnabled() ? nAlpha : std::min<uint8_t>(nAlpha, 128);
        DrawSwitchImage(pRender, pImage, UiRect(nStartX, nIconTop, nStartX + nIconSize, nIconTop + nIconSize), nImageAlpha);
        nStartX += nIconSize + nGap;
    }
    if (!strText.empty()) {
        // Reserve 2 pixels of margin to avoid text clipping caused by measurement error
        drawParam.textRect = UiRect(nStartX, rcContent.top, nStartX + nTextWidth + 2, rcContent.bottom);
        pRender->DrawString(strText, drawParam);
    }
}

void Switch::PaintLoadingIndicator(IRender* pRender, const UiRect& rcThumb) const
{
    if ((pRender == nullptr) || rcThumb.IsEmpty()) {
        return;
    }
    const UiColor color = GetUiColor(IsEnabled() ? m_strLoadingColor : "text_disabled");

    const float fCenterX = static_cast<float>(rcThumb.CenterX());
    const float fCenterY = static_cast<float>(rcThumb.CenterY());
    const float fRadius = std::max(2.0f, static_cast<float>(rcThumb.Width()) / 4.0f);
    const float fDotRadius = std::max(1.0f, static_cast<float>(rcThumb.Width()) / 10.0f);

    // 8 dots distributed by angle, with opacity decreasing from head to tail, forming a spinning indicator
    constexpr double fPi = 3.14159265358979323846;
    for (int32_t nIndex = 0; nIndex < 8; ++nIndex) {
        const double fAngle = (m_nLoadingAngle + nIndex * 45) * fPi / 180.0;
        const float fX = fCenterX + static_cast<float>(std::cos(fAngle)) * fRadius;
        const float fY = fCenterY + static_cast<float>(std::sin(fAngle)) * fRadius;
        const uint8_t nAlpha = static_cast<uint8_t>(std::max<int32_t>(79, 255 - nIndex * 22));
        pRender->FillRoundRect(UiRectF(fX - fDotRadius, fY - fDotRadius, fX + fDotRadius, fY + fDotRadius),
                               fDotRadius, fDotRadius, color, nAlpha);
    }
}

void Switch::Activate(const EventArgs* pMsg)
{
    if (m_bLoading) {
        // Disallow user toggling while loading
        return;
    }
    BaseClass::Activate(pMsg);
}

void Switch::OnPrivateSetSelected()
{
    //Update the animation target value
    const int32_t nTargetValue = IsSelected() ? 100 : 0;

    //If the control is not initialized yet (for example during XML loading) or the animation duration is 0, jump to the target value
    if (!IsInited() || (m_nAnimationMs <= 0)) {
        m_nAnimValue = nTargetValue;
        return;
    }

    //Nothing to do when the current value already is the target value
    if (m_nAnimValue == nTargetValue) {
        return;
    }

    //Stop the previous animation first
    if ((m_pAnimationPlayer != nullptr) && m_pAnimationPlayer->IsPlaying()) {
        m_pAnimationPlayer->SetCompleteCallback(nullptr);
        m_pAnimationPlayer->Stop();
    }

    m_pAnimationPlayer = std::make_unique<AnimationPlayer>();
    m_pAnimationPlayer->SetAnimationType(AnimationType::kAnimationNone);
    m_pAnimationPlayer->SetTotalMillSeconds(m_nAnimationMs);
    m_pAnimationPlayer->SetFrameIntervalMillSeconds(16);
    m_pAnimationPlayer->SetEasingFunctionType(EaseInOutQuad);
    m_pAnimationPlayer->SetStartValue(m_nAnimValue);
    m_pAnimationPlayer->SetEndValue(nTargetValue);

    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    m_pAnimationPlayer->SetPlayCallback([this, weakFlag](int32_t nValue) {
        if (weakFlag.expired()) {
            return;
        }
        m_nAnimValue = nValue;
        Invalidate();
    });
    m_pAnimationPlayer->SetCompleteCallback([this, weakFlag]() {
        if (weakFlag.expired()) {
            return;
        }
        //The animation has finished: make sure it lands on the final value
        m_nAnimValue = IsSelected() ? 100 : 0;
        Invalidate();
    });
    m_pAnimationPlayer->Start();
}

} // namespace ui

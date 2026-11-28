#include "dui/Control/Progress.h"
#include "dui/Core/GlobalManager.h"

namespace ui
{

Progress::Progress(Window* pWindow) :
    LabelTemplate<Control>(pWindow),
    m_bHorizontal(true),
    m_bStretchForeImage(true),
    m_nMaxValue(100),
    m_nMinValue(0),
    m_fCurrentValue(0),
    m_sProgressColor(),
    m_pProgressImage(nullptr),
    m_sProgressImageModify(),
    m_bMarquee(false),
    m_nMarqueeWidth(0),
    m_nMarqueeStep(0),
    m_nMarqueeElapsed(50), // for 1s 25fps,will use 20fps default
    m_nMarqueePos(0),
    m_bReverse(false)
{
    SetTextStyle(TEXT_SINGLELINE | TEXT_HCENTER, false);
    SetFixedHeight(UiFixedInt(12), true, true);
    SetMarqueeWidth(10, true);
    SetMarqueeStep(4, true);
}

Progress::~Progress()
{
    if (m_pProgressImage != nullptr) {
        delete m_pProgressImage;
        m_pProgressImage = nullptr;
    }
}

std::string Progress::GetType() const { return DUI_CTR_PROGRESS; }

bool Progress::IsHorizontal() const
{
    return m_bHorizontal;
}

void Progress::SetHorizontal(bool bHorizontal)
{
    if (m_bHorizontal != bHorizontal) {
        m_bHorizontal = bHorizontal;
        Invalidate();
    }    
}

int32_t Progress::GetMinValue() const
{
    return m_nMinValue;
}

void Progress::SetMinValue(int32_t nMin)
{
    if (m_nMinValue != nMin) {
        m_nMinValue = nMin;
        Invalidate();
    }
}

int32_t Progress::GetMaxValue() const
{
    return m_nMaxValue;
}

void Progress::SetMaxValue(int32_t nMax)
{
    if (m_nMaxValue != nMax) {
        m_nMaxValue = nMax;
        Invalidate();
    }    
}

double Progress::GetValue() const
{
    return m_fCurrentValue;
}

void Progress::SetValue(double fValue)
{
    if (fValue == m_fCurrentValue) {
        return;
    }
    m_fCurrentValue = fValue;
    if (m_fCurrentValue > m_nMaxValue) {
        m_fCurrentValue = m_nMaxValue;
    }
    if (m_fCurrentValue < m_nMinValue) {
        m_fCurrentValue = m_nMinValue;
    }
    Invalidate();
}

bool Progress::IsStretchForeImage()
{
    return m_bStretchForeImage;
}

void Progress::SetStretchForeImage(bool bStretchForeImage /*= true*/)
{
    if (m_bStretchForeImage == bStretchForeImage) {
        return;
    }
    m_bStretchForeImage = bStretchForeImage;
    Invalidate();
}

std::string Progress::GetProgressImage() const
{
    if (m_pProgressImage != nullptr) {
        return m_pProgressImage->GetImageString();
    }
    return std::string();
}

void Progress::SetProgressImage(const std::string& strImage)
{
    if (m_pProgressImage == nullptr) {
        m_pProgressImage = new Image;
    }
    m_pProgressImage->SetImageString(strImage, Dpi());
    Invalidate();
}

std::string Progress::GetProgressColor() const
{
    return m_sProgressColor.c_str();
}

void Progress::SetProgressColor(const std::string& strProgressColor)
{
    ASSERT(strProgressColor.empty() || HasUiColor(strProgressColor));
    if (m_sProgressColor == strProgressColor) {
        return;
    }
    m_sProgressColor = strProgressColor;
    Invalidate();
}

void Progress::SetAttribute(const std::string& srName, const std::string& strValue)
{
    if ((srName == "horizontal") || (srName == "hor")){
        SetHorizontal(strValue == "true");
    }
    else if (srName == "min") {
        SetMinValue(StringUtil::StringToInt32(strValue));
    }
    else if (srName == "max") {
        SetMaxValue(StringUtil::StringToInt32(strValue));
    }
    else if (srName == "value") {
        SetValue(StringUtil::StringToInt32(strValue));
    }
    else if ((srName == "progress_image") || (srName == "progressimage")){
        SetProgressImage(strValue);
    }
    else if ((srName == "stretch_fore_image") || (srName == "is_stretch_fore") || (srName == "isstretchfore")){
        SetStretchForeImage(strValue == "true");
    }
    else if ((srName == "progress_color") || (srName == "progresscolor")) {
        SetProgressColor(strValue);
    }
    else if (srName == "marquee") {
        SetMarquee(strValue == "true");
    }
    else if ((srName == "marquee_width") || (srName == "marqueewidth")){
        SetMarqueeWidth(StringUtil::StringToInt32(strValue), true);
    }
    else if ((srName == "marquee_step") || (srName == "marqueestep")){
        SetMarqueeStep(StringUtil::StringToInt32(strValue), true);
    }
    else if (srName == "reverse") {
        SetReverse(strValue == "true");
    }
    else {
        Label::SetAttribute(srName, strValue);
    }
}

void Progress::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    int32_t iValue = GetMarqueeWidth();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetMarqueeWidth(iValue, false);

    iValue = GetMarqueeStep();
    iValue = Dpi().GetScaleInt(iValue, nOldDpiScale);
    SetMarqueeStep(iValue, false);

    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
}

void Progress::PaintStateImages(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    if (m_bMarquee && !m_sProgressColor.empty()) {
        PaintMarquee(pRender);
        return;
    }

    UiRect rc = GetProgressPos();
    if (!m_sProgressColor.empty()) {
        UiColor dwProgressColor = this->GetUiColor(m_sProgressColor.c_str());
        if (dwProgressColor.GetARGB() != 0) {
            UiRect rcProgressColor = GetRect();
            if (IsHorizontal()) {
                rcProgressColor.right = rcProgressColor.left + rc.right;
            }
            else {
                rcProgressColor.top = rcProgressColor.top + rc.top;
            }
            // A rounded control wants a rounded filled part as well, otherwise
            // the colour squares off the rounded end of the track it sits on.
            float fRoundWidth = 0;
            float fRoundHeight = 0;
            if (ShouldBeRoundRectFill() && GetBorderRound(fRoundWidth, fRoundHeight)) {
                pRender->FillRoundRect(UiRectF::MakeFromRect(rcProgressColor),
                                       fRoundWidth, fRoundHeight, dwProgressColor);
            }
            else {
                pRender->FillRect(UiRectF::MakeFromRect(rcProgressColor), dwProgressColor);
            }
        }
    }
    if (rc.IsEmpty() || (m_pProgressImage == nullptr) || (m_pProgressImage->GetImageString().empty())) {
        return;
    }
    //Load image resources
    LoadImageInfo(*m_pProgressImage);

    m_sProgressImageModify.clear();
    if (m_bStretchForeImage) {
        m_sProgressImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d'", rc.left, rc.top, rc.right, rc.bottom);
    }
    else {
        ui::UiRect m_rcSrc = rc;
        std::shared_ptr<ImageInfo> pProgressImageCache = m_pProgressImage->GetImageInfo();
        if (pProgressImageCache != nullptr) {
            if (m_rcSrc.right > pProgressImageCache->GetWidth()) {
                m_rcSrc.right = pProgressImageCache->GetWidth();
            }
            if (m_rcSrc.bottom > pProgressImageCache->GetHeight()) {
                m_rcSrc.bottom = pProgressImageCache->GetHeight();
            }
        }
        m_sProgressImageModify = StringUtil::Printf("destscale='false' dest='%d,%d,%d,%d' source='%d,%d,%d,%d'"
            , rc.left, rc.top, rc.right, rc.bottom
            , m_rcSrc.left, m_rcSrc.top, m_rcSrc.right, m_rcSrc.bottom);
    }

    // Make the corner value not exceed the drawable range
    const UiRect corner = m_pProgressImage->GetImageAttribute().GetImageCorner();
    if (IsHorizontal()) {
        if (corner.left != 0 && corner.left >= rc.right) {
            std::string imageModify = m_sProgressImageModify.c_str();
            imageModify += StringUtil::Printf(" corner='%d,%d,%d,%d'",
                rc.right,
                corner.top,
                0,
                corner.bottom);
            m_sProgressImageModify = imageModify;
        }
    }
    else {
        if (corner.top != 0 && corner.top >= rc.bottom) {
            std::string imageModify = m_sProgressImageModify.c_str();
            imageModify += StringUtil::Printf(" corner='%d,%d,%d,%d'",
                corner.left,
                corner.bottom,
                corner.right,
                0);
            m_sProgressImageModify = imageModify;
        }
    }
    PaintImage(pRender, m_pProgressImage, m_sProgressImageModify.c_str());
}

UiRect Progress::GetProgressPos()
{
    int32_t nMax = GetMaxValue();
    int32_t nMin = GetMinValue();
    double fValue = GetValue();

    if (nMax <= nMin) {
        nMax = nMin + 1;
    }
    if (fValue > nMax) {
        fValue = nMax;
    }
    if (fValue < nMin) {
        fValue = nMin;
    }
    if (IsReverse()) {
        //Reverse direction
        fValue = (nMax - nMin) - fValue;
    }

    UiRect rc;
    if (IsHorizontal()) {
        rc.right = static_cast<int>(std::ceil(static_cast<double>((fValue - nMin) * (GetRect().right - GetRect().left)) / static_cast<double>(nMax - nMin)));
        rc.bottom = GetRect().bottom - GetRect().top;
    }
    else {
        rc.top = static_cast<int>(std::ceil(static_cast<double>((nMax - fValue) * (GetRect().bottom - GetRect().top)) / static_cast<double>(nMax - nMin)));
        rc.bottom = GetRect().bottom - GetRect().top;
        rc.right = GetRect().right - GetRect().left;
    }
    return rc;
}

void Progress::ClearImageCache()
{
    BaseClass::ClearImageCache();
    if (m_pProgressImage != nullptr) {
        m_pProgressImage->ClearImageCache();
    }    
}

void Progress::Play()
{
    if (!m_bMarquee || !IsVisible() || !IsEnabled()) {
        m_timer.Cancel();
        return;
    }
    m_nMarqueePos = m_nMarqueePos + GetMarqueeStep();

    ui::UiRect rc = GetRect();
    if (IsHorizontal()) {
        if (m_nMarqueePos > rc.right - rc.left) {
            m_nMarqueePos = (m_nMarqueePos - (rc.right - rc.left)) - GetMarqueeWidth();
        }
    }
    else {
        if (m_nMarqueePos > rc.bottom - rc.top) {
            m_nMarqueePos = (m_nMarqueePos - (rc.bottom - rc.top) - GetMarqueeWidth());
        }
    }

    Invalidate();
}

void Progress::PaintMarquee(IRender* pRender) 
{
    if (pRender == nullptr) {
        return;
    }
    if (!m_sProgressColor.empty()) {
        UiColor dwProgressColor = GlobalManager::Instance().Color().GetColor(m_sProgressColor.c_str());
        if (dwProgressColor.GetARGB() != 0) {
            ui::UiRect rc = GetRect();
            if (IsHorizontal()) {
                rc.left = std::max(m_nMarqueePos, 0) + rc.left;
                rc.right = rc.left + (m_nMarqueePos >= 0 ? GetMarqueeWidth() : (GetMarqueeWidth() + m_nMarqueePos));
            }
            else {
                rc.top = std::max(m_nMarqueePos, 0) + rc.top;
                rc.bottom = rc.top + (m_nMarqueePos >= 0 ? GetMarqueeWidth() : (GetMarqueeWidth() + m_nMarqueePos));
            }
            pRender->FillRect(UiRectF::MakeFromRect(rc), dwProgressColor);
        }
    }
}

bool Progress::IsMarquee() const
{
    return m_bMarquee;
}

void Progress::SetMarquee(bool bMarquee)
{
    if (m_bMarquee == bMarquee) {
        return;
    }

    m_bMarquee = bMarquee;
    m_nMarqueePos = 0;

    if (m_bMarquee) {
        auto playCallback = UiBind(&Progress::Play, this);
        GlobalManager::Instance().Timer().AddTimer(m_timer.GetWeakFlag(), playCallback, m_nMarqueeElapsed);
    }
    else {
        m_timer.Cancel();
    }
    Invalidate();
}

int32_t Progress::GetMarqueeWidth() const
{
    return m_nMarqueeWidth;
}

void Progress::SetMarqueeWidth(int32_t nMarqueeWidth, bool bNeedDpiScale)
{
    if (nMarqueeWidth < 0) {
        nMarqueeWidth = 10;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nMarqueeWidth);
    }
    if (m_nMarqueeWidth != nMarqueeWidth) {
        m_nMarqueeWidth = nMarqueeWidth;
        Invalidate();
    }
}

int32_t Progress::GetMarqueeStep() const
{
    return m_nMarqueeStep;
}

void Progress::SetMarqueeStep(int32_t nMarqueeStep, bool bNeedDpiScale)
{
    if (nMarqueeStep < 0) {
        nMarqueeStep = 4;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nMarqueeStep);
    }
    if (m_nMarqueeStep != nMarqueeStep) {
        m_nMarqueeStep = nMarqueeStep;
        Invalidate();
    }    
}

int32_t Progress::GetMarqueeElapsed() const
{
    return m_nMarqueeElapsed;
}

void Progress::SetMarqueeElapsed(int32_t nMarqueeElapsed)
{
    if (!IsMarquee() || nMarqueeElapsed == m_nMarqueeElapsed) {
        return;
    }

    m_nMarqueeElapsed = nMarqueeElapsed;
    m_timer.Cancel();

    auto playCallback = UiBind(&Progress::Play, this);
    GlobalManager::Instance().Timer().AddTimer(m_timer.GetWeakFlag(), playCallback, m_nMarqueeElapsed);

    Invalidate();
}

void Progress::SetReverse(bool bReverse)
{
    m_bReverse = bReverse;
}

bool Progress::IsReverse() const
{
    return m_bReverse;
}

}

#include "dui/Control/LabelImpl.h"
#include "dui/Control/TextDrawer.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/Box.h"
#include "dui/Core/Window.h"
#include "dui/Core/StateColorMap.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Animation/AnimationManager.h"
#include "dui/Animation/AnimationPlayer.h"

namespace ui
{
LabelImpl::LabelImpl(Control* pOwner):
    m_pOwner(pOwner),
    m_sFontId(),
    m_uTextStyle(TEXT_LEFT | TEXT_VCENTER | TEXT_END_ELLIPSIS | TEXT_SINGLELINE),
    m_bSingleLine(true),
    m_bAutoShowToolTipEnabled(false),
    m_bAutoShowTooltip(false),
    m_bReplaceNewline(false),
    m_fSpacingMul(1.0f),
    m_fSpacingAdd(0),
    m_fWordSpacing(0),
    m_bVerticalText(false),
    m_bUseFontHeight(true),
    m_bRotate90ForAscii(true),
    m_rcTextPadding(),
    m_bRichText(false)
{
    Box* pBox = dynamic_cast<Box*>(pOwner);
    if (pBox != nullptr) {
        pOwner->SetFixedWidth(UiFixedInt::MakeStretch(), false, false);
        pOwner->SetFixedHeight(UiFixedInt::MakeStretch(), false, false);
    }
    else {
        pOwner->SetFixedWidth(UiFixedInt::MakeAuto(), false, false);
        pOwner->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
    }
    m_pTextDrawer = std::make_unique<TextDrawer>();
}

LabelImpl::~LabelImpl()
{
    m_pTextDrawer.reset();
}

bool LabelImpl::OnSetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "text_align") {
        bool bHCenter = false;        
        size_t centerPos = strValue.find("center");
        if (centerPos != std::string::npos) {
            //The "center" attribute is ambiguous; it is kept for compatibility, the new attribute is "hcenter"
            bHCenter = true;
            size_t vCenterPos = strValue.find("vcenter");
            if (vCenterPos != std::string::npos) {
                if ((vCenterPos + 1) == centerPos) {
                    bHCenter = false;
                }
            }
        }

        //Horizontal alignment
        if (strValue.find("hcenter") != std::string::npos) {            
            bHCenter = true;
        }
        if (bHCenter) {
            //Horizontal alignment: center
            m_uTextStyle &= ~TEXT_HALIGN_ALL;
            m_uTextStyle |= TEXT_HCENTER;
        }
        else if (strValue.find("right") != std::string::npos) {
            //Horizontal alignment: right
            m_uTextStyle &= ~TEXT_HALIGN_ALL;
            m_uTextStyle |= TEXT_RIGHT;
        }
        else if (strValue.find("left") != std::string::npos) {
            //Horizontal alignment: left
            m_uTextStyle &= ~TEXT_HALIGN_ALL;
            m_uTextStyle |= TEXT_LEFT;
        }
        else if (strValue.find("hjustify") != std::string::npos) {
            //Horizontal alignment: justified
            m_uTextStyle &= ~TEXT_HALIGN_ALL;
            m_uTextStyle |= TEXT_HJUSTIFY;
        }

        //Vertical alignment
        if (strValue.find("top") != std::string::npos) {
            //Vertical alignment: top
            m_uTextStyle &= ~TEXT_VALIGN_ALL;
            m_uTextStyle |= TEXT_TOP;
        }
        else if (strValue.find("vcenter") != std::string::npos) {
            //Vertical alignment: center
            m_uTextStyle &= ~TEXT_VALIGN_ALL;
            m_uTextStyle |= TEXT_VCENTER;
        }
        else if (strValue.find("bottom") != std::string::npos) {
            //Vertical alignment: bottom
            m_uTextStyle &= ~TEXT_VALIGN_ALL;
            m_uTextStyle |= TEXT_BOTTOM;
        }
        else if (strValue.find("vjustify") != std::string::npos) {
            //Vertical alignment: bottom
            m_uTextStyle &= ~TEXT_VALIGN_ALL;
            m_uTextStyle |= TEXT_VJUSTIFY;
        }
    }
    else if ((strName == "end_ellipsis") || (strName == "endellipsis")) {
        if (strValue == "true") {
            m_uTextStyle |= TEXT_END_ELLIPSIS;
        }
        else {
            m_uTextStyle &= ~TEXT_END_ELLIPSIS;
        }
    }
    else if ((strName == "path_ellipsis") || (strName == "pathellipsis")) {
        if (strValue == "true") {
            m_uTextStyle |= TEXT_PATH_ELLIPSIS;
        }
        else {
            m_uTextStyle &= ~TEXT_PATH_ELLIPSIS;
        }
    }
    else if ((strName == "single_line") || (strName == "singleline")) {
        SetSingleLine(strValue == "true");
    }
    else if ((strName == "multi_line") || (strName == "multiline")) {
        SetSingleLine(strValue != "true");
    }
    else if (strName == "text") {
        SetText(strValue);
    }
    else if ((strName == "text_id") || (strName == "textid")){
        SetTextId(strValue);
    }
    else if ((strName == "auto_tooltip") || (strName == "autotooltip")) {
        SetAutoShowToolTipEnabled(strValue == "true");
    }
    else if (strName == "font") {
        SetFontId(strValue);
    }
    else if ((strName == "normal_text_color") || (strName == "normaltextcolor")) {
        SetStateTextColor(kControlStateNormal, strValue);
    }
    else if ((strName == "hot_text_color") || (strName == "hottextcolor")) {
        SetStateTextColor(kControlStateHot, strValue);
    }
    else if ((strName == "pushed_text_color") || (strName == "pushedtextcolor")) {
        SetStateTextColor(kControlStatePushed, strValue);
    }
    else if ((strName == "disabled_text_color") || (strName == "disabledtextcolor")) {
        SetStateTextColor(kControlStateDisabled, strValue);
    }
    else if ((strName == "text_padding") || (strName == "textpadding")) {
        UiPadding rcTextPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcTextPadding);
        SetTextPadding(rcTextPadding, true);
    }
    else if (strName == "replace_newline") {
        // Set whether to replace newline characters (replace the string "\\n" with the newline character "\n"
        SetReplaceNewline(strValue == "true");
    }
    else if (strName == "spacing_mul") {
        // Set the line spacing multiplier
        float mul = 1.0f;
        float add = 0;
        GetLineSpacing(&mul, &add);
        mul = StringUtil::StringToFloat(strValue.c_str(), nullptr);
        SetLineSpacing(mul, add, false);
    }
    else if (strName == "spacing_add") {
        // Set the fixed additional pixel value of the line spacing
        float mul = 1.0f;
        float add = 0;
        GetLineSpacing(&mul, &add);
        add = StringUtil::StringToFloat(strValue.c_str(), nullptr);
        SetLineSpacing(mul, add, true);
    }
    else if (strName == "vertical_text") {
        // Set whether the text is vertical
        SetVerticalText(strValue == "true");
    }
    else if (strName == "word_spacing") {
        // Set the spacing between two adjacent characters (pixels)
        SetWordSpacing(StringUtil::StringToFloat(strValue.c_str(), nullptr), true);
    }
    else if (strName == "use_font_height") {
        // Set whether, when drawing text vertically, the font's default height is used instead of each font's height (all fonts are displayed at equal height)
        SetUseFontHeight(strValue == "true");
    }
    else if (strName == "ascii_rotate_90") {
        // Set whether, when drawing text vertically, characters such as letters and digits are displayed rotated 90 degrees clockwise
        SetRotate90ForAscii(strValue == "true");
    }
    else if (strName == "rich_text") {
        // Set whether the text content is RichText
        SetRichText(strValue == "true");
    }
    else {
        return false;
    }
    return true;
}

void LabelImpl::OnWindowChanged()
{
    //In RichText mode, the draw cache needs to be regenerated
    m_pTextDrawer->SetTextChanged();
}

void LabelImpl::OnLanguageChanged()
{
    CheckShowToolTip();

    //In RichText mode, the draw cache needs to be regenerated
    m_pTextDrawer->SetTextChanged();
}

void LabelImpl::OnDpiScaleChanged(uint32_t nOldDpiScale, uint32_t /*nNewDpiScale*/)
{
    UiPadding rcTextPadding = GetTextPadding();
    rcTextPadding = m_pOwner->Dpi().GetScalePadding(rcTextPadding, nOldDpiScale);
    SetTextPadding(rcTextPadding, false);

    float mul = 1.0f;
    float add = 0;
    GetLineSpacing(&mul, &add);
    add = m_pOwner->Dpi().GetScaleFloat(add, nOldDpiScale);
    SetLineSpacing(mul, add, false);

    float fWordSpacing = GetWordSpacing();
    fWordSpacing = m_pOwner->Dpi().GetScaleFloat(fWordSpacing, nOldDpiScale);
    SetWordSpacing(fWordSpacing, false);

    //In RichText mode, the draw cache needs to be regenerated
    m_pTextDrawer->SetTextChanged();
}

uint32_t LabelImpl::GetValidTextStyle(uint32_t nTextFormat)
{
    uint32_t nValidTextFormat = 0;
    if (nTextFormat & TEXT_HCENTER) {
        nValidTextFormat |= TEXT_HCENTER;
    }
    else if (nTextFormat & TEXT_RIGHT) {
        nValidTextFormat |= TEXT_RIGHT;
    }
    else if (nTextFormat & TEXT_HJUSTIFY) {
        nValidTextFormat |= TEXT_HJUSTIFY;
    }
    else {
        nValidTextFormat |= TEXT_LEFT;
    }

    if (nTextFormat & TEXT_VCENTER) {
        nValidTextFormat |= TEXT_VCENTER;
    }
    else if (nTextFormat & TEXT_BOTTOM) {
        nValidTextFormat |= TEXT_BOTTOM;
    }
    else if (nTextFormat & TEXT_VJUSTIFY) {
        nValidTextFormat |= TEXT_VJUSTIFY;
    }
    else {
        nValidTextFormat |= TEXT_TOP;
    }

    if (nTextFormat & TEXT_SINGLELINE) {
        nValidTextFormat |= TEXT_SINGLELINE;
    }
    if (nTextFormat & TEXT_END_ELLIPSIS) {
        nValidTextFormat |= TEXT_END_ELLIPSIS;
    }
    if (nTextFormat & TEXT_PATH_ELLIPSIS) {
        nValidTextFormat |= TEXT_PATH_ELLIPSIS;
    }
    if (nTextFormat & TEXT_NOCLIP) {
        nValidTextFormat |= TEXT_NOCLIP;
    }

    if (nTextFormat & TEXT_WORD_WRAP) {
        nValidTextFormat |= TEXT_WORD_WRAP;
    }

    if (nTextFormat & TEXT_VERTICAL) {
        nValidTextFormat |= TEXT_VERTICAL;
    }

    return nValidTextFormat;
}

std::string LabelImpl::GetText() const
{
    std::string strText = m_sText.c_str();
    if (strText.empty() && !m_sTextId.empty()) {
        strText = GlobalManager::Instance().Lang().GetStringViaID(m_sTextId.c_str());
    }

    if (IsReplaceNewline()) {
        //Replace the two characters backslash + n with a newline character
        StringUtil::ReplaceAll("\\n", "\n", strText);
    }
    return strText;
}

void LabelImpl::SetText(const std::string& strText)
{
    if (m_sText == strText) {
        return;
    }
    m_sText = strText;
    m_pOwner->RelayoutOrRedraw();
    m_pTextDrawer->SetTextChanged();
    CheckShowToolTip();
}

std::string LabelImpl::GetTextId() const
{
    return m_sTextId.c_str();
}

void LabelImpl::SetTextId(const std::string& strTextId)
{
    if (m_sTextId == strTextId) {
        return;
    }
    m_sTextId = strTextId;
    m_pOwner->RelayoutOrRedraw();
    m_pTextDrawer->SetTextChanged();
    CheckShowToolTip();
}

std::string LabelImpl::GetUTF8Text() const
{
    std::string strIn = GetOwnerText();
    return StringConvert::TToUTF8(strIn);
}

void LabelImpl::SetUTF8Text(const std::string& strText)
{
    std::string strOut = StringConvert::UTF8ToT(strText);
    LabelOwner* pLabelOwner = dynamic_cast<LabelOwner*>(m_pOwner);
    if (pLabelOwner != nullptr) {
        pLabelOwner->SetText(strOut);
    }
    else {
        SetText(strOut);
    }    
}

void LabelImpl::SetUTF8TextId(const std::string& strTextId)
{
    std::string strOut = StringConvert::UTF8ToT(strTextId);
    LabelOwner* pLabelOwner = dynamic_cast<LabelOwner*>(m_pOwner);
    if (pLabelOwner != nullptr) {
        pLabelOwner->SetTextId(strOut);
    }
    else {
        SetTextId(strOut);
    }    
}

std::string LabelImpl::GetUTF8TextId() const
{
    std::string textId;
    LabelOwner* pLabelOwner = dynamic_cast<LabelOwner*>(m_pOwner);
    if (pLabelOwner != nullptr) {
        textId = pLabelOwner->GetTextId();
    }
    else {
        textId = GetTextId();
    }
    return StringConvert::TToUTF8(textId);
}

void LabelImpl::SetRichText(bool bRichText)
{
    if (m_bRichText != bRichText) {
        m_bRichText = bRichText;
        //Plain text and rich text are parsed and measured differently, so the paint cache
        //must be invalidated and the layout recalculated
        m_pTextDrawer->SetTextChanged();
        m_pOwner->RelayoutOrRedraw();
    }
}

bool LabelImpl::IsRichText() const
{
    return m_bRichText;
}

bool LabelImpl::IsTextEquals(const std::string& text) const
{
    if (m_sText.empty() && !m_sTextId.empty()) {
        return StringUtil::StringCompare(GetText().c_str(), text.c_str()) == 0;
    }
    else {
        return StringUtil::StringCompare(m_sText.c_str(), text.c_str()) == 0;
    }
}

std::string LabelImpl::GetOwnerText() const
{
    LabelOwner* pLabelOwner = dynamic_cast<LabelOwner*>(m_pOwner);
    if (pLabelOwner != nullptr) {
        return pLabelOwner->GetText();
    }
    else {
        return GetText();
    }    
}

void LabelImpl::SetAutoShowToolTipEnabled(bool bAutoShow)
{
    m_bAutoShowToolTipEnabled = bAutoShow;
    CheckShowToolTip();
}

bool LabelImpl::IsAutoShowToolTipEnabled() const
{
    return m_bAutoShowToolTipEnabled;
}

void LabelImpl::SetReplaceNewline(bool bReplaceNewline)
{
    m_bReplaceNewline = bReplaceNewline;
}

bool LabelImpl::IsReplaceNewline() const
{
    return m_bReplaceNewline;
}

void LabelImpl::SetVerticalText(bool bVerticalText)
{
    if (m_bVerticalText != bVerticalText) {
        m_bVerticalText = bVerticalText;
        if (m_bVerticalText) {
            m_uTextStyle |= TEXT_VERTICAL;
        }
        else {
            m_uTextStyle &= ~TEXT_VERTICAL;
        }
        m_pOwner->Invalidate();
    }
}

bool LabelImpl::IsVerticalText() const
{
    return m_bVerticalText;
}

void LabelImpl::SetLineSpacing(float mul, float add, bool bNeedDpiScale)
{
    if (mul < 0) {
        mul = 1.0f;
    }
    if (add < 0) {
        add = 0;
    }
    if (bNeedDpiScale) {
        add = m_pOwner->Dpi().GetScaleFloat(add);
    }
    if ((mul != m_fSpacingMul) || (add != m_fSpacingAdd)) {
        m_fSpacingMul = mul;
        m_fSpacingAdd = add;
        m_pOwner->Invalidate();
    }
}

void LabelImpl::GetLineSpacing(float* mul, float* add) const
{
    if (mul != nullptr) {
        *mul = m_fSpacingMul;
    }
    if (add != nullptr) {
        *add = m_fSpacingAdd;
    }
}

void LabelImpl::SetWordSpacing(float fWordSpacing, bool bNeedDpiScale)
{
    if (fWordSpacing < 0) {
        fWordSpacing = 0;
    }
    if (bNeedDpiScale) {
        fWordSpacing = m_pOwner->Dpi().GetScaleFloat(fWordSpacing);
    }
    if (m_fWordSpacing != fWordSpacing) {
        m_fWordSpacing = fWordSpacing;
        if (IsVerticalText()) {
            m_pOwner->Invalidate();
        }
    }
}

float LabelImpl::GetWordSpacing() const
{
    return m_fWordSpacing;
}

void LabelImpl::SetUseFontHeight(bool bUseFontHeight)
{
    if (m_bUseFontHeight != bUseFontHeight) {
        m_bUseFontHeight = bUseFontHeight;
        if (IsVerticalText()) {
            m_pOwner->Invalidate();
        }
    }
}

bool LabelImpl::IsUseFontHeight() const
{
    return m_bUseFontHeight;
}

void LabelImpl::SetRotate90ForAscii(bool bRotate90ForAscii)
{
    if (m_bRotate90ForAscii != bRotate90ForAscii) {
        m_bRotate90ForAscii = bRotate90ForAscii;
        if (IsVerticalText()) {
            m_pOwner->Invalidate();
        }
    }
}

bool LabelImpl::IsRotate90ForAscii() const
{
    return m_bRotate90ForAscii;
}

MeasureStringParam LabelImpl::GetMeasureParam() const
{
    MeasureStringParam measureParam;
    measureParam.pFont = m_pOwner->GetIFontById(this->GetFontId());
    measureParam.uFormat = m_uTextStyle;
    measureParam.fSpacingMul = m_fSpacingMul;
    measureParam.fSpacingAdd = m_fSpacingAdd;
    measureParam.fLetterSpacing = m_fWordSpacing;
    measureParam.bUseFontHeight = m_bUseFontHeight;
    measureParam.bRotate90ForAscii = m_bRotate90ForAscii;
    return measureParam;
}

DrawStringParam LabelImpl::GetDrawParam() const
{
    DrawStringParam drawParam;
    drawParam.pFont = m_pOwner->GetIFontById(this->GetFontId());
    drawParam.uFormat = m_uTextStyle;
    drawParam.fSpacingMul = m_fSpacingMul;
    drawParam.fSpacingAdd = m_fSpacingAdd;
    drawParam.fLetterSpacing = m_fWordSpacing;
    drawParam.bUseFontHeight = m_bUseFontHeight;
    drawParam.bRotate90ForAscii = m_bRotate90ForAscii;
    return drawParam;
}

std::string LabelImpl::GetAutoToolTipText() const
{
    std::string toolTip;
    if (m_bAutoShowToolTipEnabled && m_bAutoShowTooltip) {
        toolTip = GetOwnerText();
    }
    return toolTip;
}

void LabelImpl::CheckShowToolTip()
{
    m_bAutoShowTooltip = false;
    if (!m_bAutoShowToolTipEnabled || (m_pOwner->GetWindow() == nullptr)) {
        return;
    }
    auto pRender = m_pOwner->GetWindow()->GetRender();
    if (pRender == nullptr) {
        return;
    }    
    const std::string sText = GetOwnerText();
    if (sText.empty()) {
        return;
    }
    UiRect rc = m_pOwner->GetRect();
    if (rc.IsEmpty()) {
        return;
    }
    UiPadding rcPadding = m_pOwner->GetControlPadding();
    rc.Deflate(rcPadding);
    rc.Deflate(this->GetTextPadding());

    int32_t rectSize = 0;
    if (!IsVerticalText()) {
        int32_t width = m_pOwner->GetFixedWidth().GetInt32();
        if (m_pOwner->GetFixedWidth().IsStretch()) {
            width = 0;
        }
        if (width < 0) {
            width = 0;
        }
        if (!m_bSingleLine && (width == 0)) {
            //When evaluating the width and height of multi-line text, the width must be specified
            width = rc.Width();
        }
        rectSize = width;
    }
    else {
        int32_t height = m_pOwner->GetFixedHeight().GetInt32();
        if (m_pOwner->GetFixedHeight().IsStretch()) {
            height = 0;
        }
        if (height < 0) {
            height = 0;
        }
        if (!m_bSingleLine && (height == 0)) {
            //When evaluating the width and height of multi-line text, the height must be specified
            height = rc.Height();
        }
        rectSize = height;
    }

    MeasureStringParam measureParam = GetMeasureParam();
    if (IsVerticalText()) {
        measureParam.limitHeight = rectSize;
    }
    else {
        measureParam.limitWidth = rectSize;
    }
    UiRect rcMessure = m_pTextDrawer->MeasureString(pRender, sText, measureParam, GetFontId(), IsRichText(), m_pOwner);
    if (rc.Width() < rcMessure.Width() || rc.Height() < rcMessure.Height()) {
        m_bAutoShowTooltip = true;
    }
}

bool LabelImpl::HasHotColorState()
{
    if (m_pTextColorMap != nullptr) {
        return m_pTextColorMap->HasHotColor();
    }
    return false;
}

UiSize LabelImpl::OnEstimateText(UiSize szAvailable)
{
    return OnEstimateTextWith(GetOwnerText(), szAvailable);
}

UiSize LabelImpl::OnEstimateTextWith(const std::string& textValue, UiSize szAvailable)
{
    UiSize fixedSize;
    if (textValue.empty()) {
        //When the text is empty, the estimated width and height are both 0
        return fixedSize;
    }
    IRender* pRender = nullptr;
    if (m_pOwner->GetWindow() != nullptr) {
        pRender = m_pOwner->GetWindow()->GetRender();
    }
    if (pRender == nullptr) {
        //Unable to estimate
        return fixedSize;
    }

    int32_t nWidth = szAvailable.cx;    //The final calculation result is the maximum width
    int32_t nHeight = szAvailable.cy;   //The final calculation result is the maximum height
    const UiPadding rcTextPadding = this->GetTextPadding();
    const UiPadding rcPadding = m_pOwner->GetControlPadding();
    if (!m_bVerticalText) {
        //Text direction: horizontal
        if (m_pOwner->GetFixedWidth().IsStretch()) {
            //If it is a stretch type, use the external width
            nWidth = CalcStretchValue(m_pOwner->GetFixedWidth(), szAvailable.cx);
        }
        else if (m_pOwner->GetFixedWidth().IsInt32()) {
            nWidth = m_pOwner->GetFixedWidth().GetInt32();
        }
        else if (m_pOwner->GetFixedWidth().IsAuto()) {
            //When the width is auto, the width is not limited
            nWidth = m_pOwner->GetMaxWidth();
            if (nWidth != INT32_MAX) {
                nWidth -= (rcPadding.left + rcPadding.right);
                nWidth -= (rcTextPadding.left + rcTextPadding.right);
            }
            if (nWidth <= 0) {
                nWidth = INT32_MAX;
            }
        }
        if (!m_pOwner->GetFixedWidth().IsAuto()) {
            if (nWidth != INT32_MAX) {
                nWidth -= (rcPadding.left + rcPadding.right);
                nWidth -= (rcTextPadding.left + rcTextPadding.right);
            }
        }
        if (nWidth < 0) {
            nWidth = 0;
        }

        //In horizontal mode, if the height is auto, GetMaxHeight()/INT32_MAX should be used as a fallback;
        //otherwise nHeight follows szAvailable.cy, and multi-line text gets truncated by the parent container's estimate limit.
        if (m_pOwner->GetFixedHeight().IsAuto()) {
            nHeight = m_pOwner->GetMaxHeight();
            if (nHeight != INT32_MAX) {
                nHeight -= (rcPadding.top + rcPadding.bottom);
                nHeight -= (rcTextPadding.top + rcTextPadding.bottom);
            }
            if (nHeight <= 0) {
                nHeight = INT32_MAX;
            }
        }
    }
    else {
        //Text direction: vertical
        if (m_pOwner->GetFixedHeight().IsStretch()) {
            //If it is a stretch type, use the external height
            nHeight = CalcStretchValue(m_pOwner->GetFixedHeight(), szAvailable.cy);
        }
        else if (m_pOwner->GetFixedHeight().IsInt32()) {
            nHeight = m_pOwner->GetFixedHeight().GetInt32();
        }
        else if (m_pOwner->GetFixedHeight().IsAuto()) {
            //When the height is auto, the height is not limited
            nHeight = m_pOwner->GetMaxHeight();
            if (nHeight != INT32_MAX) {
                nHeight -= (rcPadding.top + rcPadding.bottom);
                nHeight -= (rcTextPadding.top + rcTextPadding.bottom);
            }
            if (nHeight <= 0) {
                nHeight = INT32_MAX;
            }
        }
        if (!m_pOwner->GetFixedHeight().IsAuto()) {
            if (nHeight != INT32_MAX) {
                nHeight -= (rcPadding.top + rcPadding.bottom);
                nHeight -= (rcTextPadding.top + rcTextPadding.bottom);
            }
        }
        if (nHeight < 0) {
            nHeight = 0;
        }

        //In vertical mode, if the width is auto, GetMaxWidth()/INT32_MAX should be used as a fallback;
        //otherwise nWidth follows szAvailable.cx, and it gets truncated by the passed-in estimate limit.
        if (m_pOwner->GetFixedWidth().IsAuto()) {
            nWidth = m_pOwner->GetMaxWidth();
            if (nWidth != INT32_MAX) {
                nWidth -= (rcPadding.left + rcPadding.right);
                nWidth -= (rcTextPadding.left + rcTextPadding.right);
            }
            if (nWidth <= 0) {
                nWidth = INT32_MAX;
            }
        }
    }
    
    MeasureStringParam measureParam = GetMeasureParam();
    if (m_bVerticalText) {
        measureParam.limitHeight = nHeight;
    }
    else {
        measureParam.limitWidth = nWidth;
    }
    UiRect rect = m_pTextDrawer->MeasureString(pRender, textValue, measureParam, GetFontId(), IsRichText(), m_pOwner);
    fixedSize.cx = std::min(rect.Width(), nWidth);
    fixedSize.cx = std::max(fixedSize.cx, 0);
    if (fixedSize.cx > 0) {
        fixedSize.cx += (rcTextPadding.left + rcTextPadding.right);
        fixedSize.cx += (rcPadding.left + rcPadding.right);
    }

    fixedSize.cy = std::min(rect.Height(), nHeight);
    fixedSize.cy = std::max(fixedSize.cy, 0);
    if (fixedSize.cy > 0) {
        fixedSize.cy += (rcTextPadding.top + rcTextPadding.bottom);
        fixedSize.cy += (rcPadding.top + rcPadding.bottom);
    }
    return fixedSize;
}

void LabelImpl::OnPaintText(IRender* pRender)
{
    UiRect rc = m_pOwner->GetRect();
    rc.Deflate(m_pOwner->GetControlPadding());
    rc.Deflate(this->GetTextPadding());
    DoPaintText(rc, pRender);
}

void LabelImpl::DoPaintText(const UiRect& rc, IRender* pRender)
{
    std::string textValue = GetOwnerText();
    if (textValue.empty() || (pRender == nullptr)) {
        return;
    }

    ControlStateType stateType = m_pOwner->GetState();
    UiColor dwClrColor = m_pOwner->GetUiColor(GetPaintStateTextColor(m_pOwner->GetState(), stateType));

    DrawStringParam drawParam = GetDrawParam();//Draw parameters
    drawParam.textRect = rc;

    if (m_pOwner->IsAnimationPlayerPlaying(AnimationType::kAnimationHot)) {
        if ((stateType == kControlStateNormal || stateType == kControlStateHot) && 
            !GetStateTextColor(kControlStateHot).empty()) {
            //First draw the default text
            const uint8_t nHotAlpha = m_pOwner->GetHotAlpha();
            bool bPainted = false;
            std::string clrColor = GetStateTextColor(kControlStateNormal);
            if (!clrColor.empty()) {                
                drawParam.dwTextColor = m_pOwner->GetUiColor(clrColor);
                drawParam.uFade = 255 - nHotAlpha;
                m_pTextDrawer->DrawString(pRender, textValue, drawParam, GetFontId(), IsRichText(), m_pOwner);
                bPainted = true;
            }
            //Draw the Hot state text (semi-transparent)
            std::string textColor = GetStateTextColor(kControlStateHot);
            if (!textColor.empty()) {
                drawParam.dwTextColor = m_pOwner->GetUiColor(textColor);
                drawParam.uFade = nHotAlpha;
                m_pTextDrawer->DrawString(pRender, textValue, drawParam, GetFontId(), IsRichText(), m_pOwner);
                bPainted = true;
            }
            if (bPainted) {
                return;
            }
        }
    }

    drawParam.dwTextColor = dwClrColor;
    drawParam.uFade = 255;
    m_pTextDrawer->DrawString(pRender, textValue, drawParam, GetFontId(), IsRichText(), m_pOwner);
}

void LabelImpl::SetTextStyle(uint32_t uStyle, bool bRedraw)
{
    //Old state
    uint32_t uOldStyle = m_uTextStyle;
    bool bOldSingleLine = m_bSingleLine;
    bool bOldVerticalText = m_bVerticalText;

    m_uTextStyle = GetValidTextStyle(uStyle);
    if (m_uTextStyle & TEXT_SINGLELINE) {
        m_bSingleLine = true;
    }
    else {
        m_bSingleLine = false;
    }
    if (m_uTextStyle & TEXT_VERTICAL) {
        m_bVerticalText = true;
    }
    else {
        m_bVerticalText = false;
    }
    if (bRedraw) {
        bool bChanged = (uOldStyle != m_uTextStyle) || (bOldSingleLine != m_bSingleLine) || (bOldVerticalText != m_bVerticalText);
        if (bChanged) {
            //Redraw only when the state changes
            m_pOwner->Invalidate();
        }        
    }
}

void LabelImpl::SetDefaultTextStyle(bool bRedraw)
{
    SetTextStyle(TEXT_LEFT | TEXT_VCENTER | TEXT_END_ELLIPSIS | TEXT_NOCLIP | TEXT_SINGLELINE, bRedraw);
}

uint32_t LabelImpl::GetTextStyle() const
{
    return m_uTextStyle;
}

std::string LabelImpl::GetStateTextColor(ControlStateType stateType) const
{
    std::string stateColor;
    if (m_pTextColorMap != nullptr) {
        stateColor = m_pTextColorMap->GetStateColor(stateType);
    }
    if (stateColor.empty() && (stateType == kControlStateNormal)) {
        stateColor = GlobalManager::Instance().Color().GetDefaultTextColor();
    }
    if (stateColor.empty() && (stateType == kControlStateDisabled)) {
        stateColor = GlobalManager::Instance().Color().GetDefaultDisabledTextColor();
    }
    return stateColor;
}

void LabelImpl::SetStateTextColor(ControlStateType stateType, const std::string& dwTextColor)
{
    if (m_pTextColorMap != nullptr) {
        if (m_pTextColorMap->GetStateColor(stateType) == dwTextColor) {
            //The color has not changed: no need to set it again (this avoids repeatedly writing the
            //color and triggering a redraw when a list/table refills its items while scrolling)
            return;
        }
    }
    if (stateType == kControlStateHot) {
        m_pOwner->SetFadeHot(true);
    }
    if (m_pTextColorMap == nullptr) {
        m_pTextColorMap = std::make_unique<StateColorMap>(m_pOwner);
    }
    m_pTextColorMap->SetStateColor(stateType, dwTextColor);
    m_pOwner->Invalidate();
}

std::string LabelImpl::GetPaintStateTextColor(ControlStateType buttonStateType, ControlStateType& stateType)
{
    stateType = buttonStateType;
    if (stateType == kControlStatePushed && GetStateTextColor(kControlStatePushed).empty()) {
        stateType = kControlStateHot;
    }
    if (stateType == kControlStateHot && GetStateTextColor(kControlStateHot).empty()) {
        stateType = kControlStateNormal;
    }
    if (stateType == kControlStateDisabled && GetStateTextColor(kControlStateDisabled).empty()) {
        stateType = kControlStateNormal;
    }
    return GetStateTextColor(stateType);
}

std::string LabelImpl::GetFontId() const
{
    return m_sFontId.c_str();
}

void LabelImpl::SetFontId(const std::string& strFontId)
{
    m_sFontId = strFontId;
    m_pOwner->Invalidate();
}

UiPadding LabelImpl::GetTextPadding() const
{
    return UiPadding(m_rcTextPadding.left, m_rcTextPadding.top, m_rcTextPadding.right, m_rcTextPadding.bottom);
}

void LabelImpl::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
{
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    if ((padding.left < 0) || (padding.top < 0) ||
        (padding.right < 0) || (padding.bottom < 0)) {
        return;
    }
    if (bNeedDpiScale) {
        m_pOwner->Dpi().ScalePadding(padding);
    }    
    if (!this->GetTextPadding().Equals(padding)) {
        m_rcTextPadding.left = TruncateToUInt16(padding.left);
        m_rcTextPadding.top = TruncateToUInt16(padding.top);
        m_rcTextPadding.right = TruncateToUInt16(padding.right);
        m_rcTextPadding.bottom = TruncateToUInt16(padding.bottom);
        m_pOwner->RelayoutOrRedraw();
    }    
}

bool LabelImpl::IsSingleLine() const
{
    return m_bSingleLine;
}

void LabelImpl::SetSingleLine(bool bSingleLine)
{
    if (m_bSingleLine != bSingleLine) {
        m_bSingleLine = bSingleLine;
        if (m_bSingleLine) {
            m_uTextStyle |= TEXT_SINGLELINE;
        }
        else {
            m_uTextStyle &= ~TEXT_SINGLELINE;
        }
        m_pOwner->Invalidate();
    }   
}

}

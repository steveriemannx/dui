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
    m_pLabelOwner(dynamic_cast<LabelOwner*>(pOwner)),
    m_sFontId(),
    m_sTextCache(),
    m_pTextColorMap(),
    m_pFont(nullptr),
    m_pExtras(),
    m_uTextStyle(TEXT_LEFT | TEXT_VCENTER | TEXT_END_ELLIPSIS | TEXT_SINGLELINE),
    m_nFontCacheVersion(0),
    m_flags(),
    m_fSpacingMul(1.0f),
    m_fSpacingAdd(0),
    m_fWordSpacing(0),
    m_rcTextPadding()
{
    //Default values for boolean flags (other flags are initialized to false by m_flags())
    m_flags.m_bSingleLine = true;
    m_flags.m_bUseFontHeight = true;
    m_flags.m_bRotate90ForAscii = true;

    Box* pBox = dynamic_cast<Box*>(pOwner);
    if (pBox != nullptr) {
        pOwner->SetFixedWidth(UiFixedInt::MakeStretch(), false, false);
        pOwner->SetFixedHeight(UiFixedInt::MakeStretch(), false, false);
    }
    else {
        pOwner->SetFixedWidth(UiFixedInt::MakeAuto(), false, false);
        pOwner->SetFixedHeight(UiFixedInt::MakeAuto(), false, false);
    }
}

LabelImpl::~LabelImpl()
{
    m_pExtras.reset();
}

bool LabelImpl::OnSetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "text_align") {
        bool bHCenter = false;        
        size_t centerPos = strValue.find("center");
        if (centerPos != std::string::npos) {
            //The "center" attribute is ambiguous; keep it for compatibility; the new attribute is "hcenter"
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
            //Horizontal alignment: justify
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
            //Vertical alignment: justify
            m_uTextStyle &= ~TEXT_VALIGN_ALL;
            m_uTextStyle |= TEXT_VJUSTIFY;
        }
    }
    else if ((strName == "end_ellipsis") || (strName == "endellipsis")) {
        if (StringUtil::IsValueTrue(strValue)) {
            m_uTextStyle |= TEXT_END_ELLIPSIS;
        }
        else {
            m_uTextStyle &= ~TEXT_END_ELLIPSIS;
        }
    }
    else if ((strName == "path_ellipsis") || (strName == "pathellipsis")) {
        if (StringUtil::IsValueTrue(strValue)) {
            m_uTextStyle |= TEXT_PATH_ELLIPSIS;
        }
        else {
            m_uTextStyle &= ~TEXT_PATH_ELLIPSIS;
        }
    }
    else if ((strName == "single_line") || (strName == "singleline")) {
        SetSingleLine(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "multi_line") || (strName == "multiline")) {
        //Consistent with other boolean attributes: supports "true"/"1"
        SetSingleLine(!StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "text") {
        SetText(strValue);
    }
    else if ((strName == "text_id") || (strName == "textid")){
        SetTextId(strValue);
    }
    else if ((strName == "auto_tooltip") || (strName == "autotooltip")) {
        SetAutoShowToolTipEnabled(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "font") {
        SetFontId(strValue);
    }
    else if ((strName == "text_color") || (strName == "normal_text_color") || (strName == "normaltextcolor")) {
        SetStateTextColor(kControlStateNormal, strValue);
    }
    else if ((strName == "hovered_text_color") || (strName == "hot_text_color") || (strName == "hottextcolor")) {
        SetStateTextColor(kControlStateHovered, strValue);
    }
    else if ((strName == "pressed_text_color") || (strName == "pushed_text_color") || (strName == "pushedtextcolor")) {
        SetStateTextColor(kControlStatePressed, strValue);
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
        // Set whether to replace newline escapes (replace the string "\\n" with a newline "\n"
        SetReplaceNewline(StringUtil::IsValueTrue(strValue));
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
        // Set the fixed additional pixel value for line spacing
        float mul = 1.0f;
        float add = 0;
        GetLineSpacing(&mul, &add);
        add = StringUtil::StringToFloat(strValue.c_str(), nullptr);
        SetLineSpacing(mul, add, true);
    }
    else if (strName == "vertical_text") {
        // Set whether the text is vertical
        SetVerticalText(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "word_spacing") {
        // Set the spacing between two adjacent characters (pixels)
        SetWordSpacing(StringUtil::StringToFloat(strValue.c_str(), nullptr), true);
    }
    else if (strName == "use_font_height") {
        // When drawing text vertically, set whether to use the font's default height instead of each font's height (so all fonts are the same height when displayed)
        SetUseFontHeight(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "ascii_rotate_90") {
        // When drawing text vertically, set whether to display alphanumeric characters, etc. rotated 90 degrees clockwise
        SetRotate90ForAscii(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "rich_text") {
        // Set whether the text content is RichText
        SetRichText(StringUtil::IsValueTrue(strValue));
    }
    else {
        return false;
    }
    return true;
}

void LabelImpl::OnWindowChanged()
{
    //In RichText mode the draw cache must be regenerated; also synchronize the window associated with the RichText
    if ((m_pExtras != nullptr) && (m_pExtras->m_pTextDrawer != nullptr)) {
        m_pExtras->m_pTextDrawer->OnWindowChanged(m_pOwner);
    }
    InvalidateTextCache();
    InvalidateMeasureCache();
}

void LabelImpl::OnLanguageChanged()
{
    //In RichText mode the draw cache must be regenerated; invalidate the cache before re-measuring
    InvalidateRichTextCache();
    InvalidateTextCache();
    InvalidateMeasureCache();
    CheckShowToolTip();
}

void LabelImpl::OnThemeChanged()
{
    //In RichText mode the text color was resolved to a color value from the theme color during parsing, so the parse cache must be invalidated
    InvalidateRichTextCache();
}

void LabelImpl::OnDpiScaleChanged(uint32_t nOldDpiScale, uint32_t /*nNewDpiScale*/)
{
    //After a DPI change, the font cache must be queried again
    m_pFont = nullptr;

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

    //In RichText mode the draw cache must be regenerated
    InvalidateRichTextCache();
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
    //Fast path: with literal text and no newline replacement needed, skip caching to avoid extra memory use
    if (!m_flags.m_bReplaceNewline && !m_sText.empty()) {
        return m_sText.c_str();
    }
    if (!m_flags.m_bTextCacheValid) {
        std::string strText = m_sText.c_str();
        if (strText.empty() && !m_sTextId.empty()) {
            strText = GlobalManager::Instance().Lang().GetStringByID(m_sTextId.c_str());
        }

        if (m_flags.m_bReplaceNewline) {
            //Replace the two characters backslash+n with a newline
            StringUtil::ReplaceAll("\\n", "\n", strText);
        }
        m_sTextCache = strText.c_str();
        m_flags.m_bTextCacheValid = true;
    }
    return m_sTextCache.c_str();
}

void LabelImpl::SetText(const std::string& strText)
{
    if (m_sText == strText) {
        return;
    }
    m_sText = strText;
    InvalidateTextCache();
    InvalidateMeasureCache();
    //Must invalidate the RichText parse cache before re-layout:
    //Re-layout re-measures text (OnEstimateText); if the cache is not invalidated, auto width/height is calculated from the old text
    InvalidateRichTextCache();
    m_pOwner->RelayoutOrRedraw();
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
    InvalidateTextCache();
    InvalidateMeasureCache();
    //Invalidate the RichText parse cache before re-layout, to prevent auto width/height from being calculated from the old language text
    InvalidateRichTextCache();
    m_pOwner->RelayoutOrRedraw();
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
    if (m_pLabelOwner != nullptr) {
        m_pLabelOwner->SetText(strOut);
    }
    else {
        SetText(strOut);
    }    
}

void LabelImpl::SetUTF8TextId(const std::string& strTextId)
{
    std::string strOut = StringConvert::UTF8ToT(strTextId);
    if (m_pLabelOwner != nullptr) {
        m_pLabelOwner->SetTextId(strOut);
    }
    else {
        SetTextId(strOut);
    }    
}

std::string LabelImpl::GetUTF8TextId() const
{
    std::string textId;
    if (m_pLabelOwner != nullptr) {
        textId = m_pLabelOwner->GetTextId();
    }
    else {
        textId = GetTextId();
    }
    return StringConvert::TToUTF8(textId);
}

void LabelImpl::SetRichText(bool bRichText)
{
    if (m_flags.m_bRichText != bRichText) {
        m_flags.m_bRichText = bRichText;
        //Plain text and rich text parse and measure differently, so the draw cache must be invalidated and layout redone
        InvalidateRichTextCache();
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
    }
}

bool LabelImpl::IsRichText() const
{
    return m_flags.m_bRichText;
}

bool LabelImpl::IsTextEquals(const std::string& text) const
{
    //Consistent with GetText(): processed results such as text ID and newline replacement participate in the comparison
    return StringUtil::StringCompare(GetText().c_str(), text.c_str()) == 0;
}

std::string LabelImpl::GetOwnerText() const
{
    if (m_pLabelOwner != nullptr) {
        return m_pLabelOwner->GetText();
    }
    else {
        return GetText();
    }    
}

void LabelImpl::SetAutoShowToolTipEnabled(bool bAutoShow)
{
    m_flags.m_bAutoShowToolTipEnabled = bAutoShow;
    CheckShowToolTip();
}

bool LabelImpl::IsAutoShowToolTipEnabled() const
{
    return m_flags.m_bAutoShowToolTipEnabled;
}

void LabelImpl::SetReplaceNewline(bool bReplaceNewline)
{
    if (m_flags.m_bReplaceNewline != bReplaceNewline) {
        m_flags.m_bReplaceNewline = bReplaceNewline;
        //Newline replacement changes the actually displayed text content, so the parse cache must be invalidated and layout redone
        InvalidateTextCache();
        InvalidateMeasureCache();
        InvalidateRichTextCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
    }
}

bool LabelImpl::IsReplaceNewline() const
{
    return m_flags.m_bReplaceNewline;
}

void LabelImpl::SetVerticalText(bool bVerticalText)
{
    if (m_flags.m_bVerticalText != bVerticalText) {
        m_flags.m_bVerticalText = bVerticalText;
        if (m_flags.m_bVerticalText) {
            m_uTextStyle |= TEXT_VERTICAL;
        }
        else {
            m_uTextStyle &= ~TEXT_VERTICAL;
        }
        //A text direction change alters measured width/height, so layout must be redone
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
    }
}

bool LabelImpl::IsVerticalText() const
{
    return m_flags.m_bVerticalText;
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
        //Line spacing affects measured text height, so layout must be redone
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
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
        //Word spacing affects measured width for both horizontal and vertical text, so layout must be redone
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
    }
}

float LabelImpl::GetWordSpacing() const
{
    return m_fWordSpacing;
}

void LabelImpl::SetUseFontHeight(bool bUseFontHeight)
{
    if (m_flags.m_bUseFontHeight != bUseFontHeight) {
        m_flags.m_bUseFontHeight = bUseFontHeight;
        InvalidateMeasureCache();
        if (IsVerticalText()) {
            //Vertical text measurement changes, so layout must be redone
            m_pOwner->RelayoutOrRedraw();
            CheckShowToolTip();
        }
    }
}

bool LabelImpl::IsUseFontHeight() const
{
    return m_flags.m_bUseFontHeight;
}

void LabelImpl::SetRotate90ForAscii(bool bRotate90ForAscii)
{
    if (m_flags.m_bRotate90ForAscii != bRotate90ForAscii) {
        m_flags.m_bRotate90ForAscii = bRotate90ForAscii;
        InvalidateMeasureCache();
        if (IsVerticalText()) {
            //Vertical text measurement changes, so layout must be redone
            m_pOwner->RelayoutOrRedraw();
            CheckShowToolTip();
        }
    }
}

bool LabelImpl::IsRotate90ForAscii() const
{
    return m_flags.m_bRotate90ForAscii;
}

MeasureStringParam LabelImpl::GetMeasureParam() const
{
    MeasureStringParam measureParam;
    measureParam.pFont = GetFont();
    measureParam.uFormat = m_uTextStyle;
    measureParam.fSpacingMul = m_fSpacingMul;
    measureParam.fSpacingAdd = m_fSpacingAdd;
    measureParam.fLetterSpacing = m_fWordSpacing;
    measureParam.bUseFontHeight = m_flags.m_bUseFontHeight;
    measureParam.bRotate90ForAscii = m_flags.m_bRotate90ForAscii;
    return measureParam;
}

DrawStringParam LabelImpl::GetDrawParam() const
{
    DrawStringParam drawParam;
    drawParam.pFont = GetFont();
    drawParam.uFormat = m_uTextStyle;
    drawParam.fSpacingMul = m_fSpacingMul;
    drawParam.fSpacingAdd = m_fSpacingAdd;
    drawParam.fLetterSpacing = m_fWordSpacing;
    drawParam.bUseFontHeight = m_flags.m_bUseFontHeight;
    drawParam.bRotate90ForAscii = m_flags.m_bRotate90ForAscii;
    return drawParam;
}

std::string LabelImpl::GetAutoToolTipText() const
{
    std::string toolTip;
    if (m_flags.m_bAutoShowToolTipEnabled && m_flags.m_bAutoShowTooltip) {
        toolTip = GetOwnerText();
        if (IsRichText()) {
            //In rich text mode, tooltip content needs tags stripped to avoid showing tags such as <b>, <font> to users
            toolTip = TextDrawer::ToPlainText(toolTip);
        }
    }
    return toolTip;
}

void LabelImpl::CheckShowToolTip()
{
    m_flags.m_bAutoShowTooltip = false;
    if (!m_flags.m_bAutoShowToolTipEnabled || (m_pOwner->GetWindow() == nullptr)) {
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
    auto pRender = m_pOwner->GetWindow()->GetRender();
    if (pRender == nullptr) {
        return;
    }
    UiPadding rcPadding = m_pOwner->GetControlPadding();
    rc.Deflate(rcPadding);
    rc.Deflate(this->GetTextPadding());

    //Single-line text does not limit measure width (height), so the complete text size is obtained for deciding whether to show a tooltip;
    //Multi-line text must use the text area width (height), otherwise line-breaking results differ from actual drawing
    const bool bVerticalText = IsVerticalText();
    int32_t nLimitSize = INT32_MAX;
    if (!m_flags.m_bSingleLine) {
        nLimitSize = bVerticalText ? rc.Height() : rc.Width();
    }

    //Measurement result cache: reuse the previous result directly when font, measure limit size, available width/height and DPI are unchanged
    //(The cache object is created only when auto_tooltip is enabled; controls not using this feature do not consume this memory)
    const uint32_t nDpiScale = m_pOwner->Dpi().GetDisplayScaleFactor();
    const uint32_t nFontVersion = GlobalManager::Instance().Font().GetCacheVersion();
    ToolTipCache& cache = EnsureToolTipCache();
    if (cache.m_bValid &&
        (cache.m_nFontVersion == nFontVersion) &&
        (cache.m_nLimitSize == nLimitSize) &&
        (cache.m_nWidth == rc.Width()) &&
        (cache.m_nHeight == rc.Height()) &&
        (cache.m_nDpiScale == nDpiScale)) {
        m_flags.m_bAutoShowTooltip = cache.m_bOverflow;
        return;
    }

    MeasureStringParam measureParam = GetMeasureParam();
    if (bVerticalText) {
        measureParam.limitHeight = nLimitSize;
    }
    else {
        measureParam.limitWidth = nLimitSize;
    }
    UiRect rcMessure = MeasureText(pRender, sText, measureParam);
    const bool bOverflow = (rc.Width() < rcMessure.Width()) || (rc.Height() < rcMessure.Height());

    cache.m_bValid = true;
    cache.m_nFontVersion = nFontVersion;
    cache.m_nLimitSize = nLimitSize;
    cache.m_nWidth = rc.Width();
    cache.m_nHeight = rc.Height();
    cache.m_nDpiScale = nDpiScale;
    cache.m_bOverflow = bOverflow;
    m_flags.m_bAutoShowTooltip = bOverflow;
}

void LabelImpl::InvalidateTextCache()
{
    m_flags.m_bTextCacheValid = false;
    m_sTextCache.clear();
}

void LabelImpl::InvalidateMeasureCache()
{
    //Nothing to do when the ToolTip cache object has not been created
    if (m_pExtras != nullptr) {
        m_pExtras->m_toolTipCache.m_bValid = false;
    }
}

IFont* LabelImpl::GetFont() const
{
    const uint32_t nFontCacheVersion = GlobalManager::Instance().Font().GetCacheVersion();
    if ((m_pFont == nullptr) || (m_nFontCacheVersion != nFontCacheVersion)) {
        m_nFontCacheVersion = nFontCacheVersion;
        m_pFont = m_pOwner->GetIFontById(m_sFontId.c_str());
    }
    return m_pFont;
}

TextDrawer* LabelImpl::GetTextDrawer()
{
    if (!m_flags.m_bRichText) {
        //Plain text does not need a TextDrawer; call the render interface directly to avoid allocating the object for every control
        return nullptr;
    }
    if (m_pExtras == nullptr) {
        m_pExtras = std::make_unique<Extras>();
    }
    if (m_pExtras->m_pTextDrawer == nullptr) {
        m_pExtras->m_pTextDrawer = std::make_unique<TextDrawer>();
    }
    return m_pExtras->m_pTextDrawer.get();
}

void LabelImpl::InvalidateRichTextCache()
{
    if ((m_pExtras != nullptr) && (m_pExtras->m_pTextDrawer != nullptr)) {
        m_pExtras->m_pTextDrawer->SetTextChanged();
    }
}

LabelImpl::ToolTipCache& LabelImpl::EnsureToolTipCache()
{
    if (m_pExtras == nullptr) {
        m_pExtras = std::make_unique<Extras>();
    }
    return m_pExtras->m_toolTipCache;
}

UiRect LabelImpl::MeasureText(IRender* pRender, const std::string& strText, const MeasureStringParam& measureParam)
{
    if (strText.empty()) {
        return UiRect();
    }
    TextDrawer* pTextDrawer = GetTextDrawer();
    if (pTextDrawer != nullptr) {
        return pTextDrawer->MeasureString(pRender, strText, measureParam, GetFontId(), IsRichText(), m_pOwner);
    }
    return pRender->MeasureString(strText, measureParam);
}

void LabelImpl::DrawLabelText(IRender* pRender, const std::string& strText, const DrawStringParam& drawParam)
{
    if (strText.empty()) {
        return;
    }
    TextDrawer* pTextDrawer = GetTextDrawer();
    if (pTextDrawer != nullptr) {
        pTextDrawer->DrawString(pRender, strText, drawParam, GetFontId(), IsRichText(), m_pOwner);
    }
    else {
        pRender->DrawString(strText, drawParam);
    }
}

bool LabelImpl::HasHoveredStateColor()
{
    if (m_pTextColorMap != nullptr) {
        return m_pTextColorMap->HasHoveredColor();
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
        //When the text is empty, both width and height estimates are 0
        return fixedSize;
    }
    IRender* pRender = nullptr;
    if (m_pOwner->GetWindow() != nullptr) {
        pRender = m_pOwner->GetWindow()->GetRender();
    }
    ASSERT(pRender != nullptr);
    if (pRender == nullptr) {
        //Cannot estimate
        return fixedSize;
    }

    int32_t nWidth = szAvailable.cx;    //Final result is the maximum width
    int32_t nHeight = szAvailable.cy;   //Final result is the maximum height
    const UiPadding rcTextPadding = this->GetTextPadding();
    const UiPadding rcPadding = m_pOwner->GetControlPadding();
    if (!m_flags.m_bVerticalText) {
        //Text direction: horizontal
        if (m_pOwner->GetFixedWidth().IsStretch()) {
            //If it is stretch, use the external width
            nWidth = CalcStretchValue(m_pOwner->GetFixedWidth(), szAvailable.cx);
        }
        else if (m_pOwner->GetFixedWidth().IsInt32()) {
            nWidth = m_pOwner->GetFixedWidth().GetInt32();
        }
        else if (m_pOwner->GetFixedWidth().IsAuto()) {
            //When width is auto, do not limit width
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

        //In horizontal mode, if height is auto, fall back to GetMaxHeight()/INT32_MAX,
        //otherwise nHeight keeps szAvailable.cy and multi-line text is truncated by the parent container's estimate limit.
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
            //If it is stretch, use the external height
            nHeight = CalcStretchValue(m_pOwner->GetFixedHeight(), szAvailable.cy);
        }
        else if (m_pOwner->GetFixedHeight().IsInt32()) {
            nHeight = m_pOwner->GetFixedHeight().GetInt32();
        }
        else if (m_pOwner->GetFixedHeight().IsAuto()) {
            //When height is auto, do not limit height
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

        //In vertical mode, if width is auto, fall back to GetMaxWidth()/INT32_MAX,
        //otherwise nWidth keeps szAvailable.cx and is truncated by the passed estimate limit.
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
    if (m_flags.m_bVerticalText) {
        measureParam.limitHeight = nHeight;
    }
    else {
        measureParam.limitWidth = nWidth;
    }
    UiRect rect = MeasureText(pRender, textValue, measureParam);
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

    DrawStringParam drawParam = GetDrawParam();//Drawing parameters
    drawParam.textRect = rc;

    if (m_pOwner->IsWindowActive() && m_pOwner->IsAnimationPlayerPlaying(AnimationType::kAnimationHovered)) {
        if ((stateType == kControlStateNormal || stateType == kControlStateHovered) && 
            !GetStateTextColor(kControlStateHovered).empty()) {
            //First draw the default text
            const uint8_t nHoveredAlpha = m_pOwner->GetHoveredAlpha();
            bool bPainted = false;
            std::string clrColor = GetStateTextColor(kControlStateNormal);
            if (!clrColor.empty()) {                
                drawParam.dwTextColor = m_pOwner->GetUiColor(clrColor);
                drawParam.uFade = 255 - nHoveredAlpha;
                DrawLabelText(pRender, textValue, drawParam);
                bPainted = true;
            }
            //Draw the Hovered-state text (semi-transparent)
            std::string textColor = GetStateTextColor(kControlStateHovered);
            if (!textColor.empty()) {
                drawParam.dwTextColor = m_pOwner->GetUiColor(textColor);
                drawParam.uFade = nHoveredAlpha;
                DrawLabelText(pRender, textValue, drawParam);
                bPainted = true;
            }
            if (bPainted) {
                return;
            }
        }
    }

    drawParam.dwTextColor = dwClrColor;
    drawParam.uFade = 255;
    DrawLabelText(pRender, textValue, drawParam);
}

void LabelImpl::SetTextStyle(uint32_t uStyle, bool bRedraw)
{
    //Old state
    uint32_t uOldStyle = m_uTextStyle;
    bool bOldSingleLine = m_flags.m_bSingleLine;
    bool bOldVerticalText = m_flags.m_bVerticalText;

    m_uTextStyle = GetValidTextStyle(uStyle);
    if (m_uTextStyle & TEXT_SINGLELINE) {
        m_flags.m_bSingleLine = true;
    }
    else {
        m_flags.m_bSingleLine = false;
    }
    if (m_uTextStyle & TEXT_VERTICAL) {
        m_flags.m_bVerticalText = true;
    }
    else {
        m_flags.m_bVerticalText = false;
    }
    //Invalidate the measure cache only when state changes (alignment, single-line, vertical and other properties affect measurement)
    const bool bChanged = (uOldStyle != m_uTextStyle) || (bOldSingleLine != m_flags.m_bSingleLine) || (bOldVerticalText != m_flags.m_bVerticalText);
    if (bChanged) {
        //Even without an immediate redraw, the cache must be invalidated to avoid subsequent layout using stale measurements
        InvalidateMeasureCache();
        if (bRedraw) {
            m_pOwner->RelayoutOrRedraw();
            CheckShowToolTip();
        }
    }
}

void LabelImpl::SetDefaultTextStyle(bool bRedraw)
{
    //Keep consistent with the default text style in the constructor (without TEXT_NOCLIP, to avoid drawing text outside the control area)
    SetTextStyle(TEXT_LEFT | TEXT_VCENTER | TEXT_END_ELLIPSIS | TEXT_SINGLELINE, bRedraw);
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
        if (m_pOwner->GetWindow() != nullptr) {
            stateColor = m_pOwner->GetWindow()->GetDefaultTextColor();
        }
        else {
            stateColor = GlobalManager::Instance().Color().GetDefaultTextColor();
        }
    }
    if (stateColor.empty() && (stateType == kControlStateDisabled)) {
        if (m_pOwner->GetWindow() != nullptr) {
            stateColor = m_pOwner->GetWindow()->GetDefaultDisabledTextColor();
        }
        else {
            stateColor = GlobalManager::Instance().Color().GetDefaultDisabledTextColor();
        }
    }
    return stateColor;
}

void LabelImpl::SetStateTextColor(ControlStateType stateType, const std::string& dwTextColor)
{
    if (m_pTextColorMap != nullptr) {
        if (m_pTextColorMap->EqualsStateColor(stateType, dwTextColor)) {
            //Color unchanged: no need to set again (avoids repeatedly writing the color and triggering redraws during list/table scroll refill)
            return;
        }
    }
    if ((stateType == kControlStateHovered) && !dwTextColor.empty()) {
        //Do not enable fade when no hover color is set, to avoid creating a useless animation player
        m_pOwner->SetFadeHovered(true);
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
    //When the window is inactive: prefer the inactive-state text color (internally already falls back to inactive normal state)
    if (!m_pOwner->IsWindowActive()) {
        std::string strInactiveColor = m_pOwner->GetInactiveTextColor(buttonStateType);
        //When the color value is invalid (for example, the active color theme does not define that color), keep falling back to the active-state text color
        if (!strInactiveColor.empty() && !m_pOwner->GetUiColor(strInactiveColor).IsEmpty()) {
            return strInactiveColor;
        }
    }
    if (stateType == kControlStatePressed && GetStateTextColor(kControlStatePressed).empty()) {
        stateType = kControlStateHovered;
    }
    if (stateType == kControlStateHovered && GetStateTextColor(kControlStateHovered).empty()) {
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
    if (m_sFontId == strFontId) {
        //Do not trigger a redraw when the font is unchanged (list/table scroll refill repeatedly sets the font)
        return;
    }
    m_sFontId = strFontId;
    //Font ID changed, so the IFont* in the font cache must be queried again
    m_pFont = nullptr;
    //A font change affects text measurement, so layout must be redone
    InvalidateMeasureCache();
    m_pOwner->RelayoutOrRedraw();
    CheckShowToolTip();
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
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
    }    
}

bool LabelImpl::IsSingleLine() const
{
    return m_flags.m_bSingleLine;
}

void LabelImpl::SetSingleLine(bool bSingleLine)
{
    if (m_flags.m_bSingleLine != bSingleLine) {
        m_flags.m_bSingleLine = bSingleLine;
        if (m_flags.m_bSingleLine) {
            m_uTextStyle |= TEXT_SINGLELINE;
        }
        else {
            m_uTextStyle &= ~TEXT_SINGLELINE;
        }
        //Single-line/multi-line mode affects text measurement, so layout must be redone
        InvalidateMeasureCache();
        m_pOwner->RelayoutOrRedraw();
        CheckShowToolTip();
    }   
}

}

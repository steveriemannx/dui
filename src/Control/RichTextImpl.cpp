#include "dui/Control/RichTextImpl.h"
#include "dui/Control/RichTextUtil.h"
#include "dui/Animation/AnimationManager.h"
#include "dui/Animation/AnimationPlayer.h"
#include "dui/Core/WindowBuilder.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Utils/Clipboard.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Core/Window.h"

#include <utility>
#include <memory>
#include <algorithm>
#include <cmath>

namespace ui 
{

RichTextImpl::RichTextImpl(Control* pOwner) :
    m_pOwner(pOwner),
    m_hAlignType(HorAlignType::kAlignLeft),
    //Default vertical alignment is center, consistent with the Label control
    m_vAlignType(VerAlignType::kAlignCenter),
    m_fRowSpacingMul(1.0f),
    m_fRowSpacingAdd(0.0f),
    m_bLinkUnderlineFont(true),
    m_nTextDataDisplayScaleFactor(0),
    m_bWordWrap(true),
    m_bReplaceBrace(true),
    m_bEnableRedraw(true)
{
}

RichTextImpl::~RichTextImpl()
{
    m_spDrawRichTextCache.reset();
}

bool RichTextImpl::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (strName == "text_align") {
        //Horizontal alignment ("center" is an alias for "hcenter"; supports comma-separated multiple values)
        const RichTextTextAlign alignValue = ParseRichTextTextAlign(strValue);
        if (alignValue.m_nHAlign == 0) {
            SetTextHAlignType(HorAlignType::kAlignLeft);
        }
        else if (alignValue.m_nHAlign == 1) {
            SetTextHAlignType(HorAlignType::kAlignCenter);
        }
        else if (alignValue.m_nHAlign == 2) {
            SetTextHAlignType(HorAlignType::kAlignRight);
        }

        //Vertical alignment
        if (alignValue.m_nVAlign == 0) {
            SetTextVAlignType(VerAlignType::kAlignTop);
        }
        else if (alignValue.m_nVAlign == 1) {
            SetTextVAlignType(VerAlignType::kAlignCenter);
        }
        else if (alignValue.m_nVAlign == 2) {
            SetTextVAlignType(VerAlignType::kAlignBottom);
        }

        //Justify: not part of HorAlignType, recorded separately
        if (m_bHAlignJustify != alignValue.m_bJustify) {
            m_bHAlignJustify = alignValue.m_bJustify;
            Redraw();
        }
        //After alignment changes, text must be re-parsed and re-measured
        m_textData.clear();
        m_bTextParsed = false;
        m_spDrawRichTextCache.reset();
        m_bCachedTextRectValid = false;
        ++m_nLayoutVersion;
        ResetTextSelect();
    }    
    else if (strName == "font") {
        SetFontId(strValue);
    }
    else if ((strName == "text_color") || (strName == "normal_text_color")) {
        SetTextColor(strValue);
    }    
    else if ((strName == "text_padding") || (strName == "textpadding")) {
        UiPadding rcTextPadding;
        AttributeUtil::ParsePaddingValue(strValue.c_str(), rcTextPadding);
        SetTextPadding(rcTextPadding);
    }
    else if (strName == "row_spacing_mul") {
        SetRowSpacingMul(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == "row_spacing_add") {
        SetRowSpacingAdd(StringUtil::StringToFloat(strValue.c_str(), nullptr));
    }
    else if (strName == "default_link_font_color") {
        //Hyperlink: normal text color (participates in generating drawing data; changes require re-parsing and refreshing the paint cache)
        if (m_linkNormalTextColor.c_str() != strValue) {
            m_linkNormalTextColor = strValue.c_str();
            Redraw();
        }
    }
    else if ((strName == "hovered_link_font_color") || (strName == "hover_link_font_color")) {
        //Hyperlink: hover-state text color (used only when drawing; no re-layout needed)
        if (m_linkHoveredTextColor.c_str() != strValue) {
            m_linkHoveredTextColor = strValue.c_str();
            Invalidate();
        }
    }
    else if ((strName == "pressed_link_font_color") || (strName == "mouse_down_link_font_color")) {
        //Hyperlink: mouse-down-state text color (used only when drawing; no re-layout needed)
        if (m_linkPressedTextColor.c_str() != strValue) {
            m_linkPressedTextColor = strValue.c_str();
            Invalidate();
        }
    }
    else if (strName == "link_font_underline") {
        //Hyperlink: whether to use an underlined font (link fonts are generated during parsing; changes require re-parsing)
        const bool bLinkUnderlineFont = StringUtil::IsValueTrue(strValue);
        if (m_bLinkUnderlineFont != bLinkUnderlineFont) {
            m_bLinkUnderlineFont = bLinkUnderlineFont;
            Redraw();
        }
    }
    else if (strName == "visited_link_font_color") {
        //Hyperlink: visited (clicked) text color (used only when drawing; no re-layout needed)
        if (m_linkVisitedTextColor.c_str() != strValue) {
            m_linkVisitedTextColor = strValue.c_str();
            Invalidate();
        }
    }
    else if (strName == "letter_spacing") {
        //Letter spacing (pixels)
        float fLetterSpacing = StringUtil::StringToFloat(strValue.c_str(), nullptr);
        if (fLetterSpacing < 0.0f) {
            fLetterSpacing = 0.0f;
        }
        if (m_fLetterSpacing != fLetterSpacing) {
            m_fLetterSpacing = fLetterSpacing;
            Redraw();
        }
    }
    else if (strName == "text_indent") {
        //First-line indent (pixels)
        int32_t nTextIndent = StringUtil::StringToInt32(strValue.c_str());
        if (nTextIndent < 0) {
            nTextIndent = 0;
        }
        if (m_nTextIndent != nTextIndent) {
            m_nTextIndent = nTextIndent;
            Redraw();
        }
    }
    else if (strName == "paragraph_spacing") {
        //Paragraph spacing (pixels): used for block-level tags such as <p>/<h1>~<h6>
        int32_t nParagraphSpacing = StringUtil::StringToInt32(strValue.c_str());
        if (nParagraphSpacing < 0) {
            nParagraphSpacing = 0;
        }
        if (m_nParagraphSpacing != nParagraphSpacing) {
            m_nParagraphSpacing = nParagraphSpacing;
            Redraw();
        }
    }
    else if (strName == "max_lines") {
        //Maximum number of lines to display
        int32_t nMaxLines = StringUtil::StringToInt32(strValue.c_str());
        if (nMaxLines < 0) {
            nMaxLines = 0;
        }
        if (m_nMaxLines != nMaxLines) {
            m_nMaxLines = nMaxLines;
            Redraw();
        }
    }
    else if (strName == "text_overflow") {
        //Handling when exceeding the maximum line count: ellipsis or clip
        const bool bEllipsis = (strValue != "clip");
        if (m_bTextOverflowEllipsis != bEllipsis) {
            m_bTextOverflowEllipsis = bEllipsis;
            Redraw();
        }
    }
    else if (strName == "textalign") {
        //Compatibility alias: horizontal text alignment (justify means justified)
        if (strValue == "justify") {
            if (!m_bHAlignJustify) {
                m_bHAlignJustify = true;
                Redraw();
            }
        }
        else {
            if (m_bHAlignJustify) {
                m_bHAlignJustify = false;
                Redraw();
            }
            if (strValue == "center") {
                SetTextHAlignType(HorAlignType::kAlignCenter);
            }
            else if ((strValue == "right") || (strValue == "end")) {
                SetTextHAlignType(HorAlignType::kAlignRight);
            }
            else if ((strValue == "left") || (strValue == "start")) {
                SetTextHAlignType(HorAlignType::kAlignLeft);
            }
        }
    }
    else if (strName == "replace_brace") {
        //Whether curly brace replacement is allowed for the text property
        m_bReplaceBrace = StringUtil::IsValueTrue(strValue);
    }
    else if (strName == "text") {
        //Allows '{' in place of '<' and '}' in place of '>' (controlled by m_bReplaceBrace)
        if (m_bReplaceBrace &&
            ((strValue.find('<') == std::string::npos) && (strValue.find('>') == std::string::npos)) &&
            ((strValue.find('{') != std::string::npos) && (strValue.find('}') != std::string::npos))) {
            std::string richText(strValue);
            StringUtil::ReplaceAll("{", "<", richText);
            StringUtil::ReplaceAll("}", ">", richText);
            if (IsSupportedRichTextTags(richText)) {
                //Only parse as rich text when the replacement yields a valid RichText tag
                SetText(richText);
            }
            else {
                //Otherwise treat as plain text to avoid misinterpretation or data loss
                SetText(strValue);
            }
        }
        else {
            SetText(strValue);
        }        
    }
    else if ((strName == "text_id") || (strName == "textid")) {
        SetTextId(strValue);
    }
    else if (strName == "trim_policy") {
        //The trim policy applies when parsing text; changes require re-parsing
        RichTextTrimPolicy trimPolicy = RichTextTrimPolicy::kAll;
        if (strValue == "none") {
            trimPolicy = RichTextTrimPolicy::kNone;
        }
        else if (strValue == "keep_one") {
            trimPolicy = RichTextTrimPolicy::kKeepOne;
        }
        if (m_trimPolicy != trimPolicy) {
            m_trimPolicy = trimPolicy;
            Redraw();
        }
    }
    else if (strName == "word_wrap") {
        SetWordWrap(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "selection_bg_color") {
        //Background color of the text selection area
        m_selectBgColor = strValue;
        Invalidate();
    }
    else if ((strName == "enable_text_select") || (strName == "text_select")) {
        //Whether mouse text selection is allowed
        SetEnableTextSelect(StringUtil::IsValueTrue(strValue));
    }
    else {
        return false;
    }
    return true;
}

void RichTextImpl::OnWindowChanged()
{
    //When the bound window changes, DPI may change and repainting is needed
    Redraw();
}

void RichTextImpl::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!m_pOwner->Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    UiPadding rcTextPadding = GetTextPadding();
    rcTextPadding = m_pOwner->Dpi().GetScalePadding(rcTextPadding, nOldDpiScale);
    SetTextPadding(rcTextPadding, false);
    //When DPI changes, repaint is needed (font sizes etc. must scale)
    Redraw();
}

void RichTextImpl::Redraw()
{
    //Repaint
    m_textData.clear();
    m_bTextParsed = false;
    m_spDrawRichTextCache.reset();
    m_bCachedTextRectValid = false;
    ++m_nLayoutVersion;
    //After layout properties change, text selection geometry must be recalculated
    InvalidateSelectLayout();
    if (IsEnableRedraw()) {
        m_pOwner->Invalidate();
        m_pOwner->RelayoutOrRedraw();
    }    
}

void RichTextImpl::Invalidate()
{
    if (IsEnableRedraw()) {
        m_pOwner->Invalidate();
    }
}

uint16_t RichTextImpl::GetTextStyle() const
{
    uint32_t uTextStyle = 0;
    if (m_bHAlignJustify) {
        uTextStyle |= TEXT_HJUSTIFY;
    }
    else if (m_hAlignType == HorAlignType::kAlignCenter) {
        uTextStyle |= TEXT_HCENTER;
    }
    else if (m_hAlignType == HorAlignType::kAlignRight) {
        uTextStyle |= TEXT_RIGHT;
    }
    else {
        uTextStyle |= TEXT_LEFT;
    }

    if (m_vAlignType == VerAlignType::kAlignCenter) {
        uTextStyle |= TEXT_VCENTER;
    }
    else if (m_vAlignType == VerAlignType::kAlignBottom) {
        uTextStyle |= TEXT_BOTTOM;
    }
    else {
        uTextStyle |= TEXT_TOP;
    }

    if (IsWordWrap()) {
        uTextStyle |= TEXT_WORD_WRAP;
    }
    else {
        uTextStyle &= ~TEXT_WORD_WRAP;
    }

    //Should not contain single-line properties
    uTextStyle &= ~TEXT_SINGLELINE;

    return ui::TruncateToUInt16(uTextStyle);
}

const RichTextDataList& RichTextImpl::GetRichTextLayoutData()
{
    if ((m_nRichTextLayoutDataVersion != m_nLayoutVersion) ||
        (m_nRichTextLayoutColorVersion != m_nTextColorVersion) ||
        (m_richTextLayoutData.Size() != m_textData.size())) {
        UiColor normalLinkTextColor;
        if (!m_linkNormalTextColor.empty()) {
            normalLinkTextColor = m_pOwner->GetUiColor(m_linkNormalTextColor.c_str());
        }
        //Default text color: uses the current color; color changes only rebuild drawing data without re-parsing text
        const UiColor defaultTextColor = GetDefaultTextColor();
        m_richTextLayoutData.Clear();
        //Font/color/image index tables stay consistent with parse results, avoiding duplicate font objects and colors per fragment
        m_richTextLayoutData.m_attrs = m_textDataAttrs;
        m_richTextLayoutData.Reserve(m_textData.size());
        for (const RichTextDataEx& textDataEx : m_textData) {
            RichTextData textData = textDataEx;
            if (textDataEx.m_bDefaultTextColor) {
                textData.m_nTextColorIndex = m_richTextLayoutData.m_attrs.AddColor(defaultTextColor);
            }
            if (!textDataEx.m_linkUrl.empty()) {
                //For hyperlinks, set default text formatting
                if (textDataEx.m_pLinkFontInfo != nullptr) {
                    //Link fonts are generated during parsing and shared directly here, avoiding font creation every frame
                    textData.m_nFontIndex = m_richTextLayoutData.m_attrs.AddFont(textDataEx.m_pLinkFontInfo.get());
                }
                if (!normalLinkTextColor.IsEmpty()) {
                    textData.m_nTextColorIndex = m_richTextLayoutData.m_attrs.AddColor(normalLinkTextColor);//Font color for the normal state
                }
            }
            m_richTextLayoutData.PushBack(textData);
        }
        m_nRichTextLayoutDataVersion = m_nLayoutVersion;
        m_nRichTextLayoutColorVersion = m_nTextColorVersion;
    }
    return m_richTextLayoutData;
}

void RichTextImpl::CalcDestRect(IRender* pRender, const UiRect& rc, UiRect& rect)
{
    if (pRender == nullptr) {
        return;
    }
    //Measurement result cache: reused directly when available size is unchanged, avoiding repeated measurement
    if (m_bCachedTextRectValid &&
        (m_cachedAvailableSize.cx == rc.Width()) &&
        (m_cachedAvailableSize.cy == rc.Height())) {
        rect = m_cachedTextRect;
        return;
    }
    rect.Clear();
    //Measurement and drawing share the same layout data to ensure consistent per-paragraph alignment and other properties
    const RichTextDataList& richTextData = GetRichTextLayoutData();
    if (!richTextData.IsEmpty()) {
        std::vector<std::vector<UiRect>> richTextRects;
        pRender->MeasureRichText(rc, UiSize(), richTextData, nullptr, nullptr, &richTextRects);
        ASSERT(richTextRects.size() == m_textData.size());
        if (richTextRects.size() == m_textData.size()) {
            for (size_t index = 0; index < m_textData.size(); ++index) {
                m_textData[index].m_textRects.swap(richTextRects[index]);
            }
            m_nTextRectsLayoutVersion = m_nLayoutVersion;
            m_textRectsTextRect = rc;
        }
    }
    for (const RichTextDataEx& textData : m_textData) {
        for (const UiRect& textRect : textData.m_textRects) {
            rect.Union(textRect);
        }
    }
    //Update the measurement result cache
    m_cachedTextRect = rect;
    m_cachedAvailableSize.cx = rc.Width();
    m_cachedAvailableSize.cy = rc.Height();
    m_bCachedTextRectValid = true;
}

UiSize RichTextImpl::EstimateText(UiSize szAvailable)
{
    UiSize fixedSize;
    IRender* pRender = nullptr;
    if (m_pOwner->GetWindow() != nullptr) {
        pRender = m_pOwner->GetWindow()->GetRender();
    }
    if (pRender == nullptr) {
        return fixedSize;
    }

    int32_t nWidth = szAvailable.cx;
    if (m_pOwner->GetFixedWidth().IsStretch()) {
        //If stretch type, use the external width
        nWidth = CalcStretchValue(m_pOwner->GetFixedWidth(), szAvailable.cx);
    }
    else if (m_pOwner->GetFixedWidth().IsInt32()) {
        nWidth = m_pOwner->GetFixedWidth().GetInt32();
    }
    else if (m_pOwner->GetFixedWidth().IsAuto()) {
        //When width is automatic, do not constrain width
        nWidth = m_pOwner->GetMaxWidth();
    }

    //Maximum height: unlimited
    int32_t nHeight = INT_MAX;

    UiRect rc;
    rc.left = 0;
    rc.right = rc.left + nWidth;
    rc.top = 0;
    rc.bottom = rc.top + nHeight;

    const UiPadding rcTextPadding = GetTextPadding();
    const UiPadding rcPadding = m_pOwner->GetControlPadding();
    if (nWidth != INT_MAX) {
        rc.left += (rcPadding.left + rcTextPadding.left);
        rc.right -= (rcPadding.right + rcTextPadding.right);
    }
    if (nHeight != INT_MAX) {
        rc.top += (rcPadding.top + rcTextPadding.top);
        rc.bottom -= (rcPadding.bottom + rcTextPadding.bottom);
    }
    if (rc.IsEmpty()) {
        return fixedSize;
    }

    //Check and update text
    CheckParseText();

    //Calculate the size of the area occupied by drawing
    UiRect rect;
    CalcDestRect(pRender, rc, rect);

    fixedSize.cx = rect.Width();
    fixedSize.cx += (rcTextPadding.left + rcTextPadding.right);
    fixedSize.cx += (rcPadding.left + rcPadding.right);

    fixedSize.cy = rect.Height();
    fixedSize.cy += (rcTextPadding.top + rcTextPadding.bottom);
    fixedSize.cy += (rcPadding.top + rcPadding.bottom);

    return fixedSize;
}

void RichTextImpl::PaintText(IRender* pRender)
{
    if (pRender == nullptr) {
        return;
    }
    //Check and update text
    CheckParseText();

    //Target area for drawing text (horizontal alignment offsets are computed per line when drawing)
    const UiRect rc = GetTextDrawRect(pRender);
    if (rc.IsEmpty()) {
        return;
    }
    //Opacity used for drawing (externally specified to avoid triggering window repaint via Control::SetAlpha during drawing)
    const uint8_t nPaintAlpha = GetPaintAlpha();

    if (!m_textData.empty()) {
        UiColor mouseDownLinkTextColor;
        if (!m_linkPressedTextColor.empty()) {
            mouseDownLinkTextColor = m_pOwner->GetUiColor(m_linkPressedTextColor.c_str());
        }
        UiColor linkHoverTextColor;
        if (!m_linkHoveredTextColor.empty()) {
            linkHoverTextColor = m_pOwner->GetUiColor(m_linkHoveredTextColor.c_str());
        }
        UiColor linkVisitedTextColor;
        if (!m_linkVisitedTextColor.empty()) {
            linkVisitedTextColor = m_pOwner->GetUiColor(m_linkVisitedTextColor.c_str());
        }

        //Base drawing data depends only on parse results (link font, base color) and is rebuilt once after parsing;
        //State changes such as hover/pressed/visited only affect color via textColors overrides without triggering re-layout
        const RichTextDataList& richTextLayoutData = GetRichTextLayoutData();
        //Current default text color (fragments with default color use this value directly; color changes require no re-parsing)
        const UiColor defaultTextColor = GetDefaultTextColor();

        //Compute the color used this frame per fragment (only color changes with interaction state)
        std::vector<UiColor>& textColors = m_richTextTextColorBuffer;
        textColors.clear();
        textColors.reserve(m_textData.size());
        int32_t nLinkGroup = -1;
        const UiString* pLastLinkUrl = nullptr;
        for (size_t nIndex = 0; nIndex < m_textData.size(); ++nIndex) {
            const RichTextDataEx& textDataEx = m_textData[nIndex];
            UiColor textColor = textDataEx.m_bDefaultTextColor ? defaultTextColor :
                richTextLayoutData.m_attrs.GetColor(richTextLayoutData[nIndex].m_nTextColorIndex);
            if (!textDataEx.m_linkUrl.empty()) {
                if ((pLastLinkUrl == nullptr) || (*pLastLinkUrl != textDataEx.m_linkUrl)) {
                    ++nLinkGroup;
                    pLastLinkUrl = &textDataEx.m_linkUrl;
                }
                if (textDataEx.m_bMouseDown && !mouseDownLinkTextColor.IsEmpty()) {
                    textColor = mouseDownLinkTextColor;//Font color when the mouse is pressed
                }
                else if (textDataEx.m_bMouseHover && !linkHoverTextColor.IsEmpty()) {
                    textColor = linkHoverTextColor;//Font color when hovering with the mouse
                }
                else if ((nLinkGroup == m_nFocusedLinkGroup) && !linkHoverTextColor.IsEmpty()) {
                    textColor = linkHoverTextColor;//Font color when focused by keyboard
                }
                else if (!linkVisitedTextColor.IsEmpty() && !m_visitedLinks.empty() &&
                         (m_visitedLinks.find(std::string(textDataEx.m_linkUrl.c_str())) != m_visitedLinks.end())) {
                    textColor = linkVisitedTextColor;//Visited font color
                }
            }
            textColors.push_back(textColor);
        }
        const UiRect& textRect = rc;
        //Drawing areas of text fragments only need refreshing when layout or drawing area changes (for hit testing and text selection)
        const bool bNeedTextRects = (m_nTextRectsLayoutVersion != m_nLayoutVersion) ||
                                    (m_textRectsTextRect != textRect);
        std::vector<std::vector<UiRect>> richTextRects;
        std::vector<std::vector<UiRect>>* pRichTextRects = bNeedTextRects ? &richTextRects : nullptr;
        UiSize szScrollOffset;
        if (m_spDrawRichTextCache != nullptr) {
            //Validate cache; regenerate if invalid
            //Text color does not affect layout; hover/press override via pTextColors to avoid re-layout
            if ((m_nDrawCacheLayoutVersion != m_nLayoutVersion) || (m_drawCacheTextRect != textRect)) {
                //Only compare contents item by item when layout version or drawing area changes
                if (!pRender->IsValidDrawRichTextCache(textRect, richTextLayoutData, m_spDrawRichTextCache, false)) {
                    m_spDrawRichTextCache.reset();
                }
            }
        }
        if (m_spDrawRichTextCache == nullptr) {
            bool bRet = pRender->CreateDrawRichTextCache(textRect, szScrollOffset,
                                                         richTextLayoutData, m_spDrawRichTextCache);
            if (bRet) {
                m_nDrawCacheLayoutVersion = m_nLayoutVersion;
                m_drawCacheTextRect = textRect;
            }
            else {
                m_spDrawRichTextCache.reset();
            }
        }

        //Draw the text selection background (before drawing text to avoid covering it)
        if (HasSelection() && UpdateTextSelectLayout(pRender)) {
            std::vector<UiRect> selectionRects;
            GetSelectionRects(selectionRects);
            if (!selectionRects.empty()) {
                UiColor selectBgColor;
                if (!m_selectBgColor.empty()) {
                    selectBgColor = m_pOwner->GetUiColor(m_selectBgColor.c_str());
                }
                if (selectBgColor.IsEmpty()) {
                    selectBgColor = UiColor(0x66, 0x33, 0x99, 0xFF);
                }
                for (UiRect& rcSelect : selectionRects) {
                    //Selection area is relative to the text drawing area, so add the text area offset
                    rcSelect.Offset(textRect.left, textRect.top);
                    UiRect rcDraw;
                    if (UiRect::Intersect(rcDraw, rcSelect, textRect)) {
                        pRender->FillRect(UiRectF::MakeFromRect(rcDraw), selectBgColor, nPaintAlpha);
                    }
                }
            }
        }

        if (m_spDrawRichTextCache != nullptr) {
            //Use draw cache
            std::vector<int32_t> rowXOffset;//Used when alignment is center or right
            pRender->DrawRichTextCacheData(m_spDrawRichTextCache, textRect, szScrollOffset,
                                           rowXOffset, nPaintAlpha, pRichTextRects, &textColors);

#if 0
            //End of test code (compare results with and without draw cache)
            std::vector<std::vector<UiRect>> richTextRectsOld;
            pRender->DrawRichText(textRect, szScrollOffset, m_richTextLayoutData, GetAlpha(), &richTextRectsOld);
            ASSERT(richTextRects.size() == m_textData.size());
            ASSERT(richTextRectsOld.size() == m_textData.size());
            if (richTextRectsOld.size() == richTextRects.size()) {
                for (size_t i = 0; i < richTextRectsOld.size(); ++i) {
                    const std::vector<UiRect>& rectOld = richTextRectsOld[i];
                    const std::vector<UiRect>& rectNew = richTextRects[i];
                    ASSERT(rectOld.size() == rectNew.size());
                    for (size_t j = 0; j < rectOld.size(); ++j) {
                        const UiRect& oldRect = rectOld[j];
                        const UiRect& newRect = rectNew[j];
                        ASSERT(oldRect == newRect);
                    }
                }

            }
#endif      //End of test code
        }
        else {
            //Do not use draw cache
            pRender->DrawRichText(textRect, szScrollOffset, richTextLayoutData, nPaintAlpha, pRichTextRects);
        }
        if (pRichTextRects != nullptr) {
            ASSERT(richTextRects.size() == m_textData.size());
            if (richTextRects.size() == m_textData.size()) {
                for (size_t index = 0; index < m_textData.size(); ++index) {
                    m_textData[index].m_textRects.swap(richTextRects[index]);
                }
                m_nTextRectsLayoutVersion = m_nLayoutVersion;
                m_textRectsTextRect = textRect;
            }
        }

        if (!m_bLinkUnderlineFont) {
            //When link underlining is not globally enabled, add an underline for hover/pressed states to keep link visual feedback consistent
            const int32_t nLineHeight = std::max<int32_t>(1, m_pOwner->Dpi().GetScaleInt(1));
            for (size_t nIndex = 0; nIndex < m_textData.size(); ++nIndex) {
                const RichTextDataEx& textDataEx = m_textData[nIndex];
                if (textDataEx.m_linkUrl.empty()) {
                    continue;
                }
                if (!textDataEx.m_bMouseHover && !textDataEx.m_bMouseDown) {
                    continue;
                }
                for (const UiRect& rcText : textDataEx.m_textRects) {
                    if (rcText.IsEmpty()) {
                        continue;
                    }
                    //rcText is the control layout coordinate, used directly; the underline is drawn on the last line of pixels in the text area
                    UiRect rcLine = rcText;
                    rcLine.top = rcLine.bottom - nLineHeight;
                    UiRect rcDraw;
                    if (UiRect::Intersect(rcDraw, rcLine, textRect)) {
                        pRender->FillRect(UiRectF::MakeFromRect(rcDraw), textColors[nIndex], nPaintAlpha);
                    }
                }
            }
        }
    }
}

void RichTextImpl::CheckParseText()
{
    if (!m_richTextId.empty() && (m_langFileName != GlobalManager::Instance().GetLanguageFileName())) {
        //Multilingual: update text content when the language changes
        DoSetText(GlobalManager::Instance().Lang().GetStringByID(m_richTextId.c_str()));
        m_langFileName = GlobalManager::Instance().GetLanguageFileName();
    }

    const uint32_t nDisplayScaleFactor = m_pOwner->Dpi().GetDisplayScaleFactor();
    //When DPI changes, re-parse text to update font sizes
    if (m_nTextDataDisplayScaleFactor != nDisplayScaleFactor) {
        m_textData.clear();
        m_bTextParsed = false;
        m_spDrawRichTextCache.reset();
        m_bCachedTextRectValid = false;
        ++m_nLayoutVersion;
        //After text layout results change, selected text becomes invalid
        ResetTextSelect();
    }

    //Only parse once when unparsed: when text is empty or parsing fails, do not retry every frame
    if (!m_bTextParsed) {
        m_textData.clear();
        ParseText(m_textData);
        //Mark as processed regardless of parse success, avoiding retrying every frame after failure
        m_bTextParsed = true;
        m_nTextDataDisplayScaleFactor = nDisplayScaleFactor;
        m_spDrawRichTextCache.reset();
        m_bCachedTextRectValid = false;
        ++m_nLayoutVersion;
    }
}

UiColor RichTextImpl::GetDefaultTextColor() const
{
    UiColor textColor = m_pOwner->GetUiColor(GetTextColor());
    if (textColor.IsEmpty()) {
        textColor = UiColor(UiColors::Black);
    }
    return textColor;
}

bool RichTextImpl::ParseText(std::vector<RichTextDataEx>& outTextData) const
{
    //Default font
    std::string sFontId = GetFontId();
    IFont* pFont = GlobalManager::Instance().Font().GetIFont(sFontId, m_pOwner->Dpi());
    ASSERT(pFont != nullptr);
    if (pFont == nullptr) {
        return false;
    }

    RichTextDataEx parentTextData;
    //Default text color (record as default so modifying it at runtime requires no re-parsing)
    parentTextData.m_textColor = GetDefaultTextColor();
    parentTextData.m_bDefaultTextColor = true;
    parentTextData.m_pFontInfo = make_share_ptr<UiFontEx>();
    parentTextData.m_pFontInfo->m_fontName = pFont->FontName();
    parentTextData.m_pFontInfo->m_fontSize = pFont->FontSize();
    parentTextData.m_pFontInfo->m_bBold = pFont->IsBold();
    parentTextData.m_pFontInfo->m_bUnderline = pFont->IsUnderline();
    parentTextData.m_pFontInfo->m_bItalic = pFont->IsItalic();
    parentTextData.m_pFontInfo->m_bStrikeOut = pFont->IsStrikeOut();
    parentTextData.m_fRowSpacingMul = m_fRowSpacingMul;
    parentTextData.m_fRowSpacingAdd = m_fRowSpacingAdd;
    parentTextData.m_textStyle = GetTextStyle();
    //Letter spacing and first-line indent: scale by current DPI
    parentTextData.m_fLetterSpacing = m_pOwner->Dpi().GetScaleFloat(m_fLetterSpacing);
    parentTextData.m_nFirstLineIndent = m_pOwner->Dpi().GetScaleInt(m_nTextIndent);
    parentTextData.m_nMaxLines = m_nMaxLines;
    parentTextData.m_bTextOverflowEllipsis = m_bTextOverflowEllipsis;

    std::vector<RichTextDataEx> textData;

    for (const RichTextSlice& textSlice : m_textSlice) {
        if (!ParseTextSlice(textSlice, parentTextData, textData)) {
            return false;
        }
    }

    if (m_trimPolicy != RichTextTrimPolicy::kNone) {
        //Cross-text-node space handling: keep one space between words and remove spaces at the start and end of the whole text
        std::vector<std::wstring_view> textViews;
        textViews.reserve(textData.size());
        for (const RichTextDataEx& textDataItem : textData) {
            textViews.push_back(textDataItem.m_textView);
        }
        TrimRichTextSlices(textViews);
        for (size_t nIndex = 0; nIndex < textData.size(); ++nIndex) {
            textData[nIndex].m_textView = textViews[nIndex];
        }
    }

    //Generate font/color/image indexes for drawing data: each font/color is stored once in the index table,
    //drawing data (RichTextData) stores only indexes, avoiding duplicate font objects and colors per fragment
    m_textDataAttrs.Clear();
    for (RichTextDataEx& textDataItem : textData) {
        textDataItem.m_nTextColorIndex = m_textDataAttrs.AddColor(textDataItem.m_textColor);
        textDataItem.m_nBgColorIndex = m_textDataAttrs.AddColor(textDataItem.m_bgColor);
        textDataItem.m_nFontIndex = m_textDataAttrs.AddFont(textDataItem.m_pFontInfo.get());
        if (textDataItem.m_pImage != nullptr) {
            textDataItem.m_nImageIndex = m_textDataAttrs.AddImage(textDataItem.m_pImage,
                                                                  textDataItem.m_nImageWidth,
                                                                  textDataItem.m_nImageHeight);
        }
    }

    outTextData.swap(textData);
    return true;
}

bool RichTextImpl::ParseTextSlice(const RichTextSlice& textSlice, 
                                  const RichTextDataEx& parentTextData, 
                                  std::vector<RichTextDataEx>& textData) const
{
    //Current node
    RichTextDataEx currentTextData;
    currentTextData.m_fRowSpacingMul = parentTextData.m_fRowSpacingMul;
    currentTextData.m_fRowSpacingAdd = parentTextData.m_fRowSpacingAdd;
    currentTextData.m_textStyle = parentTextData.m_textStyle;
    currentTextData.m_textView = std::wstring_view(textSlice.m_text.c_str(), textSlice.m_text.size());
    //Inherit layout properties from the parent node
    currentTextData.m_fLetterSpacing = parentTextData.m_fLetterSpacing;
    currentTextData.m_nFirstLineIndent = parentTextData.m_nFirstLineIndent;
    currentTextData.m_nMaxLines = parentTextData.m_nMaxLines;
    currentTextData.m_bTextOverflowEllipsis = parentTextData.m_bTextOverflowEllipsis;
    currentTextData.m_bHorizontalRule = textSlice.m_bHorizontalRule;
    if (textSlice.m_fRowSpacingAdd != 0.0f) {
        //Paragraph spacing: the owning text fragment adds to the line spacing offset
        currentTextData.m_fRowSpacingAdd += m_pOwner->Dpi().GetScaleFloat(textSlice.m_fRowSpacingAdd);
    }
    if (textSlice.m_nHAlign >= 0) {
        //Per-paragraph alignment: overrides horizontal alignment
        currentTextData.m_textStyle = static_cast<uint16_t>(currentTextData.m_textStyle &
                                                            static_cast<uint16_t>(~DrawStringFormat::TEXT_HALIGN_ALL));
        if (textSlice.m_nHAlign == 1) {
            currentTextData.m_textStyle |= DrawStringFormat::TEXT_HCENTER;
        }
        else if (textSlice.m_nHAlign == 2) {
            currentTextData.m_textStyle |= DrawStringFormat::TEXT_RIGHT;
        }
        else if (textSlice.m_nHAlign == 3) {
            currentTextData.m_textStyle |= DrawStringFormat::TEXT_HJUSTIFY;
        }
        else {
            currentTextData.m_textStyle |= DrawStringFormat::TEXT_LEFT;
        }
    }

    //Text may contain newlines and TABs (handled by DrawRichText when drawing)
    currentTextData.m_linkUrl = textSlice.m_linkUrl;
    if (currentTextData.m_linkUrl.empty()) {
        //If a child of a link node, inherit the parent node's link URL
        currentTextData.m_linkUrl = parentTextData.m_linkUrl;
    }
    currentTextData.m_linkTitle = textSlice.m_linkTitle;
    if (currentTextData.m_linkTitle.empty()) {
        currentTextData.m_linkTitle = parentTextData.m_linkTitle;
    }
    //Baseline offset: used for superscript/subscript
    //1. m_nBaselineOffset is a fixed pixel value (at 96 DPI) and must be scaled by DPI
    //2. m_fBaselineScale is a ratio relative to the parent font size and scales with font size (the parent font size is already DPI-scaled)
    int32_t nBaselineOffset = 0;
    if (textSlice.m_nBaselineOffset != 0) {
        nBaselineOffset += m_pOwner->Dpi().GetScaleInt(textSlice.m_nBaselineOffset);
    }
    if ((textSlice.m_fBaselineScale != 0.0f) && (parentTextData.m_pFontInfo != nullptr)) {
        nBaselineOffset += (int32_t)std::lround((float)parentTextData.m_pFontInfo->m_fontSize * textSlice.m_fBaselineScale);
    }
    currentTextData.m_nBaselineOffset = parentTextData.m_nBaselineOffset + nBaselineOffset;
    //Text color: records whether it is the default color, so runtime color updates avoid re-parsing
    currentTextData.m_bDefaultTextColor = parentTextData.m_bDefaultTextColor;
    if (!textSlice.m_textColor.empty()) {
        //When the color value is invalid (parse result empty), keep inheriting the parent color to avoid transparent text
        const UiColor textColor = m_pOwner->GetUiColor(textSlice.m_textColor.c_str());
        if (!textColor.IsEmpty()) {
            currentTextData.m_textColor = textColor;
            currentTextData.m_bDefaultTextColor = false;
        }
        else {
            currentTextData.m_textColor = parentTextData.m_textColor;
        }
    }
    else {
        currentTextData.m_textColor = parentTextData.m_textColor;
    }

    if (!textSlice.m_bgColor.empty()) {
        currentTextData.m_bgColor = m_pOwner->GetUiColor(textSlice.m_bgColor.c_str());
    }
    else {
        currentTextData.m_bgColor = parentTextData.m_bgColor;
    }

    //Font info: share the parent font when no font attributes exist, avoiding creating a font object for every text node
    const bool bHasFontAttribute = !textSlice.m_fontInfo.m_fontName.empty() ||
                                   (textSlice.m_fontInfo.m_fontSize > 0) ||
                                   textSlice.m_fontInfo.m_bBold ||
                                   textSlice.m_fontInfo.m_bUnderline ||
                                   textSlice.m_fontInfo.m_bItalic ||
                                   textSlice.m_fontInfo.m_bStrikeOut ||
                                   (textSlice.m_fFontScale != 1.0f);
    if (!bHasFontAttribute && (parentTextData.m_pFontInfo != nullptr)) {
        currentTextData.m_pFontInfo = parentTextData.m_pFontInfo;
    }
    else {
        currentTextData.m_pFontInfo = make_share_ptr<UiFontEx>();
        if (parentTextData.m_pFontInfo != nullptr) {
            currentTextData.m_pFontInfo->CopyFrom(*parentTextData.m_pFontInfo);
        }
        if (!textSlice.m_fontInfo.m_fontName.empty()) {
            currentTextData.m_pFontInfo->m_fontName = textSlice.m_fontInfo.m_fontName;
        }
        if (textSlice.m_fontInfo.m_fontSize > 0) {
            currentTextData.m_pFontInfo->m_fontSize = m_pOwner->Dpi().GetScaleInt(textSlice.m_fontInfo.m_fontSize); //Font size; needs DPI scaling
        }
        if (textSlice.m_fontInfo.m_bBold) {
            currentTextData.m_pFontInfo->m_bBold = textSlice.m_fontInfo.m_bBold;
        }
        if (textSlice.m_fontInfo.m_bUnderline) {
            currentTextData.m_pFontInfo->m_bUnderline = textSlice.m_fontInfo.m_bUnderline;
        }
        if (textSlice.m_fontInfo.m_bItalic) {
            currentTextData.m_pFontInfo->m_bItalic = textSlice.m_fontInfo.m_bItalic;
        }
        if (textSlice.m_fontInfo.m_bStrikeOut) {
            currentTextData.m_pFontInfo->m_bStrikeOut = textSlice.m_fontInfo.m_bStrikeOut;
        }
        if ((textSlice.m_fFontScale > 0.0f) && (textSlice.m_fFontScale != 1.0f) &&
            (currentTextData.m_pFontInfo->m_fontSize > 0)) {
            //Font scaling: used for <h1>~<h6>, <sup>, <sub>
            const float fFontSize = (float)currentTextData.m_pFontInfo->m_fontSize * textSlice.m_fFontScale;
            currentTextData.m_pFontInfo->m_fontSize = std::max(1, (int32_t)(fFontSize + 0.5f));
        }
    }

    if (!currentTextData.m_linkUrl.empty() && m_bLinkUnderlineFont &&
        ((currentTextData.m_pFontInfo == nullptr) || !currentTextData.m_pFontInfo->m_bUnderline)) {
        //Links needing underline: generate font object during parsing and share when drawing, avoiding per-frame creation
        currentTextData.m_pLinkFontInfo = make_share_ptr<UiFontEx>();
        if (currentTextData.m_pFontInfo != nullptr) {
            currentTextData.m_pLinkFontInfo->CopyFrom(*currentTextData.m_pFontInfo);
        }
        currentTextData.m_pLinkFontInfo->m_bUnderline = true;
    }

    if (!textSlice.m_imageSrc.empty()) {
        //Inline images: load and decode bitmaps during parsing and reuse when drawing (avoid loading every frame)
        FilePath windowResPath;
        if (m_pOwner->GetWindow() != nullptr) {
            windowResPath = m_pOwner->GetWindow()->GetResourcePath();
        }
        FilePath imageFileFullPath;
        std::vector<uint8_t> imageFileData;
        const ThemeManager& themeMgr = GlobalManager::Instance().Theme();
        if (themeMgr.GetResFile(FilePath(textSlice.m_imageSrc.c_str()), windowResPath, imageFileFullPath, imageFileData)) {
            ImageDecodeParam decodeParam;
            decodeParam.m_imageFilePath = imageFileFullPath;
            decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>();
            decodeParam.m_fImageSizeScale = m_pOwner->Dpi().GetDisplayScale();
            decodeParam.m_bAssertEnabled = false;
            decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); //Image load limits (prevents image decompression bombs)
            if (imageFileData.empty()) {
                FileUtil::ReadFileData(decodeParam.m_imageFilePath, *decodeParam.m_pFileData);
            }
            else {
                decodeParam.m_pFileData->swap(imageFileData);
            }
            currentTextData.m_pImage = GlobalManager::Instance().ImageDecoders().DecodeImageData(decodeParam);
        }
        if (currentTextData.m_pImage != nullptr) {
            //Display size: when specified, scale by 96 DPI; otherwise use the bitmap's original size (already DPI-scaled)
            const int32_t nBitmapWidth = (int32_t)currentTextData.m_pImage->GetWidth();
            const int32_t nBitmapHeight = (int32_t)currentTextData.m_pImage->GetHeight();
            currentTextData.m_nImageWidth = (textSlice.m_nImageWidth > 0) ?
                m_pOwner->Dpi().GetScaleInt(textSlice.m_nImageWidth) : nBitmapWidth;
            currentTextData.m_nImageHeight = (textSlice.m_nImageHeight > 0) ?
                m_pOwner->Dpi().GetScaleInt(textSlice.m_nImageHeight) : nBitmapHeight;
        }
    }

    if (!currentTextData.m_textView.empty() || currentTextData.m_bHorizontalRule ||
        (currentTextData.m_pImage != nullptr)) {
        //Empty text nodes do not participate in layout (link text is carried by child nodes); horizontal rules and inline images have no text but must participate in layout
        if (textSlice.m_children.empty()) {
            //Leaf node: move directly to avoid copying parse results
            textData.emplace_back(std::move(currentTextData));
        }
        else {
            //When there are child nodes, children must inherit current node properties, so it cannot be moved
            textData.push_back(currentTextData);
        }
    }
        
    if (!textSlice.m_children.empty()) {
        //Child nodes
        for (const RichTextSlice& childSlice : textSlice.m_children) {
            if (!ParseTextSlice(childSlice, currentTextData, textData)) {
                return false;
            }
        }
    }
    return true;
}

UiPadding RichTextImpl::GetTextPadding() const
{
    return UiPadding(m_rcTextPadding.left, m_rcTextPadding.top, m_rcTextPadding.right, m_rcTextPadding.bottom);
}

void RichTextImpl::SetTextPadding(UiPadding padding, bool bNeedDpiScale)
{
    ASSERT((padding.left >= 0) && (padding.top >= 0) && (padding.right >= 0) && (padding.bottom >= 0));
    if ((padding.left < 0) || (padding.top < 0) ||
        (padding.right < 0) || (padding.bottom < 0)) {
        return;
    }
    if (bNeedDpiScale) {
        m_pOwner->Dpi().ScalePadding(padding);
    }
    if (!GetTextPadding().Equals(padding)) {
        m_rcTextPadding.left = TruncateToUInt16(padding.left);
        m_rcTextPadding.top = TruncateToUInt16(padding.top);
        m_rcTextPadding.right = TruncateToUInt16(padding.right);
        m_rcTextPadding.bottom = TruncateToUInt16(padding.bottom);
        //After the text area changes, text selection geometry must be recalculated
        InvalidateSelectLayout();
        if (IsEnableRedraw()) {
            m_pOwner->RelayoutOrRedraw();
        }        
    }
}

const std::string& RichTextImpl::TrimText(std::string& text)
{
    text = TrimRichText(text, m_trimPolicy);
    return text;
}

std::string RichTextImpl::TrimText(const std::string::value_type* text)
{
    std::string retText;
    if (text != nullptr) {
        retText = text;
    }
    return TrimText(retText);
}

void RichTextImpl::SetEnableRedraw(bool bEnable)
{
    m_bEnableRedraw = bEnable;
}

bool RichTextImpl::IsEnableRedraw() const
{
    return m_bEnableRedraw;
}

void RichTextImpl::SetPaintAlpha(uint8_t nAlpha)
{
    //Only records drawing opacity without triggering repaint (avoids window repaint during drawing)
    m_nPaintAlpha = nAlpha;
    m_bPaintAlphaSet = true;
}

uint8_t RichTextImpl::GetPaintAlpha() const
{
    if (m_bPaintAlphaSet) {
        return m_nPaintAlpha;
    }
    return m_pOwner->GetAlpha();
}

/** Determine whether formatted text starts with the <RichText> root tag (case-insensitive)
*/
static bool HasRichTextRootTag(const std::string& richText)
{
    //"<RichText>" requires at least 10 characters
    if ((richText.size() < 10) || (richText[0] != '<')) {
        return false;
    }
    return StringUtil::MakeLowerString(richText.substr(1, 8)) == "richtext";
}

bool RichTextImpl::DoSetText(const std::string& richText)
{
    Clear();
    //XML parsing content is all encapsulated in the WindowBuilder class to avoid scattered XML parser use and reduce maintenance complexity
    bool bResult = true;
    if (!richText.empty()) {
        std::string trimmedText = richText;
        StringUtil::Trim(trimmedText);
        if (HasRichTextRootTag(trimmedText)) {
            bResult = WindowBuilder::ParseRichTextXmlText(trimmedText, m_pOwner);
        }
        else {
            std::string formatedText = "<RichText>" + richText + "</RichText>";
            bResult = WindowBuilder::ParseRichTextXmlText(formatedText, m_pOwner);
        }
        if (!bResult) {
            //On parse failure, fall back to plain text to avoid losing text content
            m_textSlice.clear();
            m_textData.clear();
            m_bTextParsed = false;
            m_spDrawRichTextCache.reset();
            m_bCachedTextRectValid = false;
            ++m_nLayoutVersion;
            std::string formatedText = "<RichText>" + EscapeRichTextXmlText(richText) + "</RichText>";
            bResult = WindowBuilder::ParseRichTextXmlText(formatedText, m_pOwner);
        }
    }
    return bResult;
}

bool RichTextImpl::SetText(const std::string& richText, bool bRedraw)
{
    //When setting text directly, clear the record set via text ID (SetTextId will set it again after SetText)
    m_richTextId.clear();
    m_langFileName.clear();
    bool bResult = DoSetText(richText);
    if (bResult && bRedraw) {
        if (IsEnableRedraw()) {
            m_pOwner->RelayoutOrRedraw();
        }
    }
    return bResult;
}

bool RichTextImpl::SetTextId(const std::string& richTextId, bool bRedraw)
{
    bool bRet = SetText(GlobalManager::Instance().Lang().GetStringByID(richTextId), bRedraw);
    m_richTextId = richTextId;
    if (!m_richTextId.empty()) {
        m_langFileName = GlobalManager::Instance().GetLanguageFileName();
    }
    else {
        m_langFileName.clear();
    }
    return bRet;
}

void RichTextImpl::Clear()
{
    m_textData.clear();
    m_bTextParsed = false;
    m_spDrawRichTextCache.reset();
    m_bCachedTextRectValid = false;
    ++m_nLayoutVersion;
    //After text content changes, selected text and link hover/focus states become invalid
    ResetTextSelect();
    m_nHoveredLinkGroup = -1;
    m_nFocusedLinkGroup = -1;
    if (!m_textSlice.empty()) {
        m_textSlice.clear();
        Invalidate();
    }
}

std::string RichTextImpl::GetFontId() const
{
    return m_sFontId.c_str();
}

void RichTextImpl::SetFontId(const std::string& strFontId)
{
    if (m_sFontId != strFontId) {
        m_sFontId = strFontId;
        Redraw();
    }
}

std::string RichTextImpl::GetTextColor() const
{
    return m_sTextColor.c_str();
}

void RichTextImpl::SetTextColor(const std::string& sTextColor)
{
    if (m_sTextColor != sTextColor) {
        m_sTextColor = sTextColor;
        //Default text color only affects drawing data, not layout: no re-parse needed, just update color version and repaint
        ++m_nTextColorVersion;
        if (IsEnableRedraw()) {
            m_pOwner->Invalidate();
        }
    }
}

float RichTextImpl::GetRowSpacingMul() const
{
    return m_fRowSpacingMul;
}

void RichTextImpl::SetRowSpacingMul(float fRowSpacingMul)
{
    if (m_fRowSpacingMul != fRowSpacingMul) {
        m_fRowSpacingMul = fRowSpacingMul;
        if (m_fRowSpacingMul <= 0.01f) {
            m_fRowSpacingMul = 1.0f;
        }
        Redraw();
    }
}

float RichTextImpl::GetRowSpacingAdd() const
{
    return m_fRowSpacingAdd;
}

void RichTextImpl::SetRowSpacingAdd(float fRowSpacingAdd)
{
    if (m_fRowSpacingAdd != fRowSpacingAdd) {
        m_fRowSpacingAdd = fRowSpacingAdd;
        if (m_fRowSpacingAdd <= 0.0001f) {
            m_fRowSpacingAdd = 0.0f;
        }
        Redraw();
    }
}

bool RichTextImpl::IsWordWrap() const
{
    return m_bWordWrap;
}

void RichTextImpl::SetWordWrap(bool bWordWrap)
{
    if (m_bWordWrap != bWordWrap) {
        m_bWordWrap = bWordWrap;
        Redraw();
    }
}

void RichTextImpl::SetTextHAlignType(HorAlignType alignType)
{
    if (m_hAlignType != alignType) {
        m_hAlignType = alignType;
        Redraw();
    }
}

HorAlignType RichTextImpl::GetHAlignType() const
{
    return m_hAlignType;
}

void RichTextImpl::SetTextVAlignType(VerAlignType alignType)
{
    if (m_vAlignType != alignType) {
        m_vAlignType = alignType;
        Redraw();
    }
}

void RichTextImpl::SetTextHAlignJustify(bool bJustify)
{
    if (m_bHAlignJustify != bJustify) {
        m_bHAlignJustify = bJustify;
        //Justification affects layout properties of each text fragment and requires re-parsing
        Redraw();
    }
}

void RichTextImpl::SetLetterSpacing(float fLetterSpacing)
{
    if (fLetterSpacing < 0.0f) {
        fLetterSpacing = 0.0f;
    }
    if (m_fLetterSpacing != fLetterSpacing) {
        m_fLetterSpacing = fLetterSpacing;
        //Letter spacing affects measurement and layout
        Redraw();
    }
}

void RichTextImpl::SetTextOverflowEllipsis(bool bEllipsis)
{
    if (m_bTextOverflowEllipsis != bEllipsis) {
        m_bTextOverflowEllipsis = bEllipsis;
        //The truncation mode when exceeding the visible area changed, requiring regeneration of drawing data
        Redraw();
    }
}

VerAlignType RichTextImpl::GetVAlignType() const
{
    return m_vAlignType;
}


void RichTextImpl::AppendTextSlice(RichTextSlice&& textSlice, bool bRedraw)
{
    m_textSlice.emplace_back(std::move(textSlice));
    m_textData.clear();
    m_bTextParsed = false;
    m_spDrawRichTextCache.reset();
    m_bCachedTextRectValid = false;
    ++m_nLayoutVersion;
    ResetTextSelect();
    if (bRedraw) {
        //After appending content, re-layout and repaint are needed
        Redraw();
    }
}

void RichTextImpl::AppendTextSlice(const RichTextSlice& textSlice, bool bRedraw)
{
    m_textSlice.emplace_back(textSlice);
    m_textData.clear();
    m_bTextParsed = false;
    m_spDrawRichTextCache.reset();
    m_bCachedTextRectValid = false;
    ++m_nLayoutVersion;
    ResetTextSelect();
    if (bRedraw) {
        //After appending content, re-layout and repaint are needed
        Redraw();
    }
}

std::string RichTextImpl::ToString() const
{
    const std::string indentValue = "    ";
    const std::string lineBreak = "\r\n";
    std::string richText = "<RichText>";
    richText += lineBreak;
    for (const RichTextSlice& textSlice : m_textSlice) {
        richText += ToString(textSlice, indentValue);
    }
    richText += "</RichText>";
    return richText;
}

std::string RichTextImpl::ToString(const RichTextSlice& textSlice, const std::string& indent) const
{
    // List of supported tags (HTML-compatible tags):
    // 
    // Hyperlink:   <a href="URL">text</a>
    // Bold:        <b> </b>
    // Italic:      <i> </i>
    // Strikethrough: <s> </s>, <del> </del>, or <strike> </strike>
    // Underline:   <u> </u>
    // Set background color: <bgcolor color="#000000"> </bgcolor>
    // Set font:    <font face="SimSun" size="12" color="#000000">
    // Line break tag: <br/>
    const std::string indentValue = "    ";
    const std::string lineBreak = "\r\n";
    std::string richText;
    if (textSlice.m_nodeName.empty()) {
        if (!textSlice.m_text.empty()) {
            richText += indent;
            richText += EscapeRichTextXmlText(StringConvert::WStringToT(textSlice.m_text));
            richText += lineBreak;
        }
        //Without a node name there are no attributes or child nodes; return directly
        return richText;
    }

    //Generate the attribute list (separated by spaces; special characters in attribute values must be escaped)
    std::string attrList;    
    if (!textSlice.m_linkUrl.empty()) {
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "href=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_linkUrl.c_str());
        attrList += "\"";
    }
    if (!textSlice.m_linkTitle.empty()) {
        //Custom tooltip text for the hyperlink
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "title=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_linkTitle.c_str());
        attrList += "\"";
    }
    if (textSlice.m_nHAlign >= 0) {
        //Horizontal alignment of paragraphs/headings
        const std::string::value_type* pAlignValue = "left";
        if (textSlice.m_nHAlign == 1) {
            pAlignValue = "center";
        }
        else if (textSlice.m_nHAlign == 2) {
            pAlignValue = "right";
        }
        else if (textSlice.m_nHAlign == 3) {
            pAlignValue = "justify";
        }
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "align=\"";
        attrList += pAlignValue;
        attrList += "\"";
    }
    if (!textSlice.m_bgColor.empty()) {
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "color=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_bgColor.c_str());
        attrList += "\"";
    }
    if (!textSlice.m_textColor.empty()) {
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "color=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_textColor.c_str());
        attrList += "\"";
    }
    if (!textSlice.m_fontInfo.m_fontName.empty()) {
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "face=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_fontInfo.m_fontName.c_str());
        attrList += "\"";
    }
    if (textSlice.m_fontInfo.m_fontSize != 0) {
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "size=\"";
        attrList += StringUtil::Printf("%d", textSlice.m_fontInfo.m_fontSize);
        attrList += "\"";
    }
    if (!textSlice.m_imageSrc.empty()) {
        //Inline image: output resource path and display size
        if (!attrList.empty()) {
            attrList += " ";
        }
        attrList += "src=\"";
        attrList += EscapeRichTextXmlAttribute(textSlice.m_imageSrc.c_str());
        attrList += "\"";
        if (textSlice.m_nImageWidth > 0) {
            attrList += StringUtil::Printf(" width=\"%d\"", textSlice.m_nImageWidth);
        }
        if (textSlice.m_nImageHeight > 0) {
            attrList += StringUtil::Printf(" height=\"%d\"", textSlice.m_nImageHeight);
        }
    }

    if(!textSlice.m_children.empty()) {
        //Has child nodes: node start
        richText += indent;
        richText += "<";
        richText += textSlice.m_nodeName.c_str();
        if (!attrList.empty()) {
            richText += " ";
            richText += attrList;
        }
        richText += ">";
        richText += lineBreak;

        //Add child nodes
        for (const RichTextSlice& childSlice : textSlice.m_children) {
            richText += ToString(childSlice, indent + indentValue);
        }

        //Node end
        richText += indent;
        richText += "</";
        richText += textSlice.m_nodeName.c_str();
        richText += ">";
        richText += lineBreak;
    }
    else if (!textSlice.m_linkUrl.empty()) {
        //Hyperlink node: requires special handling
        richText += indent;
        richText += "<";
        richText += textSlice.m_nodeName.c_str();
        if (!attrList.empty()) {
            richText += " ";
            richText += attrList;
        }
        richText += ">";

        //Add the hyperlink text
        richText += EscapeRichTextXmlText(StringConvert::WStringToT(textSlice.m_text));

        //Node end
        richText += "</";
        richText += textSlice.m_nodeName.c_str();
        richText += ">";
        richText += lineBreak;
    }
    else {
        //No child nodes: emit on a single line
        richText += indent;
        richText += "<";
        richText += textSlice.m_nodeName.c_str();
        if (!attrList.empty()) {
            richText += " ";
            richText += attrList;
        }
        richText += "/>";
        richText += lineBreak;
    }
    return richText;
}

void RichTextImpl::ButtonDown(const EventArgs& msg)
{
    if (msg.IsSenderExpired()) {
        return;
    }
    bool bInvalidate = false;
    bool bOnLink = false;
    //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
    UiPoint ptMouse = msg.ptMouse;
    ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
    for (RichTextDataEx& textData : m_textData) {
        bool bMouseDown = false;
        if (!textData.m_linkUrl.empty()) {
            for (const UiRect& textRect : textData.m_textRects) {
                if (textRect.ContainsPt(ptMouse)) {
                    //On a hyperlink
                    bMouseDown = true;
                    break;
                }
            }
        }
        if (bMouseDown) {
            bOnLink = true;
        }
        if (textData.m_bMouseDown != bMouseDown) {
            textData.m_bMouseDown = bMouseDown;
            bInvalidate = true;
        }
    }

    //Left mouse button pressed on a non-link area: start selecting text
    if (!bOnLink && m_bEnableTextSelect) {
        IRender* pRender = nullptr;
        Window* pWindow = m_pOwner->GetWindow();
        if (pWindow != nullptr) {
            pRender = pWindow->GetRender();
        }
        if (UpdateTextSelectLayout(pRender)) {
            if (!m_pOwner->IsFocused()) {
                //Get keyboard focus to receive shortcuts such as Ctrl+A and Ctrl+C
                m_pOwner->SetFocus();
            }
            const size_t nPos = HitTestTextPos(ptMouse);
            if ((m_nSelectAnchor != nPos) || (m_nSelectCaret != nPos)) {
                bInvalidate = true;
            }
            m_nSelectAnchor = nPos;
            m_nSelectCaret = nPos;
            m_bSelecting = true;
        }
    }
    if (bInvalidate) {
        //Repaint only once when state changes
        Invalidate();
    }
}

void RichTextImpl::ButtonUp(const EventArgs& msg)
{
    if (msg.IsSenderExpired()) {
        return;
    }
    //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
    UiPoint ptMouse = msg.ptMouse;
    ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
    if (m_bSelecting) {
        //End text selection
        m_bSelecting = false;
        const size_t nPos = HitTestTextPos(ptMouse);
        if (nPos != m_nSelectCaret) {
            m_nSelectCaret = nPos;
            Invalidate();
        }
    }
    for (RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            continue;
        }
        for (const UiRect& textRect : textData.m_textRects) {
            if (textRect.ContainsPt(ptMouse)) {
                //On a hyperlink, and the same one as when the mouse was pressed: trigger the click event
                if (textData.m_bMouseDown) {
                    textData.m_bMouseDown = false;
                    //Record as a visited link (for the visited-state color)
                    m_visitedLinks.insert(std::string(textData.m_linkUrl.c_str()));
                    Invalidate();
                    //Use the URL in the member directly to avoid local variables invalidating pointers in callbacks
                    m_pOwner->SendEvent(kEventLinkClick, (WPARAM)textData.m_linkUrl.c_str());
                    return;
                }                
            }
        }
    }
    bool bInvalidate = false;
    for (RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            continue;
        }
        if (textData.m_bMouseDown) {
            textData.m_bMouseDown = false;
            bInvalidate = true;
        }
    }
    if (bInvalidate) {
        Invalidate();
    }
}

void RichTextImpl::MouseMove(const EventArgs& msg)
{
    bool bOnLinkUrl = false;
    bool bInvalidate = false;
    //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
    UiPoint ptMouse = msg.ptMouse;
    ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
    for (RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            if (textData.m_bMouseHover) {
                //When leaving a link, cancel the hover state
                textData.m_bMouseHover = false;
                bInvalidate = true;
            }
            continue;
        }
        bool bMouseHover = false;
        for (const UiRect& textRect : textData.m_textRects) {
            if (textRect.ContainsPt(ptMouse)) {
                //On a hyperlink
                bMouseHover = true;
                bOnLinkUrl = true;
            }
        }
        if (textData.m_bMouseHover != bMouseHover) {
            textData.m_bMouseHover = bMouseHover;
            bInvalidate = true;
        }
    }
    if (bInvalidate) {
        //Only repaint when a link's hover state changes
        Invalidate();
    }
    if (!bOnLinkUrl && m_bLinkToolTipActive) {
        //After leaving a link, clear only the ToolTip set by the link (avoid clearing the application's own ToolTip)
        m_pOwner->SetToolTipText("");
        m_bLinkToolTipActive = false;
    }
    //Update the hovered link and dispatch Hover/Leave events
    UpdateHoveredLink(HitTestLinkGroup(ptMouse));

    //Drag to select text
    if (m_bSelecting) {
        const size_t nPos = HitTestTextPos(ptMouse);
        if (nPos != m_nSelectCaret) {
            m_nSelectCaret = nPos;
            Invalidate();
        }
    }
}

void RichTextImpl::MouseHover(const EventArgs& msg)
{
    std::string toolTipText;
    //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
    UiPoint ptMouse = msg.ptMouse;
    ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
    for (const RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            continue;
        }
        for (const UiRect& textRect : textData.m_textRects) {
            if (textRect.ContainsPt(ptMouse)) {
                //Hyperlink: prefer the title attribute; when title is unset, show a tooltip only if the URL differs substantially from the display text,
                //avoiding meaningless ToolTips when the link text itself is the URL
                if (!textData.m_linkTitle.empty()) {
                    toolTipText = textData.m_linkTitle.c_str();
                }
                else if (IsRichTextLinkUrlDifferentFromText(textData.m_textView, std::string(textData.m_linkUrl.c_str()))) {
                    toolTipText = textData.m_linkUrl.c_str();
                }
            }
        }        
    }
    if (!toolTipText.empty()) {
        m_pOwner->SetToolTipText(toolTipText);
        m_bLinkToolTipActive = true;
    }
    else if (m_bLinkToolTipActive) {
        //The currently hovered link needs no tooltip (or the mouse left the link): clear the ToolTip set by the link
        m_pOwner->SetToolTipText("");
        m_bLinkToolTipActive = false;
    }
}

void RichTextImpl::MouseLeave(const EventArgs& /*msg*/)
{
    bool bInvalidate = false;
    for (RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            continue;
        }
        if (textData.m_bMouseHover) {
            textData.m_bMouseHover = false;
            bInvalidate = true;
        }
        if (textData.m_bMouseDown) {
            textData.m_bMouseDown = false;
            bInvalidate = true;
        }
    }
    if (bInvalidate) {
        Invalidate();
    }
    //Mouse leaves the control: clear the ToolTip set by the link and dispatch the link's Leave event
    if (m_bLinkToolTipActive) {
        m_pOwner->SetToolTipText("");
        m_bLinkToolTipActive = false;
    }
    UpdateHoveredLink(-1);
}

bool RichTextImpl::OnSetCursor(const EventArgs& msg)
{
    if (m_pOwner->IsEnabled() && m_pOwner->IsVisible()) {
        //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
        UiPoint ptMouse = msg.ptMouse;
        ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
        for (const RichTextDataEx& textData : m_textData) {
            if (textData.m_linkUrl.empty()) {
                continue;
            }
            for (const UiRect& textRect : textData.m_textRects) {
                if (textRect.ContainsPt(ptMouse)) {
                    //Hyperlink: change cursor to a hand
                    m_pOwner->SetCursor(CursorType::kCursorHand);
                    return true;
                }
            }
        }
    }
    return false;
}

void RichTextImpl::GetLinkGroups(std::vector<size_t>& groupStartIndexes, std::vector<std::string>& groupUrls) const
{
    groupStartIndexes.clear();
    groupUrls.clear();
    std::string lastLinkUrl;
    for (size_t nIndex = 0; nIndex < m_textData.size(); ++nIndex) {
        const RichTextDataEx& textData = m_textData[nIndex];
        if (textData.m_linkUrl.empty()) {
            lastLinkUrl.clear();
            continue;
        }
        if (textData.m_linkUrl != lastLinkUrl) {
            //Consecutive text fragments with the same URL belong to the same link
            groupStartIndexes.push_back(nIndex);
            groupUrls.push_back(textData.m_linkUrl.c_str());
            lastLinkUrl = textData.m_linkUrl.c_str();
        }
    }
}

int32_t RichTextImpl::HitTestLinkGroup(const UiPoint& ptMouse) const
{
    //Iterate text fragments directly to accumulate link group indices, avoiding building group arrays and copying URLs on every mouse move
    int32_t nGroup = -1;
    const UiString* pLastLinkUrl = nullptr;
    for (const RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            pLastLinkUrl = nullptr;
            continue;
        }
        if ((pLastLinkUrl == nullptr) || (*pLastLinkUrl != textData.m_linkUrl)) {
            //Consecutive text fragments with the same URL belong to the same link
            ++nGroup;
            pLastLinkUrl = &textData.m_linkUrl;
        }
        for (const UiRect& textRect : textData.m_textRects) {
            if (textRect.ContainsPt(ptMouse)) {
                return nGroup;
            }
        }
    }
    return -1;
}

std::string RichTextImpl::GetLinkGroupUrl(int32_t nLinkGroupIndex) const
{
    if (nLinkGroupIndex < 0) {
        return std::string();
    }
    int32_t nGroup = -1;
    const UiString* pLastLinkUrl = nullptr;
    for (const RichTextDataEx& textData : m_textData) {
        if (textData.m_linkUrl.empty()) {
            pLastLinkUrl = nullptr;
            continue;
        }
        if ((pLastLinkUrl == nullptr) || (*pLastLinkUrl != textData.m_linkUrl)) {
            ++nGroup;
            pLastLinkUrl = &textData.m_linkUrl;
            if (nGroup == nLinkGroupIndex) {
                return std::string(textData.m_linkUrl.c_str());
            }
            if (nGroup > nLinkGroupIndex) {
                break;
            }
        }
    }
    return std::string();
}

void RichTextImpl::UpdateHoveredLink(int32_t nLinkGroupIndex)
{
    if (m_nHoveredLinkGroup == nLinkGroupIndex) {
        return;
    }
    const int32_t nOldGroupIndex = m_nHoveredLinkGroup;
    //Extract the old and new link URLs before updating state, ensuring event parameters remain valid during dispatch
    std::string oldLinkUrl;
    if (nOldGroupIndex >= 0) {
        oldLinkUrl = GetLinkGroupUrl(nOldGroupIndex);
    }
    std::string newLinkUrl;
    if (nLinkGroupIndex >= 0) {
        newLinkUrl = GetLinkGroupUrl(nLinkGroupIndex);
    }
    m_nHoveredLinkGroup = nLinkGroupIndex;
    if (!oldLinkUrl.empty()) {
        //Mouse leaves link
        m_pOwner->SendEvent(kEventLinkLeave, (WPARAM)oldLinkUrl.c_str());
    }
    if (!newLinkUrl.empty()) {
        //Mouse enters link
        m_pOwner->SendEvent(kEventLinkHover, (WPARAM)newLinkUrl.c_str());
    }
}

void RichTextImpl::SetLinkColor(const std::string& normalColor, const std::string& hoveredColor,
                                const std::string& pressedColor, const std::string& visitedColor)
{
    bool bChanged = false;
    if (!normalColor.empty() && (m_linkNormalTextColor != normalColor)) {
        m_linkNormalTextColor = normalColor;
        bChanged = true;
    }
    if (!hoveredColor.empty() && (m_linkHoveredTextColor != hoveredColor)) {
        m_linkHoveredTextColor = hoveredColor;
        bChanged = true;
    }
    if (!pressedColor.empty() && (m_linkPressedTextColor != pressedColor)) {
        m_linkPressedTextColor = pressedColor;
        bChanged = true;
    }
    if (!visitedColor.empty() && (m_linkVisitedTextColor != visitedColor)) {
        m_linkVisitedTextColor = visitedColor;
        bChanged = true;
    }
    if (bChanged) {
        Redraw();
    }
}

size_t RichTextImpl::GetLinkCount() const
{
    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    return groupUrls.size();
}

std::string RichTextImpl::GetLinkUrl(size_t nLinkIndex) const
{
    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    if (nLinkIndex < groupUrls.size()) {
        return groupUrls[nLinkIndex];
    }
    return std::string();
}

bool RichTextImpl::GetLinkRect(size_t nLinkIndex, UiRect& rcLink) const
{
    rcLink.Clear();
    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    if (nLinkIndex >= groupStartIndexes.size()) {
        return false;
    }
    const std::string linkUrl = groupUrls[nLinkIndex];
    bool bFound = false;
    for (size_t nIndex = groupStartIndexes[nLinkIndex]; nIndex < m_textData.size(); ++nIndex) {
        const RichTextDataEx& textData = m_textData[nIndex];
        if (textData.m_linkUrl.empty() || (textData.m_linkUrl != linkUrl)) {
            break;
        }
        for (const UiRect& textRect : textData.m_textRects) {
            if (!bFound) {
                rcLink = textRect;
                bFound = true;
            }
            else {
                rcLink.left = std::min(rcLink.left, textRect.left);
                rcLink.top = std::min(rcLink.top, textRect.top);
                rcLink.right = std::max(rcLink.right, textRect.right);
                rcLink.bottom = std::max(rcLink.bottom, textRect.bottom);
            }
        }
    }
    return bFound;
}

std::string RichTextImpl::GetLinkTitle(size_t nLinkIndex) const
{
    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    if (nLinkIndex >= groupStartIndexes.size()) {
        return std::string();
    }
    //Get the tooltip text of the first text fragment in the link group
    const RichTextDataEx& textData = m_textData[groupStartIndexes[nLinkIndex]];
    if (!textData.m_linkTitle.empty()) {
        return textData.m_linkTitle.c_str();
    }
    return groupUrls[nLinkIndex];
}

void RichTextImpl::SetEnableTextSelect(bool bEnable)
{
    if (m_bEnableTextSelect != bEnable) {
        m_bEnableTextSelect = bEnable;
        if (!bEnable) {
            ClearSelection();
        }
    }
}

bool RichTextImpl::HasSelection() const
{
    return m_nSelectAnchor != m_nSelectCaret;
}

void RichTextImpl::GetSelectionRange(size_t& nBegin, size_t& nEnd) const
{
    if (m_nSelectAnchor <= m_nSelectCaret) {
        nBegin = m_nSelectAnchor;
        nEnd = m_nSelectCaret;
    }
    else {
        nBegin = m_nSelectCaret;
        nEnd = m_nSelectAnchor;
    }
}

std::string RichTextImpl::GetSelectedText() const
{
    size_t nBegin = 0;
    size_t nEnd = 0;
    GetSelectionRange(nBegin, nEnd);
    if (nBegin >= nEnd) {
        return std::string();
    }
    BuildSelectText();
    if (nBegin >= m_selectText.size()) {
        return std::string();
    }
    if (nEnd > m_selectText.size()) {
        nEnd = m_selectText.size();
    }
    //Remove carriage returns and convert line breaks uniformly to "\r\n" (Windows clipboard format)
    const std::wstring selectedText = NormalizeRichTextSelectedText(
        std::wstring_view(m_selectText.data() + nBegin, nEnd - nBegin));
    return StringConvert::WStringToT(selectedText);
}

bool RichTextImpl::CopySelectedText()
{
    const std::string selectedText = GetSelectedText();
    if (selectedText.empty()) {
        return false;
    }
    return Clipboard::SetClipboardText(StringConvert::TToWString(selectedText));
}

void RichTextImpl::SelectAll()
{
    if (!m_bEnableTextSelect) {
        return;
    }
    //Ensure the text is parsed before retrieving text content
    CheckParseText();
    BuildSelectText();
    if (m_selectText.empty()) {
        ClearSelection();
        return;
    }
    m_bSelecting = false;
    if ((m_nSelectAnchor == 0) && (m_nSelectCaret == m_selectText.size())) {
        return;
    }
    m_nSelectAnchor = 0;
    m_nSelectCaret = m_selectText.size();
    Invalidate();
}

void RichTextImpl::ClearSelection()
{
    m_bSelecting = false;
    if ((m_nSelectAnchor == 0) && (m_nSelectCaret == 0)) {
        return;
    }
    m_nSelectAnchor = 0;
    m_nSelectCaret = 0;
    Invalidate();
}

void RichTextImpl::BuildSelectText() const
{
    m_selectText.clear();
    for (const RichTextDataEx& textData : m_textData) {
        if (textData.m_textView.empty()) {
            continue;
        }
        m_selectText.append(textData.m_textView.data(), textData.m_textView.size());
    }
}

void RichTextImpl::ResetTextSelect()
{
    m_nSelectAnchor = 0;
    m_nSelectCaret = 0;
    m_bSelecting = false;
    InvalidateSelectLayout();
}

void RichTextImpl::InvalidateSelectLayout()
{
    m_selectRows.clear();
    m_selectText.clear();
    m_bSelectLayoutValid = false;
    m_selectLayoutRect.Clear();
}

UiRect RichTextImpl::GetTextDrawRect(IRender* pRender)
{
    UiRect rc = m_pOwner->GetRect();
    rc.Deflate(m_pOwner->GetControlPadding());
    rc.Deflate(GetTextPadding());
    if (rc.IsEmpty() || (pRender == nullptr)) {
        return rc;
    }

    //If alignment is set, evaluate the drawing position
    const uint32_t uTextStyle = GetTextStyle();
    if ((uTextStyle & (TEXT_VCENTER | TEXT_BOTTOM))) {
        //Calculate the size of the area occupied by drawing
        UiRect rect;
        CalcDestRect(pRender, rc, rect);
        if (rect.Height() < rc.Height()) {
            //Vertical direction
            const int32_t diff = rc.Height() - rect.Height();
            if (uTextStyle & TEXT_VCENTER) {
                rc.Offset(0, diff / 2);
            }
            else if (uTextStyle & TEXT_BOTTOM) {
                rc.Offset(0, diff);
            }
        }
    }
    return rc;
}

bool RichTextImpl::UpdateTextSelectLayout(IRender* pRender)
{
    if (pRender == nullptr) {
        return false;
    }
    //Ensure the text is parsed
    CheckParseText();
    const UiRect rcText = GetTextDrawRect(pRender);
    if (rcText.IsEmpty()) {
        InvalidateSelectLayout();
        return false;
    }
    if (m_bSelectLayoutValid &&
        (m_selectLayoutRect.Width() == rcText.Width()) &&
        (m_selectLayoutRect.Height() == rcText.Height())) {
        //Text area size unchanged; only update position (the coordinate origin changes when the control moves)
        m_selectLayoutRect = rcText;
        return !m_selectRows.empty();
    }
    InvalidateSelectLayout();
    BuildSelectText();
    m_bSelectLayoutValid = true;
    m_selectLayoutRect = rcText;
    if (m_selectText.empty() || m_textData.empty()) {
        return false;
    }

    //Pre-allocate data structures for each physical line (newlines in text and <hr> each create a new physical line)
    uint32_t nLineCount = 1;
    for (const wchar_t ch : m_selectText) {
        if (ch == L'\n') {
            ++nLineCount;
        }
    }
    for (const RichTextDataEx& textData : m_textData) {
        if (textData.m_bHorizontalRule) {
            nLineCount += 2;
        }
    }
    nLineCount += 2; //Reserve margin to avoid underestimating line count
    RichTextLineInfoList lineInfoList;
    lineInfoList.reserve(nLineCount);
    for (uint32_t nLine = 0; nLine < nLineCount; ++nLine) {
        lineInfoList.emplace_back(make_share_ptr<RichTextLineInfo>());
    }
    RichTextLineInfoParam lineInfoParam;
    lineInfoParam.m_pLineInfoList = &lineInfoList;

    //Data used for measurement (consistent with drawing; color does not affect layout results)
    RichTextDataList measureTextData;
    measureTextData.m_attrs = m_textDataAttrs;
    measureTextData.Reserve(m_textData.size());
    for (const RichTextDataEx& textData : m_textData) {
        measureTextData.PushBack(textData);
    }
    pRender->MeasureRichText(rcText, UiSize(), measureTextData, &lineInfoParam, nullptr, nullptr);

    //Build character geometry line by line (line coordinates are relative to the top-left of the text area)
    const int32_t nAvailableWidth = rcText.Width();
    const uint32_t uTextStyle = GetTextStyle();
    size_t nCharOffset = 0;
    m_selectRows.reserve(lineInfoList.size() * 2);
    for (const RichTextLineInfoPtr& lineInfoPtr : lineInfoList) {
        if (lineInfoPtr == nullptr) {
            continue;
        }
        for (const RichTextRowInfo& rowInfo : lineInfoPtr->m_rowInfo) {
            if (rowInfo.m_charInfo.Empty()) {
                continue;
            }
            TextSelectRow selectRow;
            selectRow.m_fLeft = rowInfo.m_rowRect.left;
            selectRow.m_fRight = rowInfo.m_rowRect.right;
            selectRow.m_nTop = (int32_t)rowInfo.m_rowRect.top;
            selectRow.m_nBottom = (int32_t)rowInfo.m_rowRect.bottom;
            selectRow.m_nFirstChar = nCharOffset;

            //Per-line horizontal alignment: measurement coordinates do not include alignment offsets
            const int32_t nRowWidth = (int32_t)rowInfo.m_rowRect.Width();
            int32_t nXOffset = 0;
            if ((nRowWidth > 0) && (nRowWidth < nAvailableWidth)) {
                if (uTextStyle & DrawStringFormat::TEXT_HCENTER) {
                    nXOffset = (nAvailableWidth - nRowWidth) / 2;
                }
                else if (uTextStyle & DrawStringFormat::TEXT_RIGHT) {
                    nXOffset = nAvailableWidth - nRowWidth;
                }
            }
            selectRow.m_fLeft += (float)nXOffset;
            selectRow.m_fRight += (float)nXOffset;

            const size_t nCharCount = rowInfo.m_charInfo.CharCount();
            selectRow.m_charWidths.reserve(nCharCount);
            for (size_t nCharIndex = 0; nCharIndex < nCharCount; ++nCharIndex) {
                selectRow.m_charWidths.push_back(rowInfo.m_charInfo.CharWidth(nCharIndex));
            }
            nCharOffset += nCharCount;
            m_selectRows.push_back(std::move(selectRow));
        }
    }
    return !m_selectRows.empty();
}

size_t RichTextImpl::HitTestTextPos(const UiPoint& ptMouse) const
{
    if (m_selectRows.empty()) {
        return 0;
    }
    //Convert to coordinates relative to the text area
    const int32_t nX = ptMouse.x - m_selectLayoutRect.left;
    const int32_t nY = ptMouse.y - m_selectLayoutRect.top;

    for (const TextSelectRow& selectRow : m_selectRows) {
        if (nY < selectRow.m_nTop) {
            //Above the text in the first line
            return selectRow.m_nFirstChar;
        }
        if ((nY >= selectRow.m_nTop) && (nY < selectRow.m_nBottom)) {
            //Within this line: find the insertion position by character width
            float fX = selectRow.m_fLeft;
            const size_t nCharCount = selectRow.m_charWidths.size();
            for (size_t nIndex = 0; nIndex < nCharCount; ++nIndex) {
                const float fCharWidth = selectRow.m_charWidths[nIndex];
                if (nX < (fX + fCharWidth * 0.5f)) {
                    return selectRow.m_nFirstChar + nIndex;
                }
                fX += fCharWidth;
            }
            return selectRow.m_nFirstChar + nCharCount;
        }
    }
    //Below the text in the last line
    const TextSelectRow& lastRow = m_selectRows.back();
    return lastRow.m_nFirstChar + lastRow.m_charWidths.size();
}

void RichTextImpl::GetSelectionRects(std::vector<UiRect>& selectionRects) const
{
    selectionRects.clear();
    size_t nBegin = 0;
    size_t nEnd = 0;
    GetSelectionRange(nBegin, nEnd);
    if ((nBegin >= nEnd) || m_selectRows.empty()) {
        return;
    }
    for (const TextSelectRow& selectRow : m_selectRows) {
        const size_t nRowCharCount = selectRow.m_charWidths.size();
        if (nRowCharCount == 0) {
            continue;
        }
        const size_t nRowBegin = selectRow.m_nFirstChar;
        const size_t nRowEnd = nRowBegin + nRowCharCount;
        if ((nEnd <= nRowBegin) || (nBegin >= nRowEnd)) {
            continue;
        }
        const size_t nStart = (nBegin > nRowBegin) ? (nBegin - nRowBegin) : 0;
        const size_t nStop = (nEnd < nRowEnd) ? (nEnd - nRowBegin) : nRowCharCount;
        float fLeft = selectRow.m_fLeft;
        for (size_t nIndex = 0; nIndex < nStart; ++nIndex) {
            fLeft += selectRow.m_charWidths[nIndex];
        }
        float fRight = fLeft;
        for (size_t nIndex = nStart; nIndex < nStop; ++nIndex) {
            fRight += selectRow.m_charWidths[nIndex];
        }
        if (fRight <= fLeft) {
            //Only zero-width characters such as line breaks are selected
            continue;
        }
        UiRect rcSelect;
        rcSelect.left = (int32_t)fLeft;
        rcSelect.top = selectRow.m_nTop;
        rcSelect.right = (int32_t)CEILF(fRight);
        rcSelect.bottom = selectRow.m_nBottom;
        selectionRects.push_back(rcSelect);
    }
}

bool RichTextImpl::AppendText(const std::string& richText, bool bRedraw)
{
    bool bResult = true;
    if (!richText.empty()) {
        std::string trimmedText = richText;
        StringUtil::Trim(trimmedText);
        if (HasRichTextRootTag(trimmedText)) {
            bResult = WindowBuilder::ParseRichTextXmlText(trimmedText, m_pOwner);
        }
        else {
            bResult = WindowBuilder::ParseRichTextXmlText("<RichText>" + richText + "</RichText>", m_pOwner);
        }
        if (!bResult) {
            //If appended content fails to parse, append as plain text
            bResult = WindowBuilder::ParseRichTextXmlText("<RichText>" + EscapeRichTextXmlText(richText) + "</RichText>", m_pOwner);
        }
    }
    //Text data needs re-parsing
    m_textData.clear();
    m_bTextParsed = false;
    m_spDrawRichTextCache.reset();
    m_bCachedTextRectValid = false;
    ++m_nLayoutVersion;
    m_nHoveredLinkGroup = -1;
    m_nFocusedLinkGroup = -1;
    ResetTextSelect();
    if (bRedraw) {
        Redraw();
    }
    return bResult;
}

bool RichTextImpl::OnKeyDown(const EventArgs& msg)
{
    if (!m_pOwner->IsFocused()) {
        return false;
    }
    //Text selection shortcuts: Ctrl+A (select all), Ctrl+C (copy)
    if (m_bEnableTextSelect && ((msg.modifierKey & kControl) != 0)) {
        if (msg.vkCode == kVK_A) {
            SelectAll();
            return true;
        }
        if (msg.vkCode == kVK_C) {
            return CopySelectedText();
        }
    }

    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    if (groupUrls.empty()) {
        return false;
    }
    const int32_t nGroupCount = (int32_t)groupUrls.size();
    if (msg.vkCode == kVK_TAB) {
        //Tab/Shift+Tab: move keyboard focus between links
        const bool bShiftKey = ((msg.modifierKey & kShift) != 0);
        int32_t nGroupIndex = m_nFocusedLinkGroup;
        if (bShiftKey) {
            nGroupIndex = (nGroupIndex <= 0) ? (nGroupCount - 1) : (nGroupIndex - 1);
        }
        else {
            nGroupIndex = ((nGroupIndex < 0) || (nGroupIndex >= (nGroupCount - 1))) ? 0 : (nGroupIndex + 1);
        }
        if (nGroupIndex != m_nFocusedLinkGroup) {
            m_nFocusedLinkGroup = nGroupIndex;
            Invalidate();
        }
        return true;
    }
    if ((msg.vkCode == kVK_RETURN) && (m_nFocusedLinkGroup >= 0) && (m_nFocusedLinkGroup < nGroupCount)) {
        //Enter: activate the currently focused link
        std::string linkUrl = groupUrls[(size_t)m_nFocusedLinkGroup];
        m_visitedLinks.insert(linkUrl);
        Invalidate();
        m_pOwner->SendEvent(kEventLinkClick, (WPARAM)linkUrl.c_str());
        return true;
    }
    return false;
}

void RichTextImpl::RButtonUp(const EventArgs& msg)
{
    //Right mouse button: copy link URL to clipboard
    //GetRect() returns layout coordinates (excluding scroll offsets of ancestor scroll containers); convert mouse coordinates to layout coordinates
    UiPoint ptMouse = msg.ptMouse;
    ptMouse.Offset(m_pOwner->GetScrollOffsetInScrollBox());
    const int32_t nGroupIndex = HitTestLinkGroup(ptMouse);
    if (nGroupIndex < 0) {
        return;
    }
    std::vector<size_t> groupStartIndexes;
    std::vector<std::string> groupUrls;
    GetLinkGroups(groupStartIndexes, groupUrls);
    if ((size_t)nGroupIndex < groupUrls.size()) {
        Clipboard::SetClipboardText(StringConvert::TToWString(groupUrls[(size_t)nGroupIndex]));
    }
}

} // namespace ui

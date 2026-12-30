#include "dui/Control/TextDrawer.h"

namespace ui
{

namespace
{
/** Removes rich text tags and returns plain text
*   Only skips tags in the form "<...>", keeping all other characters as-is;
*   if there is no matching ">" after "<", it is treated as a normal character.
*/
std::string RemoveRichTextTags(const std::string& strText)
{
    std::string strPlainText;
    strPlainText.reserve(strText.size());
    const size_t nTextCount = strText.size();
    bool bInTag = false;
    for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex) {
        const std::string::value_type ch = strText[nIndex];
        if (bInTag) {
            if (ch == '>') {
                bInTag = false;
            }
        }
        else if ((ch == '<') && (strText.find('>', nIndex + 1) != std::string::npos)) {
            bInTag = true;
        }
        else {
            strPlainText.push_back(ch);
        }
    }
    return strPlainText;
}
}//namespace

/** Implementation and cache used in RichText mode: created only in RichText mode, so normal text mode does not consume this memory
*/
struct TextDrawer::RichTextState
{
    /** RichText implementation interface
    */
    std::unique_ptr<RichText> m_pRichText;

    /** The text content currently parsed by RichText (used as the parse cache key: no re-parse is needed when the text content is unchanged)
    */
    std::string m_sRichTextText;

    /** Source text for the plain-text cache when vertical text falls back to plain display
    */
    std::string m_sPlainTextSource;

    /** Plain text with tags removed when vertical text falls back to plain display
    */
    std::string m_sPlainText;
};

TextDrawer::TextDrawer()
{
}

TextDrawer::~TextDrawer()
{
}

TextDrawer::RichTextState& TextDrawer::EnsureRichTextState()
{
    if (m_pRichTextState == nullptr) {
        m_pRichTextState = std::make_unique<RichTextState>();
    }
    return *m_pRichTextState;
}

void TextDrawer::SetTextChanged()
{
    // Clear the cache key so the text is re-parsed on the next measure/paint
    if (m_pRichTextState != nullptr) {
        m_pRichTextState->m_sRichTextText.clear();
    }
}

void TextDrawer::OnWindowChanged(Control* pOwner)
{
    SetTextChanged();
    if ((m_pRichTextState != nullptr) && (m_pRichTextState->m_pRichText != nullptr) && (pOwner != nullptr)) {
        Window* pWindow = pOwner->GetWindow();
        if (m_pRichTextState->m_pRichText->GetWindow() != pWindow) {
            // RichText re-parses when switching windows; suppress Invalidate calls here
            m_pRichTextState->m_pRichText->SetEnableRedraw(false);
            m_pRichTextState->m_pRichText->SetWindow(pWindow);
            m_pRichTextState->m_pRichText->SetEnableRedraw(true);
        }
    }
}

void TextDrawer::SyncWindow(Control* pOwner)
{
    if ((m_pRichTextState == nullptr) || (m_pRichTextState->m_pRichText == nullptr)) {
        return;
    }
    Window* pWindow = pOwner->GetWindow();
    if (m_pRichTextState->m_pRichText->GetWindow() != pWindow) {
        // Only switch the window when it actually changes, avoiding clearing RichText's parse cache on every measure/paint
        m_pRichTextState->m_pRichText->SetWindow(pWindow);
    }
}

std::string TextDrawer::ToPlainText(const std::string& strRichText)
{
    return RemoveRichTextTags(strRichText);
}

const std::string& TextDrawer::GetPlainText(const std::string& strText)
{
    RichTextState& richTextState = EnsureRichTextState();
    if (richTextState.m_sPlainTextSource != strText) {
        richTextState.m_sPlainTextSource = strText;
        richTextState.m_sPlainText = RemoveRichTextTags(strText);
    }
    return richTextState.m_sPlainText;
}

void TextDrawer::UpdateTextDrawProps(uint32_t uFormat, float fSpacingMul, float fSpacingAdd, float fLetterSpacing, const std::string& fontId)
{
    if ((m_pRichTextState == nullptr) || (m_pRichTextState->m_pRichText == nullptr)) {
        return;
    }
    RichText& richText = *(m_pRichTextState->m_pRichText);
    richText.SetRowSpacingMul(fSpacingMul);
    richText.SetRowSpacingAdd(fSpacingAdd);
    // Justify: supported by RichText itself and mapped to stay consistent with other controls
    // (when hjustify is present, LabelImpl guarantees left/hcenter/right are not also set, so it is treated as left-aligned here)
    richText.SetTextHAlignJustify((uFormat & TEXT_HJUSTIFY) != 0);
    if (uFormat & TEXT_HCENTER) {
        richText.SetTextHAlignType(HorAlignType::kAlignCenter);
    }
    else if (uFormat & TEXT_RIGHT) {
        richText.SetTextHAlignType(HorAlignType::kAlignRight);
    }
    else {
        richText.SetTextHAlignType(HorAlignType::kAlignLeft);
    }

    if (uFormat & TEXT_VCENTER) {
        richText.SetTextVAlignType(VerAlignType::kAlignCenter);
    }
    else if (uFormat & TEXT_BOTTOM) {
        richText.SetTextVAlignType(VerAlignType::kAlignBottom);
    }
    else {
        richText.SetTextVAlignType(VerAlignType::kAlignTop);
    }
    richText.SetWordWrap(uFormat & TEXT_SINGLELINE ? false : true);
    // Letter spacing and end ellipsis: stay consistent with other controls
    richText.SetLetterSpacing(fLetterSpacing);
    richText.SetTextOverflowEllipsis((uFormat & TEXT_END_ELLIPSIS) != 0);
    richText.SetFontId(fontId);
}

UiRect TextDrawer::MeasureString(IRender* pRender,
                                 const std::string& strText,
                                 const MeasureStringParam& measureParam,
                                 const std::string& fontId,
                                 bool bRichText,
                                 Control* pOwner)
{
    ASSERT(pRender != nullptr);
    if ((pRender == nullptr) || strText.empty()) {
        return UiRect();
    }
    const std::string* pText = &strText;
    if (measureParam.uFormat & TEXT_VERTICAL) {
        // Vertical text does not support RichText: fall back to plain text with tags removed so tags are not displayed as text
        if (bRichText) {
            pText = &GetPlainText(strText);
        }
        bRichText = false;
    }
    UiRect rcMessure;
    if (bRichText && (pOwner != nullptr)) {
        // RichText text
        RichTextState& richTextState = EnsureRichTextState();
        if (richTextState.m_pRichText == nullptr) {
            richTextState.m_pRichText = std::make_unique<RichText>(pOwner->GetWindow());
            richTextState.m_pRichText->SetAttribute("trim_policy", "none"); // Do not trim whitespace
        }
        richTextState.m_pRichText->SetEnableRedraw(false);
        SyncWindow(pOwner); // Only switch when the window changes, avoiding triggering a RichText re-parse on every measure
        UpdateTextDrawProps(measureParam.uFormat, measureParam.fSpacingMul, measureParam.fSpacingAdd, measureParam.fLetterSpacing, fontId);

        // Use the actual text content as the cache key so it re-parses correctly even when the measured text differs from the painted text
        if (richTextState.m_sRichTextText != strText) {
            richTextState.m_pRichText->SetText(strText, false);
            richTextState.m_sRichTextText = strText;
        }
        richTextState.m_pRichText->SetEnableRedraw(true);

        UiSize szAvailable;
        szAvailable.cx = (measureParam.limitWidth >= 0) ? measureParam.limitWidth : INT32_MAX;
        szAvailable.cy = 0;
        UiSize szEstimateSize = richTextState.m_pRichText->EstimateText(szAvailable);
        rcMessure.right = rcMessure.left + szEstimateSize.cx;
        rcMessure.bottom = rcMessure.top + szEstimateSize.cy;
    }
    else {
        // Plain text
        rcMessure = pRender->MeasureString(*pText, measureParam);
    }
    return rcMessure;
}

void TextDrawer::DrawString(IRender* pRender,
                            const std::string& strText,
                            const DrawStringParam& drawParam,
                            const std::string& fontId,
                            bool bRichText,
                            Control* pOwner)
{
    ASSERT(pRender != nullptr);
    if ((pRender == nullptr) || strText.empty()) {
        return;
    }
    const std::string* pText = &strText;
    if (drawParam.uFormat & TEXT_VERTICAL) {
        // Vertical text does not support RichText: fall back to plain text with tags removed so tags are not displayed as text
        if (bRichText) {
            pText = &GetPlainText(strText);
        }
        bRichText = false;
    }
    if (bRichText && (pOwner != nullptr)) {
        // RichText text
        RichTextState& richTextState = EnsureRichTextState();
        if (richTextState.m_pRichText == nullptr) {
            richTextState.m_pRichText = std::make_unique<RichText>(pOwner->GetWindow());
            richTextState.m_pRichText->SetAttribute("trim_policy", "none"); // Do not trim whitespace
        }
        richTextState.m_pRichText->SetEnableRedraw(false);
        SyncWindow(pOwner); // Only switch when the window changes, avoiding triggering a RichText re-parse on every paint
        richTextState.m_pRichText->SetRect(drawParam.textRect);// Do not call SetPos to avoid generating callbacks and similar events
        richTextState.m_pRichText->SetPaintAlpha(drawParam.uFade);// Only set the paint alpha to avoid triggering a window repaint during painting
        richTextState.m_pRichText->SetTextColor(pOwner->GetColorString(drawParam.dwTextColor));
        UpdateTextDrawProps(drawParam.uFormat, drawParam.fSpacingMul, drawParam.fSpacingAdd, drawParam.fLetterSpacing, fontId);

        // Use the actual text content as the cache key so it re-parses correctly even when the measured text differs from the painted text
        if (richTextState.m_sRichTextText != strText) {
            richTextState.m_pRichText->SetText(strText, false);
            richTextState.m_sRichTextText = strText;
        }
        richTextState.m_pRichText->SetEnableRedraw(true);
        richTextState.m_pRichText->PaintText(pRender);
    }
    else {
        // Plain text
        pRender->DrawString(*pText, drawParam);
    }
}

}//namespace ui


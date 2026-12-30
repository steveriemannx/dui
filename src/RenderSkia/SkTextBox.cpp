/*
 * Copyright 2006 The Android Open Source Project
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include "dui/RenderSkia/SkTextBox.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"
#include "include/core/SkTextBlob.h"
#include "include/core/SkSpan.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include "dui/RenderSkia/DrawSkiaText.h"

// Original source of this file: skia/chrome_67/src/utils/SkTextBox.cpp
// Modified from the original file for compatibility with the latest Skia code (2023-06-25)
// The original file was removed after Chrome 68.

namespace ui
{

SkTextBox::SkTextBox()
{
    m_clipBox = true;
    m_box.setEmpty();
    m_spacingMul = SK_Scalar1;
    m_spacingAdd = 0;
    m_lineMode = kWordBreak_Mode;
    m_spacingAlign = kStart_SpacingAlign;
    m_textAlign = kLeft_Align;

    m_endEllipsis = false;
    m_pathEllipsis = false;
    m_underline = false;
    m_strikeOut = false;

    m_pPaint = nullptr;
    m_pFont = nullptr;
    m_fallbackFontCreator = nullptr;
}

void SkTextBox::SetLineMode(TextBoxLineMode lineMode)
{
    ASSERT((unsigned)lineMode < kModeCount);
    m_lineMode = lineMode;
}

void SkTextBox::SetSpacingAlign(SpacingAlign align)
{
    ASSERT((unsigned)align < kSpacingAlignCount);
    m_spacingAlign = SkToU8(align);
}

void SkTextBox::SetTextAlign(TextAlign align)
{
    ASSERT((unsigned)align < kAlignCount);
    m_textAlign = SkToU8(align);
}

void SkTextBox::SetEndEllipsis(bool bEndEllipsis)
{
    m_endEllipsis = bEndEllipsis;
}

void SkTextBox::SetPathEllipsis(bool bPathEllipsis)
{
    m_pathEllipsis = bPathEllipsis;
}

void SkTextBox::SetUnderline(bool bUnderline)
{
    m_underline = bUnderline;
}

void SkTextBox::SetStrikeOut(bool bStrikeOut)
{
    m_strikeOut = bStrikeOut;
}

void SkTextBox::GetBox(SkRect* pBox) const
{
    if (pBox) {
        *pBox = m_box;
    }
}

void SkTextBox::SetBox(const SkRect& box)
{
    m_box = box;
}

void SkTextBox::SetBox(SkScalar left, SkScalar top, SkScalar right, SkScalar bottom)
{
    m_box.setLTRB(left, top, right, bottom);
}

void SkTextBox::SetClipBox(bool bClipBox)
{
    m_clipBox = bClipBox;
}

void SkTextBox::GetSpacing(SkScalar* pMul, SkScalar* pAdd) const
{
    if (pMul) {
        *pMul = m_spacingMul;
    }
    if (pAdd) {
        *pAdd = m_spacingAdd;
    }
}

void SkTextBox::SetSpacing(SkScalar mul, SkScalar add)
{
    m_spacingMul = mul;
    m_spacingAdd = add;
}

SkScalar SkTextBox::Visit(Visitor& visitor) const
{
    if (m_textData.IsEmpty() || m_pFont == nullptr || m_pPaint == nullptr) {
        ASSERT(!m_textData.IsEmpty());
        ASSERT(m_pFont != nullptr);
        ASSERT(m_pPaint != nullptr);
        return 0;
    }
    // Not strictly checked; nullptr is allowed
    //if (m_fallbackFontCreator == nullptr) {
    //    ASSERT(m_fallbackFontCreator != nullptr);
    //    return 0;
    //}

    MeasureTextTempData measureTempData;  // Internal temporary variable; declared externally to improve execution speed

    const char* pText = static_cast<const char*>(m_textData.GetText());
    const size_t nByteLen = m_textData.GetByteLength();
    SkTextEncoding textEncoding = m_textData.GetTextEncoding();
    const SkFont& font = *m_pFont;
    const SkPaint& paint = *m_pPaint;
    TextBoxLineMode lineMode = m_lineMode;
    SkRect boxRect = m_box;
    SkScalar spacingMul = m_spacingMul;
    SkScalar spacingAdd = m_spacingAdd;
    uint8_t spacingAlign = m_spacingAlign;
    uint8_t textAlign = m_textAlign;
    FallbackFontCreator fallbackFontCreator = m_fallbackFontCreator;

    SkScalar marginWidth = boxRect.width();
    if (marginWidth <= 0 || nByteLen == 0) {
        return boxRect.fTop;
    }

    SkScalar fontHeight = 0;
    SkFontMetrics metrics;
    fontHeight = font.getMetrics(&metrics);
    SkScalar scaledSpacing = fontHeight * spacingMul + spacingAdd;
    SkScalar height = boxRect.height();

    SkScalar x = boxRect.fLeft;
    SkScalar y = boxRect.fTop;

    // With top-left alignment, the drawable line count is fixed, so layout can stop early to avoid processing large amounts of invisible text
    int32_t nMaxLines = 0;
    if ((spacingAlign == kStart_SpacingAlign) && (scaledSpacing > 0)) {
        const SkScalar fBottomLimit = boxRect.fBottom - metrics.fAscent / 2;
        nMaxLines = 1;
        SkScalar fLineY = boxRect.fTop - metrics.fAscent + scaledSpacing;
        while (fLineY < fBottomLimit) {
            ++nMaxLines;
            fLineY += scaledSpacing;
        }
    }

    // A single line-break pass also produces each line's glyph run results:
    // The line count needed for vertical alignment and line widths needed for horizontal alignment reuse these results, avoiding repeated line breaking/measurement.
    // When ellipsis is enabled, drawn content is truncated (requiring re-parsing); in that case layout only computes line widths and does not build runs
    const bool bBuildRuns = !(m_endEllipsis || m_pathEllipsis);
    TextGlyphRunList glyphRuns;
    std::vector<TextLineLayout> lineLayouts;
    const int32_t nLineCount = DrawSkiaText::LayoutText(pText, nByteLen, textEncoding,
                                                        font, fallbackFontCreator, paint,
                                                        marginWidth, lineMode,
                                                        glyphRuns, lineLayouts, nMaxLines, bBuildRuns);
    if (nLineCount <= 0) {
        return boxRect.fTop;
    }

    // Whether layout stopped early due to the line limit (more unlaid-out text remains)
    bool bHasMoreLines = false;
    {
        size_t nLayoutBytes = 0;
        for (const TextLineLayout& lineLayout : lineLayouts) {
            nLayoutBytes += lineLayout.m_nByteLength;
        }
        bHasMoreLines = nLayoutBytes < nByteLen;
    }

    // Calculate the Y position of the first line of text (handles vertical alignment)
    {
        SkScalar textHeight = fontHeight;

        if (spacingAlign != kStart_SpacingAlign) {
            textHeight += scaledSpacing * (nLineCount - 1);
        }

        switch (spacingAlign) {
        case kStart_SpacingAlign:
            y = 0;
            break;
        case kCenter_SpacingAlign:
            y = (height - textHeight) * 0.5f;
            if (y < 0) {
                // If the drawing area is too small for center alignment, center the visible text instead
                y = (height - fontHeight) * 0.5f;
            }
            break;
        case kEnd_SpacingAlign:
            y = height - textHeight;
            break;
        default:
            ASSERT(false);
            y = 0;
            break;
        }
        y += boxRect.fTop - metrics.fAscent;
    }

    // Iterate over each line of text and invoke the visitor callback
    for (int32_t nLineIndex = 0; nLineIndex < nLineCount; ++nLineIndex) {
        const TextLineLayout& lineLayout = lineLayouts[nLineIndex];
        // Whether more text remains to be drawn
        const bool bHasMoreText = ((nLineIndex + 1) < nLineCount) || bHasMoreLines;
        if (y + metrics.fDescent + metrics.fLeading > 0) {
            // Calculate the horizontal alignment position of the current line
            if (textAlign == kLeft_Align) {
                // Horizontal: left alignment
                x = boxRect.fLeft;
            }
            else {
                // Right or center alignment (line width reuses layout results to avoid repeated measurement)
                const SkScalar textWidth = lineLayout.m_fWidth;
                if (textAlign == kCenter_Align) {
                    // Horizontal: center alignment
                    x = boxRect.fLeft + (marginWidth - textWidth) * 0.5f;
                    if (x < boxRect.fLeft) {
                        x = boxRect.fLeft;
                    }
                }
                else {
                    // Horizontal: right alignment
                    x = boxRect.fRight - textWidth;
                    if (x < boxRect.fLeft) {
                        x = boxRect.fLeft;
                    }
                }
            }
            // Whether this is the last line
            bool bIsLastLine = (y + scaledSpacing + metrics.fAscent / 2) >= boxRect.fBottom;

            SkiaTextData lineTextData(pText, lineLayout.m_nByteLength - lineLayout.m_nTrailing, textEncoding);
            visitor(lineTextData, x, y, font, paint, bHasMoreText, bIsLastLine, fallbackFontCreator,
                    measureTempData, glyphRuns, lineLayout);
        }
        pText += lineLayout.m_nByteLength;
        if (!bHasMoreText) {
            break;
        }
        y += scaledSpacing;
        if ((y + metrics.fAscent / 2) >= boxRect.fBottom) {
            break;
        }
        if ((nLineIndex + 1) >= nLineCount) {
            // Layout is limited by the line cap; remaining lines are invisible, so stop drawing
            break;
        }
    }
    return y + metrics.fDescent + metrics.fLeading;
}

/** Calculate the number of bytes for one character in the given encoding
 * @param [in] textEncoding Text encoding format
 * @return Bytes per character (UTF8:1, UTF16:2, UTF32:4)
 */
static inline size_t GetCharBytes(SkTextEncoding textEncoding)
{
    switch (textEncoding) {
    case SkTextEncoding::kUTF8:
        return 1;
    case SkTextEncoding::kUTF16:
        return 2;
    case SkTextEncoding::kUTF32:
        return 4;
    default:
        ASSERT(false);
        return 1;
    }
}

template<typename T>
static bool EllipsisTextUTF(const char pText[], size_t nByteLen, SkTextEncoding textEncoding,
                            bool bEndEllipsis, bool bPathEllipsis,
                            const SkFont& font, FallbackFontCreator fallbackFontCreator,
                            const SkPaint& paint,
                            SkScalar destWidth,
                            const char** pTextOut,
                            size_t& nByteLenOut,
                            T& stringUtf,
                            const T& ellipsisStr,
                            const T& pathSep,
                            MeasureTextTempData& measureTempData)
{
    if ((pText == nullptr) || (nByteLen == 0)) {
        return false;
    }
    if (destWidth <= 0) {
        return false;
    }

    size_t charBytes = GetCharBytes(textEncoding);
    SkScalar ellipsisWidth = DrawSkiaText::MeasureText(font, ellipsisStr.c_str(), ellipsisStr.size() * charBytes, textEncoding, nullptr, &paint, fallbackFontCreator, measureTempData);
    if (ellipsisWidth >= destWidth) {
        return false;
    }

    T pathEnd;
    T string;
    string.assign((const typename T::value_type*)pText, nByteLen / charBytes);

    SkScalar pathEndWidth = 0;
    if (bPathEllipsis) {
        // Find the path separator (supports both backslashes and forward slashes)
        size_t pos = string.find_last_of(pathSep);
        if (pos != T::npos && pos > 0) {
            pathEnd = string.substr(pos);
            pathEndWidth = DrawSkiaText::MeasureText(font, pathEnd.c_str(), pathEnd.size() * charBytes, textEncoding, nullptr, &paint, fallbackFontCreator, measureTempData);
            if ((pathEndWidth + ellipsisWidth) > destWidth) {
                // Width is insufficient to show the last path segment
                pathEnd.clear();
                pathEndWidth = 0;
            }
            else {
                string = string.substr(0, pos);
            }
        }
    }

    if (!bEndEllipsis && pathEnd.empty()) {
        return false;
    }

    SkScalar leftWidth = destWidth - ellipsisWidth - pathEndWidth;
    if (leftWidth <= 1) {
        return false;
    }

    size_t textByteLen = DrawSkiaText::BreakText(string.c_str(), string.size() * charBytes, textEncoding,
                                                 font, fallbackFontCreator, paint, leftWidth, nullptr, measureTempData);
    textByteLen /= charBytes;
    if ((textByteLen > 0) && (textByteLen <= string.size())) {
        string.erase(textByteLen);
        string += ellipsisStr;
        string += pathEnd;
        stringUtf = string;
        if (pTextOut) {
            *pTextOut = reinterpret_cast<const char*>(stringUtf.c_str());
        }
        nByteLenOut = stringUtf.size() * charBytes;
        return true;
    }
    return false;
}

static bool EllipsisText(const char pText[], size_t nByteLen, SkTextEncoding textEncoding,
                         std::string& stringUtf8,
                         std::u16string& stringUtf16,
                         std::u32string& stringUtf32,
                         bool bEndEllipsis, bool bPathEllipsis,
                         const SkFont& font, FallbackFontCreator fallbackFontCreator, const SkPaint& paint,
                         SkScalar destWidth,
                         const char** pTextOut, size_t& nByteLenOut, MeasureTextTempData& measureTempData)
{
    // Path separators support both backslashes and forward slashes to accommodate different OS path formats
    switch (textEncoding) {
    case SkTextEncoding::kUTF8:
        return EllipsisTextUTF<std::string>(pText, nByteLen, SkTextEncoding::kUTF8,
                                            bEndEllipsis, bPathEllipsis,
                                            font, fallbackFontCreator, paint,
                                            destWidth,
                                            pTextOut, nByteLenOut,
                                            stringUtf8,
                                            "...",
                                            "\\/",
                                            measureTempData);
    case SkTextEncoding::kUTF16:
        return EllipsisTextUTF<std::u16string>(pText, nByteLen, SkTextEncoding::kUTF16,
                                            bEndEllipsis, bPathEllipsis,
                                            font, fallbackFontCreator, paint,
                                            destWidth,
                                            pTextOut, nByteLenOut,
                                            stringUtf16,
                                            u"...",
                                            u"\\/",
                                            measureTempData);
    case SkTextEncoding::kUTF32:
        return EllipsisTextUTF<std::u32string>(pText, nByteLen, SkTextEncoding::kUTF32,
                                            bEndEllipsis, bPathEllipsis,
                                            font, fallbackFontCreator, paint,
                                            destWidth,
                                            pTextOut, nByteLenOut,
                                            stringUtf32,
                                            U"...",
                                            U"\\/",
                                            measureTempData);
    default:
        ASSERT(false);
        return false;
    }
}

/** Draw a strikethrough or underline
 * @param [in] pSkCanvas Drawing canvas
 * @param [in] x Starting X coordinate
 * @param [in] y Baseline Y coordinate
 * @param [in] width Line width
 * @param [in] textSize Font size
 * @param [in] lineOffset Line offset factor relative to the baseline (positive above, negative below)
 * @param [in] thicknessFactor Line thickness factor (relative to font size)
 * @param [in] paint Paint properties
 */
static void DrawTextLine(SkCanvas* pSkCanvas,
                         SkScalar x, SkScalar y, SkScalar width, SkScalar textSize,
                         SkScalar lineOffset, SkScalar thicknessFactor,
                         const SkPaint& paint)
{
    SkScalar thickness = textSize * thicknessFactor;
    SkScalar top = y + textSize * lineOffset - thickness / 2;
    SkRect r = SkRect::MakeLTRB(x, top, x + width, top + thickness);
    pSkCanvas->drawRect(r, paint);
}

/** Draw text with strikethrough/underline
 * @param [in] pTextBox Text box object
 * @param [in] pSkCanvas Drawing canvas
 * @param [in] textData Text data
 * @param [in] x Drawing X coordinate
 * @param [in] y Drawing Y coordinate (baseline position)
 * @param [in] font Font
 * @param [in] paint Paint properties
 * @param [in] bHasMoreText Whether more text remains
 * @param [in] bIsLastLine Whether this is the last line
 * @param [in] fallbackFontCreator Fallback font manager
 * @param [in] glyphRuns Glyph run results for all lines
 * @param [in] lineLayout Layout result for this line
 */
static void TextBox_DrawText(SkTextBox* pTextBox,
                             SkCanvas* pSkCanvas,
                             const SkiaTextData& textData,
                             SkScalar x, SkScalar y,
                             const SkFont& font, const SkPaint& paint,
                             bool bHasMoreText, bool bIsLastLine,
                             FallbackFontCreator fallbackFontCreator,
                             MeasureTextTempData& measureTempData,
                             const TextGlyphRunList& glyphRuns,
                             const TextLineLayout& lineLayout)
{
    ASSERT(pTextBox != nullptr);
    ASSERT(pSkCanvas != nullptr);
    if (pTextBox == nullptr || pSkCanvas == nullptr) {
        return;
    }
    // Draw one line of text
    SkRect boxRect;
    pTextBox->GetBox(&boxRect);

    // Automatically draw an ellipsis at the end when the drawing area is insufficient
    bool bEndEllipsis = pTextBox->GetEndEllipsis();
    // Automatically draw an ellipsis in place of text when the drawing area is insufficient
    // If the string contains a backslash (\\) character, keep as much text as possible after the last backslash.
    bool bPathEllipsis = pTextBox->GetPathEllipsis();
    // Font attribute: underline
    bool bUnderline = pTextBox->GetUnderline();
    // Font attribute: strikethrough
    bool bStrikeOut = pTextBox->GetStrikeOut();
    // Single-line mode
    bool isSingleLine = pTextBox->GetLineMode() == TextBoxLineMode::kOneLine_Mode;

    // Whether layout produced reusable runs (when ellipsis is enabled, layout only computes line widths and produces no runs)
    const bool bHasGlyphRuns = lineLayout.m_nRunCount > 0;

    if (!bEndEllipsis && !bPathEllipsis && !bUnderline && !bStrikeOut) {
        // Batch-draw using runs produced during layout; no re-parsing of glyphs or fallback fonts during drawing
        DrawSkiaText::DrawGlyphRuns(pSkCanvas, glyphRuns, lineLayout.m_nRunStart, lineLayout.m_nRunCount, x, y, paint);
        return;
    }

    bool needEllipsis = false;
    if (bEndEllipsis || bPathEllipsis) {
        if (isSingleLine) {
            // Single-line mode (line width reuses layout results to avoid repeated measurement)
            SkScalar textWidth = lineLayout.m_fWidth;
            if ((x + textWidth) > boxRect.fRight) {
                // Text exceeds bounds; add "..." to replace text that cannot be displayed
                needEllipsis = true;
            }
        }
        else {
            // Multi-line mode
            if (bEndEllipsis && bIsLastLine && bHasMoreText) {
                // Text exceeds bounds; add "..." to replace text that cannot be displayed
                needEllipsis = true;
            }
        }
    }

    if (!needEllipsis && !bUnderline && !bStrikeOut) {
        // Ellipsis enabled but text is within bounds: drawn content matches layout, so prefer reusing runs
        if (bHasGlyphRuns) {
            DrawSkiaText::DrawGlyphRuns(pSkCanvas, glyphRuns, lineLayout.m_nRunStart, lineLayout.m_nRunCount, x, y, paint);
        }
        else {
            DrawSkiaText::DrawSimpleText(pSkCanvas, textData, x, y, font, paint, fallbackFontCreator);
        }
        return;
    }

    std::string stringUtf8;
    std::u16string stringUtf16;
    std::u32string stringUtf32;
    SkiaTextData drawTextData = textData;

    if (needEllipsis) {
        const char* pTextOut = nullptr;
        size_t nLengthOut = 0;
        if (EllipsisText(static_cast<const char*>(textData.GetText()), textData.GetByteLength(), textData.GetTextEncoding(),
                         stringUtf8, stringUtf16, stringUtf32,
                         bEndEllipsis, bPathEllipsis,
                         font, fallbackFontCreator, paint,
                         boxRect.fRight - x,
                         &pTextOut, nLengthOut, measureTempData)) {
            drawTextData.SetText(pTextOut, nLengthOut, textData.GetTextEncoding());
        }
    }
    // Draw text
    SkScalar textWidth = lineLayout.m_fWidth;
    if (!needEllipsis && bHasGlyphRuns) {
        // When not truncated, batch-draw using runs produced during layout without re-parsing
        DrawSkiaText::DrawGlyphRuns(pSkCanvas, glyphRuns, lineLayout.m_nRunStart, lineLayout.m_nRunCount, x, y, paint);
    }
    else {
        // Text was truncated by ellipsis (or layout produced no runs); re-parse the current content
        DrawSkiaText::DrawSimpleText(pSkCanvas, drawTextData, x, y, font, paint, fallbackFontCreator);
        if ((bUnderline || bStrikeOut) && needEllipsis) {
            textWidth = DrawSkiaText::MeasureText(font, drawTextData, nullptr, &paint, fallbackFontCreator, measureTempData);
        }
    }

    if (bUnderline || bStrikeOut) {
        SkScalar textSize = font.getSize();

        if (bStrikeOut) {
            // Draw strikethrough
            DrawTextLine(pSkCanvas, x, y, textWidth, textSize,
                         -SkTextBox::kStrikeThroughOffset, SkTextBox::kLineThicknessFactor, paint);
        }
        if (bUnderline) {
            // Draw underline
            DrawTextLine(pSkCanvas, x, y, textWidth, textSize,
                         SkTextBox::kUnderlineOffset,
                         SkTextBox::kLineThicknessFactor * SkTextBox::kUnderlineThicknessFactor, paint);
        }
    }
}

///////////////////////////////////////////////////////////////////////////////

class CanvasVisitor : public SkTextBox::Visitor {
    SkCanvas* m_pCanvas;
    SkTextBox* m_pTextBox;
public:
    CanvasVisitor(SkCanvas* pCanvas, SkTextBox* pTextBox) :
        m_pCanvas(pCanvas),
        m_pTextBox(pTextBox) {
    }

    void operator()(const SkiaTextData& textData,
                    SkScalar x, SkScalar y,
                    const SkFont& font, const SkPaint& paint,
                    bool bHasMoreText, bool bIsLastLine,
                    FallbackFontCreator fallbackFontCreator,
                    MeasureTextTempData& measureTempData,
                    const TextGlyphRunList& glyphRuns,
                    const TextLineLayout& lineLayout) override
    {
        // Call the separately encapsulated text drawing function for extensibility
        TextBox_DrawText(m_pTextBox,
                         m_pCanvas,
                         textData,
                         x, y,
                         font, paint,
                         bHasMoreText, bIsLastLine,
                         fallbackFontCreator, measureTempData,
                         glyphRuns, lineLayout);
    }
};

void SkTextBox::SetText(const SkiaTextData& textData,
                        const SkFont& font, const SkPaint& paint,
                        FallbackFontCreator fallbackFontCreator)
{
    m_textData = textData;
    m_pPaint = &paint;
    m_pFont = &font;
    m_fallbackFontCreator = fallbackFontCreator;
}

void SkTextBox::Draw(SkCanvas* pSkCanvas,
                     const SkiaTextData& textData,
                     const SkFont& font, const SkPaint& paint,
                     FallbackFontCreator fallbackFontCreator)
{
    SetText(textData, font, paint, fallbackFontCreator);
    Draw(pSkCanvas);
}

void SkTextBox::Draw(SkCanvas* pSkCanvas)
{
    ASSERT(pSkCanvas != nullptr);
    if (pSkCanvas == nullptr) {
        return;
    }

    if (m_textData.IsEmpty()) {
        return;
    }

    if (m_pFont == nullptr || m_pPaint == nullptr) {
        ASSERT(m_pFont != nullptr);
        ASSERT(m_pPaint != nullptr);
        return;
    }

    int saveCount = 0;
    if (m_clipBox) {
        saveCount = pSkCanvas->save();
        pSkCanvas->clipRect(m_box, true);
    }

    CanvasVisitor sink(pSkCanvas, this);
    this->Visit(sink);

    if (m_clipBox) {
        pSkCanvas->restoreToCount(saveCount);
    }
}

int32_t SkTextBox::CountLines() const
{
    if (m_textData.IsEmpty() || m_pFont == nullptr || m_pPaint == nullptr) {
        return 0;
    }
    return DrawSkiaText::CountLines(m_textData,
                                    *m_pFont, m_fallbackFontCreator, *m_pPaint, m_box.width(),
                                    m_lineMode);
}

SkScalar SkTextBox::GetTextHeight() const
{
    if (m_pFont == nullptr) {
        return 0;
    }
    SkScalar spacing = m_pFont->getSize() * m_spacingMul + m_spacingAdd;
    int32_t nLines = this->CountLines();
    return nLines * spacing;
}

}//namespace ui

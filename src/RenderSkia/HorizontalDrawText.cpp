#include "dui/RenderSkia/HorizontalDrawText.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/DrawSkiaText.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"
#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui {

HorizontalDrawText::HorizontalDrawText(SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg):
    m_pSkCanvas(pSkCanvas),
    m_pSkPaint(pSkPaint),
    m_pSkPointOrg(pSkPointOrg)
{
}

/** Character attributes for horizontal text drawing
*/
struct THorizontalChar
{
    DUTF32Char ch;
    bool bNewLine;  //Whether this is a newline character
    SkSize size;    //Width and height after drawing the character
    SkRect bounds;  //Bounding information after drawing the character
    const SkFont* pHitSkFont;   //The Skia font actually hit when drawing this character
    SkGlyphID glyphId;          //Glyph ID used when drawing this character (0 means draw a box placeholder)
};

bool HorizontalDrawText::CalculateTextCharBounds(const UTF32String& textUTF32, const IFont* pFont,
                                                 const SkFont* pSkFont, const SkPaint* skPaint,
                                                 float fFontHeight, std::vector<THorizontalChar>& charRects) const
{
    if (textUTF32.empty()) {
        return false;
    }
    ASSERT(fFontHeight > 0);
    if (fFontHeight <= 0) {
        return false;
    }
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return false;
    }
    ASSERT(skPaint != nullptr);
    if (skPaint == nullptr) {
        return false;
    }
    //Rectangle range occupied by each character drawing
    charRects.clear();
    charRects.reserve(textUTF32.size());

    constexpr SkScalar fMinCharSize = 0.01f;
    THorizontalChar horizontalChar;
    for (DUTF32Char ch : textUTF32) {
        horizontalChar.ch = ch;
        horizontalChar.pHitSkFont = pSkFont;
        horizontalChar.glyphId = 0;
        if (ch == L'\n') {
            //Newline character
            horizontalChar.bNewLine = true;
            horizontalChar.size = SkSize();
            horizontalChar.bounds = SkRect();
            charRects.push_back(horizontalChar);
        }
        else {
            horizontalChar.bNewLine = false;
            const SkFont* pHitSkFont = pSkFont;
            SkGlyphID glyphId = 0;
            SkScalar fTextWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, &horizontalChar.bounds,//For italic text, this width includes the overhang
                                                                skPaint, pFont, true, &pHitSkFont, &glyphId);
            if ((fTextWidth < fMinCharSize) || (horizontalChar.bounds.width() < fMinCharSize) || (horizontalChar.bounds.height() < fMinCharSize)) {
                //Space or invisible character (determine display area using lowercase letters)
                ch = DrawSkiaText::GetMeasureDefaultChar();
                fTextWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, &horizontalChar.bounds,//For italic text, this width includes the overhang
                                                           skPaint, pFont, true);
                if ((glyphId == 0) && !iswspace((wchar_t)horizontalChar.ch)) {
                    //No font supports this character: draw using the primary font's box placeholder
                    //When the glyph exists but bounds are empty (such as variation selectors or combining marks), keep the original glyph; it is invisible after drawing
                    pHitSkFont = pSkFont;
                }
            }
            horizontalChar.pHitSkFont = pHitSkFont;
            horizontalChar.glyphId = glyphId;

            //Use the font height as the character height so all characters have equal height
            horizontalChar.size = SkSize::Make(std::max(fTextWidth, horizontalChar.bounds.width()), (SkScalar)fFontHeight);
            charRects.push_back(horizontalChar);
        }
    }
    return (charRects.size() == textUTF32.size());
}

SkRect HorizontalDrawText::CalculateHorizontalTextBounds(const std::vector<THorizontalChar>& charRects, int32_t width, bool bSingleLineMode,
                                                         float fSpacingMul, float fSpacingAdd, float fLetterSpacing,
                                                         float fDefaultCharWidth, float fDefaultCharHeight,
                                                         std::vector<std::vector<int32_t>>* pRowColumns,
                                                         std::vector<float>* pRowHeights,
                                                         std::vector<float>* pRowWidths) const
{
    if (charRects.empty()) {
        return SkRect::MakeEmpty();
    }
    if (width <= 0) {
        width = INT32_MAX; //Handle infinite width
    }
    if (fSpacingMul <= 0.01f) {
        fSpacingMul = 1.0f;
    }
    if (fSpacingAdd < 0) {
        fSpacingAdd = 0;
    }
    if (fLetterSpacing < 0) {
        fLetterSpacing = 0;
    }

    std::vector<std::vector<int32_t>> rowColumns;   //Indexes in charRects of the characters in each row and column
    std::vector<float> rowWidths;  //Width of each row

    float currentX = 0.0f;       //Current starting X position (left to right)
    float maxX = 0.0f;           //Maximum X value

    //Row and column counts
    int32_t currentRow = 0;      //Current row index

    bool bNextLine = false; //Marks whether to line break
    const int32_t nCharCount = (int32_t)charRects.size();
    for (int32_t nCharIndex = 0; nCharIndex < nCharCount; ++nCharIndex) {
        const THorizontalChar& horizontalChar = charRects[nCharIndex];

        //Handle line breaks
        if (!bSingleLineMode && (horizontalChar.bNewLine || bNextLine)) {
            currentX = 0.0f;
            currentRow++;             //Row index + 1
            rowColumns.emplace_back();  //Add a new row
            rowWidths.emplace_back(fDefaultCharWidth); //Row width
  
            bNextLine = false;
            if (horizontalChar.bNewLine) {
                continue;
            }
        }

        //Calculate character position
        float charLeft = currentX;
        float charRight = charLeft + horizontalChar.size.width();

        //Record character row/column index
        while (rowColumns.size() <= (size_t)currentRow) {
            rowColumns.emplace_back(); //Automatically add a row if insufficient
        }
        //Add the current character index to the current column of the current row
        rowColumns[currentRow].push_back(nCharIndex);

        //Record row width
        while (rowWidths.size() <= (size_t)currentRow) {
            rowWidths.emplace_back(fDefaultCharWidth); //Automatically add a row if insufficient
        }
        float& currentRowWidth = rowWidths[currentRow];
        currentRowWidth = std::max(currentRowWidth, charRight);

        //Update maximum X value
        maxX = std::max(maxX, charRight);

        //Calculate the next character's X position
        float nextX = charRight;

        //Increase character spacing (horizontal)
        nextX += fLetterSpacing;

        //Determine whether a line break is needed
        if (!bSingleLineMode) {
            bNextLine = nextX > width ? true : false;
            if (!bNextLine && (nCharIndex < (nCharCount - 1))) {
                const THorizontalChar& nextHorizontalChar = charRects[nCharIndex + 1];
                if (nextHorizontalChar.size.width() > 0) {
                    if ((nextX + (nextHorizontalChar.size.width() * 0.75f)) > width) {
                        bNextLine = true;
                    }
                }
            }
        }

        if (!bNextLine) {
            //No line break; update X position and column index
            currentX = nextX;
        }
    }

    //No valid data
    if (rowColumns.empty()) {
        return SkRect::MakeEmpty();
    }

    // Calculate the height of each row
    std::vector<float> rowHeights;
    rowHeights.resize(rowColumns.size());

    const size_t nRowCount = rowColumns.size();
    for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
        const std::vector<int32_t>& row = rowColumns[nRowIndex];
        SkScalar rowHeight = 0;
        const size_t nColumnCount = row.size();
        for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
            const size_t nCharIndex = (size_t)row[nColumnIndex];
            ASSERT(nCharIndex < charRects.size());
            if (nCharIndex < charRects.size()) {
                //Draw one character
                const THorizontalChar& horizontalChar = charRects[nCharIndex];
                rowHeight = std::max(rowHeight, horizontalChar.size.height());
            }
        }
        rowHeights[nRowIndex] = (float)rowHeight;
    }

    //Detect an empty line containing only a newline character
    const float fMinValue = 0.001f;
    float lastRowHeight = 0;
    for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
        float& rowHeight = rowHeights[nRowIndex];
        if (rowHeight < fMinValue) {
            if (lastRowHeight > fMinValue) {
                rowHeight = lastRowHeight;
            }
            else {
                for (size_t j = nRowIndex + 1; j < nRowCount; ++j) {
                    if (rowHeights[j] > fMinValue) {
                        rowHeight = rowHeights[j];
                        break;
                    }
                }
            }
        }
        else {
            lastRowHeight = rowHeight;
        }
    }

    //If all rows are empty, recalculate (fallback handling)
    for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
        if (rowHeights[nRowIndex] < fMinValue) {
            rowHeights[nRowIndex] = fDefaultCharHeight;
        }
    }

    // Calculate total height
    SkScalar maxY = 0;
    for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
        float fHeight = rowHeights[nRowIndex];
        if (nRowIndex != 0) {
            fHeight = fHeight * fSpacingMul + fSpacingAdd;
        }
        maxY += fHeight;
    }
    maxX = std::max(maxX, fDefaultCharWidth); //When there is only a newline and no other characters, use the default character width

    if (pRowColumns != nullptr) {
        pRowColumns->swap(rowColumns);
    }
    if (pRowHeights != nullptr) {
        pRowHeights->swap(rowHeights);
    }
    if (pRowWidths != nullptr) {
        pRowWidths->swap(rowWidths);
    }
    return SkRect::MakeWH(maxX, maxY);
}

float HorizontalDrawText::CalculateDefaultCharWidth(const IFont* pFont, const SkFont* pSkFont, const SkPaint* skPaint) const
{
    if ((pSkFont == nullptr) || (skPaint == nullptr)) {
        return 0;
    }
    DUTF32Char ch = DrawSkiaText::GetMeasureDefaultChar();
    SkRect bounds;
    SkScalar fCharWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch,  &bounds,//For italic text, this width includes the overhang
                                                        skPaint, pFont, true);

    SkScalar nWidthDiff = 0;
    if (bounds.fLeft < 0) {
        //Italic text overflows on the left
        nWidthDiff += -bounds.fLeft;
    }
    if (bounds.fRight > fCharWidth) {
        //Italic text overflows on the right
        nWidthDiff += bounds.fRight - fCharWidth;
    }
    fCharWidth += nWidthDiff;
    return fCharWidth;
}

UiRect HorizontalDrawText::MeasureString(const std::string& strText, const MeasureStringParam& measureParam)
{
    //The measurement process does not use a canvas; the canvas may be nullptr (pure measurement without a Surface)
    ASSERT((m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return UiRect();
    }
    ASSERT(!strText.empty());
    if (strText.empty()) {
        return UiRect();
    }
    ASSERT(measureParam.pFont != nullptr);
    if (measureParam.pFont == nullptr) {
        return UiRect();
    }

    //Get the font interface
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(measureParam.pFont);
    ASSERT(pSkiaFont != nullptr);
    if (pSkiaFont == nullptr) {
        return UiRect();
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return UiRect();
    }

    //Set drawing attributes
    SkPaint skPaint = *m_pSkPaint;

    bool bSingleLineMode = (measureParam.uFormat & DrawStringFormat::TEXT_SINGLELINE) != 0;

    // Calculate font height (as the row height)
    SkFontMetrics fontMetrics;
    const SkScalar fFontHeight = pSkFont->getMetrics(&fontMetrics);
    ASSERT(fFontHeight > 0);
    if (fFontHeight <= 0) {
        return UiRect();
    }

    //Text drawing always uses UTF32 encoding
    UTF32String textUTF32;
    DrawSkiaText::GetDrawStringUTF32(strText, bSingleLineMode, textUTF32);

    std::vector<THorizontalChar> charRects;
    charRects.reserve(textUTF32.size());
    if (!CalculateTextCharBounds(textUTF32, measureParam.pFont, pSkFont, &skPaint, (float)fFontHeight, charRects)) {
        return UiRect();
    }
    ASSERT(charRects.size() == textUTF32.size());
    if (charRects.size() != textUTF32.size()) {
        return UiRect();
    }

    //Width of the default character
    float fDefaultCharWidth = CalculateDefaultCharWidth(measureParam.pFont, pSkFont, &skPaint);
    SkRect skTextBounds = CalculateHorizontalTextBounds(charRects, measureParam.limitWidth, bSingleLineMode,
                                                        measureParam.fSpacingMul, measureParam.fSpacingAdd,
                                                        measureParam.fLetterSpacing,
                                                        fDefaultCharWidth, fFontHeight,
                                                        nullptr, nullptr, nullptr);

    int32_t nTextWidth = SkScalarTruncToInt(skTextBounds.width() + 0.5f);
    if (skTextBounds.width() > nTextWidth) {
        nTextWidth += 1;
    }
    int32_t nTextHeight = SkScalarTruncToInt(skTextBounds.height() + 0.5f);
    if (skTextBounds.height() > nTextHeight) {
        nTextHeight += 1;
    }
    return UiRect(0, 0, nTextWidth, nTextHeight);
}

void HorizontalDrawText::DrawString(const std::string& strText, const DrawStringParam& drawParam)
{
    // Note: horizontal text drawing does not support the following features
    // 1. Text style: DrawStringFormat::TEXT_PATH_ELLIPSIS is not supported; treated as DrawStringFormat::TEXT_END_ELLIPSIS
    ASSERT((m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return;
    }

    ASSERT(!strText.empty());
    if (strText.empty()) {
        return;
    }
    ASSERT(!drawParam.textRect.IsEmpty());
    if (drawParam.textRect.IsEmpty()) {
        return;
    }

    ASSERT(drawParam.pFont != nullptr);
    if (drawParam.pFont == nullptr) {
        return;
    }

    SkCanvas* skCanvas = m_pSkCanvas;

    //Get the font interface
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(drawParam.pFont);
    ASSERT(pSkiaFont != nullptr);
    if (pSkiaFont == nullptr) {
        return;
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return;
    }

    // Set drawing attributes
    SkPaint skPaint = *m_pSkPaint;
    //The color's own Alpha is multiplied by the overlay transparency (uFade no longer overrides the color's Alpha)
    const uint8_t uTextAlpha = (uint8_t)(((uint32_t)drawParam.dwTextColor.GetA() * (uint32_t)drawParam.uFade + 127) / 255);
    skPaint.setARGB(uTextAlpha, drawParam.dwTextColor.GetR(),
                    drawParam.dwTextColor.GetG(), drawParam.dwTextColor.GetB());

    // Drawing area
    SkIRect rcSkDestI = { drawParam.textRect.left, drawParam.textRect.top,
                          drawParam.textRect.right, drawParam.textRect.bottom };
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(*m_pSkPointOrg);

    bool bSingleLineMode = (drawParam.uFormat & DrawStringFormat::TEXT_SINGLELINE) != 0;

    // Calculate font height
    SkFontMetrics fontMetrics;
    const SkScalar fFontHeight = pSkFont->getMetrics(&fontMetrics);
    ASSERT(fFontHeight > 0);
    if (fFontHeight <= 0) {
        return;
    }

    // Line spacing setting
    float fSpacingMul = drawParam.fSpacingMul;
    float fSpacingAdd = drawParam.fSpacingAdd;
    float fLetterSpacing = drawParam.fLetterSpacing;
    if (fSpacingMul <= 0.01f) {
        fSpacingMul = 1.0f;
    }
    if (fSpacingAdd < 0) {
        fSpacingAdd = 0;
    }
    if (fLetterSpacing < 0) {
        fLetterSpacing = 0;
    }

    //Text drawing always uses UTF32 encoding
    UTF32String textUTF32;
    DrawSkiaText::GetDrawStringUTF32(strText, bSingleLineMode, textUTF32);

    std::vector<THorizontalChar> charRects;
    charRects.reserve(textUTF32.size());
    if (!CalculateTextCharBounds(textUTF32, drawParam.pFont, pSkFont, &skPaint, (float)fFontHeight, charRects)) {
        return;
    }
    ASSERT(charRects.size() == textUTF32.size());
    if (charRects.size() != textUTF32.size()) {
        return;
    }

    // Default character width
    float fDefaultCharWidth = CalculateDefaultCharWidth(drawParam.pFont, pSkFont, &skPaint);

    std::vector<std::vector<int32_t>> rowColumns;
    std::vector<float> rowHeights;
    std::vector<float> rowWidths;
    rowColumns.reserve(charRects.size());
    rowHeights.reserve(charRects.size());
    rowWidths.reserve(charRects.size());
    SkRect skTextBounds = CalculateHorizontalTextBounds(charRects, drawParam.textRect.Width(), bSingleLineMode,
                                                        fSpacingMul, fSpacingAdd, fLetterSpacing,
                                                        fDefaultCharWidth, fFontHeight,
                                                        &rowColumns, &rowHeights, &rowWidths);

    ASSERT(rowColumns.size() == rowHeights.size());
    if (rowColumns.size() != rowHeights.size()) {
        return;
    }

    //Record the drawing position of each character; alignment is handled later
    struct TDrawCharPos
    {
        DUTF32Char ch = 0;          //Character
        int32_t nRowIndex = 0;      //Row index
        int32_t nColumnIndex = 0;   //Column index
        SkScalar xPos = 0;          //X coordinate when drawing
        SkScalar yPos = 0;          //Y coordinate when drawing
        int32_t chWidth = 0;        //Character width (used to draw strikethrough and underline)
        bool bDrew = false;         //Whether the character was drawn (used to draw strikethrough and underline)
        const SkFont* pHitSkFont = nullptr; //The Skia font actually hit when drawing this character
        SkGlyphID glyphId = 0;      //Glyph ID used when drawing this character (0 means draw a box placeholder)
    };
    std::vector<TDrawCharPos> drawCharPos;
    drawCharPos.reserve(charRects.size());

    // Number of characters per row
    std::vector<int32_t> rowColumnCount;
    rowColumnCount.resize(rowColumns.size(), 0);

    // Calculate drawing positions (draw row by row)
    SkScalar yPos = rcSkDest.top();
    const size_t nRowCount = rowColumns.size();
    for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
        float fRowHeight = rowHeights[nRowIndex]; //Row height (already precomputed)
        SkScalar xPos = rcSkDest.left();
        const std::vector<int32_t>& column = rowColumns[nRowIndex];
        const size_t nColCount = column.size();
        rowColumnCount[nRowIndex] = (int32_t)nColCount;//Record the number of characters in each row

        for (size_t nColIndex = 0; nColIndex < nColCount; ++nColIndex) {
            const size_t nCharIndex = (size_t)column[nColIndex];
            ASSERT(nCharIndex < charRects.size());
            if (nCharIndex >= charRects.size()) {
                continue;
            }
            //Draw one character
            TDrawCharPos& charPos = drawCharPos.emplace_back(); //Add a character
            const THorizontalChar& horizontalChar = charRects[nCharIndex];

            //Record the drawing position of the character; draw after alignment is handled
            charPos.ch = horizontalChar.ch;
            charPos.nRowIndex = (int32_t)nRowIndex;
            charPos.nColumnIndex = (int32_t)nColIndex;
            charPos.chWidth = (int32_t)horizontalChar.size.width();
            charPos.pHitSkFont = horizontalChar.pHitSkFont;
            charPos.glyphId = horizontalChar.glyphId;

            // Horizontal position
            charPos.xPos = xPos + (horizontalChar.bounds.left() < 0 ? -horizontalChar.bounds.left() : 0);

            // Vertical position; all fonts have equal height
            charPos.yPos = yPos - fontMetrics.fAscent;

            // Update the next character's X position
            xPos += (horizontalChar.size.width() + fLetterSpacing);
        }

        // Update the next row's Y position
        yPos += (fRowHeight * fSpacingMul + fSpacingAdd);
    }

    // Vertical alignment: align all drawn content as a whole
    int32_t textBoundHeight = SkScalarTruncToInt(skTextBounds.height() + 0.5f);
    if (textBoundHeight < drawParam.textRect.Height()) {
        int32_t nOffsetY = 0;
        if (drawParam.uFormat & DrawStringFormat::TEXT_VCENTER) {
            // Vertical alignment: center (shift down)
            nOffsetY = (drawParam.textRect.Height() - textBoundHeight) / 2;
        }
        else if (drawParam.uFormat & DrawStringFormat::TEXT_BOTTOM) {
            // Vertical alignment: bottom (shift down)
            nOffsetY = (drawParam.textRect.Height() - textBoundHeight);
        }
        else {
            //Vertical alignment: top (default; no action)
            nOffsetY = 0;
        }
        if (nOffsetY != 0) {
            for (TDrawCharPos& charPos : drawCharPos) {
                charPos.yPos += nOffsetY;
            }
        }
    }

    //Horizontal alignment: align according to the actual area occupied by each column
    std::vector<float> rowOffsets;
    if (drawParam.uFormat & DrawStringFormat::TEXT_HCENTER) {
        //Horizontal alignment: center
        rowOffsets.resize(rowWidths.size(), 0.0f);
        int32_t textRectWidth = drawParam.textRect.Width();
        for (size_t nRowIndex = 0; nRowIndex < rowWidths.size(); ++nRowIndex) {
            if (rowWidths[nRowIndex] < textRectWidth) {
                rowOffsets[nRowIndex] = (textRectWidth - rowWidths[nRowIndex]) / 2;
            }
        }
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_RIGHT) {
        //Horizontal alignment: right
        rowOffsets.resize(rowWidths.size(), 0.0f);
        int32_t textRectWidth = drawParam.textRect.Width();
        for (size_t nRowIndex = 0; nRowIndex < rowWidths.size(); ++nRowIndex) {
            if (rowWidths[nRowIndex] < textRectWidth) {
                rowOffsets[nRowIndex] = (textRectWidth - rowWidths[nRowIndex]);
            }
        }
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_HJUSTIFY) {
        //Horizontal alignment: justify
        ASSERT(rowColumnCount.size() == rowWidths.size());
        if (!rowColumnCount.empty() && rowColumnCount.size() == rowWidths.size()) {
            std::vector<std::vector<float>> rowColOffsets; //Offset of each character
            rowColOffsets.resize(rowWidths.size());

            int32_t textRectWidth = drawParam.textRect.Width();
            for (size_t nRowIndex = 0; nRowIndex < rowWidths.size(); ++nRowIndex) {
                const int32_t nColCount = rowColumnCount[nRowIndex];
                // Calculate the offset of each character
                rowColOffsets[nRowIndex].resize(nColCount, 0.0f);

                if (nColCount < 2) {
                    //This row has fewer than 2 characters; no justification needed
                    continue;
                }

                if (rowWidths[nRowIndex] < textRectWidth) {
                    float fOffsetTotal = (textRectWidth - rowWidths[nRowIndex]); //Total offset
                    float fOffset = fOffsetTotal / (nColCount - 1); //Offset per character

                    for (int32_t nCol = 0; nCol < nColCount; ++nCol) {
                        rowColOffsets[nRowIndex][nCol] = fOffset * nCol;
                    }
                }
            }

            //Set the horizontal offset for each character
            const int32_t nOffsetRowCount = (int32_t)rowColOffsets.size();
            for (TDrawCharPos& charPos : drawCharPos) {
                ASSERT(charPos.nRowIndex < nOffsetRowCount);
                if (charPos.nRowIndex < nOffsetRowCount) {
                    const std::vector<float>& colOffsets = rowColOffsets[charPos.nRowIndex];
                    ASSERT(charPos.nColumnIndex < (int32_t)colOffsets.size());
                    if (charPos.nColumnIndex < (int32_t)colOffsets.size()) {
                        charPos.xPos += colOffsets[charPos.nColumnIndex];
                    }
                }
            }
        }
    }
    else {
        //Horizontal alignment: left (default; no action)
    }

    if (rowOffsets.size() == rowWidths.size()) {
        const size_t nOffsetCount = rowOffsets.size();
        for (TDrawCharPos& charPos : drawCharPos) {
            if (charPos.nRowIndex < (int32_t)nOffsetCount) {
                charPos.xPos += rowOffsets[charPos.nRowIndex];
            }
        }
    }

    //Draw each character
    
    //Expand the range a bit to avoid misjudgment preventing characters from being drawn
    SkRect skTextRect = rcSkDest;
    skTextRect.fLeft -= fFontHeight;
    skTextRect.fRight += fFontHeight;
    skTextRect.fTop -= fFontHeight;
    skTextRect.fBottom += fFontHeight;

    bool bNeedEllipsis = false;
    if ((drawParam.uFormat & TEXT_PATH_ELLIPSIS) || (drawParam.uFormat & TEXT_END_ELLIPSIS)) {
        //If the drawing area is insufficient, append "..." at the end to omit part of the text (TEXT_PATH_ELLIPSIS is unsupported; treated as TEXT_END_ELLIPSIS)
        bNeedEllipsis = true;
    }

    //Automatically restore the clip region on destruction
    struct AutoClipInfo
    {
        bool bCliped = false;
        int drawSaveCount = 0;
        SkCanvas* skCanvas = nullptr;

        ~AutoClipInfo()
        {
            if (bCliped && (skCanvas != nullptr)) {
                skCanvas->restoreToCount(drawSaveCount);
            }
        }
    };

    //Start drawing
    AutoClipInfo autoClip;
    if (!(drawParam.uFormat & TEXT_NOCLIP)) {
        //Set the clip region
        autoClip.bCliped = true;
        autoClip.drawSaveCount = skCanvas->save();
        autoClip.skCanvas = skCanvas;
        skCanvas->clipRect(rcSkDest, true);
    }

    // Draw characters
    // Batch draw by run: merge consecutive characters hitting the same font and same row into one run to reduce draw calls
    TextGlyphRunList glyphRuns;
    struct TDrawRunBuffer
    {
        const SkFont* pSkFont = nullptr;   //Font of the current run
        int32_t nRowIndex = -1;            //Row of the current run
        SkScalar fX = 0;                   //Run start X coordinate (drawing position of the first glyph)
        SkScalar fY = 0;                   //Run baseline Y coordinate
        FastVector<SkGlyphID> glyphs;      //Glyph IDs
        FastVector<SkScalar> xPos;         //Drawing X coordinate of each glyph (absolute coordinates)

        void Clear()
        {
            pSkFont = nullptr;
            nRowIndex = -1;
            glyphs.clear();
            xPos.clear();
        }
    };
    TDrawRunBuffer runBuffer;
    //Finish the current run and add it to the pending draw list
    auto flushRun = [&]() {
        const size_t nGlyphCount = runBuffer.glyphs.size();
        if ((runBuffer.pSkFont != nullptr) && (nGlyphCount > 0)) {
            glyphRuns.BeginRun(nullptr, runBuffer.pSkFont, runBuffer.fX, runBuffer.fY);
            for (size_t nIndex = 0; nIndex < nGlyphCount; ++nIndex) {
                //Advance width uses the difference in X coordinates of adjacent characters to keep positions exact for justification and character spacing
                SkScalar fAdvance = (nIndex + 1 < nGlyphCount) ? (runBuffer.xPos[nIndex + 1] - runBuffer.xPos[nIndex]) : 0;
                glyphRuns.AddGlyph(runBuffer.glyphs[nIndex], fAdvance);
            }
            glyphRuns.EndRun();
        }
        runBuffer.Clear();
    };

    const size_t drawCharCount = drawCharPos.size();
    for (size_t charIndex = 0; charIndex < drawCharCount; ++charIndex) {
        TDrawCharPos& charPos = drawCharPos[charIndex];
        if (bSingleLineMode && charPos.nRowIndex != 0) {
            //Single-line mode: draw only one row
            break;
        }

        if (bNeedEllipsis && (charIndex < (drawCharCount - 1))) {// Business logic for whether to draw "..."
            //Determine whether the next character is out of bounds (horizontal)
            float fRowHeight = 0;
            if (charPos.nRowIndex < (int32_t)rowHeights.size()) {
                fRowHeight = rowHeights[charPos.nRowIndex]; //Row height
            }
            bool bNeedDrawEllipsis = false;
            const TDrawCharPos& nextCharPos = drawCharPos[charIndex + 1];
            if (nextCharPos.nRowIndex == charPos.nRowIndex) {
                SkScalar xPos = nextCharPos.xPos;
                xPos += nextCharPos.chWidth;
                if ((xPos > (SkScalar)rcSkDest.fRight) &&
                    (bSingleLineMode || (charPos.yPos + fRowHeight) > (SkScalar)rcSkDest.fBottom)) {
                    //The next character cannot be displayed
                    bNeedDrawEllipsis = true;
                }
            }
            else if (!bSingleLineMode && (charPos.yPos + fRowHeight) > (SkScalar)rcSkDest.fBottom) {
                //Data in the other columns below can no longer be displayed
                bNeedDrawEllipsis = true;
            }

            if (bNeedDrawEllipsis) {
                //First draw cached characters, then draw the ellipsis, ensuring draw order matches character-by-character drawing
                flushRun();
                DrawSkiaText::DrawGlyphRuns(skCanvas, glyphRuns, skPaint);
                glyphRuns.Clear();

                //Character out of bounds; draw "..."
                std::string ellipsis = "...";
                skCanvas->drawSimpleText(ellipsis.data(), ellipsis.size(), SkTextEncoding::kUTF8,
                                         charPos.xPos, charPos.yPos,
                                         *pSkFont, skPaint);
                //Stop drawing after going out of bounds
                break;
            }
        }

        if (!skTextRect.contains(charPos.xPos, charPos.yPos)) {
            //Current character is outside the text display area; do not draw it (also interrupt the current run to avoid wrong advance width across this character)
            flushRun();
            continue;
        }

        //When the font or row changes, end the current run
        if ((runBuffer.pSkFont != charPos.pHitSkFont) || (runBuffer.nRowIndex != charPos.nRowIndex)) {
            flushRun();
        }
        if (runBuffer.glyphs.empty()) {
            //Record the run's start coordinates
            runBuffer.pSkFont = charPos.pHitSkFont;
            runBuffer.nRowIndex = charPos.nRowIndex;
            runBuffer.fX = charPos.xPos;
            runBuffer.fY = charPos.yPos;
        }
        runBuffer.glyphs.push_back(charPos.glyphId);
        runBuffer.xPos.push_back(charPos.xPos);
        charPos.bDrew = true;
    }

    //Draw cached characters
    flushRun();
    DrawSkiaText::DrawGlyphRuns(skCanvas, glyphRuns, skPaint);

    // Draw underline/strikethrough
    if ((drawParam.pFont->IsUnderline() || drawParam.pFont->IsStrikeOut()) && !rowHeights.empty()) {
        struct TextRowInfo
        {
            UiPoint ptStart;
            UiPoint ptEnd;
            bool bStartFlag = false;
            bool bEndFlag = false;
            int32_t chStartWidth = 0;
            int32_t chEndWidth = 0;
        };
        std::vector<TextRowInfo> textRowInfo;
        textRowInfo.resize(rowHeights.size());

        for (const TDrawCharPos& charPos : drawCharPos) {
            if (!charPos.bDrew) {
                continue;
            }
            ASSERT(charPos.nRowIndex <= (int32_t)textRowInfo.size());
            if (charPos.nRowIndex >= (int32_t)textRowInfo.size()) {
                continue;
            }
            TextRowInfo& textRow = textRowInfo[charPos.nRowIndex];
            if (!textRow.bStartFlag) {
                textRow.bStartFlag = true;
                textRow.ptStart.x = (int32_t)charPos.xPos;
                textRow.ptStart.y = (int32_t)(charPos.yPos + 0.5f);
                textRow.chStartWidth = charPos.chWidth;
            }
            else {
                textRow.bEndFlag = true;
                textRow.ptEnd.x = (int32_t)charPos.xPos;
                textRow.ptEnd.y = (int32_t)charPos.yPos;
                textRow.chEndWidth = charPos.chWidth;
            }
        }

        // Draw lines
        for (size_t nRowIndex = 0; nRowIndex < textRowInfo.size(); ++nRowIndex) {
            const TextRowInfo& textRow = textRowInfo[nRowIndex];
            if (!textRow.bStartFlag && !textRow.bEndFlag) {
                continue;
            }
            SkScalar left = (SkScalar)textRow.ptStart.x;
            SkScalar right = left + (SkScalar)textRow.chStartWidth;
            if (textRow.bEndFlag) {
                right = (SkScalar)textRow.ptEnd.x + (SkScalar)textRow.chEndWidth;
            }
            SkScalar width = right - left;

            SkScalar x = (SkScalar)textRow.ptStart.x;
            SkScalar y = (SkScalar)textRow.ptStart.y;
            if (textRow.bEndFlag) {
                y = ((SkScalar)textRow.ptStart.y + (SkScalar)textRow.ptEnd.y) / 2 ;
            }

            // Default fraction of the text size to use for a strike-through or underline.
            static constexpr SkScalar kLineThicknessFactor = (SK_Scalar1 / 18);
            // Fraction of the text size to raise the center of a strike-through line above
            // the baseline.
            const SkScalar kStrikeThroughOffset = (SK_Scalar1 * 65 / 252);
            // Fraction of the text size to lower an underline below the baseline.
            const SkScalar kUnderlineOffset = (SK_Scalar1 / 9);

            if (drawParam.pFont->IsStrikeOut()) {
                //Draw strikethrough
                SkScalar thickness_factor = kLineThicknessFactor;
                const SkScalar text_size = pSkFont->getSize();
                const SkScalar height = text_size * thickness_factor;
                const SkScalar top = y - text_size * kStrikeThroughOffset - height / 2;
                SkScalar x_scalar = SkIntToScalar(x);
                const SkRect r = SkRect::MakeLTRB(x_scalar, top, x_scalar + width, top + height);
                skCanvas->drawRect(r, skPaint);
            }
            if (drawParam.pFont->IsUnderline()) {
                //Draw underline
                SkScalar thickness_factor = 1.5;
                SkScalar x_scalar = SkIntToScalar(x);
                const SkScalar text_size = pSkFont->getSize();
                SkRect r = SkRect::MakeLTRB(
                    x_scalar, y + text_size * kUnderlineOffset, x_scalar + width,
                    y + (text_size *
                        (kUnderlineOffset +
                            (thickness_factor * kLineThicknessFactor))));
                skCanvas->drawRect(r, skPaint);
            }
        }
    }
}

} // namespace ui

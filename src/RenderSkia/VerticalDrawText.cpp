#include "dui/RenderSkia/VerticalDrawText.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/DrawSkiaText.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

namespace ui {

VerticalDrawText::VerticalDrawText(SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg):
    m_pSkCanvas(pSkCanvas),
    m_pSkPaint(pSkPaint),
    m_pSkPointOrg(pSkPointOrg)
{
}

bool VerticalDrawText::NeedRotateForVertical(DUTF32Char ch) const
{
    // Latin letters, digits, general symbols: need rotation
    if (
        // Uppercase letters
        (ch >= 0x41 && ch <= 0x5A) ||
        // Lowercase letters
        (ch >= 0x61 && ch <= 0x7A) ||
        // Digits
        (ch >= 0x30 && ch <= 0x39) ||
        // Basic punctuation marks (!@#$%^&*, etc.)
        (ch >= 0x21 && ch <= 0x2F) ||
        (ch >= 0x3A && ch <= 0x40) ||
        (ch >= 0x5B && ch <= 0x60) ||
        (ch >= 0x7B && ch <= 0x7E) ||
        // Half-width punctuation
        (ch >= 0xFF01 && ch <= 0xFF5E) ||
        // Other symbols (such as arrows, mathematical symbols, etc.)
        (ch >= 0x2190 && ch <= 0x21FF) ||
        (ch >= 0x2200 && ch <= 0x22FF)
        ) {
        return true; // Needs 90-degree rotation
    }

    // Other characters: no rotation by default
    return false;
}

/** Character attributes for vertical text drawing
*/
struct TVerticalChar
{
    DUTF32Char ch;
    bool bNewLine;  //Whether it is a newline character
    bool bRotate90; //This character needs to be rotated 90 degrees when drawn
    SkSize size;    //Width and height after drawing the character
    SkRect bounds;  //Bounds information after drawing the character
    const SkFont* pHitSkFont;   //Skia font actually matched when drawing this character
    SkGlyphID glyphId;          //Glyph ID used to draw this character (0 means draw a placeholder box)
};

bool VerticalDrawText::CalculateTextCharBounds(const UTF32String& textUTF32, const IFont* pFont,
                                               const SkFont* pSkFont, const SkPaint* skPaint,
                                               bool bUseFontHeight, float fFontHeight, bool bRotate90ForAscii,
                                               std::vector<TVerticalChar>& charRects) const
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
    //Rectangular bounds occupied by each character when drawn
    charRects.clear();
    charRects.reserve(textUTF32.size());

    constexpr SkScalar fMinCharSize = 0.01f;
    TVerticalChar verticalChar;
    for (DUTF32Char ch : textUTF32) {
        verticalChar.ch = ch;
        verticalChar.pHitSkFont = pSkFont;
        verticalChar.glyphId = 0;
        if (ch == L'\n') {
            //Newline character
            verticalChar.bNewLine = true;
            verticalChar.bRotate90 = false;
            verticalChar.size = SkSize();
            verticalChar.bounds = SkRect();
            charRects.push_back(verticalChar);
        }
        else {
            verticalChar.bNewLine = false;
            verticalChar.bRotate90 = false;
            const SkFont* pHitSkFont = pSkFont;
            SkGlyphID glyphId = 0;
            SkScalar fTextWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, &verticalChar.bounds,//For italic characters, this width includes the overhang width
                                                                skPaint, pFont, true, &pHitSkFont, &glyphId);
            if ((fTextWidth < fMinCharSize) || (verticalChar.bounds.width() < fMinCharSize) || (verticalChar.bounds.height() < fMinCharSize)) {
                //Whitespace or invisible character (display area determined using a lowercase letter)
                if (fTextWidth > fMinCharSize) {
                    int32_t nTextWidth = (int32_t)(ceilf(fTextWidth) + 0.5f);
                    verticalChar.bounds = SkRect::MakeIWH(nTextWidth, nTextWidth);
                }
                else {
                    ch = DrawSkiaText::GetMeasureDefaultChar();
                    fTextWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, &verticalChar.bounds,//For italic characters, this width includes the overhang width
                                                                skPaint, pFont, true);
                    if ((glyphId == 0) && !iswspace((wchar_t)verticalChar.ch)) {
                        //No font supports this character: draw a placeholder box from the primary font
                        //If the glyph exists but bounds is empty (such as variation selectors or combining marks), keep the original glyph; it is invisible after drawing
                        pHitSkFont = pSkFont;
                    }
                }
                //Use the font's actual height as the character height
                verticalChar.size = SkSize::Make(std::max(fTextWidth, verticalChar.bounds.width()), verticalChar.bounds.height()); // Use actual height
            }
            else if (bUseFontHeight) {
                //Use the font height as the character height so all characters have equal height
                verticalChar.size = SkSize::Make(std::max(fTextWidth, verticalChar.bounds.width()), (SkScalar)fFontHeight);
            }
            else {
                //Use the font's actual height as the character height
                verticalChar.size = SkSize::Make(std::max(fTextWidth, verticalChar.bounds.width()), verticalChar.bounds.height()); // Use actual height
            }
            verticalChar.pHitSkFont = pHitSkFont;
            verticalChar.glyphId = glyphId;
            if (bRotate90ForAscii && NeedRotateForVertical(verticalChar.ch)) {
                verticalChar.bRotate90 = true;
                std::swap(verticalChar.size.fHeight, verticalChar.size.fWidth);
            }
            charRects.push_back(verticalChar);
        }
    }
    ASSERT(charRects.size() == textUTF32.size());
    return (charRects.size() == textUTF32.size());
}

SkRect VerticalDrawText::CalculateVerticalTextBounds(const std::vector<TVerticalChar>& charRects, int32_t height, bool bSingleLineMode,
                                                     float fSpacingMul, float fSpacingAdd, float fLetterSpacing,
                                                     float fDefaultCharWidth, float fDefaultCharHeight,
                                                     std::vector<std::vector<int32_t>>* pColumnRows,
                                                     std::vector<float>* pColumnWidths,
                                                     std::vector<float>* pColumnHeights) const
{
    if (charRects.empty()) {
        return SkRect::MakeEmpty();
    }
    if (height <= 0) {
        height = INT32_MAX; // Treat as infinite height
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

    std::vector<std::vector<int32_t>> columnRows;   // Index of each character per column and row in the charRects container
    std::vector<float> columnHeights;  //Returns the column height for each column

    float currentY = 0.0f;       // Y start position of the current row (drawn top to bottom)
    float maxY = 0.0f;           // Maximum Y coordinate value

    // Row/column counting (starts at 0, matching vector indexes)
    int32_t currentColumn = 0;   // Current column index (0-based)
 
    bool bNextRow = false; // Marks whether to wrap to a new column
    const int32_t nCharCount = (int32_t)charRects.size();
    for (int32_t nCharIndex = 0; nCharIndex < nCharCount; ++nCharIndex) {
        const TVerticalChar& verticalChar = charRects[nCharIndex];

        // Handle line break
        if (!bSingleLineMode && (verticalChar.bNewLine || bNextRow)) {
            // Wrap to a new column on the left
            currentY = 0.0f;
            currentColumn++;            // Column index + 1
            columnRows.emplace_back();  // Add a new column
            columnHeights.emplace_back(fDefaultCharHeight); //Column height; add 1 column

            bNextRow = false;
            if (verticalChar.bNewLine) {
                continue;
            }
        }

        // Calculate the actual drawing position of the character
        float charTop = currentY;
        float charBottom = charTop + verticalChar.size.height();

        // Record the row and column index of the current character
        while (columnRows.size() <= (size_t)currentColumn) {
            columnRows.emplace_back(); // Automatically add a column if there are not enough
        }
        // Add the current character index to the current row of the current column
        columnRows[currentColumn].push_back(nCharIndex);

        // Record the current column height
        while (columnHeights.size() <= (size_t)currentColumn) {
            columnHeights.emplace_back(fDefaultCharHeight); // Automatically add a column if there are not enough
        }
        float& currentColumnHeight = columnHeights[currentColumn];
        currentColumnHeight = std::max(currentColumnHeight, charBottom);

        // Record the maximum Y coordinate of characters
        maxY = std::max(maxY, charBottom);

        // Calculate the Y position of the next character (bottom of the current character)
        float nextY = charBottom;

        // Add letter spacing (vertical)
        nextY += fLetterSpacing;

        // Marks whether to wrap to a new column
        if (!bSingleLineMode) {
            bNextRow = nextY > height ? true : false;
            if (!bNextRow && (nCharIndex < (nCharCount - 1))) {
                // Check whether the next character can be drawn; if not, wrap to a new line
                const TVerticalChar& nextVerticalChar = charRects[nCharIndex + 1];
                if (nextVerticalChar.size.height() > 0) {
                    if ((nextY + (nextVerticalChar.size.height() * 0.75f)) > height) {
                        bNextRow = true;
                    }
                }
            }
        }
        if (!bNextRow) {
            // No wrap: update Y position and row index
            currentY = nextY;
        }
    }

    //No valid data
    if (columnRows.empty()) {
        return SkRect::MakeEmpty();
    }

    //Calculate the width of each column
    std::vector<float> columnWidths;  //Returns the column width for each column
    columnWidths.resize(columnRows.size());

    const size_t nColumnCount = columnRows.size();
    for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
        const std::vector<int32_t>& row = columnRows[nColumnIndex];
        SkScalar columnWidth = 0;
        const size_t nRowCount = row.size();
        for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
            const size_t nCharIndex = (size_t)row[nRowIndex];
            ASSERT(nCharIndex < charRects.size());
            if (nCharIndex < charRects.size()) {
                //Draw one character
                const TVerticalChar& verticalChar = charRects[nCharIndex];
                SkScalar nWidthDiff = 0;
                if (verticalChar.bounds.fLeft < 0) {
                    //Italic overhang on the left
                    nWidthDiff += -verticalChar.bounds.fLeft;
                }
                if (verticalChar.bounds.fRight > verticalChar.size.width()) {
                    //Italic overhang on the right
                    nWidthDiff += verticalChar.bounds.fRight - verticalChar.size.width();
                }
                columnWidth = std::max(columnWidth, verticalChar.size.width() + nWidthDiff);
            }
        }
        columnWidths[nColumnIndex] = (float)columnWidth;
    }

    //Detect empty columns containing only a newline
    const float fMinValue = 0.001f;
    float lastColumnWidth = 0;
    for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
        float& columnWidth = columnWidths[nColumnIndex];
        if (columnWidth < fMinValue) {
            if (lastColumnWidth > fMinValue) {
                columnWidth = lastColumnWidth;
            }
            else {
                for (size_t j = nColumnIndex + 1; j < nColumnCount; ++j) {
                    if (columnWidths[j] > fMinValue) {
                        columnWidth = columnWidths[j];
                        break;
                    }
                }
            }
        }
        else {
            lastColumnWidth = columnWidth;
        }
    }

    //If all columns are empty, recalculate (fallback handling)
    for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
        float& columnWidth = columnWidths[nColumnIndex];
        if (columnWidth < fMinValue) {
            columnWidth = fDefaultCharWidth;
        }
    }

    // Calculate total width
    SkScalar maxX = 0;
    for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
        float fWidth = columnWidths[nColumnIndex];
        if (nColumnIndex != 0) {
            fWidth = fWidth * fSpacingMul + fSpacingAdd;
        }
        maxX += fWidth;
    }
    maxY = std::max(maxY, fDefaultCharHeight); //When there is only a newline and no other characters, the default character height is needed

    if (pColumnRows != nullptr) {
        pColumnRows->swap(columnRows);
    }
    if (pColumnWidths != nullptr) {
        pColumnWidths->swap(columnWidths);
    }
    if (pColumnHeights != nullptr) {
        pColumnHeights->swap(columnHeights);
    }
    return SkRect::MakeWH(maxX, maxY);
}

float VerticalDrawText::CalculateDefaultCharWidth(const IFont* pFont, const SkFont* pSkFont, const SkPaint* skPaint) const
{
    if ((pSkFont == nullptr) || (skPaint == nullptr)) {
        return 0;
    }
    DUTF32Char ch = DrawSkiaText::GetMeasureDefaultChar();
    SkRect bounds;
    SkScalar fCharWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, &bounds,//For italic characters, this width includes the overhang width
                                                        skPaint, pFont, true);

    SkScalar nWidthDiff = 0;
    if (bounds.fLeft < 0) {
        //Italic overhang on the left
        nWidthDiff += -bounds.fLeft;
    }
    if (bounds.fRight > fCharWidth) {
        //Italic overhang on the right
        nWidthDiff += bounds.fRight - fCharWidth;
    }
    fCharWidth += nWidthDiff;
    return fCharWidth;
}

UiRect VerticalDrawText::MeasureString(const std::string& strText, const MeasureStringParam& measureParam)
{
    //The measure process does not use a canvas; the canvas may be nullptr (pure measurement scenario without a surface)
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

    //Drawing property setup
    SkPaint skPaint = *m_pSkPaint;

    bool bSingleLineMode = (measureParam.uFormat & DrawStringFormat::TEXT_SINGLELINE) != 0;

    // Calculate font height
    SkFontMetrics fontMetrics;
    const SkScalar fFontHeight = pSkFont->getMetrics(&fontMetrics);
    ASSERT(fFontHeight > 0);
    if (fFontHeight <= 0) {
        return UiRect();
    }

    //Draw text always uses UTF-32 encoding
    UTF32String textUTF32;
    DrawSkiaText::GetDrawStringUTF32(strText, bSingleLineMode, textUTF32);

    std::vector<TVerticalChar> charRects;
    charRects.reserve(textUTF32.size());
    if (!CalculateTextCharBounds(textUTF32, measureParam.pFont, pSkFont, &skPaint,
                                 measureParam.bUseFontHeight, (float)fFontHeight,
                                 measureParam.bRotate90ForAscii, charRects)) {
        return UiRect();
    }
    ASSERT(charRects.size() == textUTF32.size());
    if (charRects.size() != textUTF32.size()) {
        return UiRect();
    }

    //Width of the default character
    float fDefaultCharWidth = CalculateDefaultCharWidth(measureParam.pFont, pSkFont, &skPaint);
    SkRect skTextBounds = CalculateVerticalTextBounds(charRects, measureParam.limitHeight, bSingleLineMode,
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

void VerticalDrawText::DrawString(const std::string& strText, const DrawStringParam& drawParam)
{
    // Note: vertical text drawing does not support the following features
    // 1. Text style: DrawStringFormat::TEXT_PATH_ELLIPSIS is not supported; handled as DrawStringFormat::TEXT_END_ELLIPSIS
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

    // Set drawing properties
    SkPaint skPaint = *m_pSkPaint;
    //Multiply the color's own alpha by the overlay transparency (uFade no longer overrides the color's alpha)
    const uint8_t uTextAlpha = (uint8_t)(((uint32_t)drawParam.dwTextColor.GetA() * (uint32_t)drawParam.uFade + 127) / 255);
    skPaint.setARGB(uTextAlpha, drawParam.dwTextColor.GetR(),
                    drawParam.dwTextColor.GetG(), drawParam.dwTextColor.GetB());

    //Drawing area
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

    // Column spacing setup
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

    //Draw text always uses UTF-32 encoding
    UTF32String textUTF32;
    DrawSkiaText::GetDrawStringUTF32(strText, bSingleLineMode, textUTF32);

    std::vector<TVerticalChar> charRects;
    charRects.reserve(textUTF32.size());
    if (!CalculateTextCharBounds(textUTF32, drawParam.pFont, pSkFont, &skPaint,
                                 drawParam.bUseFontHeight, (float)fFontHeight,
                                 drawParam.bRotate90ForAscii, charRects)) {
        return;
    }
    ASSERT(charRects.size() == textUTF32.size());
    if (charRects.size() != textUTF32.size()) {
        return;
    }

    // Default character width
    float fDefaultCharWidth = CalculateDefaultCharWidth(drawParam.pFont, pSkFont, &skPaint);

    std::vector<std::vector<int32_t>> columnRows;
    std::vector<float> columnWidths;
    std::vector<float> columnHeights;
    columnRows.reserve(charRects.size());
    columnWidths.reserve(charRects.size());
    columnHeights.reserve(charRects.size());
    SkRect skTextBounds = CalculateVerticalTextBounds(charRects, drawParam.textRect.Height(), bSingleLineMode,
                                                      fSpacingMul, fSpacingAdd, fLetterSpacing,
                                                      fDefaultCharWidth, fFontHeight,
                                                      &columnRows, &columnWidths, &columnHeights);

    ASSERT(columnRows.size() == columnWidths.size());
    if (columnRows.size() != columnWidths.size()) {
        return;
    }

    //Record each character's drawing position; alignment still needs to be handled later
    struct TDrawCharPos
    {
        DUTF32Char ch = 0;          //Character
        bool bRotate90 = false;     //Whether 90-degree rotated drawing is needed
        bool bDrew = false;         //Whether the character has been drawn (used for drawing strikethrough and underline)
        int32_t nColumnIndex = 0;   //Column index
        int32_t nRowIndex = 0;      //Row index
        SkScalar xPos = 0;          //X coordinate when drawing
        SkScalar yPos = 0;          //Y coordinate when drawing
        int32_t chHeight = 0;       //Character height (used for drawing strikethrough and underline)
        const SkFont* pHitSkFont = nullptr; //Skia font actually matched when drawing this character
        SkGlyphID glyphId = 0;      //Glyph ID used to draw this character (0 means draw a placeholder box)
    };
    std::vector<TDrawCharPos> drawCharPos;
    drawCharPos.reserve(charRects.size());

    //Number of characters in each column
    std::vector<int32_t> columnRowCount;
    columnRowCount.resize(columnRows.size(), 0);

    //Start drawing text (column by column, character by character)
    SkScalar xPos = rcSkDest.right();
    const size_t nColumnCount = columnRows.size();
    for (size_t nColumnIndex = 0; nColumnIndex < nColumnCount; ++nColumnIndex) {
        float fColumnWidth = columnWidths[nColumnIndex]; //Column width (already precomputed)
        SkScalar yPos = rcSkDest.top();
        const std::vector<int32_t>& row = columnRows[nColumnIndex];
        const size_t nRowCount = row.size();
        columnRowCount[nColumnIndex] = (int32_t)nRowCount; //Record how many characters are in each column
        for (size_t nRowIndex = 0; nRowIndex < nRowCount; ++nRowIndex) {
            const size_t nCharIndex = (size_t)row[nRowIndex];
            ASSERT(nCharIndex < charRects.size());
            if (nCharIndex >= charRects.size()) {
                continue;
            }
            //Draw one character
            TDrawCharPos& charPos = drawCharPos.emplace_back(); //Add a new character
            const TVerticalChar& verticalChar = charRects[nCharIndex];
                
            //Record the character's drawing position; draw after handling alignment
            charPos.ch = verticalChar.ch;
            charPos.nColumnIndex = (int32_t)nColumnIndex;
            charPos.nRowIndex = (int32_t)nRowIndex;
            charPos.bRotate90 = verticalChar.bRotate90;
            charPos.chHeight = (int32_t)verticalChar.size.height();
            charPos.pHitSkFont = verticalChar.pHitSkFont;
            charPos.glyphId = verticalChar.glyphId;

            if (charPos.bRotate90) { // this character needs 90-degree rotated drawing
                charPos.xPos = xPos + fontMetrics.fAscent / fFontHeight * fColumnWidth;
                charPos.yPos = yPos;
            }
            else { //Draw the character normally

                //Actual width occupied by the character (including overhang)
                SkScalar fCharWidth = verticalChar.size.width();
                SkScalar nWidthDiff = 0;
                if (verticalChar.bounds.fLeft < 0) {
                    //Italic overhang on the left
                    nWidthDiff += -verticalChar.bounds.fLeft;
                }
                if (verticalChar.bounds.fRight > fCharWidth) {
                    //Italic overhang on the right
                    nWidthDiff += verticalChar.bounds.fRight - fCharWidth;
                }
                fCharWidth += nWidthDiff;

                //Character alignment within the same column: choose one of three (center alignment best fits the current logic, because the overhanging fLeft and fRight values are included when calculating character width)
                //charPos.xPos = xPos - fCharWidth;                     //Right-align the character in the column
                //charPos.xPos = xPos - fColumnWidth;                   //Left-align
                charPos.xPos = xPos - (fColumnWidth + fCharWidth) / 2;  //Center-align

                if (verticalChar.bounds.fLeft < 0) {
                    charPos.xPos += -verticalChar.bounds.fLeft; //The font's left edge is left of the base point, so the base point needs to be shifted
                }
                if (drawParam.bUseFontHeight) {
                    //All fonts have equal height
                    charPos.yPos = yPos - fontMetrics.fAscent;
                }
                else {
                    //Use actual height
                    charPos.yPos = yPos - verticalChar.bounds.top();
                }
            }

            //Update the Y coordinate of the next character (with vertical letter spacing)
            yPos += (verticalChar.size.height() + fLetterSpacing); //Use the height determined during estimation for the font height
        }

        //Coordinate of the next column, with line spacing
        xPos -= (fColumnWidth * fSpacingMul + fSpacingAdd);
    }

    //Horizontal alignment: align all drawn content as a whole
    int32_t textBoundWidth = SkScalarTruncToInt(skTextBounds.width() + 0.5f);
    if (textBoundWidth < drawParam.textRect.Width()) {
        int32_t nOffsetX = 0;
        if (drawParam.uFormat & DrawStringFormat::TEXT_HCENTER) {
            //Horizontal alignment: center (shift left)
            nOffsetX = -(drawParam.textRect.Width() - textBoundWidth) / 2;
        }
        else if (drawParam.uFormat & DrawStringFormat::TEXT_LEFT) {
            //Horizontal alignment: left (shift left)
            nOffsetX = -(drawParam.textRect.Width() - textBoundWidth);
        }
        else {
            //Horizontal alignment: right (default, no adjustment)
            nOffsetX = 0;
        }
        if (nOffsetX != 0) {
            for (TDrawCharPos& charPos : drawCharPos) {
                charPos.xPos += nOffsetX;
            }
        }
    }

    //Vertical alignment: align by the actual occupied area of each column
    std::vector<float> columnOffsets;    
    if (drawParam.uFormat & DrawStringFormat::TEXT_VCENTER) {
        //Vertical alignment: center
        columnOffsets.resize(columnHeights.size(), 0.0f);
        int32_t textRectHeight = drawParam.textRect.Height();
        for (size_t nColumnIndex = 0; nColumnIndex < columnHeights.size(); ++nColumnIndex) {
            if (columnHeights[nColumnIndex] < textRectHeight) {
                columnOffsets[nColumnIndex] = (textRectHeight - columnHeights[nColumnIndex]) / 2;
            }
        }
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_BOTTOM) {
        //Vertical alignment: bottom
        columnOffsets.resize(columnHeights.size(), 0.0f);
        int32_t textRectHeight = drawParam.textRect.Height();
        for (size_t nColumnIndex = 0; nColumnIndex < columnHeights.size(); ++nColumnIndex) {
            if (columnHeights[nColumnIndex] < textRectHeight) {
                columnOffsets[nColumnIndex] = (textRectHeight - columnHeights[nColumnIndex]);
            }
        }
    }
    else if (drawParam.uFormat & DrawStringFormat::TEXT_VJUSTIFY) {
        //Vertical alignment: justify
        ASSERT(columnRowCount.size() == columnHeights.size());
        if (!columnRowCount.empty() && columnRowCount.size() == columnHeights.size()) {
            std::vector<std::vector<float>> columnRowOffsets; //Offset of each character
            columnRowOffsets.resize(columnHeights.size());

            int32_t textRectHeight = drawParam.textRect.Height();
            for (size_t nColumnIndex = 0; nColumnIndex < columnHeights.size(); ++nColumnIndex) {
                const int32_t nRowCount = columnRowCount[nColumnIndex];
                // Calculate the offset of each character
                columnRowOffsets[nColumnIndex].resize(nRowCount, 0.0f);

                if (nRowCount < 2) {
                    //Fewer than 2 characters in this column; no justification needed
                    continue;
                }

                if (columnHeights[nColumnIndex] < textRectHeight) {
                    float fOffsetTotal = (textRectHeight - columnHeights[nColumnIndex]); //Total offset
                    float fOffset = fOffsetTotal / (nRowCount - 1); //Offset per character

                    for (int32_t nRow = 0; nRow < nRowCount; ++nRow) {
                        columnRowOffsets[nColumnIndex][nRow] = fOffset * nRow;
                    }
                }
            }

            //Set the vertical offset for each character
            const int32_t nOffsetColumnCount = (int32_t)columnRowOffsets.size();
            for (TDrawCharPos& charPos : drawCharPos) {
                ASSERT(charPos.nColumnIndex < nOffsetColumnCount);
                if (charPos.nColumnIndex < nOffsetColumnCount) {
                    const std::vector<float>& rowOffsets = columnRowOffsets[charPos.nColumnIndex];
                    ASSERT(charPos.nRowIndex < (int32_t)rowOffsets.size());
                    if (charPos.nRowIndex < (int32_t)rowOffsets.size()) {
                        charPos.yPos += rowOffsets[charPos.nRowIndex];
                    }
                }
            }
        }
    }
    else {
        //Vertical alignment: top (default, no adjustment)
    }
    if (columnOffsets.size() == columnHeights.size()) {
        const size_t nOffsetCount = columnOffsets.size();
        for (TDrawCharPos& charPos : drawCharPos) {
            if (charPos.nColumnIndex < (int32_t)nOffsetCount) {
                charPos.yPos += columnOffsets[charPos.nColumnIndex];
            }
        }
    }

    //Draw each character
    
    //Expand the range a little to avoid false negatives preventing characters from being drawn
    SkRect skTextRect = rcSkDest;
    skTextRect.fLeft -= fFontHeight;
    skTextRect.fRight += fFontHeight;
    skTextRect.fTop -= fFontHeight;
    skTextRect.fBottom += fFontHeight;

    bool bNeedEllipsis = false;
    if ((drawParam.uFormat & TEXT_PATH_ELLIPSIS) || (drawParam.uFormat & TEXT_END_ELLIPSIS)) {
        //If the drawing area is insufficient, append "..." at the end to omit part of the text (TEXT_PATH_ELLIPSIS is not supported; handled as TEXT_END_ELLIPSIS)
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
    // Batch draw by run: merge consecutive characters hitting the same font, same column, and same rotation property into one run to reduce draw calls
    TextGlyphRunList glyphRuns;
    struct TDrawRunBuffer
    {
        const SkFont* pSkFont = nullptr;   //Font of the current run
        int32_t nColumnIndex = -1;         //Column of the current run
        bool bRotate90 = false;            //Whether the current run is drawn rotated 90 degrees
        SkScalar fX = 0;                   //Run start X coordinate (drawing position of the first glyph)
        SkScalar fY = 0;                   //Run baseline Y coordinate
        FastVector<SkGlyphID> glyphs;      //Glyph IDs
        FastVector<SkScalar> xPos;         //Drawing X coordinate for each glyph (absolute coordinate)
        FastVector<SkScalar> yPos;         //Drawing Y coordinate for each glyph (absolute coordinate)

        void Clear()
        {
            pSkFont = nullptr;
            nColumnIndex = -1;
            bRotate90 = false;
            glyphs.clear();
            xPos.clear();
            yPos.clear();
        }
    };
    TDrawRunBuffer runBuffer;
    //End the current run and add it to the pending draw list
    auto flushRun = [&]() {
        const size_t nGlyphCount = runBuffer.glyphs.size();
        if ((runBuffer.pSkFont != nullptr) && (nGlyphCount > 0)) {
            if (runBuffer.bRotate90) {
                //Rotated 90-degree drawing: rotate around the run start point; advance width uses the Y-coordinate difference of adjacent characters
                glyphRuns.BeginRun(nullptr, runBuffer.pSkFont, runBuffer.fX, runBuffer.fY, true, false);
                for (size_t nIndex = 0; nIndex < nGlyphCount; ++nIndex) {
                    SkScalar fAdvance = (nIndex + 1 < nGlyphCount) ? (runBuffer.yPos[nIndex + 1] - runBuffer.yPos[nIndex]) : 0;
                    glyphRuns.AddGlyph(runBuffer.glyphs[nIndex], fAdvance);
                }
            }
            else {
                //Normal drawing: each glyph uses an offset relative to the run start (with vertical justification, glyph X and Y coordinates may both change)
                glyphRuns.BeginRun(nullptr, runBuffer.pSkFont, runBuffer.fX, runBuffer.fY, false, true);
                for (size_t nIndex = 0; nIndex < nGlyphCount; ++nIndex) {
                    SkPoint offset = SkPoint::Make(runBuffer.xPos[nIndex] - runBuffer.fX,
                                                   runBuffer.yPos[nIndex] - runBuffer.fY);
                    glyphRuns.AddGlyph(runBuffer.glyphs[nIndex], 0, offset);
                }
            }
            glyphRuns.EndRun();
        }
        runBuffer.Clear();
    };

    const size_t drawCharCount = drawCharPos.size();
    for (size_t charIndex = 0; charIndex < drawCharCount; ++charIndex) {
        TDrawCharPos& charPos = drawCharPos[charIndex];
        if (bSingleLineMode && charPos.nColumnIndex != 0) {
            //Single-line mode: draw only one column
            break;
        }

        if (bNeedEllipsis && (charIndex < (drawCharCount - 1))) {// Logic for whether to draw "..."
            //Check whether the next character is out of bounds (vertical)
            float fColumnWidth = 0;
            if (charPos.nColumnIndex < (int32_t)columnWidths.size()) {
                fColumnWidth = columnWidths[charPos.nColumnIndex]; //Column width
            }
            bool bNeedDrawEllipsis = false;
            const TDrawCharPos& nextCharPos = drawCharPos[charIndex + 1];
            if (nextCharPos.nColumnIndex == charPos.nColumnIndex) {
                SkScalar yPos = nextCharPos.yPos;
                if (nextCharPos.bRotate90) {
                    yPos += nextCharPos.chHeight;
                }                
                if ((yPos > (SkScalar)rcSkDest.fBottom) &&
                    (bSingleLineMode || (charPos.xPos - fColumnWidth) < (SkScalar)rcSkDest.fLeft)) {
                    //The next character can no longer be shown
                    bNeedDrawEllipsis = true;
                }
            }
            else if (!bSingleLineMode && (charPos.xPos - fColumnWidth) < (SkScalar)rcSkDest.fLeft) {
                //Data in other columns on the left can no longer be shown
                bNeedDrawEllipsis = true;
            }
            if (bNeedDrawEllipsis) {
                //Draw cached characters first, then the ellipsis, ensuring the drawing order matches character-by-character drawing
                flushRun();
                DrawSkiaText::DrawGlyphRuns(skCanvas, glyphRuns, skPaint);
                glyphRuns.Clear();

                //Character out of bounds: draw "..."
                std::string ellipsis = "...";
                skCanvas->save();
                skCanvas->translate(charPos.xPos, charPos.bRotate90 ? charPos.yPos : charPos.yPos - charPos.chHeight / 2);
                skCanvas->rotate(90);
                skCanvas->drawSimpleText(ellipsis.data(), ellipsis.size(), SkTextEncoding::kUTF8,
                                         0, -fColumnWidth / 5,
                                         *pSkFont, skPaint);
                skCanvas->restore();

                //Stop drawing after going out of bounds
                break;
            }
        }

        if (!skTextRect.contains(charPos.xPos, charPos.yPos)) {
            //The current character is not within the text display area; do not draw it (also end the current run to avoid incorrect offsets across this character)
            flushRun();
            continue;
        }

        //End the current run when font, column, or rotation property changes
        if ((runBuffer.pSkFont != charPos.pHitSkFont) || (runBuffer.nColumnIndex != charPos.nColumnIndex) ||
            (runBuffer.bRotate90 != charPos.bRotate90)) {
            flushRun();
        }
        if (runBuffer.glyphs.empty()) {
            //Record the run start coordinates
            runBuffer.pSkFont = charPos.pHitSkFont;
            runBuffer.nColumnIndex = charPos.nColumnIndex;
            runBuffer.bRotate90 = charPos.bRotate90;
            runBuffer.fX = charPos.xPos;
            runBuffer.fY = charPos.yPos;
        }
        runBuffer.glyphs.push_back(charPos.glyphId);
        runBuffer.xPos.push_back(charPos.xPos);
        runBuffer.yPos.push_back(charPos.yPos);
        charPos.bDrew = true;
    }

    //Draw cached characters
    flushRun();
    DrawSkiaText::DrawGlyphRuns(skCanvas, glyphRuns, skPaint);

    //Draw underline / strikethrough
    if ((drawParam.pFont->IsUnderline() || drawParam.pFont->IsStrikeOut()) && !columnWidths.empty()) {
        struct TextColumnInfo
        {
            UiPoint ptStart;
            UiPoint ptEnd;
            bool bStartRotate90 = false;
            bool bEndRotate90 = false;
            bool bStartFlag = false;
            bool bEndFlag = false;
            int32_t chStartHeight = 0;
            int32_t chEndHeight = 0;
        };
        std::vector<TextColumnInfo> textColumnInfo;
        textColumnInfo.resize(columnWidths.size());
        for (const TDrawCharPos& charPos : drawCharPos) {
            if (!charPos.bDrew) {
                continue;
            }
            ASSERT(charPos.nColumnIndex < (int32_t)textColumnInfo.size());
            if (charPos.nColumnIndex >= (int32_t)textColumnInfo.size()) {
                continue;
            }
            TextColumnInfo& textColumn = textColumnInfo[charPos.nColumnIndex];
            if (!textColumn.bStartFlag) {
                textColumn.bStartRotate90 = charPos.bRotate90;
                textColumn.bStartFlag = true;
                textColumn.ptStart.x = (int32_t)charPos.xPos;
                textColumn.ptStart.y = (int32_t)(charPos.yPos + 0.5f);
                textColumn.chStartHeight = charPos.chHeight;
            }
            else {
                textColumn.bEndRotate90 = charPos.bRotate90;
                textColumn.bEndFlag = true;
                textColumn.ptEnd.x = (int32_t)charPos.xPos;
                textColumn.ptEnd.y = (int32_t)charPos.yPos;
                textColumn.chEndHeight = charPos.chHeight;
            }
        }

        // Draw lines
        for (size_t nColumnIndex = 0; nColumnIndex < textColumnInfo.size(); ++nColumnIndex) {
            const TextColumnInfo& textColumn = textColumnInfo[nColumnIndex];
            if (!textColumn.bStartFlag && !textColumn.bEndFlag) {
                continue;
            }

            // Default fraction of the text size to use for a strike-through or underline.
            static constexpr SkScalar kLineThicknessFactor = (SK_Scalar1 / 18);

            SkScalar top = (SkScalar)textColumn.ptStart.y;
            SkScalar x_scalar = SkIntToScalar(textColumn.ptStart.x);
            if (textColumn.bEndFlag) {
                x_scalar = (SkIntToScalar(textColumn.ptStart.x) + SkIntToScalar(textColumn.ptEnd.x)) / 2;
            }
            if (!textColumn.bStartRotate90) {
                top -= textColumn.chStartHeight;
            }
            else {
                top += fFontHeight * 1 / 9;
            }
            if (top <= rcSkDest.fTop) {
                top = rcSkDest.fTop + fFontHeight * 1 / 9;
            }

            SkScalar height = (SkScalar)textColumn.chStartHeight;
            if (textColumn.bEndFlag) {
                height = (SkScalar)(textColumn.ptEnd.y - textColumn.ptStart.y + textColumn.chEndHeight * 4 / 5);
                if (textColumn.bStartRotate90) {
                    height -= fFontHeight * 4 / 5;
                }
            }

            if (drawParam.pFont->IsStrikeOut()) {
                //Strikethrough
                const SkScalar width = pSkFont->getSize() * kLineThicknessFactor;

                const float fColumnWidth = columnWidths[nColumnIndex];
                const SkScalar xOffset = fColumnWidth * 2 / 5;

                const SkRect r = SkRect::MakeLTRB(x_scalar + xOffset, top, x_scalar + xOffset + width, top + height);
                skCanvas->drawRect(r, skPaint);

            }
            if (drawParam.pFont->IsUnderline()) {
                //Underline
                const SkScalar width = pSkFont->getSize() * kLineThicknessFactor * 1.5f;

                const SkRect r = SkRect::MakeLTRB(x_scalar, top, x_scalar + width, top + height);
                skCanvas->drawRect(r, skPaint);
            }            
        }
    }
}

} // namespace ui

/*
 * Copyright 2006 The Android Open Source Project
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#ifndef UI_RENDER_SKIA_SK_TEXT_BOX_H_
#define UI_RENDER_SKIA_SK_TEXT_BOX_H_

#include "dui/RenderSkia/DrawSkiaText.h"

// Source of the original file: skia/chrome_67/include/utils/SkTextBox.h
// Modified from the original file to be compatible with the latest Skia code (2023-06-25)
// The original file was removed after Chrome 68.

namespace ui
{

/** SkTextBox text layout class
 *
 * SkTextBox is a helper class for drawing single-line or multi-line text within a rectangular area.
 * The text box is positioned and clipped by its drawing area (Frame).
 * The margin rectangle controls where the text is drawn relative to the drawing area.
 * Line breaks occur inside the margin rectangle.
 *
 * Spacing is a linear equation used to calculate the distance between text lines.
 * Spacing consists of two scalars: mul (multiplier) and add (addition),
 * The line spacing formula is: spacing = font.getSize() * mul + add
 */
class SkTextBox
{
public:
    SkTextBox();

public:
    /** Get the line break mode
     * @return Line break mode
     */
    TextBoxLineMode GetLineMode() const { return m_lineMode; }

    /** Set the line break mode
     * @param [in] lineMode Line break mode
     */
    void SetLineMode(TextBoxLineMode lineMode);

    /** Vertical text alignment
    */
    enum SpacingAlign {
        kStart_SpacingAlign,     //Top-aligned, equivalent to: top alignment (default)
        kCenter_SpacingAlign,    //Center-aligned, equivalent to: vcenter alignment
        kEnd_SpacingAlign,       //Bottom-aligned, equivalent to: bottom alignment

        kSpacingAlignCount
    };

    /** Get the vertical alignment
     * @return Vertical alignment
     */
    SpacingAlign GetSpacingAlign() const { return (SpacingAlign)m_spacingAlign; }

    /** Set the vertical alignment
     * @param [in] align Vertical alignment
     */
    void SetSpacingAlign(SpacingAlign align);

    /** Horizontal text alignment
    */
    enum TextAlign {
        kLeft_Align,     //Left-aligned (default)
        kCenter_Align,   //Center-aligned
        kRight_Align,    //Right-aligned

        kAlignCount
    };

    /** Get the horizontal alignment
     * @return Horizontal alignment
     */
    TextAlign GetTextAlign() const { return (TextAlign)m_textAlign; }

    /** Set the horizontal alignment
     * @param [in] align Horizontal alignment
     */
    void SetTextAlign(TextAlign align);

    /** Get ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis at the end
     * @return true: ellipsis mode enabled; false: disabled
     */
    bool GetEndEllipsis() const { return m_endEllipsis; };

    /** Set ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis at the end
     * @param [in] bEndEllipsis true: ellipsis mode enabled; false: disabled
     */
    void SetEndEllipsis(bool bEndEllipsis);

    /** Get path ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis in place of part of the text
     * @return true: path ellipsis mode enabled; false: disabled
     * @note Single-line text mode only; multi-line text mode does not support this property.
     *       If the string contains a backslash (\\) or forward slash (/) character, keep as much text as possible after the last separator.
     */
    bool GetPathEllipsis() const { return m_pathEllipsis; };

    /** Set path ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis in place of part of the text
     * @param [in] bPathEllipsis true: path ellipsis mode enabled; false: disabled
     * @note Single-line text mode only; multi-line text mode does not support this property.
     *       If the string contains a backslash (\\) or forward slash (/) character, keep as much text as possible after the last separator.
     */
    void SetPathEllipsis(bool bPathEllipsis);

    /** Get the underline property
     * @return true: underline enabled; false: disabled
     */
    bool GetUnderline() const { return m_underline; }

    /** Set the underline property
     * @param [in] bUnderline true: underline enabled; false: disabled
     */
    void SetUnderline(bool bUnderline);

    /** Get the strikethrough property
     * @return true: strikethrough enabled; false: disabled
     */
    bool GetStrikeOut() const { return m_strikeOut; }

    /** Set the strikethrough property
     * @param [in] bStrikeOut true: strikethrough enabled; false: disabled
     */
    void SetStrikeOut(bool bStrikeOut);

    /** Get the drawing area
     * @param [out] pBox Drawing area
     */
    void GetBox(SkRect* pBox) const;

    /** Set the drawing area
     * @param [in] box Drawing area
     */
    void SetBox(const SkRect& box);

    /** Set the drawing area
     * @param [in] left Left margin
     * @param [in] top Top margin
     * @param [in] right Right margin
     * @param [in] bottom Bottom margin
     */
    void SetBox(SkScalar left, SkScalar top, SkScalar right, SkScalar bottom);

    /** Get whether the Box area is clipped
     * @return true: clipping enabled; false: clipping disabled
     * @note Clipping prevents text from being drawn outside the bounds
     */
    bool GetClipBox() const { return m_clipBox; }

    /** Set whether the Box area is clipped
     * @param [in] bClipBox true: clipping enabled; false: clipping disabled
     * @note Clipping prevents text from being drawn outside the bounds
     */
    void SetClipBox(bool bClipBox);

    /** Get line spacing
     * @param [out] pMul Line spacing multiplier
     * @param [out] pAdd Line spacing addition
     * @note Actual line spacing = fontHeight * mul + add
     */
    void GetSpacing(SkScalar* pMul, SkScalar* pAdd) const;

    /** Set line spacing
     * @param [in] mul Line spacing multiplier
     * @param [in] add Line spacing addition
     * @note Actual line spacing = fontHeight * mul + add
     */
    void SetSpacing(SkScalar mul, SkScalar add);

    /** Draw text (convenience wrapper)
     * @param [in] pSkCanvas Drawing canvas
     * @param [in] textData Text data
     * @param [in] skFont Font
     * @param [in] skPaint Drawing attributes
     * @param [in] fallbackFontCreator Fallback font manager
     * @note Equivalent to the following code:
     *       SetText(textData, font, paint);
     *       Draw(canvas);
     */
    void Draw(SkCanvas* pSkCanvas,
              const SkiaTextData& textData,
              const SkFont& skFont, const SkPaint& skPaint,
              FallbackFontCreator fallbackFontCreator);

    /** Set the text to be drawn
     * @param [in] textData Text data
     * @param [in] skFont Font
     * @param [in] skPaint Drawing attributes
     * @param [in] fallbackFontCreator Fallback font manager
     */
    void SetText(const SkiaTextData& textData,
                 const SkFont& skFont, const SkPaint& skPaint,
                 FallbackFontCreator fallbackFontCreator);

    /** Perform text drawing
     * @param [in] pSkCanvas Drawing canvas
     */
    void Draw(SkCanvas* pSkCanvas);

    /** Get the line count
     * @return Line count
     */
    int32_t CountLines() const;

    /** Get the total text height
     * @return Total text height
     */
    SkScalar GetTextHeight() const;

    /** Text drawing visitor interface
     * @note Used to iterate over the drawing callback for each line of text
     */
    class Visitor {
    public:
        virtual ~Visitor() {}

        /** Process one line of text
         * @param [in] textData Drawable text data of this line
         * @param [in] x Drawing X coordinate of this line
         * @param [in] y Drawing Y coordinate of this line (baseline position)
         * @param [in] skFont Primary font
         * @param [in] skPaint Drawing attributes
         * @param [in] bHasMoreText Whether there is more text after this line
         * @param [in] bIsLastLine Whether this is the last line
         * @param [in] fallbackFontCreator Fallback font manager
         * @param [in] measureTempData Temporary variables for measurement
         * @param [in] glyphRuns Glyph run results for all lines
         * @param [in] lineLayout Layout result of this line (run range and line width)
         */
        virtual void operator()(const SkiaTextData& textData,
                                SkScalar x, SkScalar y,
                                const SkFont& skFont, const SkPaint& skPaint,
                                bool bHasMoreText, bool bIsLastLine,
                                FallbackFontCreator fallbackFontCreator,
                                MeasureTextTempData& measureTempData,
                                const TextGlyphRunList& glyphRuns,
                                const TextLineLayout& lineLayout) = 0;
    };

public:
    /** Thickness factor for drawing strikethrough/underline (relative to font size)
    */
    static constexpr SkScalar kLineThicknessFactor = (SK_Scalar1 / 18);

    /** Offset factor of the strikethrough above the baseline
     */
    static constexpr SkScalar kStrikeThroughOffset = (SK_Scalar1 * 65 / 252);

    /** Offset factor of the underline below the baseline
     */
    static constexpr SkScalar kUnderlineOffset = (SK_Scalar1 / 9);

    /** Underline thickness factor (multiple relative to strikethrough)
     */
    static constexpr SkScalar kUnderlineThicknessFactor = (SK_Scalar1 * 3 / 2);

private:
    /** Visit each line of text
     * @param [in] visitor Visitor
     * @return Y coordinate after drawing
     */
    SkScalar Visit(Visitor& visitor) const;

private:
    /** Text drawing area
     */
    SkRect m_box;

    /** Whether to clip the Box area; defaults to true
     */
    bool m_clipBox;

    /** Line spacing multiplier
     */
    SkScalar m_spacingMul;

    /** Line spacing addition
     */
    SkScalar m_spacingAdd;

    /** Line break mode
     */
    TextBoxLineMode m_lineMode;

    /** Vertical text alignment
     */
    uint8_t m_spacingAlign;

    /** Horizontal text alignment
     */
    uint8_t m_textAlign;

    /** Text data
     */
    SkiaTextData m_textData;

    /** Drawing attributes
     */
    const SkPaint* m_pPaint;

    /** Drawing font
     */
    const SkFont* m_pFont;

    /** Fallback font manager
     */
    FallbackFontCreator m_fallbackFontCreator;

    /** Ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis at the end
     */
    bool m_endEllipsis;

    /** Path ellipsis mode: when the drawing area is insufficient, automatically draw an ellipsis instead of text
     * @note If the string contains a backslash (\\) or forward slash (/) character, keep as much text as possible after the last separator.
     *       Single-line text mode only; multi-line text mode does not support this property.
     */
    bool m_pathEllipsis;

    /** Underline property
     */
    bool m_underline;

    /** Strikethrough property
     */
    bool m_strikeOut;
};

} //namespace ui

#endif //UI_RENDER_SKIA_SK_TEXT_BOX_H_

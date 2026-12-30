#ifndef UI_RENDER_SKIA_HORIZONTAL_DRAW_TEXT_H_
#define UI_RENDER_SKIA_HORIZONTAL_DRAW_TEXT_H_

#include "dui/Render/IRender.h"

// Forward declarations of Skia-related classes
class SkCanvas;
class SkPaint;
struct SkRect;
class SkFont;
struct SkPoint;
enum class SkTextEncoding;

namespace ui
{
/** Character attributes for horizontal text drawing
*/
struct THorizontalChar;

/** Implementation wrapper for horizontal text drawing (left to right, top to bottom)
*/
class HorizontalDrawText
{
public:
    HorizontalDrawText(SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg);
    HorizontalDrawText(const HorizontalDrawText& r) = delete;
    HorizontalDrawText& operator = (const HorizontalDrawText& r) = delete;
    ~HorizontalDrawText() = default;

public:
    /** Measure function for horizontal text drawing: text drawing direction is left to right, top to bottom
    * @param [in] strText Text content to measure
    * @param [in] measureParam Parameters needed for measuring
    */
    UiRect MeasureString(const std::string& strText, const MeasureStringParam& measureParam);

    /** Draw horizontal text: text drawing direction is left to right, top to bottom
    * @param [in] strText Text content to draw
    * @param [in] measureParam Parameters needed for drawing
    */
    void DrawString(const std::string& strText, const DrawStringParam& drawParam);

private:
    /** Calculate the bounding rectangle occupied by each character for drawing
    * @param [in] textUTF32 String
    * @param [in] pFont Font
    * @param [in] pSkFont Font
    * @param [in] skPaint Drawing attributes
    * @param [in] fFontHeight Font height
    * @param [out] charRects Returns the bounding rectangle occupied by each drawn character
    */
    bool CalculateTextCharBounds(const UTF32String& textUTF32, const IFont* pFont,
                                 const SkFont* pSkFont, const SkPaint* skPaint,
                                 float fFontHeight, std::vector<THorizontalChar>& charRects) const;

    /** Calculate the overall bounding rectangle of the drawing area for horizontal text (left to right, top to bottom)
     * @param [in] charRects Drawing rectangle of each character (width or height of 0 indicates a line break)
     * @param [in] width Target drawing area width
     * @param [in] bSingleLineMode true means single-line text mode, false means multi-line text mode
     * @param [in] fSpacingMul Line spacing multiplier: a multiple of the font size (the default is usually 1.0, i.e. 100% of the font size), used to adjust line spacing proportionally
     * @param [in] fSpacingAdd Additional line spacing: a fixed additional pixel value (the default is usually 0), used to add a fixed offset (pixels) on top of the proportional adjustment
     * @param [in] fLetterSpacing Horizontal spacing between characters (pixels)
     * @param [in] fDefaultCharWidth Default column width
     * @param [in] fDefaultCharHeight Default line height
     * @param [out] pColumnRows Returns the index in the charRects container for the character at each row of each column
     * @param [out] pColumnWidths Returns the width of each column
     * @param [out] pColumnHeights Returns the height of each column
     * @return The overall drawing rectangle containing all characters (SkRect)
     */
    SkRect CalculateHorizontalTextBounds(const std::vector<THorizontalChar>& charRects, int32_t width, bool bSingleLineMode,
                                         float fSpacingMul, float fSpacingAdd, float fLetterSpacing,
                                         float fDefaultCharWidth, float fDefaultCharHeight,
                                         std::vector<std::vector<int32_t>>* pRowColumns,
                                         std::vector<float>* pRowHeights,
                                         std::vector<float>* pRowWidths) const;

    /** Calculate the width of the default character (used for width calculation of empty lines)
    */
    float CalculateDefaultCharWidth(const IFont* pFont, const SkFont* pSkFont, const SkPaint* skPaint) const;

private:
    /** Canvas for drawing
    */
    SkCanvas* m_pSkCanvas;

    /** Drawing attributes
    */
    SkPaint* m_pSkPaint;

    /** Origin coordinates of the view
    */
    SkPoint* m_pSkPointOrg;
};

} // namespace ui

#endif // UI_RENDER_SKIA_HORIZONTAL_DRAW_TEXT_H_

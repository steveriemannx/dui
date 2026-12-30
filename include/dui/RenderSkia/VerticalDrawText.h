#ifndef UI_RENDER_SKIA_VERTICAL_DRAW_TEXT_H_
#define UI_RENDER_SKIA_VERTICAL_DRAW_TEXT_H_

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
/** Character properties for vertical text drawing
*/
struct TVerticalChar;

/** Implementation wrapper for vertical text drawing (top to bottom, right to left)
*/
class VerticalDrawText
{
public:
    VerticalDrawText(SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg);
    VerticalDrawText(const VerticalDrawText& r) = delete;
    VerticalDrawText& operator = (const VerticalDrawText& r) = delete;
    ~VerticalDrawText() = default;

public:
    /** Measurement function for vertical text drawing: text direction is top to bottom, right to left
    * @param [in] strText The text content to measure
    * @param [in] measureParam Parameters required for measurement
    */
    UiRect MeasureString(const std::string& strText, const MeasureStringParam& measureParam);

    /** Draw vertical text: text direction is top to bottom, right to left
    * @param [in] strText The text content to draw
    * @param [in] measureParam Parameters required for drawing
    */
    void DrawString(const std::string& strText, const DrawStringParam& drawParam);

private:
    /** Calculate the rectangle occupied by each character when drawing
    * @param [in] textUTF32 String
    * @param [in] pFont Font
    * @param [in] pSkFont Font
    * @param [in] skPaint Drawing attributes
    * @param [in] bUseFontHeight In vertical drawing, use the font's default height rather than each character's height (all characters have equal height when displayed)
    * @param [in] fFontHeight Font height
    * @param [in] bRotate90ForAscii In vertical drawing, rotate letters and digits 90 degrees for display
    * @param [out] charRects Returns the rectangle occupied by each character when drawing
    */
    bool CalculateTextCharBounds(const UTF32String& textUTF32, const IFont* pFont,
                                 const SkFont* pSkFont, const SkPaint* skPaint,
                                 bool bUseFontHeight, float fFontHeight, bool bRotate90ForAscii,
                                 std::vector<TVerticalChar>& charRects) const;

    /** Calculate the overall drawing area rectangle for vertical text (top to bottom, right to left)
     * @param [in] charRects Drawing rectangle of each character (width or height of 0 indicates a line break)
     * @param [in] height Height of the target drawing area
     * @param [in] bSingleLineMode true indicates single-line text mode, true indicates multi-line text mode
     * @param [in] fSpacingMul Line spacing multiplier: a multiple of the font size (default is usually 1.0, i.e. 100% of the font size), used to scale line spacing proportionally
     * @param [in] fSpacingAdd Additional line spacing: a fixed extra pixel value (default is usually 0), used to add a fixed offset (in pixels) on top of the proportional adjustment
     * @param [in] fLetterSpacing Vertical spacing between each character (in pixels)
     * @param [in] fDefaultCharWidth Default column width
     * @param [in] fDefaultCharHeight Default row height
     * @param [out] pColumnRows Returns the index in the charRects container for each character in each column and row
     * @param [out] pColumnWidths Returns the width of each column
     * @param [out] pColumnHeights Returns the height of each column
     * @return The overall drawing rectangle containing all characters (SkRect)
     */
    SkRect CalculateVerticalTextBounds(const std::vector<TVerticalChar>& charRects, int32_t height, bool bSingleLineMode,
                                       float fSpacingMul, float fSpacingAdd, float fLetterSpacing,
                                       float fDefaultCharWidth, float fDefaultCharHeight,
                                       std::vector<std::vector<int32_t>>* pColumnRows,
                                       std::vector<float>* pColumnWidths,
                                       std::vector<float>* pColumnHeights) const;

    /** Calculate the width of a default character (used for calculating the width of empty columns)
    */
    float CalculateDefaultCharWidth(const IFont* pFont, const SkFont* pSkFont, const SkPaint* skPaint) const;

    /** Determine whether a character in vertical text needs to be rotated 90 degrees for display
     * @param [in] ch UTF32 character
     * @return true: needs to be rotated 90 degrees; false: keep upright
    */
    bool NeedRotateForVertical(DUTF32Char ch) const;

private:
    /** Drawing canvas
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

#endif // UI_RENDER_SKIA_VERTICAL_DRAW_TEXT_H_

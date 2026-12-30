#ifndef UI_RENDER_SKIA_DRAW_SKIA_TEXT_H_
#define UI_RENDER_SKIA_DRAW_SKIA_TEXT_H_

#include "dui/Render/IRender.h"
#include "dui/RenderSkia/SkiaTextData.h"
#include "dui/RenderSkia/FastVector.h"
#include "dui/RenderSkia/TextGlyphRun.h"

namespace ui
{
/** Fallback font manager
* @param [in] unicodeChar UTF32 character
* @param [out] glyphId If unicodeChar is not 0, returns the corresponding SkGlyphID value
* @return Returns the corresponding Skia font interface
*/
typedef std::function<const SkFont* (SkUnichar unicodeChar, SkGlyphID* glyphId)> FallbackFontCreator;

/** Line breaking mode
*/
enum TextBoxLineMode {
    kOneLine_Mode,   //Single-line mode
    kWordBreak_Mode, //Word Break mode, multi-line mode, breaks lines at word boundaries (default)
    kCharBreak_Mode, //Char Break mode, multi-line mode, breaks lines at character boundaries (English words and numbers can be split across lines)
    kModeCount       //Total number of valid values
};

/** Temporary variables for character width measurement (managed externally to reduce memory allocations and improve performance)
*   When defining these variables externally, place them outside the loop
*/
struct MeasureTextTempData
{
    FastVector<SkUnichar> unicharList;
    FastVector<SkGlyphID> glyphIDList;
    FastVector<SkGlyphID> normalGlyphIDList;
    FastVector<SkUnichar> fallbackUnicharList;

    FastVector<uint8_t> glyphChars;   //Number of bytes occupied by each glyph character
    FastVector<SkScalar> glyphWidths; //Width occupied by each SkGlyphID character; depends on font name, font size, italic, etc.; container size matches glyphIDs
    FastVector<const SkFont*> glyphFonts; //Skia font actually matched by each Glyph character (primary or fallback font), used for grouped batch width measurement of fallback glyphs
};

/** Temporary variables for the drawable character count (managed externally to reduce memory allocations and improve performance)
*   When defining these variables externally, place them outside the loop
*/
struct BreakTextTempData
{
    FastVector<SkGlyphID> glyphIDs;          //SkGlyphID list for the text (glyph IDs matched to fallback fonts are written back and can be used directly for drawing with glyphFonts)
    FastVector<uint8_t> glyphChars;          //Number of input bytes for each SkGlyphID; container size matches glyphIDs
    FastVector<SkScalar> glyphWidths;        //Width occupied by each SkGlyphID character; depends on font name, font size, italic, etc.; container size matches glyphIDs
    FastVector<const SkFont*> glyphFonts;    //Skia font actually matched by each SkGlyphID (same container size as glyphIDs); glyph ID 0 means the primary font

    /** Whether to output the font matched by each glyph (needed only when building runs for drawing, avoiding unnecessary overhead during pure measurement)
    */
    bool m_bNeedGlyphFonts = false;
};

/** Draws Skia text on a Canvas, wrapping Skia text functions to support font fallback
 *  The goal is to support emoji and extended CJK characters (characters in other Unicode ranges such as Extensions B/C)
 */
class DrawSkiaText
{
public:
    /** Get the fallback font manager
    */
    static IFallbackFontMgr* GetFallbackFontMgr(const IFont* pFont);

    /** Create a fallback font interface for the specified font
    * @param [in] pFont Current font interface
    * @param [in] unicodeChar UTF32 character; 0 means character support detection is skipped
    * @param [out] glyphId If unicodeChar is not 0, returns the corresponding SkGlyphID value
    * @return Returns the corresponding fallback font interface
    */
    static const SkFont* CreateFallbackFont(const IFont* pFont, SkUnichar unicodeChar, SkGlyphID* glyphId);

public:
    /** Default character used for estimation (UTF32 character)
    * @return Returns the default character used for estimation, used only when character estimation fails
    */
    static DUTF32Char GetMeasureDefaultChar();

    /** Measure text width and drawing bounds, with font fallback support
    * @param [in] font Font
    * @param [in] ch Character to measure (UTF32 character)
    * @param [out] bounds If not nullptr, outputs the drawing bounds of the character
    * @param [in] paint Drawing properties
    * @param [in] pFont fontIFont interface associated with the font, used to support font fallback; if nullptr, font fallback is not supported
    * @param [in] bUseDefaultCharWhenFailed Whether to use the default character for estimation when measurement fails
    * @param [out] ppHitSkFont If not nullptr, outputs the Skia font actually matched to draw this character (used directly in the drawing stage)
    * @param [out] pGlyphId If not nullptr, outputs the glyph ID used to draw this character (0 when it cannot be drawn, drawing a placeholder box)
    * @return Returns the character width; returns 0 if the character cannot be drawn (when bUseDefaultCharWhenFailed is false)
    */
    static SkScalar MeasureTextChar(const SkFont& font, DUTF32Char ch,
                                    SkRect* bounds, const SkPaint* paint,
                                    const IFont* pFont,
                                    bool bUseDefaultCharWhenFailed,
                                    const SkFont** ppHitSkFont = nullptr, SkGlyphID* pGlyphId = nullptr);

    /** Measure text width and drawing bounds, with font fallback support
    * @param [in] font Font
    * @param [in] ch Character to measure (UTF32 character)
    * @param [out] bounds If not nullptr, outputs the drawing bounds of the character
    * @param [in] paint Drawing properties
    * @param [in] fallbackFontCreator Font fallback function; if nullptr, font fallback is not supported
    * @param [in] bUseDefaultCharWhenFailed Whether to use the default character for estimation when measurement fails
    * @param [out] ppHitSkFont If not nullptr, outputs the Skia font actually matched to draw this character (used directly in the drawing stage)
    * @param [out] pGlyphId If not nullptr, outputs the glyph ID used to draw this character (0 when it cannot be drawn, drawing a placeholder box)
    * @return Returns the character width; returns 0 if the character cannot be drawn (when bUseDefaultCharWhenFailed is false)
    */
    static SkScalar MeasureTextChar(const SkFont& font, DUTF32Char ch,
                                    SkRect* bounds, const SkPaint* paint,
                                    const FallbackFontCreator& fallbackFontCreator,
                                    bool bUseDefaultCharWhenFailed,
                                    const SkFont** ppHitSkFont = nullptr, SkGlyphID* pGlyphId = nullptr);

    /** Measure text width and drawing bounds, with font fallback support
    * @return Returns character width
    */
    static SkScalar MeasureText(const SkFont& font, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                SkRect* bounds, const SkPaint* paint,
                                const IFont* pFont,
                                MeasureTextTempData& tempData);

    /** Measure text width and drawing bounds, with font fallback support
    * @return Returns character width
    */
    static SkScalar MeasureText(const SkFont& font, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                SkRect* bounds, const SkPaint* paint,
                                const FallbackFontCreator& fallbackFontCreator,
                                MeasureTextTempData& tempData);

    /** Measure text width and drawing bounds, with font fallback support
    * @param [in] textData Text data
    * @return Returns character width
    */
    static SkScalar MeasureText(const SkFont& font, const SkiaTextData& textData,
                                SkRect* bounds, const SkPaint* paint,
                                const IFont* pFont,
                                MeasureTextTempData& tempData);

    /** Measure text width and drawing bounds, with font fallback support
    * @param [in] textData Text data
    * @return Returns character width
    */
    static SkScalar MeasureText(const SkFont& font, const SkiaTextData& textData,
                                SkRect* bounds, const SkPaint* paint,
                                const FallbackFontCreator& fallbackFontCreator,
                                MeasureTextTempData& tempData);

public:
    /** Draw text with font fallback support
    */
    static SkScalar DrawSimpleText(SkCanvas* skCanvas, DUTF32Char ch, SkScalar x, SkScalar y,
                                   const SkFont& font, const SkPaint& paint,
                                   const IFont* pFont);

    /** Draw text with font fallback support
    */
    static SkScalar DrawSimpleText(SkCanvas* skCanvas, DUTF32Char ch, SkScalar x, SkScalar y,
                                   const SkFont& font, const SkPaint& paint,
                                   const FallbackFontCreator& fallbackFontCreator);

    /** Draw text with font fallback support
    */
    static void DrawSimpleText(SkCanvas* skCanvas, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                               SkScalar x, SkScalar y,
                               const SkFont& font, const SkPaint& paint,
                               const IFont* pFont);

    /** Draw text with font fallback support
    */
    static void DrawSimpleText(SkCanvas* skCanvas, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                               SkScalar x, SkScalar y,
                               const SkFont& font, const SkPaint& paint,
                               const FallbackFontCreator& fallbackFontCreator);

    /** Draw text with font fallback support
    * @param [in] textData Text data
    */
    static void DrawSimpleText(SkCanvas* skCanvas, const SkiaTextData& textData,
                               SkScalar x, SkScalar y,
                               const SkFont& font, const SkPaint& paint,
                               const IFont* pFont);

    /** Draw text with font fallback support
    * @param [in] textData Text data
    */
    static void DrawSimpleText(SkCanvas* skCanvas, const SkiaTextData& textData,
                               SkScalar x, SkScalar y,
                               const SkFont& font, const SkPaint& paint,
                               const FallbackFontCreator& fallbackFontCreator);

public:
    /** Build text run results (run): each character is resolved only once (character -> glyph -> matched font)
     * @param [in] font Primary font
     * @param [in] fallbackFontCreator Fallback font manager; font fallback is not supported when nullptr
     * @param [in] pText Text (UTF32 character array)
     * @param [in] nCount Number of characters
     * @param [in] x Drawing X coordinate of the first character
     * @param [in] y Baseline Y coordinate
     * @param [in] paint Drawing properties
     * @param [out] glyphRuns Output text run results (cleared internally first)
     */
    static void BuildGlyphRuns(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                               const DUTF32Char* pText, size_t nCount,
                               SkScalar x, SkScalar y, const SkPaint& paint,
                               TextGlyphRunList& glyphRuns);

    /** Build run results for an encoded text segment: the run origin is (0,0), and x is the offset from the origin
     * @param [in] font Primary font
     * @param [in] fallbackFontCreator Fallback font manager; font fallback is not supported when nullptr
     * @param [in] text Start address of the text
     * @param [in] byteLength Text length in bytes
     * @param [in] textEncoding Text encoding
     * @param [in] paint Drawing properties
     * @param [out] glyphRuns Output text run results (cleared internally first)
     * @param [out] fWidth Returns the sum of all glyph advance widths
     */
    static void BuildTextRuns(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const void* text, size_t byteLength, SkTextEncoding textEncoding,
                              const SkPaint& paint,
                              TextGlyphRunList& glyphRuns, SkScalar& fWidth);

    /** Build run results using glyph data already computed during layout (no more character parsing or measuring)
     * @param [in] pGlyphIds Glyph ID array
     * @param [in] pAdvances Advance width of each glyph (corresponds one-to-one with pGlyphIds)
     * @param [in] pGlyphFonts Font actually matched by each glyph (corresponds one-to-one with pGlyphIds)
     * @param [in] nCount Number of glyphs
     * @param [out] glyphRuns Output text run results (cleared internally first)
     * @param [out] fWidth Returns the sum of all glyph advance widths
     */
    static void BuildTextRuns(const SkGlyphID* pGlyphIds, const SkScalar* pAdvances,
                              const SkFont* const* pGlyphFonts, size_t nCount,
                              TextGlyphRunList& glyphRuns, SkScalar& fWidth);

    /** Draw text run results in batches by run
     * @param [in] skCanvas Drawing canvas
     * @param [in] glyphRuns Text run results
     * @param [in] paint Drawing properties
     */
    static void DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns, const SkPaint& paint);

    /** Draw text run results in batches by run (draws only the specified range of runs with a uniform offset)
     * @param [in] skCanvas Drawing canvas
     * @param [in] glyphRuns Text run results
     * @param [in] nFirstRun Starting run index
     * @param [in] nRunCount Number of runs to draw
     * @param [in] x Offset X coordinate (added to the run's own X coordinate)
     * @param [in] y Offset Y coordinate (added to the run's own Y coordinate)
     * @param [in] paint Drawing properties
     */
    static void DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns,
                              size_t nFirstRun, size_t nRunCount,
                              SkScalar x, SkScalar y, const SkPaint& paint);

    /** Draw text run results in batches by run, inserting extra letter spacing between each glyph
     * @param [in] fSpacing Extra letter spacing (pixels); when 0, draws using each glyph's own advance width
     */
    static void DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns,
                              size_t nFirstRun, size_t nRunCount,
                              SkScalar x, SkScalar y, const SkPaint& paint,
                              SkScalar fSpacing);

    /** Text line-breaking layout: performs line breaking once and outputs both the drawing runs and line widths for each line
     * @param [in] text Start address of the text string
     * @param [in] len Length of the text string (bytes)
     * @param [in] textEncoding Text encoding, SkTextEncoding::kUTF8 or kUTF16 or kUTF32
     * @param [in] font Primary font
     * @param [in] fallbackFontCreator Fallback font manager
     * @param [in] paint Drawing properties
     * @param [in] width Width of the drawing area
     * @param [in] lineMode Line breaking mode
     * @param [out] glyphRuns Runs for each line (cleared internally first; each run's x is an offset relative to the line start, y is 0)
     * @param [out] lineLayouts Layout information for each line (cleared internally first)
     * @param [in] nMaxLines Maximum number of lines to lay out (0 means unlimited)
     * @param [in] bBuildRuns Whether to build runs for drawing (false means only line widths are calculated, for paths such as ellipsis that need re-parsing)
     * @return Returns the number of lines produced by layout
     */
    static int32_t LayoutText(const char* text, size_t len, SkTextEncoding textEncoding,
                              const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const SkPaint& paint, SkScalar width, TextBoxLineMode lineMode,
                              TextGlyphRunList& glyphRuns,
                              std::vector<TextLineLayout>& lineLayouts,
                              int32_t nMaxLines = 0,
                              bool bBuildRuns = true);

public:
    //Original function: SkPaint::breakText, which has been removed in recent Skia code; this is a custom implementation.
    /** Return text bytes that fit within the maximum width
     * @param [in] text Start address of the text string
     * @param [in] len Length of the text string (bytes)
     * @param [in] textEncoding Text encoding, SkTextEncoding::kUTF8 or kUTF16 or kUTF32
     * @param [in] font Font
     * @param [in] fallbackFontCreator Fallback font manager
     * @param [in] paint Drawing properties
     * @param [in] maxWidth Maximum drawing width
     * @param [out] measuredWidth  Returns the estimated drawing width, less than or equal to maxWidth; may be nullptr
     * @param [in] tempData Temporary variables used to improve performance
     * @return Returns the number of bytes that can be drawn on this line, always less than or equal to byteLength
     */
    static size_t BreakText(const void* text, size_t byteLength, SkTextEncoding textEncoding,
                            const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                            const SkPaint& paint, SkScalar maxWidth, SkScalar* measuredWidth,
                            MeasureTextTempData& tempData);

    /** Special version where temporary variables (glyphs, glyphChars, glyphWidths) are provided externally to improve performance
    * @param [in] tempData Temporary variables used to improve performance
    * @param [int/out] breakTextData Temporary variables related to break calculation, used to improve performance and may also return valid data
    */
    static size_t BreakText(const void* text, size_t byteLength, SkTextEncoding textEncoding,
                            const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                            const SkPaint& paint, SkScalar maxWidth, SkScalar* measuredWidth,
                            MeasureTextTempData& tempData,
                            BreakTextTempData* breakTextData);

    /** Return text bytes that fit within the maximum width
    * @param [in] textData Text data
    * @param [in] font Font
    * @param [in] fallbackFontCreator Fallback font manager
    * @param [in] paint Drawing properties
    * @param [in] maxWidth Maximum drawing width
    * @param [out] measuredWidth  Returns the estimated drawing width, less than or equal to maxWidth; may be nullptr
    * @param [in] tempData Temporary variables used to improve performance
    * @return Returns the number of bytes that can be drawn on this line, always less than or equal to byteLength
    */
    static size_t BreakText(const SkiaTextData& textData,
                            const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                            const SkPaint& paint, SkScalar maxWidth, SkScalar* measuredWidth,
                            MeasureTextTempData& tempData);

public:
    /** Count how many lines are needed for drawing
     * @param [in] text Start address of the text string
     * @param [in] len Length of the text string (bytes)
     * @param [in] textEncoding Text encoding, SkTextEncoding::kUTF8 or kUTF16 or kUTF32
     * @param [in] font Font
     * @param [in] fallbackFontCreator Fallback font manager
     * @param [in] paint Drawing properties
     * @param [in] width Width of the drawing area
     * @param [in] lineMode Line breaking mode
     * @param [out] lineLenList Returns the length of each line of text data (bytes)
     * @param [out] lineWidthList Returns the width of each line of text (reuses glyph widths from line breaking without re-parsing characters)
     */
    static int32_t CountLines(const char* text, size_t len, SkTextEncoding textEncoding,
                              const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const SkPaint& paint, SkScalar width, TextBoxLineMode lineMode,
                              std::vector<size_t>* lineLenList = nullptr,
                              std::vector<SkScalar>* lineWidthList = nullptr);

    /** Count how many lines are needed for drawing
    * @param [in] textData Text data
    * @param [in] font Font
    * @param [in] fallbackFontCreator Fallback font manager
    * @param [in] paint Drawing properties
    * @param [in] width Width of the drawing area
    * @param [in] lineMode Line breaking mode
    * @param [out] lineLenList Returns the length of each line of text data (bytes)
    * @param [out] lineWidthList Returns the width of each line of text (reuses glyph widths from line breaking without re-parsing characters)
    */
    static int32_t CountLines(const SkiaTextData& textData,
                              const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const SkPaint& paint, SkScalar width, TextBoxLineMode lineMode,
                              std::vector<size_t>* lineLenList = nullptr,
                              std::vector<SkScalar>* lineWidthList = nullptr);


    /** Return text bytes that fit within the maximum width
     * @param [in] text Start address of the text string
     * @param [in] len Length of the text string (bytes)
     * @param [in] textEncoding Text encoding, SkTextEncoding::kUTF8 or kUTF16 or kUTF32
     * @param [in] font Font
     * @param [in] fallbackFontCreator Fallback font manager
     * @param [in] paint Drawing properties
     * @param [in] margin Width of the drawing area
     * @param [in] lineMode Line breaking mode
     * @param [in] tempData Temporary variables used to improve performance
     * @param [out] trailing Returns how many bytes the trailing characters occupy (bytes)
     * @param [out] pBreakTextData If not nullptr, returns per-character glyph widths from line breaking (reused for measurement)
     */
    static size_t Linebreak(const char* text, const char* stop, SkTextEncoding textEncoding,
                            const SkFont& font, const FallbackFontCreator& fallbackFontCreator, const SkPaint& paint,
                            SkScalar margin, TextBoxLineMode lineMode, MeasureTextTempData& tempData,
                            size_t* trailing = nullptr, BreakTextTempData* pBreakTextData = nullptr);

    /** Return text bytes that fit within the maximum width
    * @param [in] textData Text data
    * @param [in] stop End position
    * @param [in] font Font
    * @param [in] fallbackFontCreator Fallback font manager
    * @param [in] paint Drawing properties
    * @param [in] margin Width of the drawing area
    * @param [in] lineMode Line breaking mode
    * @param [in] tempData Temporary variables used to improve performance
    * @param [out] trailing Returns how many bytes the trailing characters occupy (bytes)
    */
    static size_t Linebreak(const SkiaTextData& textData, const char* stop,
                            const SkFont& font, const FallbackFontCreator& fallbackFontCreator, const SkPaint& paint,
                            SkScalar margin, TextBoxLineMode lineMode, MeasureTextTempData& tempData,
                            size_t* trailing = nullptr, BreakTextTempData* pBreakTextData = nullptr);

    /** Convert text to a UTF32 string with preprocessing (shared implementation for all drawing paths)
    * @param [in] strText Text content to convert
    * @param [in] bSingleLineMode Whether single-line text mode (when true, newline characters are replaced with spaces)
    * @param [out] textUTF32 Returns the converted UTF32 string
    */
    static void GetDrawStringUTF32(const std::string& strText, bool bSingleLineMode, UTF32String& textUTF32);

    /** Get the UTF32 string; internal operations handle it as UTF32 encoding
    * @param [in] text Start address of the text
    * @param [in] byteLength Text length in bytes
    * @param [in] textEncoding Text encoding
    */
    static UTF32String GetDrawStringUTF32(const void* text, size_t byteLength, SkTextEncoding textEncoding);
};

} // namespace ui

#endif // UI_RENDER_SKIA_DRAW_SKIA_TEXT_H_

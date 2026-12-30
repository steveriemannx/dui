#ifndef UI_RENDER_SKIA_DRAW_RICH_TEXT_H_
#define UI_RENDER_SKIA_DRAW_RICH_TEXT_H_

#include "dui/Render/IRender.h"

//Forward declarations of Skia-related classes
class SkCanvas;
class SkPaint;
struct SkRect;
class SkFont;
struct SkPoint;
enum class SkTextEncoding;

namespace ui 
{
class IRender;
class TextGlyphRunList;

/** Drawing implementation for RichText formatted text
*/
class DrawRichText
{
public:
    DrawRichText(IRender* pRender, SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg);
    DrawRichText(const DrawRichText& r) = delete;
    DrawRichText& operator = (const DrawRichText& r) = delete;
    ~DrawRichText() = default;

public:

    /** Draw formatted text
    * @return Width and height of the text content (width is the maximum line width of the content, height is the total content height); the return value is independent of the input coordinate system and always uses (0,0) as its origin
    */
    UiRect InternalDrawRichText(const UiRect& rcTextRect,
                                const UiSize& szScrollOffset,
                                IRenderFactory* pRenderFactory,
                                const RichTextDataList& richTextData,
                                uint8_t uFade,
                                bool bMeasureOnly,
                                RichTextLineInfoParam* pLineInfoParam,
                                std::shared_ptr<DrawRichTextCache>* pDrawRichTextCache,
                                std::vector<std::vector<UiRect>>* pRichTextRects,
                                const RichTextDrawWindow* pDrawWindow = nullptr);

    /** Create the draw cache for formatted text (builds only lines within the specified physical line window, for lazy cache construction by visible area)
    * @param [in] rcTextRect Rectangle area for drawing text
    * @param [in] szScrollOffset Scrollbar position
    * @param [in] pRenderFactory Render interface factory
    * @param [in] richTextData Formatted text content within the window (corresponds to the physical line range specified by drawWindow)
    * @param [in] drawWindow Parameters for the build window
    * @param [out] pDrawRichTextCache Returns the draw cache
    * @return Returns true on success
    */
    bool CreateDrawRichTextCacheInRange(const UiRect& rcTextRect,
                                        const UiSize& szScrollOffset,
                                        IRenderFactory* pRenderFactory,
                                        const RichTextDataList& richTextData,
                                        const RichTextDrawWindow& drawWindow,
                                        std::shared_ptr<DrawRichTextCache>& pDrawRichTextCache);

    /** Determine whether the RichText draw cache is valid
    * @param [in] textRect Rectangle area for drawing text
    * @param [in] richTextData Formatted text content; returns the area where text is drawn
    * @param [out] spDrawRichTextCache Returns the draw cache
    * @param [in] bCompareTextColor Whether to compare text color; when false, color differences are ignored (colors are overridden at draw time)
    */
    bool IsValidDrawRichTextCache(const UiRect& textRect,
                                  const RichTextDataList& richTextData,
                                  const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                  bool bCompareTextColor = true);

    /** Update the RichText draw cache (incremental computation)
    * @param [in] spOldDrawRichTextCache Cache to update
    * @param [in] spUpdateDrawRichTextCache Cache for incremental drawing
    * @param [in,out] richTextDataNew Latest complete data; the data is swapped into the internal container
    * @param [in] nStartLine Starting line number for recomputation
    * @param [in] modifiedLines Line numbers that were modified
    * @param [in] nModifiedRows Number of lines (logical lines) the modified text splits into after computation
    * @param [in] deletedLines Deleted lines
    * @param [in] nDeletedRows Number of logical lines deleted
    * @param [in] rowRectTopList Top coordinate of each logical line, used to update line coordinates (index is the logical line, numbered from 0)
    */
    bool UpdateDrawRichTextCache(std::shared_ptr<DrawRichTextCache>& spOldDrawRichTextCache,
                                 const std::shared_ptr<DrawRichTextCache>& spUpdateDrawRichTextCache,
                                 RichTextDataList& richTextDataNew,
                                 size_t nStartLine,
                                 const std::vector<size_t>& modifiedLines,
                                 size_t nModifiedRows,
                                 const std::vector<size_t>& deletedLines,
                                 size_t nDeletedRows,
                                 const std::vector<int32_t>& rowRectTopList);

    /** Compare whether the data of two draw caches is identical
    */
    bool IsDrawRichTextCacheEqual(const DrawRichTextCache& first, const DrawRichTextCache& second) const;

    /** Draw the contents of the RichText cache (call IsValidDrawRichTextCache beforehand to check whether the cache is stale)
    * @param [in] spDrawRichTextCache Cached data
    * @param [in] rcNewTextRect Rectangle area for drawing text
    * @param [in] szNewScrollOffset New scrollbar position
    * @param [in] rowXOffset Horizontal offset list for each line (logical line)
    * @param [in] uFade Alpha (0 - 255)
    * @param [out] pRichTextRects If not nullptr, returns the list of drawn rectangles for each item in richTextData
    * @param [in] pTextColors Text color used when drawing each item (indexes correspond to richTextData); when not nullptr, overrides the colors in the cache
    */
    void DrawRichTextCacheData(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                               const UiRect& textRect,
                               const UiSize& szNewScrollOffset,
                               const std::vector<int32_t>& rowXOffset,
                               uint8_t uFade,
                               std::vector<std::vector<UiRect>>* pRichTextRects = nullptr,
                               const std::vector<UiColor>* pTextColors = nullptr);

private:
    /** Split text into multiple lines by line break characters ('\r' or '\n')
    */
    void SplitLines(const std::wstring_view& lineText, std::vector<uint32_t>& lineSeprators, std::vector<std::wstring_view>& lineTextViewList);

    /** Draw a character and record its attributes
    * @param [in] pLineInfoParam Character attribute record table
    * @param [in] ch Character currently being drawn; only meaningful for special characters such as carriage return and line feed
    * @param [in] glyphChars Number of Unicode characters for the current glyph (1 or 2)
    * @param [in] glyphCount Total number of characters
    * @param [in] nLineTextIndex Physical line number of the text (i.e. lines split by '\n')
    * @param [in] nLineTextRowIndex Logical line number within the physical line (numbered from 0 in each physical line)
    * @param [in] xPos X coordinate where the character is drawn
    * @param [in] nRowTop Top Y coordinate of the current line (the line top does not change when inline text shifts downward due to inline images, etc.)
    * @param [in] glyphWidth Draw width of the current character
    * @param [in] nRowHeight Current line height (increases when taller content appears in the line)
    */
    void OnDrawUnicodeChar(RichTextLineInfoParam* pLineInfoParam, std::wstring::value_type ch, uint8_t glyphChars, size_t glyphCount,
                           size_t nLineTextIndex, uint32_t nLineTextRowIndex, float xPos, int32_t nRowTop, float glyphWidth, int32_t nRowHeight);

    /** Draw text using the configured attributes, with the character encoding specified by the caller
    */
    void DrawTextString(const UiRect& textRect,
                        const char* text, size_t len, SkTextEncoding textEncoding,
                        uint32_t uFormat, const SkPaint& skPaint, IFont* pFont) const;

    /** Draw text using the configured attributes
    */
    void DrawTextString(const UiRect& textRect, const std::string& strText, uint32_t uFormat,
                        const SkPaint& skPaint, IFont* pFont) const;

    /** Draw a run of text, supporting letter spacing and extra spacing for justification
    * @param [in] textRect Drawing area
    * @param [in] textView Text content
    * @param [in] textCharSize Number of bytes per character
    * @param [in] textEncoding Text encoding
    * @param [in] uFormat Drawing format (see enum DrawStringFormat)
    * @param [in] skPaint Drawing attributes
    * @param [in] pFont Font
    * @param [in] fSpacing Extra letter spacing (pixels); 0 uses the default spacing
    * @param [in] pGlyphRuns Glyph run results produced during layout; when not nullptr, submitted directly in batches (no re-wrapping/glyph parsing)
    * @param [in] fGlyphRunsWidth Sum of the widths of all glyphs in pGlyphRuns (used for horizontal alignment)
    */
    void DrawTextRun(const UiRect& textRect, const std::wstring_view& textView, size_t textCharSize,
                     SkTextEncoding textEncoding, uint32_t uFormat,
                     const SkPaint& skPaint, IFont* pFont, float fSpacing,
                     const TextGlyphRunList* pGlyphRuns = nullptr,
                     float fGlyphRunsWidth = 0) const;

    /** Get the text encoding
    */
    SkTextEncoding GetTextEncoding() const;

private:
    /** Associated render interface
    */
    IRender* m_pRender;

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

#endif // UI_RENDER_SKIA_DRAW_RICH_TEXT_H_

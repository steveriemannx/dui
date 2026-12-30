#ifndef UI_RENDER_SKIA_TEXT_GLYPH_RUN_H_
#define UI_RENDER_SKIA_TEXT_GLYPH_RUN_H_

#include "dui/RenderSkia/FastVector.h"
#include "dui/RenderSkia/SkiaTextData.h"

#include <vector>

namespace ui
{

/** Text run result (run): a contiguous sequence of glyphs that hit the same font
 *
 * Design goal: turn the "character -> glyph -> hit font" resolution result from stack temporaries into transferable data,
 *          produced by the measurement/layout stage (BuildGlyphRuns / LayoutText) and submitted in batches directly by the drawing stage (DrawGlyphRuns),
 *          avoiding resolving the same text twice during measurement and drawing.
 *
 * Lifetime: m_pGlyphs / m_pAdvances point to buffers inside TextGlyphRunList,
 *          and become invalid once TextGlyphRunList is cleared or destroyed; callers must not store this struct separately.
 */
struct TextGlyphRun
{
    /** Hit font interface (including fallback fonts); nullptr if the caller cannot obtain it
    */
    const IFont*     m_pFont = nullptr;

    /** Hit Skia font handle, used directly when drawing
    */
    const SkFont*    m_pSkFont = nullptr;

    /** Glyph array (batch), pointing to buffers inside TextGlyphRunList
    */
    const SkGlyphID* m_pGlyphs = nullptr;

    /** Advance width of each glyph (one-to-one with m_pGlyphs), pointing to buffers inside TextGlyphRunList
    */
    const SkScalar*  m_pAdvances = nullptr;

    /** Offset of each glyph relative to the run start (one-to-one with m_pGlyphs), pointing to buffers inside TextGlyphRunList
    * Only valid when positions mode is enabled while building the run; when non-null it takes precedence over m_pAdvances
    */
    const SkPoint*   m_pPositions = nullptr;

    /** Run start X coordinate (drawing position of the first glyph)
    */
    SkScalar         m_x = 0;

    /** Run baseline Y coordinate
    */
    SkScalar         m_y = 0;

    /** Number of glyphs
    */
    uint32_t         m_nCount = 0;

    /** Whether to draw rotated 90 degrees (used by the vertical text path)
    */
    bool             m_bRotate90 = false;
};

/** Layout result of one line of text: line break boundary + the range of runs used for drawing this line
 *
 * Produced in one pass by DrawSkiaText::LayoutText: line breaking is done only once, and line width and glyph resolution results are obtained together;
 * the drawing stage submits runs in batches directly, without re-breaking or re-measuring lines.
 * A run's x is the offset relative to the start of this line, and y is a placeholder value (the caller supplies the line's baseline coordinate when drawing).
 */
struct TextLineLayout
{
    /** Number of bytes occupied by this line (including trailing whitespace and line break characters)
     */
    size_t   m_nByteLength = 0;

    /** Number of bytes of the non-drawn trailing part of the line (whitespace or line break characters)
     */
    size_t   m_nTrailing = 0;

    /** Width of the drawable content of this line (sum of glyph advance widths, used for horizontal alignment)
     */
    SkScalar m_fWidth = 0;

    /** Index of this line's first run in TextGlyphRunList
     */
    size_t   m_nRunStart = 0;

    /** Number of runs contained in this line
     */
    size_t   m_nRunCount = 0;
};

/** List of text run results: owns the glyph and width buffers of all runs
 *
 * Usage (cursor style, suitable for character-by-character parsing):
 *   runs.BeginRun(pFont, pSkFont, x, y);
 *   runs.AddGlyph(glyphId, advance);   // may be called multiple times
 *   runs.EndRun();
 *
 * Usage (whole-segment style, suitable when resolution results already exist):
 *   runs.AddRun(pFont, pSkFont, pGlyphs, pAdvances, nCount, x, y);
 *
 * Buffers only clear the count and retain capacity on Clear, so reusing across frames does not repeatedly allocate memory.
 */
class TextGlyphRunList
{
public:
    TextGlyphRunList() = default;
    TextGlyphRunList(const TextGlyphRunList&) = delete;
    TextGlyphRunList& operator=(const TextGlyphRunList&) = delete;
    ~TextGlyphRunList() = default;

    /** Clear all runs (retains allocated buffers for reuse across frames)
    */
    void Clear();

    /** Determine whether there are no valid runs
    */
    bool IsEmpty() const { return m_nRunCount == 0; }

    /** Get the number of runs
    */
    size_t GetRunCount() const { return m_nRunCount; }

    /** Get the run at the specified index
    * @param [in] nIndex Run index, must be less than GetRunCount()
    */
    const TextGlyphRun& GetRun(size_t nIndex) const;

    /** Whether currently between BeginRun and EndRun
    */
    bool IsInRun() const { return m_bInRun; }

    /** Begin a new run (if the previous run has not ended, it is ended automatically first)
    * @param [in] pFont Hit font interface, may be nullptr
    * @param [in] pSkFont Hit Skia font handle, may be nullptr
    * @param [in] x Run start X coordinate
    * @param [in] y Baseline Y coordinate
    * @param [in] bRotate90 Whether to draw rotated 90 degrees
    * @param [in] bUsePositions Whether to enable positions mode (each glyph carries an offset relative to the run start, taking precedence over advance widths)
    */
    void BeginRun(const IFont* pFont, const SkFont* pSkFont,
                  SkScalar x, SkScalar y, bool bRotate90 = false, bool bUsePositions = false);

    /** Append a glyph to the current run (BeginRun must be called first)
    * @param [in] glyphId Glyph ID
    * @param [in] advance Advance width of this glyph
    * @param [in] offset Offset of the glyph relative to the run start (valid only in positions mode)
    */
    void AddGlyph(SkGlyphID glyphId, SkScalar advance, const SkPoint& offset = SkPoint());

    /** End the current run (fills back the glyph/width pointers and count; runs with no glyphs are discarded)
    */
    void EndRun();

    /** Append a complete run directly (glyph and width data are copied)
    * @param [in] pFont Hit font interface, may be nullptr
    * @param [in] pSkFont Hit Skia font handle, may be nullptr
    * @param [in] pGlyphs Glyph array
    * @param [in] pAdvances Advance width array, may be nullptr (treated as 0)
    * @param [in] nCount Number of glyphs
    * @param [in] x Run start X coordinate
    * @param [in] y Baseline Y coordinate
    * @param [in] bRotate90 Whether to draw rotated 90 degrees
    */
    void AddRun(const IFont* pFont, const SkFont* pSkFont,
                const SkGlyphID* pGlyphs, const SkScalar* pAdvances, uint32_t nCount,
                SkScalar x, SkScalar y, bool bRotate90 = false);

    /** Get the sum of widths of all runs (accumulated by advance width)
    */
    SkScalar GetTotalWidth() const;

private:
    /** Data of a single run: run header + its own glyph/width buffers
    */
    struct RunData
    {
        /** Run header (its pointers are filled back in EndRun)
        */
        TextGlyphRun m_run;

        /** Glyph buffer
        */
        FastVector<SkGlyphID> m_glyphs;

        /** Advance width buffer (one-to-one with m_glyphs)
        */
        FastVector<SkScalar> m_advances;

        /** Glyph offset buffer (one-to-one with m_glyphs, used only in positions mode)
        */
        FastVector<SkPoint> m_positions;

        /** Whether positions mode is enabled
        */
        bool m_bUsePositions = false;
    };

private:
    /** Allocated run buffer (entries with index less than m_nRunCount are valid runs; the rest are a reuse pool)
    */
    std::vector<RunData> m_runPool;

    /** Number of valid runs
    */
    size_t m_nRunCount = 0;

    /** Whether currently between BeginRun and EndRun
    */
    bool m_bInRun = false;
};

} // namespace ui

#endif //UI_RENDER_SKIA_TEXT_GLYPH_RUN_H_

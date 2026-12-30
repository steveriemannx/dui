#include "dui/RenderSkia/DrawRichText.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/SkTextBox.h"
#include "dui/RenderSkia/DrawSkiaText.h"

#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/PerformanceUtil.h"

#include "dui/RenderSkia/SkiaHeaderBegin.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkPaint.h"
#include "include/core/SkFont.h"
#include "include/core/SkFontMetrics.h"

#include "dui/RenderSkia/SkiaHeaderEnd.h"

#include <unordered_set>
#include <unordered_map>

namespace ui {

//Text to be drawn
struct TPendingDrawRichText
{
    //Index in richTextData
    uint32_t m_nDataIndex = 0;

    //Physical line number
    uint32_t m_nLineNumber = 0;

    //Line number (logical line number after layout; when auto-wrapping, one physical line displays as multiple logical lines; physical line number refers to lines split by newline characters in the text)
    uint32_t m_nRowIndex = 0;

    //Text to be drawn
    std::wstring_view m_textView;

    //Drawing target area
    UiRect m_destRect;

    //Font object
    std::shared_ptr<IFont> m_spFont;

    /** Text color
    */
    UiColor m_textColor;

    /** Background color
    */
    UiColor m_bgColor;

    /** Drawing attributes for text (including text alignment etc.; see enum DrawStringFormat)
    */
    uint16_t m_textStyle = 0;

    /** Whether to use an ellipsis when text exceeds the available width (from RichTextData::m_bTextOverflowEllipsis)
    */
    bool m_bTextOverflowEllipsis = true;

    /** Letter spacing (pixels) */
    SkScalar m_fLetterSpacing = 0;

    /** Extra spacing distributed to each glyph for justification (pixels) */
    SkScalar m_fJustifySpacing = 0;

    /** Number of glyphs contained in this text segment (used for justification) */
    uint32_t m_nGlyphCount = 0;

    /** Glyph run result for drawing this text segment (produced during layout; drawing submits in bulk directly without re-breaking lines/parsing glyphs) */
    std::shared_ptr<TextGlyphRunList> m_spGlyphRuns;

    /** Sum of widths of all glyphs in m_spGlyphRuns (used to calculate horizontal alignment when drawing) */
    SkScalar m_fGlyphRunsWidth = 0;

    /** Whether to draw a horizontal divider line (for the <hr> tag) */
    bool m_bHorizontalRule = false;

    /** Bitmap of the inline image (for the <img> tag); when non-empty, draws the image and ignores text content */
    std::shared_ptr<IBitmap> m_spImage;
};

/** Text content of the ellipsis (static storage; referenced as string_view in the draw cache)
*/
static const std::wstring::value_type g_ellipsisText[] = { (std::wstring::value_type)0x2026, (std::wstring::value_type)0 };

/** Get the text view of the ellipsis
*/
static std::wstring_view GetEllipsisTextView()
{
    return std::wstring_view(g_ellipsisText, 1);
}

/** Whether the text contains drawable characters (excluding CR and LF)
*/
static bool HasDrawableText(const std::wstring_view& textView)
{
    for (std::wstring::value_type ch : textView) {
        if ((ch != L'\r') && (ch != L'\n')) {
            return true;
        }
    }
    return false;
}

/** Draw cache
*/
class DrawRichTextCache
{
public:
    /** Original parameters
    */
    UiRect m_textRect;
    RichTextDataList m_richTextData;

    SkTextEncoding m_textEncoding = SkTextEncoding::kUTF16;
    size_t m_textCharSize = sizeof(std::wstring::value_type);

    /** Generated data to be drawn
    */
    std::vector<TPendingDrawRichText> m_pendingTextData;

    /** Width of each line of text (used for per-line horizontal alignment)
        (Indexed by local line number covered by this cache; local line number = global line number - m_nFirstRowIndex)
    */
    std::vector<int32_t> m_rowWidthVector;

    /** First logical line number covered by this cache (global line number)
    */
    uint32_t m_nFirstRowIndex = 0;

    /** First physical line number covered by this cache
    */
    uint32_t m_nFirstLineNumber = 0;

    /** Number of physical lines covered by this cache (0 means all lines)
    */
    uint32_t m_nLineCount = 0;

    /** Total number of logical lines in the full text (0 means unknown)
    */
    uint32_t m_nTotalRowCount = 0;
};

DrawRichText::DrawRichText(IRender* pRender, SkCanvas* pSkCanvas, SkPaint* pSkPaint, SkPoint* pSkPointOrg) :
    m_pRender(pRender),
    m_pSkCanvas(pSkCanvas),
    m_pSkPaint(pSkPaint),
    m_pSkPointOrg(pSkPointOrg)
{
}

//Set line height data
inline static void SaveRowHeight(FastVector<int32_t>& rowHeightVector, uint32_t nRowIndex, int32_t nRowHeight)
{
    if (nRowIndex >= rowHeightVector.size()) {
        rowHeightVector.resize(nRowIndex + 1);
    }
    rowHeightVector[nRowIndex] = nRowHeight;
}

//Set line width data
inline static void SaveRowWidth(FastVector<int32_t>& rowWidthVector, uint32_t nRowIndex, int32_t nRowWidth)
{
    if (nRowIndex >= rowWidthVector.size()) {
        rowWidthVector.resize(nRowIndex + 1);
    }
    rowWidthVector[nRowIndex] = nRowWidth;
}

//Set downward offset of line content
inline static void SaveRowTopOffset(FastVector<int32_t>& rowTopOffsetVector, uint32_t nRowIndex, int32_t nRowTopOffset)
{
    if (nRowIndex >= rowTopOffsetVector.size()) {
        rowTopOffsetVector.resize(nRowIndex + 1);
    }
    rowTopOffsetVector[nRowIndex] = nRowTopOffset;
}

UiRect DrawRichText::InternalDrawRichText(const UiRect& rcTextRect,
                                          const UiSize& szScrollOffset,
                                          IRenderFactory* pRenderFactory,
                                          const RichTextDataList& richTextData,
                                          uint8_t uFade,
                                          bool bMeasureOnly,
                                          RichTextLineInfoParam* pLineInfoParam,
                                          std::shared_ptr<DrawRichTextCache>* pDrawRichTextCache,
                                          std::vector<std::vector<UiRect>>* pRichTextRects,
                                          const RichTextDrawWindow* pDrawWindow)
{
    ASSERT((m_pRender != nullptr) && (m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pRender == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return UiRect();
    }

    //Internally implemented with string_view to avoid performance impact from string copies
    if (rcTextRect.IsEmpty()) {
        return UiRect();
    }
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory == nullptr) {
        return UiRect();
    }

#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "DrawRichText::InternalDrawRichText";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    //Drawing area: coordinates are based on (rcTextRect.left,rcTextRect.top) as (0,0)
    UiRect rcDrawRect = rcTextRect;
    rcDrawRect.Offset(-szScrollOffset.cx, -szScrollOffset.cy);

    if ((pLineInfoParam != nullptr) || (pDrawRichTextCache != nullptr)) {
        ASSERT(bMeasureOnly);
        if (!bMeasureOnly) {
            return UiRect();
        }
        //Use (0,0) as the estimated (0,0) point
        rcDrawRect.Offset(-rcDrawRect.left, -rcDrawRect.top);
        ASSERT(rcDrawRect.left == 0);
        ASSERT(rcDrawRect.top == 0);
    }

    //Text encoding: fixed to UTF16 or UTF32
    constexpr const SkTextEncoding textEncoding = (sizeof(std::wstring::value_type) == sizeof(uint32_t)) ? SkTextEncoding::kUTF32 : SkTextEncoding::kUTF16;
    constexpr const size_t textCharSize = sizeof(std::wstring::value_type);

    //Whether to continue drawing when drawing exceeds the target rectangle bounds
    const bool bBreakWhenOutOfRect = !bMeasureOnly && (pDrawRichTextCache == nullptr);

    //Whether to build glyph runs during layout: only built when drawing is needed (pure measurement does not use them, avoiding extra measurement cost)
    const bool bBuildGlyphRuns = !bMeasureOnly || (pDrawRichTextCache != nullptr);

    std::vector<TPendingDrawRichText> pendingTextData;
    pendingTextData.reserve(richTextData.Size());

    const int32_t nTextRectRightMax = (int32_t)rcTextRect.right;   //Rightmost edge of the drawing area
    const int32_t nTextRectBottomMax = (int32_t)rcTextRect.bottom; //Bottom edge of the drawing area

    //When building cache by visible area, stop at the window bottom (to limit build range)
    const bool bBuildWindow = (pDrawWindow != nullptr);
    const int32_t nBottomLimit = bBuildWindow ? pDrawWindow->m_nBottom : nTextRectBottomMax;
    const bool bStopAtBottom = bBreakWhenOutOfRect || bBuildWindow;

    SkScalar xPos = (SkScalar)rcDrawRect.left;  //Horizontal coordinate: character drawing uses floating-point coordinates; each character's width is floating-point and cannot be pixel-aligned
    //Vertical coordinate, aligned to pixels, so use integer (when building cache by window, start from the top coordinate of the window's first line)
    int32_t yPos = bBuildWindow ? pDrawWindow->m_nFirstRowTop : rcDrawRect.top;
    int32_t nRowHeight = 0;   //Row height (maximum of all character drawing heights in this row, aligned to pixels)
    int32_t nRowTopOffset = 0;//Downward offset of this row's content (when the row contains an inline image taller than text, text and image shift down together)
    uint32_t nLineNumber = 0; //Physical line number
    uint32_t nRowIndex = 0;   //Logical line number
    uint32_t nLineTextRowIndex = 0; //Logical line index within a physical line (each physical line numbered from 0, continuous across text segments)

    FastVector<int32_t> rowHeightVector; //Actual row height table for each line
    rowHeightVector.reserve(richTextData.Size() * 2);

    FastVector<int32_t> rowWidthVector; //Actual text width table for each line (used for per-line horizontal alignment)
    rowWidthVector.reserve(richTextData.Size() * 2);

    FastVector<int32_t> rowTopOffsetVector; //Downward offset table for each line's content
    rowTopOffsetVector.reserve(richTextData.Size() * 2);
    SkScalar rowRightX = (SkScalar)rcDrawRect.left; //Rightmost coordinate of this line's text

    int32_t nMaxRowWidth = 0;                //Maximum line width of content (used as measured result width)
    int32_t nContentBottom = rcDrawRect.top; //Bottom edge of content (used as measured result height)

    //Save row width data and record the maximum content line width
    auto saveRowWidth = [&rowWidthVector, &nMaxRowWidth](uint32_t nRow, int32_t nWidth) {
        SaveRowWidth(rowWidthVector, nRow, nWidth);
        if (nWidth > nMaxRowWidth) {
            nMaxRowWidth = nWidth;
        }
    };

    //Font cache (font creation is relatively expensive, so reuse the same objects as much as possible; identical fonts always correspond to the same object in the index table)
    const UiFontEx* pLastFontInfo = nullptr;
    std::shared_ptr<IFont> spLastSkiaFont;

    if (pLineInfoParam != nullptr) {
        //Set starting line number
        nLineNumber = (uint32_t)pLineInfoParam->m_nStartLineIndex;
        ASSERT(pLineInfoParam->m_pLineInfoList != nullptr);
        if (pLineInfoParam->m_pLineInfoList == nullptr) {
            return UiRect();
        }
        ASSERT(nLineNumber < pLineInfoParam->m_pLineInfoList->size());
        if (nLineNumber >= pLineInfoParam->m_pLineInfoList->size()) {
            return UiRect();
        }
        //Starting logical line number
        nRowIndex = pLineInfoParam->m_nStartRowIndex;
    }

    //Drawing attributes
    SkPaint skPaint = *m_pSkPaint;
    if (uFade != 0xFF) {
        //Opacity
        skPaint.setAlpha(uFade);
    }
    UiColor textColor;

    BreakTextTempData breakTextData;            //Temporary variable for evaluating the number of drawable characters (managed externally to reduce memory allocation and improve performance)
    breakTextData.m_bNeedGlyphFonts = bBuildGlyphRuns; //Only produce glyph-hit fonts when building drawing runs is needed
    MeasureTextTempData measureTempData;        //Internal temporary variable; declared externally for speed

    //Split text by newline characters
    std::vector<std::wstring_view> lineTextViewList;

    //Internal temporary variable for text splitting during line breaking; declared externally for speed
    std::vector<uint32_t> lineSeprators;

    //Whether currently drawing a TAB (aligned to 4 characters)
    bool bDrawTabChar = false;

    //Whether currently at the start of a paragraph (first-line indent applies only to the paragraph's first line)
    bool bParagraphStart = true;

    //Lines clipped because they exceed the visible width in multi-line text (used to append ellipsis at each line end)
    struct TruncatedRowData
    {
        uint32_t m_nRowIndex = 0;    //Logical line number (local)
        uint32_t m_nLineNumber = 0;  //Physical line number
        uint32_t m_nDataIndex = 0;   //Text segment index
        int32_t m_nRowTop = 0;       //Line top coordinate
        std::shared_ptr<IFont> m_spFont; //Font of this line
        UiColor m_textColor;         //Text color of this line
    };
    std::vector<TruncatedRowData> truncatedRowList;

    //Whether text has already been drawn on the current line (to avoid extra blank lines from block-level tags)
    bool bRowHasText = false;

    //Line numbers where paragraphs end (these lines are not justified)
    std::vector<uint8_t> rowParagraphEnd;
    auto markRowParagraphEnd = [&rowParagraphEnd](uint32_t nRow) {
        if (rowParagraphEnd.size() <= nRow) {
            rowParagraphEnd.resize((size_t)nRow + 1, 0);
        }
        rowParagraphEnd[(size_t)nRow] = 1;
    };

    //Whether truncated due to exceeding the maximum line count
    bool bTruncated = false;

    //Top coordinate of the last line on truncation and whether to show an ellipsis
    int32_t nTruncatedRowTop = 0;
    bool bTruncatedEllipsis = true;

    //Text segment index where truncation occurred (for assigning the ellipsis drawing area)
    uint32_t nTruncatedDataIndex = 0;

    //Whether truncated on the current line (not yet wrapped) because non-wrapping text exceeds the visible width
    bool bTruncatedAtCurrentRow = false;

    // const std::string statHashBreakName = "DrawRichText::InternalDrawRichText Break";
    // PerformanceUtil::Instance().AddStat(statHashBreakName);
    // static const size_t statHashBreak = std::hash<std::string>{}(statHashBreakName); //2710 ms

    for (size_t index = 0; index < richTextData.Size(); ++index) {
        const RichTextData& textData = richTextData[index];
        //Parse the font, color and inline image referenced by this segment
        const UiFontEx* pFontInfo = richTextData.m_attrs.GetFont(textData.m_nFontIndex);
        const UiColor dataTextColor = richTextData.m_attrs.GetColor(textData.m_nTextColorIndex);
        const UiColor dataBgColor = richTextData.m_attrs.GetColor(textData.m_nBgColorIndex);
        const RichTextImageInfo& imageInfo = richTextData.m_attrs.GetImage(textData.m_nImageIndex);
        const std::shared_ptr<IBitmap>& pImage = imageInfo.m_pImage;
        if (textData.m_bHorizontalRule) {
            //Horizontal divider line: occupies its own line
            if (xPos > (SkScalar)rcDrawRect.left) {
                ASSERT(((int64_t)yPos + (int64_t)nRowHeight) < INT32_MAX);
                yPos += nRowHeight;
                nContentBottom = yPos;
                SaveRowHeight(rowHeightVector, nRowIndex, nRowHeight);
                saveRowWidth(nRowIndex, SkScalarCeilToInt(rowRightX - rcDrawRect.left));
                SaveRowTopOffset(rowTopOffsetVector, nRowIndex, nRowTopOffset);
                markRowParagraphEnd(nRowIndex);
                xPos = (SkScalar)rcDrawRect.left;
                rowRightX = xPos;
                nRowHeight = 0;
                nRowTopOffset = 0;
                bRowHasText = false;
                ++nRowIndex;
                ++nLineNumber;
            }
            const int32_t nHrHeight = 1;
            TPendingDrawRichText& hrData = pendingTextData.emplace_back();
            hrData.m_nDataIndex = (uint32_t)index;
            hrData.m_nLineNumber = nLineNumber;
            hrData.m_nRowIndex = nRowIndex;
            hrData.m_textStyle = textData.m_textStyle;
            hrData.m_textColor = dataTextColor;
            hrData.m_bHorizontalRule = true;
            hrData.m_destRect.left = rcDrawRect.left;
            hrData.m_destRect.right = rcDrawRect.right;
            hrData.m_destRect.top = yPos;
            hrData.m_destRect.bottom = yPos + nHrHeight;
            SaveRowHeight(rowHeightVector, nRowIndex, nHrHeight);
            saveRowWidth(nRowIndex, rcDrawRect.Width());
            SaveRowTopOffset(rowTopOffsetVector, nRowIndex, 0);
            yPos += nHrHeight;
            nContentBottom = yPos;
            xPos = (SkScalar)rcDrawRect.left;
            rowRightX = xPos;
            nRowHeight = 0;
            nRowTopOffset = 0;
            bRowHasText = false;
            ++nRowIndex;
            ++nLineNumber;
            bParagraphStart = true;
            if (bStopAtBottom && (yPos >= nBottomLimit)) {
                break;
            }
            if ((textData.m_nMaxLines > 0) && (nRowIndex >= (uint32_t)textData.m_nMaxLines)) {
                bTruncated = true;
                nTruncatedRowTop = (int32_t)(yPos - nHrHeight);
                bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                nTruncatedDataIndex = (uint32_t)index;
                break;
            }
            continue;
        }
        if (textData.m_textView.empty() && (pImage == nullptr)) {
            continue;
        }

        //First-line indent: applies only to the first line of a paragraph (pure newline characters are not indented to avoid creating a blank placeholder)
        if (bParagraphStart && (textData.m_nFirstLineIndent > 0) && (xPos <= (SkScalar)rcDrawRect.left) &&
            (HasDrawableText(textData.m_textView) || (pImage != nullptr))) {
            xPos += (SkScalar)textData.m_nFirstLineIndent;
            rowRightX = std::max(rowRightX, xPos);
        }

        //Set text color
        if (textColor != dataTextColor) {
            const UiColor& color = dataTextColor;
            //Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
            skPaint.setARGB((uint8_t)(((uint32_t)color.GetA() * (uint32_t)uFade + 127) / 255),
                            color.GetR(), color.GetG(), color.GetB());
            textColor = dataTextColor;
        }
        
        std::shared_ptr<IFont> spSkiaFont;
        if ((spLastSkiaFont != nullptr) && (pFontInfo != nullptr) && (pFontInfo == pLastFontInfo)) {
            //Reuse the font object from the cache
            spSkiaFont = spLastSkiaFont;
        }
        else {
            spSkiaFont.reset(pRenderFactory->CreateIFont());
            ASSERT(spSkiaFont != nullptr);
            if (spSkiaFont == nullptr) {
                continue;
            }
            ASSERT(pFontInfo != nullptr);
            if (pFontInfo == nullptr) {
                continue;
            }
            if (!spSkiaFont->InitFont(*pFontInfo)) {
                spSkiaFont.reset();
                continue;
            }
            spLastSkiaFont = spSkiaFont;
            pLastFontInfo = pFontInfo;
        }

        Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(spSkiaFont.get());
        ASSERT(pSkiaFont != nullptr);
        if (pSkiaFont == nullptr) {
            continue;
        }
        const SkFont* pSkFont = pSkiaFont->GetFontHandle();
        ASSERT(pSkFont != nullptr);
        if (pSkFont == nullptr) {
            continue;
        }

        FallbackFontCreator fallbackFontCreator = [this, spSkiaFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(spSkiaFont.get(), unicodeChar, glyphId);
            };

        const SkFont& skFont = *pSkFont;
        SkFontMetrics fontMetrics;
        SkScalar fFontHeight = skFont.getMetrics(&fontMetrics);     //Font height, used when wrapping
        const SkScalar textMeasuredHeight = fontMetrics.fDescent - fontMetrics.fAscent; //Height needed for the text to draw (using the font height)
        fFontHeight = textData.m_fRowSpacingMul * fFontHeight + textData.m_fRowSpacingAdd; //Apply line spacing multiplier and additional line spacing
        const int32_t nFontHeight = SkScalarCeilToInt(fFontHeight);   //Row height aligned to pixels
        nRowHeight = std::max(nRowHeight, nFontHeight);
        if (nRowHeight <= 0) {
            continue;
        }
        const uint32_t uTextStyle = textData.m_textStyle;
        const bool bSingleLineMode = (uTextStyle & DrawStringFormat::TEXT_SINGLELINE) ? true : false; //Whether in single-line mode; wrapping is disabled in single-line mode
        const bool bWordWrap = bSingleLineMode ? false : ((uTextStyle & DrawStringFormat::TEXT_WORD_WRAP) ? true : false);
        //Non-wrapping/single-line mode: measure using full content width; when generating draw cache (actual drawing), clip by visible width to avoid out-of-bounds drawing
        //Note: measurement with line info (pLineInfoParam != nullptr, e.g. RichEdit layout and cursor positioning) must measure full content,
        //so clipping is enabled only for pure draw cache (pLineInfoParam == nullptr);
        //Controls supporting horizontal scrolling (m_bCacheFullTextWidth == true) need to cache full-line text and cannot clip by visible width
        const bool bClipNoWrapText = (!bWordWrap || bSingleLineMode) && (pDrawRichTextCache != nullptr) &&
                                     (pLineInfoParam == nullptr) && !textData.m_bCacheFullTextWidth;
        bool bBreakAll = false;//Flag indicating termination

        if (pImage != nullptr) {
            //Inline image: image bottom aligns with the current text baseline; image occupies its own drawing segment
            int32_t nImageWidth = imageInfo.m_nWidth;
            int32_t nImageHeight = imageInfo.m_nHeight;
            if (nImageWidth <= 0) {
                nImageWidth = (int32_t)pImage->GetWidth();
            }
            if (nImageHeight <= 0) {
                nImageHeight = (int32_t)pImage->GetHeight();
            }
            if ((nImageWidth <= 0) || (nImageHeight <= 0)) {
                //Cannot get image dimensions; ignore this image
                continue;
            }

            //Auto-wrap: when the image does not fit on the current line, wrap first
            if (bWordWrap && (xPos > (SkScalar)rcDrawRect.left) &&
                ((xPos + (SkScalar)nImageWidth) > (SkScalar)rcDrawRect.right)) {
                xPos = (SkScalar)rcDrawRect.left;
                ASSERT(((int64_t)yPos + (int64_t)nRowHeight) < INT32_MAX);
                yPos += nRowHeight;
                nContentBottom = yPos;
                SaveRowHeight(rowHeightVector, nRowIndex, nRowHeight);
                saveRowWidth(nRowIndex, SkScalarCeilToInt(rowRightX - rcDrawRect.left));
                SaveRowTopOffset(rowTopOffsetVector, nRowIndex, nRowTopOffset);
                rowRightX = (SkScalar)rcDrawRect.left;
                nRowHeight = nFontHeight;
                nRowTopOffset = 0;
                bRowHasText = false;
                ++nRowIndex;

                if ((textData.m_nMaxLines > 0) && (nRowIndex >= (uint32_t)textData.m_nMaxLines)) {
                    //Exceeded maximum line count: stop drawing
                    bTruncated = true;
                    nTruncatedRowTop = (int32_t)(yPos - rowHeightVector[nRowIndex - 1]);
                    bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                    nTruncatedDataIndex = (uint32_t)index;
                    bBreakAll = true;
                    break;
                }
                if (bStopAtBottom && (yPos >= nBottomLimit)) {
                    //Y coordinate bottom already exceeds the target rectangle range; stop drawing
                    bBreakAll = true;
                    break;
                }
            }

            //Calculate the image drawing area: image bottom aligns to the text baseline
            const int32_t nAscent = SkScalarCeilToInt(-fontMetrics.fAscent);
            int32_t nImageBottom = yPos + nRowTopOffset + nAscent;
            int32_t nImageTop = nImageBottom - nImageHeight;
            if (nImageTop < yPos) {
                //Image is taller than this line's text: expand this line downward, align image top to line top, and shift the text baseline down accordingly
                const int32_t nShift = yPos - nImageTop;
                for (TPendingDrawRichText& pendingData : pendingTextData) {
                    if (pendingData.m_nRowIndex == nRowIndex) {
                        pendingData.m_destRect.Offset(0, nShift);
                    }
                }
                nRowTopOffset += nShift;
                nRowHeight += nShift;
                nImageTop = yPos;
                nImageBottom = yPos + nImageHeight;
            }
            nRowHeight = std::max(nRowHeight, nImageBottom - yPos);

            TPendingDrawRichText& imgData = pendingTextData.emplace_back();
            imgData.m_nDataIndex = (uint32_t)index;
            imgData.m_nLineNumber = nLineNumber;
            imgData.m_nRowIndex = nRowIndex;
            imgData.m_spImage = pImage;
            imgData.m_textStyle = textData.m_textStyle;
            imgData.m_textColor = dataTextColor;
            imgData.m_bgColor = dataBgColor;
            imgData.m_destRect.left = SkScalarTruncToInt(xPos);
            imgData.m_destRect.right = SkScalarTruncToInt(xPos) + nImageWidth;
            imgData.m_destRect.top = nImageTop;
            imgData.m_destRect.bottom = nImageBottom;
            xPos += (SkScalar)nImageWidth;
            rowRightX = std::max(rowRightX, xPos);
            bParagraphStart = false;
            bRowHasText = true;
            continue;
        }

        //Split text by newline characters
        lineTextViewList.clear();
        SplitLines(textData.m_textView, lineSeprators, lineTextViewList);

        for (const std::wstring_view& lineTextView : lineTextViewList) {
            bDrawTabChar = false;
            if (lineTextView.size() == 1) {              
                if (lineTextView[0] == L'\r') {
                    //Handle carriage return
                    if (pLineInfoParam != nullptr) {
                        OnDrawUnicodeChar(pLineInfoParam, lineTextView[0], 1, 2, nLineNumber, nLineTextRowIndex, xPos, yPos, 0, nRowHeight);
                    }
                    continue; //Ignore carriage return
                }
                if (lineTextView[0] == L'\t') {
                    //Handle TAB key
                    bDrawTabChar = true;
                }
                else if (lineTextView[0] == L'\n') {
                    //Handle newline character
                    if (pLineInfoParam != nullptr) {
                        OnDrawUnicodeChar(pLineInfoParam, lineTextView[0], 1, 2, nLineNumber, nLineTextRowIndex, xPos, yPos, 0, nRowHeight);
                    }

                    //Newline: execute line break (physical line break)
                    if (!bSingleLineMode) {
                        if (bBuildWindow && (pDrawWindow->m_nFirstRowIndex > 0) &&
                            (nRowIndex == 0) && !bRowHasText && (nRowHeight == 0)) {
                            //When building cache by window and the window's first line is empty, it must stay consistent with full layout:
                            //in full layout, this line's height was initialized to the current font height when the previous line wrapped
                            nRowHeight = nFontHeight;
                        }
                        if (!bRowHasText && (nRowHeight == 0) && (nRowIndex > 0)) {
                            //Current line is empty and row height is 0 (e.g. block tag immediately after <hr>); ignore this redundant newline to avoid creating a blank line
                            bParagraphStart = true;
                            continue;
                        }
                        xPos = (SkScalar)rcDrawRect.left;
                        ASSERT(((int64_t)yPos + (int64_t)nRowHeight) < INT32_MAX);
                        yPos += nRowHeight;
                        nContentBottom = yPos;
                        SaveRowHeight(rowHeightVector, nRowIndex, nRowHeight);
                        saveRowWidth(nRowIndex, SkScalarCeilToInt(rowRightX - rcDrawRect.left));
                        SaveRowTopOffset(rowTopOffsetVector, nRowIndex, nRowTopOffset);
                        markRowParagraphEnd(nRowIndex);
                        rowRightX = (SkScalar)rcDrawRect.left;
                        nRowHeight = nFontHeight;
                        nRowTopOffset = 0;
                        bRowHasText = false;
                        ++nRowIndex;
                        nLineTextRowIndex = 0; //Logical line index within the new physical line starts from 0
                        ++nLineNumber;
                        bParagraphStart = true;
                        if ((textData.m_nMaxLines > 0) && (nRowIndex >= (uint32_t)textData.m_nMaxLines)) {
                            //Exceeded maximum line count: stop drawing
                            bTruncated = true;
                            nTruncatedRowTop = (int32_t)(yPos - rowHeightVector[nRowIndex - 1]);
                            bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                            nTruncatedDataIndex = (uint32_t)index;
                            bBreakAll = true;
                            break;
                        }
                    }
                    continue; //Process next line
                }
            }

            //Start index of text to draw
            const size_t textCount = lineTextView.size();
            size_t textStartIndex = 0;
            while (textStartIndex < textCount) {
                //Estimate text drawing area
                size_t byteLength = (textCount - textStartIndex) * textCharSize;                
                SkScalar maxWidth = SkIntToScalar(rcDrawRect.right) - xPos;//Available width
                if (!bWordWrap || bSingleLineMode) {
                    //No auto-wrap or single-line mode: use full content width when measuring;
                    //when generating draw cache (actual drawing), clip by visible width to avoid text drawing out of bounds
                    //(controls supporting horizontal scrolling do not clip and cache full-line text)
                    if (!bClipNoWrapText) {
                        maxWidth = SK_FloatInfinity;
                    }
                }
                //if (maxWidth <= 0.0f) {
                //    ASSERT(maxWidth > 0);
                //}
                maxWidth = std::max(maxWidth, 0.0f);
                SkScalar textMeasuredWidth = 0;  //Estimated required width for the text to draw

                breakTextData.glyphIDs.clear();
                breakTextData.glyphChars.clear();
                breakTextData.glyphWidths.clear();

                size_t nDrawLength = 0;
                if (bDrawTabChar) {
                    ASSERT(textCount == 1);
                    // Get the width of the next space in the current font
                    const std::wstring blank = L"0";
                    SkScalar standardCharWidth = skFont.measureText(blank.c_str(), sizeof(std::wstring::value_type), textEncoding, nullptr, &skPaint);
                    // Each tab stop = 4 standard character widths
                    const int TAB_COUNT = 4;
                    SkScalar tabStopWidth = standardCharWidth * TAB_COUNT;

                    // Calculate how much width is needed at the current position to reach the next tab stop
                    // Tab stops are computed using in-line offset (relative to the text area left boundary) to avoid absolute coordinates
                    SkScalar currentX = xPos - SkIntToScalar(rcDrawRect.left);
                    SkScalar remainder = fmod(currentX, tabStopWidth);
                    SkScalar tabWidth = tabStopWidth - remainder; // Final tab width

                    // Final tab width
                    textMeasuredWidth = tabWidth;
                    nDrawLength = textCount * sizeof(std::wstring::value_type);
                    if (nDrawLength > 0) {
                        //TAB key treated as one character
                        breakTextData.glyphChars.clear();
                        breakTextData.glyphWidths.clear();
                        breakTextData.glyphIDs.resize(1, 0);
                        breakTextData.glyphChars.resize(1, sizeof(std::wstring::value_type));
                        breakTextData.glyphWidths.resize(1, tabWidth);
                    }
                }
                else {
                    //breakText function accounts for about 40% of execution time
                    //PerformanceStatFast ssStatHashBreak(statHashBreak);
                    nDrawLength = DrawSkiaText::BreakText(lineTextView.data() + textStartIndex,
                                                          byteLength, textEncoding,
                                                          skFont, fallbackFontCreator, skPaint,
                                                          maxWidth, &textMeasuredWidth, 
                                                          measureTempData, &breakTextData);
                }

                bool bEllipsisTruncated = false;    //Whether drawing content was truncated to reserve width for the ellipsis
                if (bClipNoWrapText && (nDrawLength < byteLength) && textData.m_bTextOverflowEllipsis && !bDrawTabChar) {
                    //Non-wrapping text: remaining content exceeds visible width; need to reserve width for the trailing ellipsis.
                    //Directly take the prefix that fits from already broken glyph data, avoiding full line breaking of the same text again
                    const SkScalar fEllipsisWidth = skFont.measureText(g_ellipsisText, sizeof(std::wstring::value_type), textEncoding, nullptr, &skPaint);
                    const SkScalar fPrefixWidth = std::max(maxWidth - fEllipsisWidth, 0.0f);
                    const size_t nGlyphCount = breakTextData.glyphWidths.size();
                    size_t nKeepCount = 0;      //Number of retained glyphs
                    size_t nKeepBytes = 0;      //Number of retained text bytes
                    SkScalar fKeepWidth = 0;    //Width of retained text
                    for (size_t nGlyph = 0; nGlyph < nGlyphCount; ++nGlyph) {
                        const SkScalar fGlyphWidth = breakTextData.glyphWidths[nGlyph];
                        if ((fKeepWidth > 0.01) && ((fKeepWidth + fGlyphWidth) > fPrefixWidth)) {
                            //Width limit reached (keep at least one character, consistent with BreakText behavior)
                            break;
                        }
                        fKeepWidth += fGlyphWidth;
                        nKeepBytes += breakTextData.glyphChars[nGlyph];
                        ++nKeepCount;
                    }
                    if (nKeepCount < nGlyphCount) {
                        breakTextData.glyphIDs.resize(nKeepCount);
                        breakTextData.glyphChars.resize(nKeepCount);
                        breakTextData.glyphWidths.resize(nKeepCount);
                        if (!breakTextData.glyphFonts.empty()) {
                            breakTextData.glyphFonts.resize(nKeepCount);
                        }
                        nDrawLength = nKeepBytes;
                        textMeasuredWidth = fKeepWidth;
                        maxWidth = fPrefixWidth;
                        bEllipsisTruncated = true;
                    }
                }

                //Letter spacing: BreakText calculates with font default spacing; here adjust the number of drawable glyphs according to letter spacing
                if (!bDrawTabChar && (nDrawLength > 0) && (textData.m_fLetterSpacing > 0.0f)) {
                    while (!breakTextData.glyphWidths.empty()) {
                        SkScalar fTotalWidth = 0;
                        const size_t nGlyphCount = breakTextData.glyphWidths.size();
                        for (size_t nGlyph = 0; nGlyph < nGlyphCount; ++nGlyph) {
                            fTotalWidth += breakTextData.glyphWidths[nGlyph];
                            if ((nGlyph + 1) < nGlyphCount) {
                                fTotalWidth += textData.m_fLetterSpacing;
                            }
                        }
                        if ((nGlyphCount <= 1) || (fTotalWidth <= maxWidth)) {
                            //Current glyph fits
                            textMeasuredWidth = fTotalWidth;
                            nDrawLength = 0;
                            for (size_t nGlyph = 0; nGlyph < nGlyphCount; ++nGlyph) {
                                nDrawLength += breakTextData.glyphChars[nGlyph];
                            }
                            break;
                        }
                        //If it does not fit, remove the last glyph and recalculate
                        const size_t nLastGlyph = nGlyphCount - 1;
                        nDrawLength -= breakTextData.glyphChars[nLastGlyph];
                        breakTextData.glyphIDs.resize(nLastGlyph);
                        breakTextData.glyphChars.resize(nLastGlyph);
                        breakTextData.glyphWidths.resize(nLastGlyph);
                    }
                }

                //Validate
                bool bBreakTextError = false;
                if (nDrawLength == 0) {
                    ASSERT(breakTextData.glyphIDs.empty() && breakTextData.glyphChars.empty() && breakTextData.glyphWidths.empty());
                    if (!breakTextData.glyphIDs.empty() || !breakTextData.glyphChars.empty() || !breakTextData.glyphWidths.empty()) {
                        bBreakTextError = true;
                    }
                }
                else {
                    ASSERT(!breakTextData.glyphIDs.empty() && !breakTextData.glyphChars.empty() && !breakTextData.glyphWidths.empty());
                    if ((breakTextData.glyphIDs.size() != breakTextData.glyphChars.size()) ||
                        (breakTextData.glyphIDs.size() != breakTextData.glyphWidths.size())) {
                        bBreakTextError = true;
                    }
                }
                if (bBreakTextError) {
                    //Error (BreakText returned an abnormal value)
                    bBreakAll = true;
                    break;
                }
                
                if (nDrawLength == 0) {
                    //At line start the available width is maximal; if still unable to draw any character, cannot continue drawing
                    const bool bAtRowStart = (xPos <= SkIntToScalar(rcDrawRect.left));
                    if (!bWordWrap || bSingleLineMode || bAtRowStart) {
                        //Error (cannot wrap, or still insufficient after wrapping)
                        if (bClipNoWrapText) {
                            //Non-wrapping text exceeds visible width: handle as truncation (append ellipsis at line end if necessary)
                            bTruncated = true;
                            bTruncatedAtCurrentRow = true;
                            bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                            nTruncatedRowTop = yPos;
                            nTruncatedDataIndex = (uint32_t)index;
                        }
                        bBreakAll = true;
                        break;
                    }
                }
                else {
                    TPendingDrawRichText& newPendingTextData = pendingTextData.emplace_back();
                    newPendingTextData.m_nDataIndex = (uint32_t)index;
                    newPendingTextData.m_nLineNumber = nLineNumber;
                    newPendingTextData.m_nRowIndex = nRowIndex;
                    newPendingTextData.m_textView = std::wstring_view(lineTextView.data() + textStartIndex, nDrawLength / textCharSize);
                    newPendingTextData.m_spFont = spSkiaFont;

                    newPendingTextData.m_bgColor = dataBgColor;
                    newPendingTextData.m_textColor = dataTextColor;
                    newPendingTextData.m_textStyle = textData.m_textStyle;
                    newPendingTextData.m_bTextOverflowEllipsis = textData.m_bTextOverflowEllipsis;
                    newPendingTextData.m_fLetterSpacing = textData.m_fLetterSpacing;
                    newPendingTextData.m_nGlyphCount = (uint32_t)breakTextData.glyphIDs.size();

                    //Build glyph runs for drawing: drawing submits them in bulk directly without re-breaking lines or parsing glyphs.
                    //Glyph IDs and widths reuse line-breaking results directly, ensuring drawing positions match layout-stage typography.
                    if (!bDrawTabChar && bBuildGlyphRuns && !bEllipsisTruncated) {
                        size_t nGlyphCount = breakTextData.glyphIDs.size();
                        if (breakTextData.glyphFonts.size() < nGlyphCount) {
                            //Letter spacing adjustment may trim trailing glyphs; in that case take the intersection of glyph ID/width/font arrays
                            nGlyphCount = breakTextData.glyphFonts.size();
                        }
                        if (nGlyphCount > 0) {
                            size_t nTextBytes = 0;
                            for (size_t nIndex = 0; nIndex < nGlyphCount; ++nIndex) {
                                nTextBytes += breakTextData.glyphChars[nIndex];
                            }
                            //Trailing whitespace does not participate in drawing (consistent with SkTextBox behavior, avoiding impact on horizontal alignment)
                            while ((nGlyphCount > 0) && (nTextBytes >= textCharSize) &&
                                   (newPendingTextData.m_textView[(nTextBytes / textCharSize) - 1] == L' ')) {
                                --nGlyphCount;
                                nTextBytes -= textCharSize;
                            }
                            //Glyph count must match glyphs participating in drawing (for justification, distribute extra spacing according to actual drawn glyph count)
                            newPendingTextData.m_nGlyphCount = (uint32_t)nGlyphCount;
                            if (nGlyphCount > 0) {
                                std::shared_ptr<TextGlyphRunList> spGlyphRuns = std::make_shared<TextGlyphRunList>();
                                DrawSkiaText::BuildTextRuns(breakTextData.glyphIDs.data(),
                                                            breakTextData.glyphWidths.data(),
                                                            breakTextData.glyphFonts.data(),
                                                            nGlyphCount, *spGlyphRuns,
                                                            newPendingTextData.m_fGlyphRunsWidth);
                                newPendingTextData.m_spGlyphRuns = std::move(spGlyphRuns);
                            }
                        }
                    }

                    bParagraphStart = false;
                    bRowHasText = true;

                    //Rectangle area needed to draw text
                    newPendingTextData.m_destRect.left = SkScalarTruncToInt(xPos); //Left value: truncate directly; drop the fractional part if present

                    SkScalar fRight = xPos + textMeasuredWidth;             //Right value: if fractional, add 1 pixel
                    newPendingTextData.m_destRect.right = SkScalarCeilToInt(fRight);
                    newPendingTextData.m_destRect.top = yPos + nRowTopOffset + textData.m_nBaselineOffset;
                    newPendingTextData.m_destRect.bottom = newPendingTextData.m_destRect.top + SkScalarCeilToInt(textMeasuredHeight); //Record actual character height
                    rowRightX = std::max(rowRightX, fRight); //Update the rightmost coordinate of this line

                    if (pLineInfoParam != nullptr) {
                        //Evaluate the rectangle range of each character
                        const size_t glyphCount = breakTextData.glyphChars.size();
                        SkScalar glyphWidth = 0;
                        uint8_t glyphCharCount = 0;
                        SkScalar glyphLeft = (SkScalar)SkScalarTruncToInt(xPos);
                        for (size_t glyphIndex = 0; glyphIndex < glyphCount; ++glyphIndex) {
                            glyphWidth = breakTextData.glyphWidths[glyphIndex];     //Character width
                            glyphCharCount = breakTextData.glyphChars[glyphIndex];  //Number of bytes this character occupies, 2 or 4
                            ASSERT((glyphCharCount == 2) || (glyphCharCount == 4));
                            ASSERT((glyphCharCount % sizeof(std::wstring::value_type)) == 0);
                            glyphCharCount /= sizeof(std::wstring::value_type); //Convert to StringW encoded character count for internal use
                            ASSERT((glyphCharCount == 1) || (glyphCharCount == 2)); //Number of characters this character occupies (UTF16 encoding, may be 1 or 2)
                            OnDrawUnicodeChar(pLineInfoParam, 0, glyphCharCount, glyphCount, nLineNumber, nLineTextRowIndex, glyphLeft, yPos, glyphWidth, nRowHeight);
                            glyphLeft += glyphWidth;
                        }
                    }
                }

                if (bClipNoWrapText && (nDrawLength < byteLength)) {
                    //Non-wrapping text exceeds visible width: truncate remaining content on the current line (append ellipsis at line end if necessary)
                    if (bSingleLineMode) {
                        //Single-line mode: no subsequent text lines; stop drawing
                        bTruncated = true;
                        bTruncatedAtCurrentRow = true;
                        bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                        nTruncatedRowTop = yPos;
                        nTruncatedDataIndex = (uint32_t)index;
                        bBreakAll = true;
                        break;
                    }
                    //Multi-line and no auto-wrap: only truncate the current line; subsequent text lines must continue drawing (cannot stop the whole drawing flow)
                    if (textData.m_bTextOverflowEllipsis) {
                        TruncatedRowData rowData;
                        rowData.m_nRowIndex = nRowIndex;
                        rowData.m_nLineNumber = nLineNumber;
                        rowData.m_nDataIndex = (uint32_t)index;
                        rowData.m_nRowTop = yPos;
                        rowData.m_spFont = spSkiaFont;
                        rowData.m_textColor = dataTextColor;
                        truncatedRowList.push_back(rowData);
                    }
                    ASSERT(((int64_t)xPos + (int64_t)textMeasuredWidth) < INT32_MAX);
                    xPos += textMeasuredWidth;
                    rowRightX = std::max(rowRightX, xPos);
                    textStartIndex = textCount; //End drawing the current line; subsequent newline character advances to the next line
                    continue;
                }

                bool bNextRow = false; //Flag indicating whether a line break is needed
                if (nDrawLength < byteLength) {
                    //Insufficient width; need line break
                    if (!bSingleLineMode) {
                        bNextRow = true;
                    }                    
                    textStartIndex += nDrawLength / textCharSize;
                    ASSERT(((int64_t)xPos + (int64_t)textMeasuredWidth) < INT32_MAX);
                    xPos += textMeasuredWidth;
                }
                else {
                    //Current line can accommodate text drawing
                    textStartIndex = textCount;//Marker; end loop
                    ASSERT(((int64_t)xPos + (int64_t)textMeasuredWidth) < INT32_MAX);
                    xPos += textMeasuredWidth;
                    //When text exactly fills a line and there is no more text after it, no line break is needed (avoid counting an extra line)
                    const bool bHasMoreData = (index + 1) < richTextData.Size();
                    if ((xPos > nTextRectRightMax) || ((xPos >= nTextRectRightMax) && bHasMoreData)) {
                        //X coordinate right side already exceeds target rectangle range
                        if (bBreakWhenOutOfRect && bSingleLineMode) {
                            //Single-line mode; stop drawing
                            bBreakAll = true;
                            break;
                        }
                        else if (bWordWrap && !bSingleLineMode) {
                            //In auto-wrap mode, wrap the line
                            bNextRow = true;
                        }
                    }
                }

                if (bNextRow) {
                    //Newline: execute line break (logical line break; nLineNumber is not incremented)
                    xPos = (SkScalar)rcDrawRect.left;
                    ASSERT(((int64_t)yPos + (int64_t)nRowHeight) < INT32_MAX);
                    yPos += nRowHeight;
                    nContentBottom = yPos;
                    SaveRowHeight(rowHeightVector, nRowIndex, nRowHeight);
                    saveRowWidth(nRowIndex, SkScalarCeilToInt(rowRightX - rcDrawRect.left));
                    SaveRowTopOffset(rowTopOffsetVector, nRowIndex, nRowTopOffset);
                    rowRightX = (SkScalar)rcDrawRect.left;
                    nRowHeight = nFontHeight;
                    nRowTopOffset = 0;
                    bRowHasText = false;
                    ++nRowIndex;
                    ++nLineTextRowIndex;

                    if ((textData.m_nMaxLines > 0) && (nRowIndex >= (uint32_t)textData.m_nMaxLines)) {
                        //Exceeded maximum line count: stop drawing
                        bTruncated = true;
                        nTruncatedRowTop = (int32_t)(yPos - rowHeightVector[nRowIndex - 1]);
                        bTruncatedEllipsis = textData.m_bTextOverflowEllipsis;
                        nTruncatedDataIndex = (uint32_t)index;
                        bBreakAll = true;
                        break;
                    }

                    if (bStopAtBottom && (yPos >= nBottomLimit)) {
                        //Y coordinate bottom already exceeds the target rectangle range; stop drawing
                        bBreakAll = true;
                        break;
                    }
                }
            }
            if (bBreakAll) {
                break;
            }
        }
        if (bBreakAll) {
            break;
        }
    }

    //Record the last line's row height: if the last line has no content it is not counted (e.g. text ends with newline), avoiding an extra line;
    //When non-wrapping text is truncated on the current line, even if no text has been drawn on that line, the row height still needs to be recorded (used to draw the ellipsis)
    if (bRowHasText || rowHeightVector.empty() || bTruncatedAtCurrentRow) {
        SaveRowHeight(rowHeightVector, nRowIndex, nRowHeight);
        saveRowWidth(nRowIndex, SkScalarCeilToInt(rowRightX - rcDrawRect.left));
        SaveRowTopOffset(rowTopOffsetVector, nRowIndex, nRowTopOffset);
        nContentBottom = yPos + nRowHeight;
    }

    //Text truncated: append ellipsis at the end of the last line (not appended when text_overflow="clip")
    if (bTruncated && bTruncatedEllipsis && (spLastSkiaFont != nullptr) &&
        ((nRowIndex > 0) || bTruncatedAtCurrentRow)) {
        const uint32_t nLastRow = bTruncatedAtCurrentRow ? nRowIndex : (nRowIndex - 1);
        Font_Skia* pLastFont = dynamic_cast<Font_Skia*>(spLastSkiaFont.get());
        const SkFont* pLastSkFont = (pLastFont != nullptr) ? pLastFont->GetFontHandle() : nullptr;
        if ((pLastSkFont != nullptr) && (nLastRow < rowHeightVector.size()) && (nLastRow < rowWidthVector.size())) {
            FallbackFontCreator fallbackFontCreator = [this, spLastSkiaFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
                return DrawSkiaText::CreateFallbackFont(spLastSkiaFont.get(), unicodeChar, glyphId);
                };
            const SkScalar fEllipsisWidth = DrawSkiaText::MeasureTextChar(*pLastSkFont, (DUTF32Char)0x2026, nullptr, m_pSkPaint, fallbackFontCreator, true);
            SkScalar fLeft = (SkScalar)rcDrawRect.left + (SkScalar)rowWidthVector[nLastRow];
            if ((fLeft + fEllipsisWidth) > (SkScalar)rcDrawRect.right) {
                fLeft = (SkScalar)rcDrawRect.right - fEllipsisWidth;
            }
            fLeft = std::max(fLeft, (SkScalar)rcDrawRect.left);

            TPendingDrawRichText& ellipsisData = pendingTextData.emplace_back();
            ellipsisData.m_nDataIndex = nTruncatedDataIndex;
            ellipsisData.m_nLineNumber = nLineNumber;
            ellipsisData.m_nRowIndex = nLastRow;
            ellipsisData.m_textView = GetEllipsisTextView();
            ellipsisData.m_spFont = spLastSkiaFont;
            ellipsisData.m_textColor = textColor;
            ellipsisData.m_destRect.left = SkScalarTruncToInt(fLeft);
            ellipsisData.m_destRect.right = SkScalarCeilToInt(fLeft + fEllipsisWidth + 1);
            int32_t nLastRowTopOffset = 0;
            if (nLastRow < rowTopOffsetVector.size()) {
                nLastRowTopOffset = rowTopOffsetVector[nLastRow];
            }
            ellipsisData.m_destRect.top = nTruncatedRowTop + nLastRowTopOffset;
            ellipsisData.m_destRect.bottom = ellipsisData.m_destRect.top + rowHeightVector[nLastRow] - nLastRowTopOffset;
        }
    }

    //Multi-line and no auto-wrap: each clipped line needs an ellipsis appended at its end
    for (const TruncatedRowData& rowData : truncatedRowList) {
        if ((rowData.m_nRowIndex >= rowHeightVector.size()) || (rowData.m_nRowIndex >= rowWidthVector.size())) {
            continue;
        }
        Font_Skia* pRowFont = dynamic_cast<Font_Skia*>(rowData.m_spFont.get());
        const SkFont* pRowSkFont = (pRowFont != nullptr) ? pRowFont->GetFontHandle() : nullptr;
        if (pRowSkFont == nullptr) {
            continue;
        }
        FallbackFontCreator fallbackFontCreator = [this, &rowData](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(rowData.m_spFont.get(), unicodeChar, glyphId);
            };
        const SkScalar fEllipsisWidth = DrawSkiaText::MeasureTextChar(*pRowSkFont, (DUTF32Char)0x2026, nullptr, m_pSkPaint, fallbackFontCreator, true);
        SkScalar fLeft = (SkScalar)rcDrawRect.left + (SkScalar)rowWidthVector[rowData.m_nRowIndex];
        if ((fLeft + fEllipsisWidth) > (SkScalar)rcDrawRect.right) {
            fLeft = (SkScalar)rcDrawRect.right - fEllipsisWidth;
        }
        fLeft = std::max(fLeft, (SkScalar)rcDrawRect.left);

        TPendingDrawRichText& ellipsisData = pendingTextData.emplace_back();
        ellipsisData.m_nDataIndex = rowData.m_nDataIndex;
        ellipsisData.m_nLineNumber = rowData.m_nLineNumber;
        ellipsisData.m_nRowIndex = rowData.m_nRowIndex;
        ellipsisData.m_textView = GetEllipsisTextView();
        ellipsisData.m_spFont = rowData.m_spFont;
        ellipsisData.m_textColor = rowData.m_textColor;
        ellipsisData.m_destRect.left = SkScalarTruncToInt(fLeft);
        ellipsisData.m_destRect.right = SkScalarCeilToInt(fLeft + fEllipsisWidth + 1);
        int32_t nTruncatedRowTopOffset = 0;
        if (rowData.m_nRowIndex < rowTopOffsetVector.size()) {
            nTruncatedRowTopOffset = rowTopOffsetVector[rowData.m_nRowIndex];
        }
        ellipsisData.m_destRect.top = rowData.m_nRowTop + nTruncatedRowTopOffset;
        ellipsisData.m_destRect.bottom = ellipsisData.m_destRect.top + rowHeightVector[rowData.m_nRowIndex] - nTruncatedRowTopOffset;
    }

    //Per-line justification: distribute remaining width within the line evenly among each glyph in the line
    const int32_t nAvailableWidth = rcDrawRect.Width();
    if ((nAvailableWidth > 0) && !pendingTextData.empty()) {
        std::vector<uint32_t> rowGlyphCount(rowWidthVector.size(), 0);
        std::vector<uint8_t> rowHasImage(rowWidthVector.size(), 0);
        for (const TPendingDrawRichText& textData : pendingTextData) {
            if (textData.m_nRowIndex >= rowGlyphCount.size()) {
                continue;
            }
            if (textData.m_spImage != nullptr) {
                //Lines containing inline images are not justified (image width is fixed and cannot share extra spacing)
                rowHasImage[textData.m_nRowIndex] = 1;
            }
            else if (!textData.m_bHorizontalRule) {
                rowGlyphCount[textData.m_nRowIndex] += textData.m_nGlyphCount;
            }
        }
        size_t nLastRowIndex = rowWidthVector.empty() ? 0 : (rowWidthVector.size() - 1);
        if (bBuildWindow && (pDrawWindow->m_nTotalRowCount > pDrawWindow->m_nFirstRowIndex)) {
            //When building by window, the last line is the last line of the whole document (local line number)
            nLastRowIndex = (size_t)(pDrawWindow->m_nTotalRowCount - 1 - pDrawWindow->m_nFirstRowIndex);
        }
        for (TPendingDrawRichText& textData : pendingTextData) {
            if (textData.m_bHorizontalRule || (textData.m_spImage != nullptr) ||
                ((textData.m_textStyle & DrawStringFormat::TEXT_HJUSTIFY) == 0)) {
                continue;
            }
            if ((textData.m_nRowIndex >= nLastRowIndex) || (textData.m_nRowIndex >= rowWidthVector.size())) {
                continue; //Last line is not justified
            }
            if ((textData.m_nRowIndex < rowHasImage.size()) && (rowHasImage[textData.m_nRowIndex] != 0)) {
                continue; //Lines containing inline images are not justified
            }
            if ((textData.m_nRowIndex < rowParagraphEnd.size()) && (rowParagraphEnd[textData.m_nRowIndex] != 0)) {
                continue; //Last line of a paragraph is not justified
            }
            const int32_t nRowWidth = rowWidthVector[textData.m_nRowIndex];
            const uint32_t nGlyphCount = rowGlyphCount[textData.m_nRowIndex];
            if ((nGlyphCount > 1) && (nRowWidth > 0) && (nRowWidth < nAvailableWidth)) {
                textData.m_fJustifySpacing = (SkScalar)(nAvailableWidth - nRowWidth) / (SkScalar)(nGlyphCount - 1);
            }
        }
    }

    //Update each line's row height (only by determining row height in advance can vertically aligned text be drawn correctly)
    for (TPendingDrawRichText& textData : pendingTextData) {
        if (textData.m_spImage != nullptr) {
            //Inline image height is determined by the image itself and does not change with row height
            continue;
        }
        if (textData.m_nRowIndex < rowHeightVector.size()) {
            int32_t nTextRowTopOffset = 0;
            if (textData.m_nRowIndex < rowTopOffsetVector.size()) {
                nTextRowTopOffset = rowTopOffsetVector[textData.m_nRowIndex];
            }
            //When this line's content shifts down as a whole, the text rectangle bottom should not exceed this line's bottom
            textData.m_destRect.bottom = textData.m_destRect.top + rowHeightVector[textData.m_nRowIndex] - nTextRowTopOffset;
        }
    }

    //Per-line horizontal alignment: calculate starting offset per line (horizontal center or right align)
    if (!bMeasureOnly) {
        for (TPendingDrawRichText& textData : pendingTextData) {
            if (textData.m_nRowIndex >= rowWidthVector.size()) {
                continue;
            }
            const int32_t nRowWidth = rowWidthVector[textData.m_nRowIndex];
            if ((nRowWidth > 0) && (nRowWidth < nAvailableWidth)) {
                int32_t nXOffset = 0;
                if (textData.m_textStyle & DrawStringFormat::TEXT_HCENTER) {
                    nXOffset = (nAvailableWidth - nRowWidth) / 2;
                }
                else if (textData.m_textStyle & DrawStringFormat::TEXT_RIGHT) {
                    nXOffset = nAvailableWidth - nRowWidth;
                }
                if (nXOffset > 0) {
                    textData.m_destRect.Offset(nXOffset, 0);
                }
            }
        }
    }

    if (pRichTextRects != nullptr) {
        pRichTextRects->clear();
        pRichTextRects->resize(richTextData.Size());
        for (const TPendingDrawRichText& textData : pendingTextData) {
            //Save drawing target area; the same text may have multiple areas (when wrapping)
            ASSERT(textData.m_nDataIndex < pRichTextRects->size());
            std::vector<UiRect>& textRects = (*pRichTextRects)[textData.m_nDataIndex];
            textRects.push_back(textData.m_destRect); 
        }
    }

    if (pDrawRichTextCache != nullptr) {
        //Generate draw cache without executing drawing
        std::shared_ptr<DrawRichTextCache> spDrawRichTextCache = std::make_shared<DrawRichTextCache>();
        *pDrawRichTextCache = spDrawRichTextCache;
        spDrawRichTextCache->m_richTextData = richTextData;
        spDrawRichTextCache->m_textRect = rcTextRect;

        spDrawRichTextCache->m_textEncoding = textEncoding;
        spDrawRichTextCache->m_textCharSize = textCharSize;

        if (bBuildWindow) {
            //Build by window: convert local line number to global line number (row height and row width tables still indexed by local line number)
            const uint32_t nRowBase = pDrawWindow->m_nFirstRowIndex;
            const uint32_t nLineBase = pDrawWindow->m_nFirstLineNumber;
            for (TPendingDrawRichText& textData : pendingTextData) {
                textData.m_nRowIndex += nRowBase;
                textData.m_nLineNumber += nLineBase;
            }
            spDrawRichTextCache->m_nFirstRowIndex = nRowBase;
            spDrawRichTextCache->m_nFirstLineNumber = nLineBase;
            spDrawRichTextCache->m_nLineCount = (uint32_t)richTextData.Size();
            spDrawRichTextCache->m_nTotalRowCount = pDrawWindow->m_nTotalRowCount;
        }

        spDrawRichTextCache->m_pendingTextData.swap(pendingTextData);
        spDrawRichTextCache->m_rowWidthVector.assign(rowWidthVector.begin(), rowWidthVector.end());
    }
    else if (!bMeasureOnly) {
        UiRect rcTemp;
        for (const TPendingDrawRichText& textData : pendingTextData) {
            //Execute drawing
            const UiRect& rcDestRect = textData.m_destRect;
            if (!UiRect::Intersect(rcTemp, rcDestRect, rcTextRect)) {
                continue;
            }

            //Draw horizontal divider line
            if (textData.m_bHorizontalRule) {
                m_pRender->FillRect(UiRectF::MakeFromRect(rcTemp), textData.m_textColor, uFade);
                continue;
            }

            //Draw inline image
            if (textData.m_spImage != nullptr) {
                const int32_t nImageWidth = (int32_t)textData.m_spImage->GetWidth();
                const int32_t nImageHeight = (int32_t)textData.m_spImage->GetHeight();
                if ((nImageWidth > 0) && (nImageHeight > 0)) {
                    if (!textData.m_bgColor.IsEmpty()) {
                        m_pRender->FillRect(UiRectF::MakeFromRect(rcDestRect), textData.m_bgColor, uFade);
                    }
                    ImageDrawParam drawParam;
                    drawParam.uFade = uFade;
                    drawParam.rcPaint = rcTemp;
                    m_pRender->DrawImage(textData.m_spImage.get(), rcDestRect,
                                         UiRect(0, 0, nImageWidth, nImageHeight), drawParam);
                }
                continue;
            }

            //Draw text background color (not drawn when there is no background color, consistent with the logic when using cache)
            if (!textData.m_bgColor.IsEmpty()) {
                m_pRender->FillRect(UiRectF::MakeFromRect(rcDestRect), textData.m_bgColor, uFade);
            }

            if (textColor != textData.m_textColor) {
                const UiColor& color = textData.m_textColor;
                //Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
                skPaint.setARGB((uint8_t)(((uint32_t)color.GetA() * (uint32_t)uFade + 127) / 255),
                                color.GetR(), color.GetG(), color.GetB());
                textColor = textData.m_textColor;
            }

            //When not auto-wrapping, clip overflow to the control area; when ellipsis is enabled, show ellipsis at the clip point
            uint32_t uDrawFormat = textData.m_textStyle | DrawStringFormat::TEXT_SINGLELINE;
            UiRect rcDrawText = rcDestRect;
            if (!(textData.m_textStyle & DrawStringFormat::TEXT_WORD_WRAP) &&
                textData.m_bTextOverflowEllipsis && (rcDrawText.right > rcTextRect.right)) {
                rcDrawText.right = rcTextRect.right;
                uDrawFormat |= DrawStringFormat::TEXT_END_ELLIPSIS;
            }
            if (rcDrawText.right <= rcDrawText.left) {
                continue;
            }

            //Draw text
            if ((textData.m_textView.size() == 1) && (textData.m_textView[0] == L'\t')) {
                //Draw TAB key
                const char* text = (const char*)" ";
                const size_t len = 1; //Number of bytes
                DrawTextString(rcDrawText, text, len, SkTextEncoding::kUTF8,
                               uDrawFormat,
                               skPaint, textData.m_spFont.get());
            }
            else {
                //Letter spacing + extra justification spacing
                const SkScalar fSpacing = textData.m_fLetterSpacing + textData.m_fJustifySpacing;
                DrawTextRun(rcDrawText, textData.m_textView, textCharSize, textEncoding,
                            uDrawFormat, skPaint, textData.m_spFont.get(), fSpacing,
                            textData.m_spGlyphRuns.get(), textData.m_fGlyphRunsWidth);
            }
        }
    }
    //Return maximum line width and total height of content (starting from (0,0), independent of input coordinate system)
    return UiRect(0, 0, nMaxRowWidth, nContentBottom - rcDrawRect.top);
}

bool DrawRichText::CreateDrawRichTextCacheInRange(const UiRect& rcTextRect,
                                                  const UiSize& szScrollOffset,
                                                  IRenderFactory* pRenderFactory,
                                                  const RichTextDataList& richTextData,
                                                  const RichTextDrawWindow& drawWindow,
                                                  std::shared_ptr<DrawRichTextCache>& pDrawRichTextCache)
{
    pDrawRichTextCache.reset();
    if (richTextData.IsEmpty()) {
        return false;
    }
    InternalDrawRichText(rcTextRect, szScrollOffset, pRenderFactory, richTextData, 255, true,
                         nullptr, &pDrawRichTextCache, nullptr, &drawWindow);
    return pDrawRichTextCache != nullptr;
}

void DrawRichText::DrawTextRun(const UiRect& textRect, const std::wstring_view& textView, size_t textCharSize,
                               SkTextEncoding textEncoding, uint32_t uFormat,
                               const SkPaint& skPaint, IFont* pFont, float fSpacing,
                               const TextGlyphRunList* pGlyphRuns, float fGlyphRunsWidth) const
{
    if (textView.empty() || (pFont == nullptr)) {
        return;
    }

    //When layout has already produced glyph run results, submit in bulk directly (no re-breaking lines or parsing characters).
    //When ellipsis is enabled drawing content is truncated, and underline/strikethrough need lines drawn after text; these two cases still use the original implementation.
    if ((pGlyphRuns != nullptr) && !pGlyphRuns->IsEmpty() &&
        (m_pSkCanvas != nullptr) && (m_pSkPointOrg != nullptr) &&
        ((uFormat & (DrawStringFormat::TEXT_END_ELLIPSIS | DrawStringFormat::TEXT_PATH_ELLIPSIS)) == 0)) {
        Font_Skia* pRunFont = dynamic_cast<Font_Skia*>(pFont);
        const SkFont* pRunSkFont = (pRunFont != nullptr) ? pRunFont->GetFontHandle() : nullptr;
        if ((pRunSkFont != nullptr) && !pRunFont->IsUnderline() && !pRunFont->IsStrikeOut()) {
            size_t nGlyphCount = 0;
            const size_t nRunCount = pGlyphRuns->GetRunCount();
            for (size_t nRunIndex = 0; nRunIndex < nRunCount; ++nRunIndex) {
                nGlyphCount += pGlyphRuns->GetRun(nRunIndex).m_nCount;
            }
            //Actual width of the entire text segment (including letter spacing)
            SkScalar fTotalWidth = fGlyphRunsWidth;
            if ((fSpacing > 0.0f) && (nGlyphCount > 1)) {
                fTotalWidth += (SkScalar)(nGlyphCount - 1) * fSpacing;
            }

            SkFontMetrics fontMetrics;
            pRunSkFont->getMetrics(&fontMetrics);
            const SkScalar fTextHeight = fontMetrics.fDescent - fontMetrics.fAscent;
            const SkScalar fBoxWidth = SkIntToScalar(textRect.Width());
            const SkScalar fBoxHeight = SkIntToScalar(textRect.Height());

            //Horizontal alignment
            SkScalar fX = SkIntToScalar(textRect.left);
            if (fTotalWidth < fBoxWidth) {
                if (uFormat & DrawStringFormat::TEXT_HCENTER) {
                    fX += (fBoxWidth - fTotalWidth) / 2;
                }
                else if (uFormat & DrawStringFormat::TEXT_RIGHT) {
                    fX += fBoxWidth - fTotalWidth;
                }
            }

            //Vertical alignment
            SkScalar fTop = SkIntToScalar(textRect.top);
            if (uFormat & DrawStringFormat::TEXT_VCENTER) {
                fTop += (fBoxHeight - fTextHeight) / 2;
            }
            else if (uFormat & DrawStringFormat::TEXT_BOTTOM) {
                fTop += fBoxHeight - fTextHeight;
            }
            const SkScalar fBaseline = fTop - fontMetrics.fAscent;

            //Clip to drawing area (justification/letter spacing can make text exceed the segment's own width; widen the right boundary according to the actual width of the whole text here)
            SkCanvas* skCanvas = m_pSkCanvas;
            skCanvas->save();
            if (!(uFormat & DrawStringFormat::TEXT_NOCLIP)) {
                SkScalar fClipRight = SkIntToScalar(textRect.right);
                const SkScalar fRunRight = fX + fTotalWidth;
                if (fRunRight > fClipRight) {
                    fClipRight = fRunRight;
                }
                SkRect rcClip = SkRect::MakeLTRB(SkIntToScalar(textRect.left), SkIntToScalar(textRect.top),
                                                 fClipRight, SkIntToScalar(textRect.bottom));
                rcClip.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);
                skCanvas->clipRect(rcClip);
            }
            DrawSkiaText::DrawGlyphRuns(skCanvas, *pGlyphRuns, 0, nRunCount,
                                        fX + m_pSkPointOrg->fX, fBaseline + m_pSkPointOrg->fY,
                                        skPaint, fSpacing);
            skCanvas->restore();
            return;
        }
    }

    if (fSpacing <= 0.0f) {
        //Draw with default letter spacing
        const char* text = (const char*)textView.data();
        const size_t len = textView.size() * textCharSize; //Number of bytes
        DrawTextString(textRect, text, len, textEncoding, uFormat, skPaint, pFont);
        return;
    }

    //Draw glyph by glyph with letter spacing
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(pFont);
    if ((pSkiaFont == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPointOrg == nullptr)) {
        return;
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    if (pSkFont == nullptr) {
        return;
    }

    FallbackFontCreator fallbackFontCreator = [this, pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
        return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
        };

    struct TGlyphItem
    {
        DUTF32Char m_ch = 0;
        SkScalar m_fWidth = 0;
    };
    std::vector<TGlyphItem> glyphItems;
    glyphItems.reserve(textView.size());

    SkScalar fTotalWidth = 0;
    for (size_t nIndex = 0; nIndex < textView.size();) {
        DUTF32Char ch = (DUTF32Char)textView[nIndex];
        size_t nCharCount = 1;
        if ((sizeof(std::wstring::value_type) == sizeof(uint16_t)) &&
            (ch >= 0xD800) && (ch <= 0xDBFF) && ((nIndex + 1) < textView.size())) {
            const DUTF32Char chLow = (DUTF32Char)textView[nIndex + 1];
            if ((chLow >= 0xDC00) && (chLow <= 0xDFFF)) {
                //UTF16 surrogate pair
                ch = 0x10000 + ((ch - 0xD800) << 10) + (chLow - 0xDC00);
                nCharCount = 2;
            }
        }
        TGlyphItem& glyphItem = glyphItems.emplace_back();
        glyphItem.m_ch = ch;
        glyphItem.m_fWidth = DrawSkiaText::MeasureTextChar(*pSkFont, ch, nullptr, &skPaint, fallbackFontCreator, true);
        fTotalWidth += glyphItem.m_fWidth;
        if ((nIndex + nCharCount) < textView.size()) {
            fTotalWidth += fSpacing;
        }
        nIndex += nCharCount;
    }
    if (glyphItems.empty()) {
        return;
    }

    SkFontMetrics fontMetrics;
    pSkFont->getMetrics(&fontMetrics);
    const SkScalar fTextHeight = fontMetrics.fDescent - fontMetrics.fAscent;
    const SkScalar fBoxWidth = SkIntToScalar(textRect.Width());
    const SkScalar fBoxHeight = SkIntToScalar(textRect.Height());

    //Horizontal alignment
    SkScalar fX = SkIntToScalar(textRect.left);
    if (fTotalWidth < fBoxWidth) {
        if (uFormat & DrawStringFormat::TEXT_HCENTER) {
            fX += (fBoxWidth - fTotalWidth) / 2;
        }
        else if (uFormat & DrawStringFormat::TEXT_RIGHT) {
            fX += fBoxWidth - fTotalWidth;
        }
    }

    //Vertical alignment
    SkScalar fTop = SkIntToScalar(textRect.top);
    if (uFormat & DrawStringFormat::TEXT_VCENTER) {
        fTop += (fBoxHeight - fTextHeight) / 2;
    }
    else if (uFormat & DrawStringFormat::TEXT_BOTTOM) {
        fTop += fBoxHeight - fTextHeight;
    }
    const SkScalar fBaseline = fTop - fontMetrics.fAscent;

    //Clip to drawing area (justification/letter spacing can make text exceed the segment's own width; widen the right boundary according to the actual width of the whole text here)
    SkCanvas* skCanvas = m_pSkCanvas;
    skCanvas->save();
    SkScalar fClipRight = SkIntToScalar(textRect.right);
    const SkScalar fRunRight = fX + fTotalWidth;
    if (fRunRight > fClipRight) {
        fClipRight = fRunRight;
    }
    SkRect rcClip = SkRect::MakeLTRB(SkIntToScalar(textRect.left), SkIntToScalar(textRect.top),
                                     fClipRight, SkIntToScalar(textRect.bottom));
    rcClip.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);
    skCanvas->clipRect(rcClip);
    for (const TGlyphItem& glyphItem : glyphItems) {
        DrawSkiaText::DrawSimpleText(skCanvas, glyphItem.m_ch,
                                     fX + m_pSkPointOrg->fX, fBaseline + m_pSkPointOrg->fY,
                                     *pSkFont, skPaint, fallbackFontCreator);
        fX += glyphItem.m_fWidth + fSpacing;
    }
    skCanvas->restore();
}

void DrawRichText::SplitLines(const std::wstring_view& lineText, std::vector<uint32_t>& lineSeprators, std::vector<std::wstring_view>& lineTextViewList)
{
    if (lineText.empty()) {
        return;
    }
    lineSeprators.clear();
    const uint32_t nTextLen = (uint32_t)lineText.size();
    lineSeprators.reserve(nTextLen/100);
    for (uint32_t nTextIndex = 0; nTextIndex < nTextLen; ++nTextIndex) {
        const std::wstring_view::value_type& ch = lineText[nTextIndex];
        if ((ch == L'\t') || (ch == L'\r') || (ch == L'\n')) {
            lineSeprators.push_back(nTextIndex);
        }
    }
    if (lineSeprators.empty()) {
        //No newline separator, single line
        lineTextViewList.emplace_back(std::wstring_view(lineText.data(), lineText.size()));
    }
    else {
        //Has newline separators, split into multiple lines and preserve newline characters
        size_t nLastIndex = 0;
        size_t nCurrentIndex = 0;
        size_t nCharCount = 0;
        const size_t nLineSepCount = lineSeprators.size();
        lineTextViewList.reserve(nLineSepCount * 2 + 1);
        for (size_t nLine = 0; nLine < nLineSepCount; ++nLine) {
            if (nLine == 0) {
                //First line
                nLastIndex = 0;
                nCurrentIndex = lineSeprators[nLine];
                ASSERT(nCurrentIndex < lineText.size());
                nCharCount = nCurrentIndex - nLastIndex;
                if (nCharCount > 0) {
                    lineTextViewList.emplace_back(std::wstring_view(lineText.data(), nCharCount));
                }
                lineTextViewList.emplace_back(std::wstring_view(lineText.data() + nCurrentIndex, 1));
            }
            else {
                //Middle line
                nLastIndex = lineSeprators[nLine - 1];
                nCurrentIndex = lineSeprators[nLine];
                ASSERT(nCurrentIndex > nLastIndex);
                ASSERT(nCurrentIndex < lineText.size());
                nCharCount = nCurrentIndex - nLastIndex - 1;
                if (nCharCount > 0) {
                    lineTextViewList.emplace_back(std::wstring_view(lineText.data() + nLastIndex + 1, nCharCount));
                }
                lineTextViewList.emplace_back(std::wstring_view(lineText.data() + nCurrentIndex, 1));
            }

            if (nLine == (nLineSepCount - 1)) {
                //Last line: add the last line's data
                nLastIndex = lineSeprators[nLine];
                nCurrentIndex = lineText.size();
                ASSERT(nCurrentIndex > nLastIndex);
                nCharCount = nCurrentIndex - nLastIndex - 1;
                if (nCharCount > 0) {
                    lineTextViewList.emplace_back(std::wstring_view(lineText.data() + nLastIndex + 1, nCharCount));
                }
            }
        }
    }
}

void DrawRichText::OnDrawUnicodeChar(RichTextLineInfoParam* pLineInfoParam,
                                     std::wstring::value_type ch, uint8_t glyphChars, size_t glyphCount,
                                     size_t nLineTextIndex, uint32_t nLineTextRowIndex,
                                     float xPos, int32_t nRowTop, float glyphWidth, int32_t nRowHeight)
{
    //This function is called very frequently, once per character; performance sensitive
    if (pLineInfoParam == nullptr) {
        ASSERT(pLineInfoParam != nullptr);
        return;
    }    
    if (pLineInfoParam->m_pLineInfoList == nullptr) {
        ASSERT(pLineInfoParam->m_pLineInfoList != nullptr);
        return;
    }
    size_t nIndex = nLineTextIndex; //External has already added the pLineInfoParam->m_nStartLineIndex value
    if (nIndex >= pLineInfoParam->m_pLineInfoList->size()) {
        ASSERT(nIndex < pLineInfoParam->m_pLineInfoList->size());
        return;
    }
    if ((*pLineInfoParam->m_pLineInfoList)[nIndex] == nullptr) {
        ASSERT((*pLineInfoParam->m_pLineInfoList)[nIndex] != nullptr);
        return;
    }

    RichTextLineInfo& lineInfo = *(*pLineInfoParam->m_pLineInfoList)[nIndex];
    bool bFound = (nLineTextRowIndex < lineInfo.m_rowInfo.size()) ? true : false;
    if (!bFound) {        
        if (nLineTextRowIndex != lineInfo.m_rowInfo.size()) {
            ASSERT(nLineTextRowIndex == lineInfo.m_rowInfo.size());
            return;
        }
        lineInfo.m_rowInfo.push_back(RichTextRowInfo());        
    }    
    RichTextRowInfo& rowInfo = lineInfo.m_rowInfo[nLineTextRowIndex];
    if (!bFound) {
        //First character of the line: the line rectangle height uses the current row height
        rowInfo.m_rowRect.left = xPos;
        rowInfo.m_rowRect.right = xPos + glyphWidth;
        rowInfo.m_rowRect.top = (SkScalar)nRowTop;
        rowInfo.m_rowRect.bottom = rowInfo.m_rowRect.top + nRowHeight;
        ASSERT(nRowHeight > 0);

        rowInfo.m_charInfo.Reserve(glyphCount + 2);
    }
    else {
        rowInfo.m_rowRect.right += glyphWidth;
        //When taller content appears within the line (e.g. an inline image taller than text, or larger font text), row height increases,
        //and the line rectangle height must be updated accordingly (line top unchanged); otherwise character position info would not match actual row height
        if (nRowHeight != (int32_t)rowInfo.m_rowRect.Height()) {
            rowInfo.m_rowRect.bottom = rowInfo.m_rowRect.top + nRowHeight;
        }
    }

    //Character positions are stored as "x offset relative to the line's left boundary" (very wide lines automatically switch to 32-bit offsets internally in the character table)
    const float fCharX = xPos - rowInfo.m_rowRect.left;
    uint8_t charFlag = 0;
    float fCharWidth = glyphWidth;
    if (ch == '\r') {
        //Carriage return
        charFlag = (uint8_t)(RichTextCharFlag::kIsIgnoredChar | RichTextCharFlag::kIsReturn);
        fCharWidth = 0;
    }
    else if (ch == '\n') {
        //Newline
        charFlag = (uint8_t)RichTextCharFlag::kIsNewLine;
        fCharWidth = 0;
    }
    rowInfo.m_charInfo.PushBack(fCharX, fCharWidth, charFlag);

    if (glyphChars == 2) {
        //Low surrogate character (not drawn, occupies no width): position uses the end position of the high surrogate character,
        //ensuring the overall character width of the surrogate pair equals the width of the drawn glyph (cursor positioning and mouse hit testing depend on this width)
        rowInfo.m_charInfo.PushBack(fCharX + glyphWidth, 0,
                                    (uint8_t)(RichTextCharFlag::kIsIgnoredChar | RichTextCharFlag::kIsLowSurrogate));
    }
    ASSERT((glyphChars == 1) || (glyphChars == 2));
}

bool DrawRichText::IsValidDrawRichTextCache(const UiRect& textRect,
                                            const RichTextDataList& richTextData,
                                            const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                            bool bCompareTextColor)
{
    ASSERT((m_pRender != nullptr) && (m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pRender == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return false;
    }
    if (spDrawRichTextCache == nullptr) {
        return false;
    }
    if ((spDrawRichTextCache->m_textRect.Width() != textRect.Width()) ||
        (spDrawRichTextCache->m_textRect.Height() != textRect.Height())) {
        //Rectangle size changed; cannot use cache (cache can be used when only position changes)
        return false;
    }
    if (spDrawRichTextCache->m_richTextData.Size() != richTextData.Size()) {
        return false;
    }
    bool bValid = true;
    const size_t nCount = richTextData.Size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const RichTextData& textData = richTextData[nIndex];
        const RichTextData& textDataCache = spDrawRichTextCache->m_richTextData[nIndex];
        if (textData.m_textView.data() != textDataCache.m_textView.data()) {
            bValid = false;
        }
        else if (textData.m_textView.size() != textDataCache.m_textView.size()) {
            bValid = false;
        }
        else if (bCompareTextColor &&
                 !RichTextAttrTable::IsColorEqual(richTextData.m_attrs, textData.m_nTextColorIndex,
                                                  spDrawRichTextCache->m_richTextData.m_attrs, textDataCache.m_nTextColorIndex)) {
            //Text color does not affect layout: can be overridden via pTextColors during drawing to avoid re-layout on hover/press
            bValid = false;
        }
        else if (!RichTextAttrTable::IsColorEqual(richTextData.m_attrs, textData.m_nBgColorIndex,
                                                  spDrawRichTextCache->m_richTextData.m_attrs, textDataCache.m_nBgColorIndex)) {
            bValid = false;
        }
        else if (!RichTextAttrTable::IsFontEqual(richTextData.m_attrs, textData.m_nFontIndex,
                                                 spDrawRichTextCache->m_richTextData.m_attrs, textDataCache.m_nFontIndex)) {
            bValid = false;
        }
        else if (textData.m_fRowSpacingMul != textDataCache.m_fRowSpacingMul) {
            bValid = false;
        }
        else if (textData.m_fRowSpacingAdd != textDataCache.m_fRowSpacingAdd) {
            bValid = false;
        }
        else if (textData.m_textStyle != textDataCache.m_textStyle) {
            bValid = false;
        }
        else if (textData.m_fLetterSpacing != textDataCache.m_fLetterSpacing) {
            bValid = false;
        }
        else if (textData.m_nBaselineOffset != textDataCache.m_nBaselineOffset) {
            bValid = false;
        }
        else if (textData.m_nFirstLineIndent != textDataCache.m_nFirstLineIndent) {
            bValid = false;
        }
        else if ((textData.m_nMaxLines != textDataCache.m_nMaxLines) ||
                 (textData.m_bTextOverflowEllipsis != textDataCache.m_bTextOverflowEllipsis) ||
                 (textData.m_bCacheFullTextWidth != textDataCache.m_bCacheFullTextWidth)) {
            bValid = false;
        }
        else if (textData.m_bHorizontalRule != textDataCache.m_bHorizontalRule) {
            bValid = false;
        }
        else if (!RichTextAttrTable::IsImageEqual(richTextData.m_attrs, textData.m_nImageIndex,
                                                  spDrawRichTextCache->m_richTextData.m_attrs, textDataCache.m_nImageIndex)) {
            bValid = false;
        }

        if (!bValid) {
            break;
        }
    }
    return bValid;
}

bool DrawRichText::UpdateDrawRichTextCache(std::shared_ptr<DrawRichTextCache>& spOldDrawRichTextCache,
                                           const std::shared_ptr<DrawRichTextCache>& spUpdateDrawRichTextCache,
                                           RichTextDataList& richTextDataNew,
                                           size_t nStartLine,
                                           const std::vector<size_t>& modifiedLines,
                                           size_t nModifiedRows,
                                           const std::vector<size_t>& deletedLines,
                                           size_t nDeletedRows,
                                           const std::vector<int32_t>& rowRectTopList)
{
    ASSERT((m_pRender != nullptr) && (m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pRender == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return false;
    }
    ASSERT(spOldDrawRichTextCache != nullptr);
    if (spOldDrawRichTextCache == nullptr) {
        return false;
    }

    ASSERT(!modifiedLines.empty() || !deletedLines.empty());

#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "DrawRichText::UpdateDrawRichTextCache";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    if (!modifiedLines.empty()) {
        if (nStartLine != modifiedLines[0]) {
            ASSERT(modifiedLines.empty() || (nStartLine == modifiedLines[0]));
            return false;
        }        
    }
    else if (!deletedLines.empty()) {
        if (nStartLine != deletedLines[0]) {
            ASSERT(deletedLines.empty() || (nStartLine == deletedLines[0]));
            return false;
        }
    }

    //Removed line data is removed correspondingly
    DrawRichTextCache& oldData = *spOldDrawRichTextCache;
    oldData.m_richTextData.Swap(richTextDataNew);

    if (!deletedLines.empty()) {
        std::unordered_set<uint32_t> deletedLineSet;
        for (size_t nLine : deletedLines) {
            deletedLineSet.insert((uint32_t)nLine);
        }
        const int32_t nCount = (int32_t)oldData.m_pendingTextData.size();
        for (int32_t nIndex = nCount - 1; nIndex >= 0; --nIndex) {
            const TPendingDrawRichText& pendingData = oldData.m_pendingTextData[nIndex];
            if (deletedLineSet.find(pendingData.m_nLineNumber) != deletedLineSet.end()) {
                oldData.m_pendingTextData.erase(oldData.m_pendingTextData.begin() + nIndex);
            }
        }
    }

    //Update the starting element index of the cache
    size_t nUpdateCacheStartIndex = (size_t)-1;
    //Whether modified content was appended to the end
    bool bAppendUpdateAtEnd = false;
    if (spUpdateDrawRichTextCache != nullptr) {
        DrawRichTextCache& updateData = *spUpdateDrawRichTextCache;
        if (!updateData.m_pendingTextData.empty()) {//Container may be empty (empty when this line is an empty line)
            //The cached text rectangle position may change (e.g. control moved, re-layout after scrolling),
            //in which case the cache can still be reused (target area is calculated from the new rectangle position when drawing),
            //but width and height must be identical, otherwise line data (relative coordinates) cannot be merged
            ASSERT((updateData.m_textRect.Width() == oldData.m_textRect.Width()) &&
                   (updateData.m_textRect.Height() == oldData.m_textRect.Height()));
            if ((updateData.m_textRect.Width() != oldData.m_textRect.Width()) ||
                (updateData.m_textRect.Height() != oldData.m_textRect.Height())) {
                return false;
            }
            //Sync the text rectangle recorded in the cache to avoid position mismatch in later comparisons (IsDrawRichTextCacheEqual)
            oldData.m_textRect = updateData.m_textRect;
            ASSERT(updateData.m_textEncoding == oldData.m_textEncoding);
            if (updateData.m_textEncoding != oldData.m_textEncoding) {
                return false;
            }
            ASSERT(updateData.m_textCharSize == oldData.m_textCharSize);
            if (updateData.m_textCharSize != oldData.m_textCharSize) {
                return false;
            }
            //Merge the new draw cache into the original draw cache
            const int32_t nCount = (int32_t)oldData.m_pendingTextData.size();
            for (int32_t nIndex = 0; nIndex < nCount; ++nIndex) {
                const TPendingDrawRichText& pendingData = oldData.m_pendingTextData[nIndex];
                if (pendingData.m_nLineNumber > nStartLine) {
                    oldData.m_pendingTextData.insert(oldData.m_pendingTextData.begin() + nIndex, updateData.m_pendingTextData.begin(), updateData.m_pendingTextData.end());
                    nUpdateCacheStartIndex = nIndex + updateData.m_pendingTextData.size();
                    break;
                }
            }
            if (nUpdateCacheStartIndex == (size_t)-1) {
                //Append at the end; line numbers (physical line number, logical line number) need not be updated because incremental drawing has already set correct values
                bAppendUpdateAtEnd = true;
                oldData.m_pendingTextData.insert(oldData.m_pendingTextData.end(), updateData.m_pendingTextData.begin(), updateData.m_pendingTextData.end());                
            }
        }
    }

    int32_t nLineNumberDiff = (int32_t)modifiedLines.size() - (int32_t)deletedLines.size();
    int32_t nRowIndexDiff = (int32_t)nModifiedRows - (int32_t)nDeletedRows;
    bool bUpdateIndex = (nLineNumberDiff != 0) || (nRowIndexDiff != 0);

    //Fix physical line number, logical line number, and this line's drawing target area value
    const size_t nRowRectCount = rowRectTopList.size();
    bool bUpdateLineRows = false;
    const int32_t nCount = (int32_t)oldData.m_pendingTextData.size();
    for (int32_t nIndex = 0; nIndex < nCount; ++nIndex) {
        TPendingDrawRichText& pendingData = oldData.m_pendingTextData[nIndex];
        if (!bUpdateLineRows && bUpdateIndex) {
            if ((nUpdateCacheStartIndex != (size_t)-1)) {
                //Update line number (modified, and modification point is not at the end)
                if (nIndex >= (int32_t)nUpdateCacheStartIndex) {
                    bUpdateLineRows = true;
                }
            }
            else if (!bAppendUpdateAtEnd) {
                //No modification, only deletion; or the newly modified line is just an empty line
                if (pendingData.m_nLineNumber >= nStartLine) {
                    bUpdateLineRows = true;
                }
            }
        }
        if (bUpdateLineRows) {
            if (nLineNumberDiff > 0) {
                pendingData.m_nLineNumber += (uint32_t)nLineNumberDiff;
            }
            else if (nLineNumberDiff < 0) {
                pendingData.m_nLineNumber -= (uint32_t)-nLineNumberDiff;
            }
            if (nRowIndexDiff > 0) {
                pendingData.m_nRowIndex += (uint32_t)nRowIndexDiff;
            }
            else if (nRowIndexDiff < 0) {
                pendingData.m_nRowIndex -= (uint32_t)-nRowIndexDiff;
            }
        }

        if (pendingData.m_nLineNumber >= nStartLine) {
            //Update the corresponding data index to an invalid value; not used further
            pendingData.m_nDataIndex = (uint32_t)-1;

            //Update this line's drawing target area
            ASSERT(pendingData.m_nRowIndex < nRowRectCount);
            if (pendingData.m_nRowIndex < nRowRectCount) {
                pendingData.m_destRect.bottom = rowRectTopList[pendingData.m_nRowIndex] + pendingData.m_destRect.Height();
                pendingData.m_destRect.top = rowRectTopList[pendingData.m_nRowIndex];
            }
        }
    }
    //After incremental update, each line's width data is invalid; avoid using stale data for per-line alignment
    oldData.m_rowWidthVector.clear();
    return true;
}

bool DrawRichText::IsDrawRichTextCacheEqual(const DrawRichTextCache& first, const DrawRichTextCache& second) const
{
    ASSERT((m_pRender != nullptr) && (m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pRender == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return false;
    }

    ASSERT(first.m_textRect == second.m_textRect);
    if (first.m_textRect != second.m_textRect) {
        return false;
    }

    ASSERT(first.m_textEncoding == second.m_textEncoding);
    if (first.m_textEncoding != second.m_textEncoding) {
        return false;
    }

    ASSERT(first.m_textCharSize == second.m_textCharSize);
    if (first.m_textCharSize != second.m_textCharSize) {
        return false;
    }

    ASSERT(first.m_richTextData.Size() == second.m_richTextData.Size());
    if (first.m_richTextData.Size() != second.m_richTextData.Size()) {
        return false;
    }
    const size_t nDataCount = first.m_richTextData.Size();
    for (size_t nIndex = 0; nIndex < nDataCount; ++nIndex) {
        const RichTextData& v1 = first.m_richTextData[nIndex];
        const RichTextData& v2 = second.m_richTextData[nIndex];
        ASSERT(v1.m_textView == v2.m_textView);
        if (v1.m_textView != v2.m_textView) {
            return false;
        }
        ASSERT(RichTextAttrTable::IsColorEqual(first.m_richTextData.m_attrs, v1.m_nTextColorIndex,
                                               second.m_richTextData.m_attrs, v2.m_nTextColorIndex));
        if (!RichTextAttrTable::IsColorEqual(first.m_richTextData.m_attrs, v1.m_nTextColorIndex,
                                             second.m_richTextData.m_attrs, v2.m_nTextColorIndex)) {
            return false;
        }
        ASSERT(RichTextAttrTable::IsColorEqual(first.m_richTextData.m_attrs, v1.m_nBgColorIndex,
                                               second.m_richTextData.m_attrs, v2.m_nBgColorIndex));
        if (!RichTextAttrTable::IsColorEqual(first.m_richTextData.m_attrs, v1.m_nBgColorIndex,
                                             second.m_richTextData.m_attrs, v2.m_nBgColorIndex)) {
            return false;
        }
        ASSERT(RichTextAttrTable::IsFontEqual(first.m_richTextData.m_attrs, v1.m_nFontIndex,
                                              second.m_richTextData.m_attrs, v2.m_nFontIndex));
        if (!RichTextAttrTable::IsFontEqual(first.m_richTextData.m_attrs, v1.m_nFontIndex,
                                            second.m_richTextData.m_attrs, v2.m_nFontIndex)) {
            return false;
        }
        ASSERT(v1.m_fRowSpacingMul == v2.m_fRowSpacingMul);
        if (v1.m_fRowSpacingMul != v2.m_fRowSpacingMul) {
            return false;
        }
        ASSERT(v1.m_fRowSpacingAdd == v2.m_fRowSpacingAdd);
        if (v1.m_fRowSpacingAdd != v2.m_fRowSpacingAdd) {
            return false;
        }
        ASSERT(v1.m_textStyle == v2.m_textStyle);
        if (v1.m_textStyle != v2.m_textStyle) {
            return false;
        }
        ASSERT(v1.m_bTextOverflowEllipsis == v2.m_bTextOverflowEllipsis);
        if (v1.m_bTextOverflowEllipsis != v2.m_bTextOverflowEllipsis) {
            return false;
        }
        ASSERT(v1.m_bCacheFullTextWidth == v2.m_bCacheFullTextWidth);
        if (v1.m_bCacheFullTextWidth != v2.m_bCacheFullTextWidth) {
            return false;
        }
    }

    ASSERT(first.m_pendingTextData.size() == second.m_pendingTextData.size());
    if (first.m_pendingTextData.size() != second.m_pendingTextData.size()) {
        return false;
    }

    const size_t nCount = first.m_pendingTextData.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const TPendingDrawRichText& v1 = first.m_pendingTextData[nIndex];
        const TPendingDrawRichText& v2 = second.m_pendingTextData[nIndex];

        //m_nDataIndex does not need comparison
        ASSERT(v1.m_nLineNumber == v2.m_nLineNumber);
        if (v1.m_nLineNumber != v2.m_nLineNumber) {
            return false;
        }
        ASSERT(v1.m_nRowIndex == v2.m_nRowIndex);
        if (v1.m_nRowIndex != v2.m_nRowIndex) {
            return false;
        }
        ASSERT(v1.m_textView == v2.m_textView);
        if (v1.m_textView != v2.m_textView) {
            return false;
        }
        ASSERT(v1.m_destRect == v2.m_destRect);
        if (v1.m_destRect != v2.m_destRect) {
            return false;
        }
        ASSERT(v1.m_bTextOverflowEllipsis == v2.m_bTextOverflowEllipsis);
        if (v1.m_bTextOverflowEllipsis != v2.m_bTextOverflowEllipsis) {
            return false;
        }

        ASSERT((v1.m_spFont != nullptr) && (v2.m_spFont != nullptr));
        if ((v1.m_spFont == nullptr) || (v2.m_spFont == nullptr)) {
            return false;
        }
        ASSERT(v1.m_spFont->FontName() == v2.m_spFont->FontName());
        if (v1.m_spFont->FontName() != v2.m_spFont->FontName()) {
            return false;
        }
        ASSERT(v1.m_spFont->FontSize() == v2.m_spFont->FontSize());
        if (v1.m_spFont->FontSize() != v2.m_spFont->FontSize()) {
            return false;
        }
        ASSERT(v1.m_spFont->IsBold() == v2.m_spFont->IsBold());
        if (v1.m_spFont->IsBold() != v2.m_spFont->IsBold()) {
            return false;
        }
        ASSERT(v1.m_spFont->IsUnderline() == v2.m_spFont->IsUnderline());
        if (v1.m_spFont->IsUnderline() != v2.m_spFont->IsUnderline()) {
            return false;
        }
        ASSERT(v1.m_spFont->IsItalic() == v2.m_spFont->IsItalic());
        if (v1.m_spFont->IsItalic() != v2.m_spFont->IsItalic()) {
            return false;
        }
        ASSERT(v1.m_spFont->IsStrikeOut() == v2.m_spFont->IsStrikeOut());
        if (v1.m_spFont->IsStrikeOut() != v2.m_spFont->IsStrikeOut()) {
            return false;
        }
        
        ASSERT(v1.m_textColor == v2.m_textColor);
        if (v1.m_textColor != v2.m_textColor) {
            return false;
        }
        ASSERT(v1.m_bgColor == v2.m_bgColor);
        if (v1.m_bgColor != v2.m_bgColor) {
            return false;
        }
        ASSERT(v1.m_textStyle == v2.m_textStyle);
        if (v1.m_textStyle != v2.m_textStyle) {
            return false;
        }
    }
    return true;
}

void DrawRichText::DrawRichTextCacheData(const std::shared_ptr<DrawRichTextCache>& spDrawRichTextCache,
                                         const UiRect& rcNewTextRect,
                                         const UiSize& szNewScrollOffset,
                                         const std::vector<int32_t>& rowXOffset,
                                         uint8_t uFade,
                                         std::vector<std::vector<UiRect>>* pRichTextRects,
                                         const std::vector<UiColor>* pTextColors)
{
    ASSERT((m_pRender != nullptr) && (m_pSkCanvas != nullptr) && (m_pSkPaint != nullptr) && (m_pSkPointOrg != nullptr));
    if ((m_pRender == nullptr) || (m_pSkCanvas == nullptr) || (m_pSkPaint == nullptr) || (m_pSkPointOrg == nullptr)) {
        return;
    }

    ASSERT(spDrawRichTextCache != nullptr);
    if (spDrawRichTextCache == nullptr) {
        return;
    }

#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "DrawRichText::DrawRichTextCacheData";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    const SkTextEncoding textEncoding = spDrawRichTextCache->m_textEncoding;
    const size_t textCharSize = spDrawRichTextCache->m_textCharSize;

    const std::vector<TPendingDrawRichText>& pendingTextData = spDrawRichTextCache->m_pendingTextData;

    //Cache may cover only part of the lines (lazy build by visible area); row width table indexed by local line number
    const uint32_t nFirstRowIndex = spDrawRichTextCache->m_nFirstRowIndex;
    const size_t nRowWidthCount = spDrawRichTextCache->m_rowWidthVector.size();

    UiRect rcTemp;
    UiRect rcDestRect;
    //Drawing attributes
    SkPaint skPaint = *m_pSkPaint;
    if (uFade != 0xFF) {
        //Opacity
        skPaint.setAlpha(uFade);
    }

    if (pRichTextRects != nullptr) {
        pRichTextRects->clear();
        pRichTextRects->resize(spDrawRichTextCache->m_richTextData.Size());
    }

    UiColor textColor;

    //Clip horizontally to the visible text area: in draw caches built by full text width (for controls supporting horizontal scrolling),
    //after scrolling segment coordinates may exceed the visible area; clip uniformly here to avoid text drawing outside the control area
    SkCanvas* skCanvas = m_pSkCanvas;
    skCanvas->save();
    {
        SkRect rcClip = SkRect::MakeLTRB(SkIntToScalar(rcNewTextRect.left), -1.0e9f,
                                         SkIntToScalar(rcNewTextRect.right), 1.0e9f);
        rcClip.offset(m_pSkPointOrg->fX, m_pSkPointOrg->fY);
        skCanvas->clipRect(rcClip);
    }

    for (const TPendingDrawRichText& textData : pendingTextData) {
        //When drawing via cache, cannot use textData.m_nDataIndex value; this value is incorrect under incremental drawing

        //Fast visible-area culling: first check whether the segment falls within the text rectangle;
        //if invisible, skip subsequent coordinate offset, per-line alignment, etc. (reduces much wasted computation when drawing large documents).
        //Note: when pRichTextRects is not empty, all segment positions must be returned; cannot skip early.
        if (pRichTextRects == nullptr) {
            const int32_t nChunkTop = rcNewTextRect.top + textData.m_destRect.top - szNewScrollOffset.cy;
            if (nChunkTop >= rcNewTextRect.bottom) {
                continue;
            }
            if ((nChunkTop + textData.m_destRect.Height()) <= rcNewTextRect.top) {
                continue;
            }
        }

        //Execute drawing
        rcDestRect = textData.m_destRect;
        rcDestRect.Offset(rcNewTextRect.left, rcNewTextRect.top);
        rcDestRect.Offset(-szNewScrollOffset.cx, -szNewScrollOffset.cy);
        if (!rowXOffset.empty()) {
            ASSERT(textData.m_nRowIndex < rowXOffset.size());
            if ((textData.m_nRowIndex < rowXOffset.size()) && (rowXOffset[textData.m_nRowIndex] > 0)) {
                rcDestRect.Offset(rowXOffset[textData.m_nRowIndex], 0);
            }
        }
        else if ((textData.m_nRowIndex >= nFirstRowIndex) && ((size_t)(textData.m_nRowIndex - nFirstRowIndex) < nRowWidthCount)) {
            //Per-line horizontal alignment: calculate starting offset per line (horizontal center or right align)
            const int32_t nRowWidth = spDrawRichTextCache->m_rowWidthVector[(size_t)(textData.m_nRowIndex - nFirstRowIndex)];
            const int32_t nAvailableWidth = rcNewTextRect.Width();
            if ((nRowWidth > 0) && (nRowWidth < nAvailableWidth)) {
                int32_t nXOffset = 0;
                if (textData.m_textStyle & DrawStringFormat::TEXT_HCENTER) {
                    nXOffset = (nAvailableWidth - nRowWidth) / 2;
                }
                else if (textData.m_textStyle & DrawStringFormat::TEXT_RIGHT) {
                    nXOffset = nAvailableWidth - nRowWidth;
                }
                if (nXOffset > 0) {
                    rcDestRect.Offset(nXOffset, 0);
                }
            }
        }

        //Record drawing area
        if (pRichTextRects != nullptr) {
            //Save drawing target area; the same text may have multiple areas (when wrapping)
            ASSERT(textData.m_nDataIndex < pRichTextRects->size());
            std::vector<UiRect>& textRects = (*pRichTextRects)[textData.m_nDataIndex];
            textRects.push_back(rcDestRect);
        }

        if (!UiRect::Intersect(rcTemp, rcDestRect, rcNewTextRect)) {
            continue;
        }

        //Draw horizontal divider line
        if (textData.m_bHorizontalRule) {
            const UiColor* pDrawTextColor = &textData.m_textColor;
            if ((pTextColors != nullptr) && (textData.m_nDataIndex < pTextColors->size())) {
                pDrawTextColor = &((*pTextColors)[textData.m_nDataIndex]);
            }
            m_pRender->FillRect(UiRectF::MakeFromRect(rcTemp), *pDrawTextColor, uFade);
            continue;
        }

        //Draw inline image
        if (textData.m_spImage != nullptr) {
            const int32_t nImageWidth = (int32_t)textData.m_spImage->GetWidth();
            const int32_t nImageHeight = (int32_t)textData.m_spImage->GetHeight();
            if ((nImageWidth > 0) && (nImageHeight > 0)) {
                if (!textData.m_bgColor.IsEmpty()) {
                    m_pRender->FillRect(UiRectF::MakeFromRect(rcDestRect), textData.m_bgColor, uFade);
                }
                ImageDrawParam drawParam;
                drawParam.uFade = uFade;
                drawParam.rcPaint = rcTemp;
                m_pRender->DrawImage(textData.m_spImage.get(), rcDestRect,
                                     UiRect(0, 0, nImageWidth, nImageHeight), drawParam);
            }
            continue;
        }

        //Draw text background color
        if (!textData.m_bgColor.IsEmpty()) {
            m_pRender->FillRect(UiRectF::MakeFromRect(rcDestRect), textData.m_bgColor, uFade);
        }

        //Set text color (prefer externally passed color, for hover/press scenarios where only color changes)
        const UiColor* pDrawTextColor = &textData.m_textColor;
        if ((pTextColors != nullptr) && (textData.m_nDataIndex < pTextColors->size())) {
            pDrawTextColor = &((*pTextColors)[textData.m_nDataIndex]);
        }
        if (textColor != *pDrawTextColor) {
            const UiColor& color = *pDrawTextColor;
            //Multiply the color's own alpha by the overlay opacity (uFade no longer overrides the color's alpha)
            skPaint.setARGB((uint8_t)(((uint32_t)color.GetA() * (uint32_t)uFade + 127) / 255),
                            color.GetR(), color.GetG(), color.GetB());
            textColor = *pDrawTextColor;
        }

        //When not auto-wrapping, clip overflow to the control area; when ellipsis is enabled, show ellipsis at the clip point
        uint32_t uDrawFormat = textData.m_textStyle | DrawStringFormat::TEXT_SINGLELINE;
        UiRect rcDrawText = rcDestRect;
        rcDrawText.right = std::min(rcDrawText.right, rcNewTextRect.right);
        if (!(textData.m_textStyle & DrawStringFormat::TEXT_WORD_WRAP) &&
            textData.m_bTextOverflowEllipsis && (rcDestRect.right > rcNewTextRect.right)) {
            uDrawFormat |= DrawStringFormat::TEXT_END_ELLIPSIS;
        }
        if (rcDrawText.right <= rcDrawText.left) {
            continue;
        }

        //Draw text
        if ((textData.m_textView.size() == 1) && (textData.m_textView[0] == L'\t')) {
            //Draw TAB key
            const char* text = (const char*)" ";
            const size_t len = 1; //Number of bytes
            DrawTextString(rcDrawText, text, len, SkTextEncoding::kUTF8,
                            uDrawFormat,
                            skPaint, textData.m_spFont.get());
        }
        else {
            //Letter spacing + extra justification spacing
            const SkScalar fSpacing = textData.m_fLetterSpacing + textData.m_fJustifySpacing;
            DrawTextRun(rcDrawText, textData.m_textView, textCharSize, textEncoding,
                        uDrawFormat, skPaint, textData.m_spFont.get(), fSpacing,
                        textData.m_spGlyphRuns.get(), textData.m_fGlyphRunsWidth);
        }
    }
    skCanvas->restore();
}

void DrawRichText::DrawTextString(const UiRect& textRect, const std::string& strText, uint32_t uFormat,
                                 const SkPaint& skPaint, IFont* pFont) const
{
    ASSERT(!strText.empty());
    if (strText.empty()) {
        return;
    }
    const char* text = (const char*)strText.c_str();
    size_t len = strText.size() * sizeof(std::string::value_type);
    SkTextEncoding textEncoding = GetTextEncoding();
    DrawTextString(textRect, text, len, textEncoding, uFormat, skPaint, pFont);
}

void DrawRichText::DrawTextString(const UiRect& textRect,
                                  const char* text, size_t len, SkTextEncoding textEncoding,
                                  uint32_t uFormat, const SkPaint& skPaint, IFont* pFont) const
{
    SkCanvas* skCanvas = m_pSkCanvas;
    ASSERT(skCanvas != nullptr);
    if (skCanvas == nullptr) {
        return;
    }
    Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(pFont);
    ASSERT(pSkiaFont != nullptr);
    if (pSkiaFont == nullptr) {
        return;
    }
    const SkFont* pSkFont = pSkiaFont->GetFontHandle();
    ASSERT(pSkFont != nullptr);
    if (pSkFont == nullptr) {
        return;
    }

    //Drawing area
    SkIRect rcSkDestI = { textRect.left, textRect.top, textRect.right, textRect.bottom };
    SkRect rcSkDest = SkRect::Make(rcSkDestI);
    rcSkDest.offset(*m_pSkPointOrg);

    //Set drawing attributes
    SkTextBox skTextBox;
    skTextBox.SetBox(rcSkDest);
    if (uFormat & DrawStringFormat::TEXT_SINGLELINE) {
        //Single-line text
        skTextBox.SetLineMode(TextBoxLineMode::kOneLine_Mode);
    }

    //When the drawing area is insufficient, automatically draw an ellipsis at the end
    bool bEndEllipsis = false;
    if (uFormat & DrawStringFormat::TEXT_END_ELLIPSIS) {
        bEndEllipsis = true;
    }
    skTextBox.SetEndEllipsis(bEndEllipsis);

    bool bPathEllipsis = false;
    if (uFormat & DrawStringFormat::TEXT_PATH_ELLIPSIS) {
        bPathEllipsis = true;
    }
    skTextBox.SetPathEllipsis(bPathEllipsis);

    //Do not use a clip region when drawing text (may cause text to draw out of bounds)
    if (uFormat & DrawStringFormat::TEXT_NOCLIP) {
        skTextBox.SetClipBox(false);
    }
    //Strikethrough
    skTextBox.SetStrikeOut(pSkiaFont->IsStrikeOut());
    //Underline
    skTextBox.SetUnderline(pSkiaFont->IsUnderline());

    if (uFormat & DrawStringFormat::TEXT_HCENTER) {
        //Horizontal alignment: center
        skTextBox.SetTextAlign(SkTextBox::kCenter_Align);
    }
    else if (uFormat & DrawStringFormat::TEXT_RIGHT) {
        //Horizontal alignment: right
        skTextBox.SetTextAlign(SkTextBox::kRight_Align);
    }
    else {
        //Horizontal alignment: left
        skTextBox.SetTextAlign(SkTextBox::kLeft_Align);
    }

    if (uFormat & DrawStringFormat::TEXT_VCENTER) {
        //Vertical alignment: center
        skTextBox.SetSpacingAlign(SkTextBox::kCenter_SpacingAlign);
    }
    else if (uFormat & DrawStringFormat::TEXT_BOTTOM) {
        //Vertical alignment: bottom
        skTextBox.SetSpacingAlign(SkTextBox::kEnd_SpacingAlign);
    }
    else {
        //Vertical alignment: top
        skTextBox.SetSpacingAlign(SkTextBox::kStart_SpacingAlign);
    }
    FallbackFontCreator fallbackFontCreator = [this, pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
        return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
        };
    skTextBox.Draw(skCanvas, SkiaTextData(text, len, textEncoding), *pSkFont, skPaint, fallbackFontCreator);
}

SkTextEncoding DrawRichText::GetTextEncoding() const
{
    constexpr const size_t nValueLen = sizeof(std::string::value_type);
    if constexpr (nValueLen == 1) {
        return SkTextEncoding::kUTF8;
    }
    else if constexpr (nValueLen == 2) {
        return SkTextEncoding::kUTF16;
    }
    else if constexpr (nValueLen == 4) {
        return SkTextEncoding::kUTF32;
    }
    else {
#ifdef DUI_UNICODE
        return SkTextEncoding::kUTF16;
#else
        return SkTextEncoding::kUTF8;
#endif
    }
}


} //namespace ui {

#include "dui/RenderSkia/DrawSkiaText.h"
#include "dui/RenderSkia/Font_Skia.h"
#include "dui/RenderSkia/SkUTF.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/PerformanceUtil.h"

#include <unordered_map>

namespace ui
{

namespace {

/** Key for the fallback font glyph width cache
*   For the same font (distinguished by Typeface unique ID and font size) and the same glyph, the width is fixed,
*   so it can be cached to avoid calling Skia measurement on every re-layout (colored glyphs such as emoji are expensive to measure).
*/
struct FallbackGlyphWidthKey
{
    uint32_t m_typefaceId = 0;  // Unique ID of the font Typeface
    float m_textSize = 0.0f;    // Font size
    SkGlyphID m_glyphId = 0;    // Glyph ID

    bool operator==(const FallbackGlyphWidthKey& rhs) const
    {
        return (m_typefaceId == rhs.m_typefaceId) &&
               (m_glyphId == rhs.m_glyphId) &&
               (m_textSize == rhs.m_textSize);
    }
};

struct FallbackGlyphWidthKeyHash
{
    size_t operator()(const FallbackGlyphWidthKey& key) const
    {
        size_t hashValue = std::hash<uint32_t>()(key.m_typefaceId);
        hashValue ^= (std::hash<uint32_t>()((uint32_t)key.m_glyphId) + 0x9e3779b9 + (hashValue << 6) + (hashValue >> 2));
        hashValue ^= (std::hash<float>()(key.m_textSize) + 0x9e3779b9 + (hashValue << 6) + (hashValue >> 2));
        return hashValue;
    }
};

/** Maximum number of entries in the fallback glyph width cache (no new entries beyond this, to avoid unbounded cache growth from abnormal text) */
constexpr size_t kMaxFallbackGlyphWidthCacheSize = 16384;

/** Fallback glyph width cache (thread-local to avoid data races during multi-threaded rendering) */
using FallbackGlyphWidthCache = std::unordered_map<FallbackGlyphWidthKey, SkScalar, FallbackGlyphWidthKeyHash>;
thread_local FallbackGlyphWidthCache g_fallbackGlyphWidthCache;

} // namespace

IFallbackFontMgr* DrawSkiaText::GetFallbackFontMgr(const IFont* pFont)
{
    if (pFont == nullptr) {
        return nullptr;
    }
    // Obtain the font manager through the font interface (to avoid dynamic_cast on hot paths)
    IFontMgr* pFontMgr = pFont->GetFontMgr();
    if (pFontMgr == nullptr) {
        return nullptr;
    }
    return pFontMgr->GetFallbackFontMgr();
}

const SkFont* DrawSkiaText::CreateFallbackFont(const IFont* pFont, SkUnichar unicodeChar, SkGlyphID* glyphId)
{
    IFont* pFallbackFont = nullptr;
    IFallbackFontMgr* pFallbackFontMgr = GetFallbackFontMgr(pFont);
    if (pFallbackFontMgr != nullptr) {
        ASSERT(sizeof(SkUnichar) == sizeof(uint32_t));
        pFallbackFont = pFallbackFontMgr->CreateFallbackFont(pFont, (uint32_t)unicodeChar);
    }

    const SkFont* pFallbackSkFont = nullptr;
    if (pFallbackFont != nullptr) {
        Font_Skia* pSkiaFont = dynamic_cast<Font_Skia*>(pFallbackFont);
        ASSERT(pSkiaFont != nullptr);
        if (pSkiaFont != nullptr) {
            pFallbackSkFont = pSkiaFont->GetFontHandle();
            ASSERT(pFallbackSkFont != nullptr);
            if ((pFallbackSkFont != nullptr) && (glyphId != nullptr)) {
                // Glyph indexes are a Skia implementation detail, converted internally by the render layer
                *glyphId = pFallbackSkFont->unicharToGlyph(unicodeChar);
            }
        }
    }
    return pFallbackSkFont;
}


/** Converts text to a UTF32 string according to the current character encoding
*/
static void TextToUTF32(const std::string& text, UTF32String& textUTF32)
{
#if defined DUI_UNICODE && defined WCHAR_T_IS_UTF16
    textUTF32 = StringConvert::UTF16ToUTF32(text.c_str(), text.size());
#elif defined DUI_UNICODE && defined WCHAR_T_IS_UTF32
    textUTF32 = text;
#else
    std::string textUTF8 = StringConvert::TToUTF8(text);
    textUTF32 = StringConvert::UTF8ToUTF32(textUTF8.c_str(), textUTF8.size());
#endif
}

void DrawSkiaText::GetDrawStringUTF32(const std::string& strText, bool bSingleLineMode, UTF32String& textUTF32)
{
    textUTF32.clear();
    const size_t nTextCount = strText.size();
    if (nTextCount == 0) {
        return;
    }

    // First check whether preprocessing is needed: most text does not need processing and can be converted directly,
    // avoiding string copies and multiple full-string scans
    bool bNeedNormalize = false;
    for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex) {
        const std::string::value_type ch = strText[nIndex];
        if ((ch == '\r') || (ch == '\t') || (bSingleLineMode && (ch == '\n'))) {
            bNeedNormalize = true;
            break;
        }
    }
    if (!bNeedNormalize) {
        TextToUTF32(strText, textUTF32);
        return;
    }

    // Preprocessing needed: use a single scan to perform all replacements, avoiding multiple full-string scans
    // Processing rules: \r\n is converted to \n, a lone \r is removed, \t is converted to a space, and in single-line mode \n is converted to a space
    std::string text;
    text.reserve(nTextCount);
    for (size_t nIndex = 0; nIndex < nTextCount; ++nIndex) {
        const std::string::value_type ch = strText[nIndex];
        if (ch == '\r') {
            if (((nIndex + 1) < nTextCount) && (strText[nIndex + 1] == '\n')) {
                // Convert "\r\n" to "\n" (or to a space in single-line mode)
                text.push_back(bSingleLineMode ? ' ' : '\n');
                ++nIndex;
            }
            // Lone "\r" character: delete directly
        }
        else if (ch == '\t') {
            text.push_back(' ');
        }
        else if (bSingleLineMode && (ch == '\n')) {
            text.push_back(' ');
        }
        else {
            text.push_back(ch);
        }
    }
    TextToUTF32(text, textUTF32);
}

UTF32String DrawSkiaText::GetDrawStringUTF32(const void* text, size_t byteLength, SkTextEncoding textEncoding)
{
    if ((text == nullptr) || (byteLength == 0)) {
        return UTF32String();
    }
    if (textEncoding == SkTextEncoding::kUTF8) {
        return StringConvert::UTF8ToUTF32((const DUTF8Char*)text, byteLength / sizeof(DUTF8Char));
    }
    else if (textEncoding == SkTextEncoding::kUTF16) {
        ASSERT(byteLength % sizeof(DUTF16Char) == 0);
        return StringConvert::UTF16ToUTF32((const DUTF16Char*)text, byteLength / sizeof(DUTF16Char));
    }
    else if (textEncoding == SkTextEncoding::kUTF32) {
        ASSERT(byteLength % sizeof(DUTF32Char) == 0);
        return UTF32String((const DUTF32Char*)text, byteLength / sizeof(DUTF32Char));
    }
    ASSERT(0);
    return UTF32String();
}

DUTF32Char DrawSkiaText::GetMeasureDefaultChar()
{
    return L'A';
}

SkScalar DrawSkiaText::MeasureTextChar(const SkFont& font, DUTF32Char ch,
                                       SkRect* bounds, const SkPaint* paint,
                                       const IFont* pFont,
                                       bool bUseDefaultCharWhenFailed,
                                       const SkFont** ppHitSkFont, SkGlyphID* pGlyphId)
{
    if (pFont != nullptr) {
        const FallbackFontCreator& fallbackFontCreator = [pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
            };
        return MeasureTextChar(font, ch, bounds, paint, fallbackFontCreator, bUseDefaultCharWhenFailed,
                               ppHitSkFont, pGlyphId);
    }
    else {
        SkGlyphID glyphID = font.unicharToGlyph((SkUnichar)ch);
        if (glyphID != 0) {
            // May only be called when the current value is non-zero; otherwise it causes a Skia internal crash
            if (ppHitSkFont != nullptr) {
                *ppHitSkFont = &font;
            }
            if (pGlyphId != nullptr) {
                *pGlyphId = glyphID;
            }
            return font.measureText(&glyphID, sizeof(SkGlyphID), SkTextEncoding::kGlyphID, bounds, paint);
        }        
    }
    // Cannot draw this character; the drawing stage uses a placeholder box
    if (ppHitSkFont != nullptr) {
        *ppHitSkFont = &font;
    }
    if (pGlyphId != nullptr) {
        *pGlyphId = 0;
    }
    if (bUseDefaultCharWhenFailed) {
        DUTF32Char defaultChar = GetMeasureDefaultChar();
        return font.measureText(&defaultChar, sizeof(defaultChar), SkTextEncoding::kUTF32, bounds, paint);
    }
    if (bounds != nullptr) {
        bounds->setEmpty();
    }
    return 0.0f;
}

SkScalar DrawSkiaText::MeasureTextChar(const SkFont& font, DUTF32Char ch,
                                       SkRect* bounds, const SkPaint* paint,
                                       const FallbackFontCreator& fallbackFontCreator,
                                       bool bUseDefaultCharWhenFailed,
                                       const SkFont** ppHitSkFont, SkGlyphID* pGlyphId)
{
    SkGlyphID glyphId = font.unicharToGlyph((SkUnichar)ch);
    if (glyphId != 0) {
        // May only be called when the current value is non-zero; otherwise it causes a Skia internal crash
        if (ppHitSkFont != nullptr) {
            *ppHitSkFont = &font;
        }
        if (pGlyphId != nullptr) {
            *pGlyphId = glyphId;
        }
        return font.measureText(&glyphId, sizeof(SkGlyphID), SkTextEncoding::kGlyphID, bounds, paint);
    }
    else if (fallbackFontCreator != nullptr) {
        // The currently set font does not support this character; a fallback font is needed
        glyphId = 0;
        const SkFont* pFallbackSkFont = fallbackFontCreator(ch, &glyphId);
        if (pFallbackSkFont != nullptr) {
            // When the fallback font also lacks this glyph, the drawing stage still uses the main font's box placeholder
            const bool bHitFallback = (glyphId != 0);
            if (ppHitSkFont != nullptr) {
                *ppHitSkFont = bHitFallback ? pFallbackSkFont : &font;
            }
            if (pGlyphId != nullptr) {
                *pGlyphId = bHitFallback ? glyphId : 0;
            }
            return pFallbackSkFont->measureText(&glyphId, sizeof(SkGlyphID), SkTextEncoding::kGlyphID, bounds, paint);
        }
    }
    // Cannot draw this character; the drawing stage uses the main font's box placeholder
    if (ppHitSkFont != nullptr) {
        *ppHitSkFont = &font;
    }
    if (pGlyphId != nullptr) {
        *pGlyphId = 0;
    }
    if (bUseDefaultCharWhenFailed) {
        DUTF32Char defaultChar = GetMeasureDefaultChar();
        return font.measureText(&defaultChar, sizeof(defaultChar), SkTextEncoding::kUTF32, bounds, paint);
    }
    if (bounds != nullptr) {
        bounds->setEmpty();
    }
    return 0.0f;
}

SkScalar DrawSkiaText::MeasureText(const SkFont& font, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                   SkRect* bounds, const SkPaint* paint,
                                   const IFont* pFont,
                                   MeasureTextTempData& tempData)
{
    if (pFont != nullptr) {
        const FallbackFontCreator& fallbackFontCreator = [pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
            };
        return MeasureText(font, text, byteLength, textEncoding, bounds, paint, fallbackFontCreator, tempData);
    }
    else {
        return font.measureText(text, byteLength, textEncoding, bounds, paint);
    }
}

/** Computes the byte count of one character in the given encoding
 * @param [in] textEncoding Text encoding
 * @return Character byte count (UTF8:1, UTF16:2, UTF32:4)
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
        break;
    }
    return 1;
}

SkScalar DrawSkiaText::MeasureText(const SkFont& font, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                   SkRect* bounds, const SkPaint* paint,
                                   const FallbackFontCreator& fallbackFontCreator,
                                   MeasureTextTempData& tempData)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "DrawSkiaText::MeasureText";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    if ((text == nullptr) || (byteLength == 0)) {
        return 0.0f;
    }    
    if (fallbackFontCreator != nullptr) {
        // UTF32 character list
        FastVector<SkUnichar>& unicharList = tempData.unicharList;
        unicharList.clear();
        unicharList.reserve(byteLength / GetCharBytes(textEncoding));

        EnumTextCallback enumTextCallback = [&](SkUnichar unicodeChar, size_t /*charByteLength*/) {
            unicharList.push_back(unicodeChar);
            return true;
            };
        SkiaTextData textData(text, byteLength, textEncoding);
        textData.EnumChars(enumTextCallback);
        if (unicharList.empty()) {
            return 0.0f;
        }

        // GlyphID list
        FastVector<SkGlyphID>& glyphIDList = tempData.glyphIDList;
        glyphIDList.clear();
        glyphIDList.resize(unicharList.size());
        font.unicharsToGlyphs(SkSpan(unicharList.data(), unicharList.size()), SkSpan(glyphIDList.data(), glyphIDList.size()));

        bool bNeedFallback = false;
        for (SkGlyphID glyphID : glyphIDList) {
            if (glyphID == 0) {
                bNeedFallback = true;
                break;
            }
        }
        if (!bNeedFallback) {
            // No font fallback needed; calculate directly
            return font.measureText(glyphIDList.data(), glyphIDList.size() * sizeof(SkGlyphID), SkTextEncoding::kGlyphID, bounds, paint);
        }

        // Font fallback needed; split into two parts (SkGlyphID list not needing fallback, UTF32 character list needing fallback)
        FastVector<SkGlyphID>& normalGlyphIDList = tempData.normalGlyphIDList;
        FastVector<SkUnichar>& fallbackUnicharList = tempData.fallbackUnicharList;
        normalGlyphIDList.clear();
        fallbackUnicharList.clear();
        normalGlyphIDList.reserve(unicharList.size());
        fallbackUnicharList.reserve(unicharList.size());
        const size_t nUnicharCount = unicharList.size();
        for (size_t nIndex = 0; nIndex < nUnicharCount; ++nIndex) {
            if (glyphIDList[nIndex] == 0) {
                fallbackUnicharList.push_back(unicharList[nIndex]);
            }
            else {
                normalGlyphIDList.push_back(glyphIDList[nIndex]);
            }
        }

        // First calculate the normal character list
        SkScalar fTotalWidth = 0;
        SkRect totalBounds;
        const bool bHasBounds = bounds != nullptr;
        SkRect* calcBounds = bHasBounds ? &totalBounds : nullptr;
        if (!normalGlyphIDList.empty()) {
            fTotalWidth = font.measureText(normalGlyphIDList.data(),
                                           normalGlyphIDList.size() * sizeof(SkGlyphID),
                                           SkTextEncoding::kGlyphID,
                                           calcBounds, paint);
        }

        // Then calculate characters that need font fallback
        SkScalar fCalcCharWidth = 0;
        SkRect calcCharBounds;
        calcBounds = bHasBounds ? &calcCharBounds : nullptr;
        EnumTextCallback enumTextCallback2 = [&](SkUnichar unicodeChar, size_t /*charByteLength*/) {
            fCalcCharWidth = MeasureTextChar(font, unicodeChar, calcBounds, paint, fallbackFontCreator, true);            
            if (bHasBounds) {
                // Keep the algorithm consistent with the implementation inside SkFont::measureText
                if (totalBounds.isEmpty()) {
                    totalBounds = *calcBounds;
                }
                else {
                    calcBounds->offset(fTotalWidth, 0);
                    totalBounds.join(*calcBounds);
                }
            }
            fTotalWidth += fCalcCharWidth;
            return true;
            };

        SkiaTextData textData2(fallbackUnicharList.data(), fallbackUnicharList.size() * sizeof(SkUnichar), SkTextEncoding::kUTF32);
        textData2.EnumChars(enumTextCallback2);

        if (bounds != nullptr) {
            *bounds = totalBounds;
        }
        return fTotalWidth;
    }
    else {
        return font.measureText(text, byteLength, textEncoding, bounds, paint);
    }
}

/** Draws one Glyph character and returns its width
* @param [in] skCanvas Canvas interface
* @param [in] font Font
* @param [in] paint Drawing attributes
* @param [in] x X coordinate to draw at
* @param [in] y Y coordinate to draw at
* @param [in] glyphID Character ID
* @return Returns the character width
*/
inline static SkScalar DrawSkGlyphChar(SkCanvas* skCanvas, const SkFont& font, const SkPaint& paint,
                                       SkScalar x, SkScalar y, SkGlyphID glyphID, DUTF32Char ch)
{
    // If glyphID is 0, an unknown character is drawn and actually shows a box
    SkRect bounds;
    SkScalar fWidth = 0;
    font.getWidthsBounds(SkSpan<const SkGlyphID>(&glyphID, 1),
                         SkSpan<SkScalar>(&fWidth, 1),
                         SkSpan<SkRect>(&bounds, 1),
                         &paint);
    if ((glyphID == 0) && !iswspace((wchar_t)ch)) {
        // No font supports this character: draw glyph 0 as a placeholder box
        skCanvas->drawSimpleText(&glyphID, sizeof(SkGlyphID), SkTextEncoding::kGlyphID, x, y, font, paint);
    }
    else {
        // Draw normally when glyphID is not 0: zero-width glyphs (such as variation selectors, combining marks) have empty bounds and are invisible after drawing, so they must not be treated as boxes
        SkPoint pt = SkPoint::Make(x, y);
        skCanvas->drawGlyphs(SkSpan<const SkGlyphID>(&glyphID, 1), SkSpan<const SkPoint>(&pt, 1), SkPoint(), font, paint);
    }
    return fWidth;
}

SkScalar DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, DUTF32Char ch,
                                      SkScalar x, SkScalar y,
                                      const SkFont& font, const SkPaint& paint,
                                      const IFont* pFont)
{
    SkScalar fWidth = 0;
    if (pFont != nullptr) {
        const FallbackFontCreator& fallbackFontCreator = [pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
            };
        fWidth = DrawSimpleText(skCanvas, ch, x, y, font, paint, fallbackFontCreator);
    }
    else {
        SkGlyphID glyphID = font.unicharToGlyph((SkUnichar)ch);
        // If glyphID is 0, an unknown character is drawn and actually shows a box
        fWidth = DrawSkGlyphChar(skCanvas, font, paint, x, y, glyphID, ch);
    }
    return fWidth;
}

SkScalar DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, DUTF32Char ch, SkScalar x, SkScalar y,
                                      const SkFont& font, const SkPaint& paint,
                                      const FallbackFontCreator& fallbackFontCreator)
{
    SkScalar fWidth = 0;
    if (skCanvas == nullptr) {
        return fWidth;
    }
    SkGlyphID glyphID = font.unicharToGlyph((SkUnichar)ch);
    if (glyphID != 0) {
        fWidth = DrawSkGlyphChar(skCanvas, font, paint, x, y, glyphID, ch);
    }
    else if (fallbackFontCreator != nullptr) {
        // This font cannot draw it; need to request a fallback font for drawing
        glyphID = 0;
        const SkFont* pFallbackSkFont = fallbackFontCreator((uint32_t)ch, &glyphID);
        if ((pFallbackSkFont != nullptr) && (glyphID != 0)) {
            fWidth = DrawSkGlyphChar(skCanvas, *pFallbackSkFont, paint, x, y, glyphID, ch);
        }
    }
    if (glyphID == 0) {
        // Use the default font to get the width, avoiding not drawing, which would make the displayed character position inconsistent with the actual position
        fWidth = DrawSkGlyphChar(skCanvas, font, paint, x, y, glyphID, ch);
    }
    return fWidth;
}

void DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                  SkScalar x, SkScalar y,
                                  const SkFont& font, const SkPaint& paint,
                                  const IFont* pFont)
{
    if (pFont != nullptr) {
        const FallbackFontCreator& fallbackFontCreator = [pFont](SkUnichar unicodeChar, SkGlyphID* glyphId) {
            return DrawSkiaText::CreateFallbackFont(pFont, unicodeChar, glyphId);
            };
        return DrawSimpleText(skCanvas, text, byteLength, textEncoding, x, y, font, paint, fallbackFontCreator);
    }
    else {
        skCanvas->drawSimpleText(text, byteLength, textEncoding, x, y, font, paint);
    }
}

void DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                  SkScalar x, SkScalar y,
                                  const SkFont& font, const SkPaint& paint,
                                  const FallbackFontCreator& fallbackFontCreator)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    // Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "DrawSkiaText::DrawSimpleText";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED
    if ((skCanvas == nullptr) || (text == nullptr) || (byteLength == 0)) {
        return;
    }
    if (fallbackFontCreator != nullptr) {
        UTF32String utf32 = GetDrawStringUTF32(text, byteLength, textEncoding);
        // Stage 1: parse once and build text run results (each character parsed once: character -> glyph -> matched font)
        TextGlyphRunList glyphRuns;
        BuildGlyphRuns(font, fallbackFontCreator, utf32.c_str(), utf32.size(), x, y, paint, glyphRuns);
        // Stage 2: batch draw by run, reusing the parsing results from stage 1
        DrawGlyphRuns(skCanvas, glyphRuns, paint);
    }
    else {
        skCanvas->drawSimpleText(text, byteLength, textEncoding, x, y, font, paint);
    }
}

/** Parses a single character: matched font, glyph, width and drawing bounds
 * @param [out] ppSkFont Outputs the matched Skia font (main font or fallback font)
 * @param [out] pGlyphId Outputs the glyph ID used for drawing (0 when it cannot be displayed; a box placeholder is drawn)
 * @param [out] pWidth Outputs the glyph width
 * @param [out] pBounds Outputs the glyph bounds
 * @return Returns true if the character can be drawn normally; returns false if only a box placeholder can be used
 */
static bool ResolveGlyphChar(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                             SkUnichar ch, const SkPaint& paint,
                             const SkFont** ppSkFont, SkGlyphID* pGlyphId,
                             SkScalar* pWidth, SkRect* pBounds)
{
    const SkFont* pSkFont = &font;
    SkGlyphID glyphId = font.unicharToGlyph(ch);
    if ((glyphId == 0) && (fallbackFontCreator != nullptr)) {
        // The main font does not support this character; try a fallback font
        SkGlyphID fallbackGlyphId = 0;
        const SkFont* pFallbackSkFont = fallbackFontCreator(ch, &fallbackGlyphId);
        if ((pFallbackSkFont != nullptr) && (fallbackGlyphId != 0)) {
            pSkFont = pFallbackSkFont;
            glyphId = fallbackGlyphId;
        }
    }

    SkScalar fGlyphWidth = 0;
    pSkFont->getWidthsBounds(SkSpan<const SkGlyphID>(&glyphId, 1),
                             SkSpan<SkScalar>(&fGlyphWidth, 1),
                             SkSpan<SkRect>(pBounds, 1),
                             &paint);
    bool bCanDraw = true;
    if ((glyphId == 0) && !iswspace((wchar_t)ch)) {
        // No font supporting this character was found: use glyph 0 to draw a placeholder box
        // Note: glyphs that exist but have empty bounds (such as variation selectors, combining marks) are zero-width glyphs and must not be treated as placeholder boxes
        bCanDraw = false;
    }
    *ppSkFont = pSkFont;
    *pGlyphId = glyphId;
    *pWidth = fGlyphWidth;
    return bCanDraw;
}

void DrawSkiaText::BuildGlyphRuns(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                                  const DUTF32Char* pText, size_t nCount,
                                  SkScalar x, SkScalar y, const SkPaint& paint,
                                  TextGlyphRunList& glyphRuns)
{
    glyphRuns.Clear();
    if ((pText == nullptr) || (nCount == 0)) {
        return;
    }

    const SkFont* pLastRunSkFont = nullptr;   // Skia font used by the current run
    SkScalar fTotalWidth = 0;                 // Accumulated width of parsed glyphs
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const DUTF32Char ch = pText[nIndex];

        // Step 1 + Step 2: resolve the glyph, matched font, width and bounds for each character (each character parsed once)
        const SkFont* pSkFont = &font;
        SkGlyphID glyphId = 0;
        SkScalar fGlyphWidth = 0;
        SkRect bounds;
        ResolveGlyphChar(font, fallbackFontCreator, (SkUnichar)ch, paint,
                         &pSkFont, &glyphId, &fGlyphWidth, &bounds);

        // Step 3: group by matched font; consecutive characters matched to the same font are merged into one run
        if ((pLastRunSkFont != pSkFont)) {
            glyphRuns.BeginRun(nullptr, pSkFont, x + fTotalWidth, y);
            pLastRunSkFont = pSkFont;
        }
        glyphRuns.AddGlyph(glyphId, fGlyphWidth);
        fTotalWidth += fGlyphWidth;
    }
    glyphRuns.EndRun();
}

/** Builds run results for a piece of encoded text (internal implementation)
 * @param [in] bClearRuns Whether to clear existing runs first
 *                        (when laying out by line, runs already generated for previous lines must be kept in the same container; pass false then)
 */
static void BuildTextRunsInternal(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                                  const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                  const SkPaint& paint,
                                  TextGlyphRunList& glyphRuns, SkScalar& fWidth,
                                  bool bClearRuns)
{
    if (bClearRuns) {
        glyphRuns.Clear();
    }
    fWidth = 0;
    if ((text == nullptr) || (byteLength == 0)) {
        return;
    }

    const SkFont* pLastRunSkFont = nullptr;   // Skia font used by the current run
    SkiaTextData textData(text, byteLength, textEncoding);
    EnumTextCallback enumTextCallback = [&](SkUnichar unicodeChar, size_t /*charByteLength*/) {
        const SkFont* pSkFont = &font;
        SkGlyphID glyphId = 0;
        SkScalar fGlyphWidth = 0;
        SkRect bounds;
        const bool bCanDraw = ResolveGlyphChar(font, fallbackFontCreator, unicodeChar, paint,
                                               &pSkFont, &glyphId, &fGlyphWidth, &bounds);
        // Group by matched font; consecutive characters matched to the same font are merged into one run
        if (pLastRunSkFont != pSkFont) {
            glyphRuns.BeginRun(nullptr, pSkFont, fWidth, 0);
            pLastRunSkFont = pSkFont;
        }
        glyphRuns.AddGlyph(glyphId, fGlyphWidth);
        fWidth += fGlyphWidth;
        if (!bCanDraw) {
            // Placeholder boxes form a separate run and are not mixed with other glyphs
            glyphRuns.EndRun();
            pLastRunSkFont = nullptr;
        }
        return true;
    };
    textData.EnumChars(enumTextCallback);
    glyphRuns.EndRun();
}

void DrawSkiaText::BuildTextRuns(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                                 const void* text, size_t byteLength, SkTextEncoding textEncoding,
                                 const SkPaint& paint,
                                 TextGlyphRunList& glyphRuns, SkScalar& fWidth)
{
    BuildTextRunsInternal(font, fallbackFontCreator, text, byteLength, textEncoding,
                          paint, glyphRuns, fWidth, true);
}

void DrawSkiaText::BuildTextRuns(const SkGlyphID* pGlyphIds, const SkScalar* pAdvances,
                                 const SkFont* const* pGlyphFonts, size_t nCount,
                                 TextGlyphRunList& glyphRuns, SkScalar& fWidth)
{
    glyphRuns.Clear();
    fWidth = 0;
    if ((pGlyphIds == nullptr) || (pAdvances == nullptr) || (pGlyphFonts == nullptr) || (nCount == 0)) {
        return;
    }

    const SkFont* pLastRunSkFont = nullptr;   // Skia font used by the current run
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const SkFont* pSkFont = pGlyphFonts[nIndex];
        if (pSkFont == nullptr) {
            continue;
        }
        const SkGlyphID glyphId = pGlyphIds[nIndex];
        // Group by matched font; consecutive glyphs matched to the same font are merged into one run
        if (pLastRunSkFont != pSkFont) {
            glyphRuns.BeginRun(nullptr, pSkFont, fWidth, 0);
            pLastRunSkFont = pSkFont;
        }
        glyphRuns.AddGlyph(glyphId, pAdvances[nIndex]);
        fWidth += pAdvances[nIndex];
        if (glyphId == 0) {
            // Placeholder boxes form a separate run and are not mixed with other glyphs
            glyphRuns.EndRun();
            pLastRunSkFont = nullptr;
        }
    }
    glyphRuns.EndRun();
}

/** Builds the run result for one line of text and returns the line width
 * @param [out] fWidth Returns the sum of glyph advance widths of this line
 */
static void BuildLineRuns(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                          const void* text, size_t byteLength, SkTextEncoding textEncoding,
                          const SkPaint& paint, TextGlyphRunList& glyphRuns,
                          SkScalar& fWidth)
{
    // Build by line: must not clear runs already generated for previous lines (LayoutText accumulates runs from all lines of a text block into the same container)
    BuildTextRunsInternal(font, fallbackFontCreator, text, byteLength, textEncoding,
                          paint, glyphRuns, fWidth, false);
}

/** Computes the width of one line (reusing glyph widths already computed during line breaking without re-parsing characters)
 * @param [in] breakTextData Per-character glyph widths produced during line breaking
 * @param [in] nLineByteLen Byte count of this line
 */
static SkScalar CalcLineWidth(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const SkPaint& paint,
                              const char* text, size_t nLineByteLen, SkTextEncoding textEncoding,
                              MeasureTextTempData& tempData, const BreakTextTempData& breakTextData);

int32_t DrawSkiaText::LayoutText(const char* text, size_t len, SkTextEncoding textEncoding,
                                 const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                                 const SkPaint& paint, SkScalar width, TextBoxLineMode lineMode,
                                 TextGlyphRunList& glyphRuns,
                                 std::vector<TextLineLayout>& lineLayouts,
                                 int32_t nMaxLines,
                                 bool bBuildRuns)
{
    glyphRuns.Clear();
    lineLayouts.clear();
    if ((text == nullptr) || (len == 0) || (width <= 0)) {
        return 0;
    }

    MeasureTextTempData tempData;   // Internal temporary variable, declared outside the loop to improve execution speed
    BreakTextTempData breakTextData; // Per-character widths during line breaking, used to compute line width when not building runs
    const char* pText = text;
    const char* textStop = text + len;
    while (pText < textStop) {
        if ((nMaxLines > 0) && ((int32_t)lineLayouts.size() >= nMaxLines)) {
            // Maximum line count reached (remaining lines are invisible); finish layout early
            break;
        }
        size_t trailing = 0;
        const size_t nLineByteLen = Linebreak(pText, textStop, textEncoding,
                                              font, fallbackFontCreator, paint,
                                              width, lineMode, tempData, &trailing,
                                              bBuildRuns ? nullptr : &breakTextData);
        if (nLineByteLen == 0) {
            // Protection against abnormal data to avoid infinite loops
            break;
        }
        TextLineLayout lineLayout;
        lineLayout.m_nByteLength = nLineByteLen;
        lineLayout.m_nTrailing = (trailing < nLineByteLen) ? trailing : nLineByteLen;
        lineLayout.m_nRunStart = glyphRuns.GetRunCount();
        if (bBuildRuns) {
            // Build runs only for content actually drawn (trailing whitespace and newline characters removed)
            BuildLineRuns(font, fallbackFontCreator, pText,
                          nLineByteLen - lineLayout.m_nTrailing, textEncoding,
                          paint, glyphRuns, lineLayout.m_fWidth);
        }
        else {
            // When not building runs, line width directly reuses glyph widths from line breaking (no extra parsing pass)
            lineLayout.m_fWidth = CalcLineWidth(font, fallbackFontCreator, paint,
                                                pText, nLineByteLen - lineLayout.m_nTrailing,
                                                textEncoding, tempData, breakTextData);
        }
        lineLayout.m_nRunCount = glyphRuns.GetRunCount() - lineLayout.m_nRunStart;
        lineLayouts.push_back(lineLayout);
        pText += nLineByteLen;
    }
    return (int32_t)lineLayouts.size();
}

void DrawSkiaText::DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns, const SkPaint& paint)
{
    DrawGlyphRuns(skCanvas, glyphRuns, 0, glyphRuns.GetRunCount(), 0, 0, paint);
}

void DrawSkiaText::DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns,
                                 size_t nFirstRun, size_t nRunCount,
                                 SkScalar x, SkScalar y, const SkPaint& paint)
{
    if (skCanvas == nullptr) {
        return;
    }
    // Drawing position of each glyph in the run (offset relative to run start); all runs reuse the same buffer
    FastVector<SkPoint> positions;
    const size_t nRunEnd = ((nFirstRun + nRunCount) < glyphRuns.GetRunCount()) ?
                           (nFirstRun + nRunCount) : glyphRuns.GetRunCount();
    for (size_t nRunIndex = nFirstRun; nRunIndex < nRunEnd; ++nRunIndex) {
        const TextGlyphRun& run = glyphRuns.GetRun(nRunIndex);
        if ((run.m_pSkFont == nullptr) || (run.m_pGlyphs == nullptr) || (run.m_nCount == 0)) {
            continue;
        }
        const SkPoint* pPositions = run.m_pPositions;
        if (pPositions == nullptr) {
            // Compute each glyph position by its advance width
            positions.clear();
            positions.reserve(run.m_nCount);
            SkScalar fOffsetX = 0;
            for (uint32_t nIndex = 0; nIndex < run.m_nCount; ++nIndex) {
                positions.push_back(SkPoint::Make(fOffsetX, 0));
                if (run.m_pAdvances != nullptr) {
                    fOffsetX += run.m_pAdvances[nIndex];
                }
            }
            pPositions = positions.data();
        }
        const SkScalar fRunX = x + run.m_x;
        const SkScalar fRunY = y + run.m_y;
        const SkSpan<const SkGlyphID> glyphSpan(run.m_pGlyphs, run.m_nCount);
        const SkSpan<const SkPoint> positionSpan(pPositions, run.m_nCount);
        if (run.m_bRotate90) {
            // Rotated characters for vertical text: drawn rotated 90 degrees around the run start; positions are offsets in the rotated coordinate system
            int nSaveCount = skCanvas->save();
            skCanvas->translate(fRunX, fRunY);
            skCanvas->rotate(90);
            skCanvas->drawGlyphs(glyphSpan, positionSpan, SkPoint::Make(0, 0), *run.m_pSkFont, paint);
            skCanvas->restoreToCount(nSaveCount);
        }
        else {
            skCanvas->drawGlyphs(glyphSpan, positionSpan, SkPoint::Make(fRunX, fRunY), *run.m_pSkFont, paint);
        }
    }
}

void DrawSkiaText::DrawGlyphRuns(SkCanvas* skCanvas, const TextGlyphRunList& glyphRuns,
                                 size_t nFirstRun, size_t nRunCount,
                                 SkScalar x, SkScalar y, const SkPaint& paint,
                                 SkScalar fSpacing)
{
    if (fSpacing <= 0.0f) {
        // With no extra letter spacing, draw using each glyph's own advance width
        DrawGlyphRuns(skCanvas, glyphRuns, nFirstRun, nRunCount, x, y, paint);
        return;
    }
    if (skCanvas == nullptr) {
        return;
    }
    // Drawing position of each glyph in the run (offset relative to run start); all runs reuse the same buffer
    FastVector<SkPoint> positions;
    size_t nGlyphIndex = 0;   // Total number of glyphs processed (used to insert letter spacing by glyph ordinal)
    const size_t nRunEnd = ((nFirstRun + nRunCount) < glyphRuns.GetRunCount()) ?
                           (nFirstRun + nRunCount) : glyphRuns.GetRunCount();
    for (size_t nRunIndex = nFirstRun; nRunIndex < nRunEnd; ++nRunIndex) {
        const TextGlyphRun& run = glyphRuns.GetRun(nRunIndex);
        if ((run.m_pSkFont == nullptr) || (run.m_pGlyphs == nullptr) || (run.m_nCount == 0)) {
            nGlyphIndex += run.m_nCount;
            continue;
        }
        positions.clear();
        positions.reserve(run.m_nCount);
        SkScalar fOffsetX = 0;
        for (uint32_t nIndex = 0; nIndex < run.m_nCount; ++nIndex) {
            SkScalar fPosX = (run.m_pPositions != nullptr) ? run.m_pPositions[nIndex].fX : fOffsetX;
            SkScalar fPosY = (run.m_pPositions != nullptr) ? run.m_pPositions[nIndex].fY : 0;
            // Before the nGlyphIndex-th glyph there are nGlyphIndex letter spacings
            fPosX += (SkScalar)nGlyphIndex * fSpacing;
            positions.push_back(SkPoint::Make(fPosX, fPosY));
            ++nGlyphIndex;
            if ((run.m_pPositions == nullptr) && (run.m_pAdvances != nullptr)) {
                fOffsetX += run.m_pAdvances[nIndex];
            }
        }
        const SkScalar fRunX = x + run.m_x;
        const SkScalar fRunY = y + run.m_y;
        const SkSpan<const SkGlyphID> glyphSpan(run.m_pGlyphs, run.m_nCount);
        const SkSpan<const SkPoint> positionSpan(positions.data(), run.m_nCount);
        if (run.m_bRotate90) {
            int nSaveCount = skCanvas->save();
            skCanvas->translate(fRunX, fRunY);
            skCanvas->rotate(90);
            skCanvas->drawGlyphs(glyphSpan, positionSpan, SkPoint::Make(0, 0), *run.m_pSkFont, paint);
            skCanvas->restoreToCount(nSaveCount);
        }
        else {
            skCanvas->drawGlyphs(glyphSpan, positionSpan, SkPoint::Make(fRunX, fRunY), *run.m_pSkFont, paint);
        }
    }
}

size_t DrawSkiaText::BreakText(const void* text, size_t byteLength, SkTextEncoding textEncoding,
                               const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                               const SkPaint& paint, SkScalar maxWidth, SkScalar* measuredWidth,
                               MeasureTextTempData& tempData)
{
    return BreakText(text, byteLength, textEncoding,
                     font, fallbackFontCreator, paint, maxWidth,
                     measuredWidth, tempData, nullptr);
}

size_t DrawSkiaText::BreakText(const void* text, size_t byteLength, SkTextEncoding textEncoding,
                               const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                               const SkPaint& paint, SkScalar maxWidth, SkScalar* measuredWidth,
                               MeasureTextTempData& tempData,
                               BreakTextTempData* breakTextData)
{
    //PerformanceUtil statPerformance("DrawSkiaText::BreakText");
    if (measuredWidth != nullptr) {
        *measuredWidth = 0;
    }
    if (breakTextData != nullptr) {
        breakTextData->glyphIDs.clear();
        breakTextData->glyphChars.clear();
        breakTextData->glyphWidths.clear();
        breakTextData->glyphFonts.clear();
    }
    if ((text == nullptr) || (maxWidth <= 0) || (byteLength == 0) || (textEncoding == SkTextEncoding::kGlyphID)) {
        return 0;
    }

    // Text -> SkUnichar -> SkGlyphID -> estimate
    tempData.unicharList.clear();
    tempData.glyphChars.clear();
    const size_t charBytes = GetCharBytes(textEncoding);
    tempData.unicharList.reserve(byteLength / charBytes);
    tempData.glyphChars.reserve(byteLength / charBytes);

    EnumTextCallback enumTextCallback = [&tempData](SkUnichar unicodeChar, size_t charByteLength) {
        tempData.unicharList.push_back(unicodeChar);
        tempData.glyphChars.push_back((uint8_t)charByteLength);
        return true;
        };
    SkiaTextData textData(text, byteLength, textEncoding);
    textData.EnumChars(enumTextCallback);

    // Enable when evaluating functional correctness; disable otherwise, as this function is time-consuming
    // ASSERT(font.countText(text, byteLength, textEncoding) == tempData.unicharList.size()); 

    ASSERT(!tempData.unicharList.empty() && (tempData.unicharList.size() == tempData.glyphChars.size()));
    if (tempData.unicharList.empty() || (tempData.unicharList.size() != tempData.glyphChars.size())) {
        return 0;
    }

    tempData.glyphIDList.resize(tempData.unicharList.size());
    font.unicharsToGlyphs(SkSpan<const SkUnichar>(tempData.unicharList.data(), tempData.unicharList.size()),
                          SkSpan<SkGlyphID>(tempData.glyphIDList.data(), tempData.glyphIDList.size()));

    tempData.glyphWidths.resize(tempData.glyphIDList.size());
    font.getWidthsBounds(SkSpan<const SkGlyphID>(tempData.glyphIDList.data(), tempData.glyphIDList.size()),
                         SkSpan<SkScalar>(tempData.glyphWidths.data(), tempData.glyphWidths.size()),
                         {}, &paint);

    const bool bHasFallbackFontCreator = fallbackFontCreator != nullptr;
    const bool bNeedGlyphFonts = (breakTextData != nullptr) && breakTextData->m_bNeedGlyphFonts;
    const size_t nCount = tempData.glyphWidths.size();

    // Skia font actually matched for each character (main font by default; updated to the fallback font when a fallback font matches)
    FastVector<const SkFont*>* pGlyphFonts = bNeedGlyphFonts ? &breakTextData->glyphFonts : &tempData.glyphFonts;
    bool bHasMissingGlyph = false; // Whether there are characters unsupported by the main font that need fallback
    if (bHasFallbackFontCreator || bNeedGlyphFonts) {
        pGlyphFonts->resize(nCount);
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            (*pGlyphFonts)[nIndex] = &font;
            if (bHasFallbackFontCreator && (tempData.glyphIDList[nIndex] == 0)) {
                bHasMissingGlyph = true;
            }
        }
    }

    if (bHasFallbackFontCreator && bHasMissingGlyph) {
        // Step 1: parse fallback glyphs character by character (glyph ID and matched fallback font); no width measurement here
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (tempData.glyphIDList[nIndex] != 0) {
                continue;
            }
            SkGlyphID fallbackGlyphId = 0;
            const SkFont* pFallbackSkFont = fallbackFontCreator(tempData.unicharList[nIndex], &fallbackGlyphId);
            if ((pFallbackSkFont != nullptr) && (fallbackGlyphId != 0)) {
                tempData.glyphIDList[nIndex] = fallbackGlyphId;
                (*pGlyphFonts)[nIndex] = pFallbackSkFont;
            }
            // On fallback failure, keep the width of glyph 0 of the main font (drawn as a placeholder box)
        }

        // Step 2: group consecutive glyphs matched to the same fallback font and batch-measure widths
        // Note: calling getWidthsBounds() per character incurs fixed Skia call overhead each time and is very slow with many emoji;
        //       after grouped batch measurement, results are identical to per-character measurement, but the number of Skia calls is greatly reduced.
        size_t nIndex = 0;
        while (nIndex < nCount) {
            const SkFont* pRunFont = (*pGlyphFonts)[nIndex];
            if (pRunFont == &font) {
                ++nIndex;
                continue;
            }
            size_t nRunEnd = nIndex + 1;
            while ((nRunEnd < nCount) && ((*pGlyphFonts)[nRunEnd] == pRunFont)) {
                ++nRunEnd;
            }
            const size_t nRunCount = nRunEnd - nIndex;
            SkGlyphID* pGlyphIds = tempData.glyphIDList.data() + nIndex;
            SkScalar* pRunWidths = tempData.glyphWidths.data() + nIndex;

            const SkTypeface* pTypeface = pRunFont->getTypeface();
            if (pTypeface == nullptr) {
                pRunFont->getWidthsBounds(SkSpan<const SkGlyphID>(pGlyphIds, nRunCount),
                                          SkSpan<SkScalar>(pRunWidths, nRunCount),
                                          {}, &paint);
                nIndex = nRunEnd;
                continue;
            }
            // Prefer the glyph width cache: if all hit the cache, no Skia measurement is needed
            // (Colored glyphs such as emoji are expensive to measure; this significantly reduces time when re-laying out the same text)
            const uint32_t nTypefaceId = pTypeface->uniqueID();
            const float fTextSize = pRunFont->getSize();
            bool bAllCached = true;
            for (size_t i = 0; i < nRunCount; ++i) {
                FallbackGlyphWidthKey cacheKey;
                cacheKey.m_typefaceId = nTypefaceId;
                cacheKey.m_textSize = fTextSize;
                cacheKey.m_glyphId = pGlyphIds[i];
                auto cacheIter = g_fallbackGlyphWidthCache.find(cacheKey);
                if (cacheIter == g_fallbackGlyphWidthCache.end()) {
                    bAllCached = false;
                    break;
                }
                pRunWidths[i] = cacheIter->second;
            }
            if (!bAllCached) {
                pRunFont->getWidthsBounds(SkSpan<const SkGlyphID>(pGlyphIds, nRunCount),
                                          SkSpan<SkScalar>(pRunWidths, nRunCount),
                                          {}, &paint);
                // Record the measurement result in the cache
                for (size_t i = 0; i < nRunCount; ++i) {
                    if (g_fallbackGlyphWidthCache.size() >= kMaxFallbackGlyphWidthCacheSize) {
                        break;
                    }
                    FallbackGlyphWidthKey cacheKey;
                    cacheKey.m_typefaceId = nTypefaceId;
                    cacheKey.m_textSize = fTextSize;
                    cacheKey.m_glyphId = pGlyphIds[i];
                    g_fallbackGlyphWidthCache.emplace(cacheKey, pRunWidths[i]);
                }
            }
            nIndex = nRunEnd;
        }
    }

    // Step 3: calculate the number of drawable characters by width (stop early when the width limit is reached)
    size_t breakTextBytes = 0;  // Byte count of drawable text data
    SkScalar totalWidth = 0;    // Total width of drawn characters
    size_t glyphCount = nCount; // Number of drawable glyph characters
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const SkScalar glyphWidth = tempData.glyphWidths[nIndex];
        if ((totalWidth > 0.01) && ((totalWidth + glyphWidth) > maxWidth)) {
            // Width limit reached; no need to calculate further (but at least one character must be drawn to avoid drawing nothing when the width is too narrow)
            glyphCount = nIndex;
            break;
        }
        totalWidth += glyphWidth;
        breakTextBytes += tempData.glyphChars[nIndex];
    }
    if (breakTextData != nullptr) {
        tempData.glyphIDList.resize(glyphCount);
        tempData.glyphChars.resize(glyphCount);
        tempData.glyphWidths.resize(glyphCount);
        breakTextData->glyphIDs.swap(tempData.glyphIDList);
        breakTextData->glyphChars.swap(tempData.glyphChars);
        breakTextData->glyphWidths.swap(tempData.glyphWidths);
        if (breakTextData->m_bNeedGlyphFonts) {
            breakTextData->glyphFonts.resize(glyphCount);
        }
    }
    if (measuredWidth != nullptr) {
        *measuredWidth = totalWidth;
    }
    return breakTextBytes;
}

/** Determines whether it is a space or invisible character
* @param [in] c A Unicode character
* Returns true if a line break can occur at the current character
* Returns false if a line break cannot occur at the current character
*/
static inline bool SkUTF_IsWhiteSpace(int c)
{
    // When the ASCII value (c) is less than 32 (including control characters and other invisible characters, and space), return true; otherwise return false
    return !((c - 1) >> 5);
}

/** Determines whether a line break is allowed at the current character
* @param [in] c A Unicode character
*/
static inline bool SkUTF_IsLineBreaker(int c)
{
    // Do not break on digits and letters (return false); avoid line breaks as much as possible to keep numbers and English words intact
    // Non-alphanumeric characters (return true) can all be line-broken
    if ((c >= -1) && (c <= 255)) {
        // ASCII value (c)
        if (::isalnum(c)) {
            return false;
        }
    }
    return true;
}

/** Gets the next Unicode (UTF32) character
* @param [in,out] ptr Input: start address of the current string; output: start address of the next character (the ptr pointer is advanced)
* @param [in] end String end address
* @param [in] textEncoding Text encoding
* @return Returns the Unicode (UTF32) character at ptr, or -1 on error
*/
static inline SkUnichar SkUTF_NextUnichar(const void** ptr, const void* end, SkTextEncoding textEncoding)
{
    if (textEncoding == SkTextEncoding::kUTF16) {
        return SkUTF::NextUTF16((const uint16_t**)ptr, (const uint16_t*)end);
    }
    else if (textEncoding == SkTextEncoding::kUTF32) {
        return SkUTF::NextUTF32((const int32_t**)ptr, (const int32_t*)end);
    }
    else if (textEncoding == SkTextEncoding::kUTF8){
        return SkUTF::NextUTF8((const char**)ptr, (const char*)end);
    }
    else {
        ASSERT(0);
        *ptr = end;
        return -1;
    }
}

size_t DrawSkiaText::Linebreak(const char* text, const char* stop, SkTextEncoding textEncoding,
                               const SkFont& font, const FallbackFontCreator& fallbackFontCreator, const SkPaint& paint,
                               SkScalar margin, TextBoxLineMode lineMode, MeasureTextTempData& tempData,
                               size_t* trailing, BreakTextTempData* pBreakTextData)
{
    size_t lengthBreak = stop - text; // Single-line mode
    if (lineMode != TextBoxLineMode::kOneLine_Mode) {
        // Multi-line mode
        lengthBreak = DrawSkiaText::BreakText(text, stop - text, textEncoding, font, fallbackFontCreator,
                                              paint, margin, nullptr, tempData, pBreakTextData);
    }

    //Check for white space or line breakers before the lengthBreak
    const char* start = text;
    const char* word_start = text;

    // Mark whether a line break is allowed
    bool prevIsLineBreaker = true;

    // If trailing is set, this part of the string is ignored and not drawn when drawing
    if (trailing) {
        *trailing = 0;
    }

    SkUnichar uni = 0;
    while (text < stop) {
        const char* prevText = text;
        uni = SkUTF_NextUnichar((const void**)&text, stop, textEncoding);
        if (uni == -1) {
            text = stop; // Error
            break;
        }

        // Whether the current character is a space (or invisible character)
        bool currIsWhiteSpace = SkUTF_IsWhiteSpace(uni);

        // Whether the current character allows a line break; conditions: the current character is a space (or invisible character), or is not a letter/digit
        // Word breaking logic: break by word to ensure an English word or a complete number is not split across lines
        bool currIsLineBreaker = SkUTF_IsLineBreaker(uni);
        if (lineMode == TextBoxLineMode::kCharBreak_Mode) {
            // Break by character; every character can be a break point
            currIsLineBreaker = true;
        }
        if (prevIsLineBreaker) {
            // If the previous character allows a break, break at the previous character
            word_start = prevText;
        }
        prevIsLineBreaker = currIsLineBreaker;

        if (text > start + lengthBreak) {
            if (currIsWhiteSpace) {
                // eat the rest of the whitespace
                while (text < stop && SkUTF_IsWhiteSpace(SkUTF_NextUnichar((const void**)&text, stop, textEncoding))) {
                    ; // Nothing to do; SkUTF_NextUnichar automatically advances the text pointer until it equals stop
                }
                if (trailing) {
                    *trailing = text - prevText;
                }
            }
            else {
                // backup until a whitespace (or 1 char)
                if (word_start == start) {
                    if (prevText > start) {
                        text = prevText;
                    }
                }
                else {
                    text = word_start;
                }
            }
            break;
        }

        if ('\n' == uni) {
            size_t ret = text - start;
            size_t lineBreakSize = 1;
            if (text < stop) {
                uni = SkUTF_NextUnichar((const void**)&text, stop, textEncoding);
                if ('\r' == uni) {
                    ret = text - start;
                    ++lineBreakSize;
                }
            }
            if (textEncoding == SkTextEncoding::kUTF16) {
                // Each character occupies 2 bytes
                lineBreakSize *= 2;
            }
            else if (textEncoding == SkTextEncoding::kUTF32) {
                // Each character occupies 4 bytes
                lineBreakSize *= 4;
            }
            if (trailing) {
                *trailing = lineBreakSize;
            }
            return ret;
        }

        if ('\r' == uni) {
            size_t ret = text - start;
            size_t lineBreakSize = 1;
            if (text < stop) {
                uni = SkUTF_NextUnichar((const void**)&text, stop, textEncoding);
                if ('\n' == uni) {
                    ret = text - start;
                    ++lineBreakSize;
                }
            }
            if (textEncoding == SkTextEncoding::kUTF16) {
                // Each character occupies 2 bytes
                lineBreakSize *= 2;
            }
            else if (textEncoding == SkTextEncoding::kUTF32) {
                // Each character occupies 4 bytes
                lineBreakSize *= 4;
            }
            if (trailing) {
                *trailing = lineBreakSize;
            }
            return ret;
        }
    }

    return text - start;
}

/** Computes the width of one line (reusing glyph widths already computed during line breaking without re-parsing characters)
 * @param [in] breakTextData Per-character glyph widths produced during line breaking
 * @param [in] nLineByteLen Byte count of this line
 */
static SkScalar CalcLineWidth(const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                              const SkPaint& paint,
                              const char* text, size_t nLineByteLen, SkTextEncoding textEncoding,
                              MeasureTextTempData& tempData, const BreakTextTempData& breakTextData)
{
    if (breakTextData.glyphWidths.empty()) {
        // Glyph widths were not produced during line breaking (e.g. single-line mode skips line breaking); fall back to a full measurement
        return DrawSkiaText::MeasureText(font, text, nLineByteLen, textEncoding, nullptr, &paint,
                                         fallbackFontCreator, tempData);
    }
    SkScalar fWidth = 0;
    size_t nBytes = 0;
    const size_t nCount = breakTextData.glyphWidths.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        const size_t nCharBytes = breakTextData.glyphChars[nIndex];
        if ((nBytes + nCharBytes) > nLineByteLen) {
            break;
        }
        nBytes += nCharBytes;
        fWidth += breakTextData.glyphWidths[nIndex];
    }
    return fWidth;
}

int32_t DrawSkiaText::CountLines(const char* text, size_t len, SkTextEncoding textEncoding,
                                 const SkFont& font, const FallbackFontCreator& fallbackFontCreator, const SkPaint& paint,
                                 SkScalar width, TextBoxLineMode lineMode,
                                 std::vector<size_t>* lineLenList,
                                 std::vector<SkScalar>* lineWidthList)
{
    MeasureTextTempData tempData;
    BreakTextTempData breakTextData;
    const bool bCalcLineWidth = (lineWidthList != nullptr);
    const char* stop = text + len;
    int32_t count = 0;
    if (width > 0) {
        do {
            count += 1;
            size_t lineLen = DrawSkiaText::Linebreak(text, stop, textEncoding, font, fallbackFontCreator, paint,
                                                     width, lineMode, tempData, nullptr,
                                                     bCalcLineWidth ? &breakTextData : nullptr);
            if (lineLenList != nullptr) {
                lineLenList->push_back(lineLen);
            }
            if (bCalcLineWidth) {
                // Line width directly reuses glyph widths from line breaking, avoiding re-parsing characters in the measurement stage
                lineWidthList->push_back(CalcLineWidth(font, fallbackFontCreator, paint,
                                                       text, lineLen, textEncoding,
                                                       tempData, breakTextData));
            }
            text += lineLen;
        } while (text < stop);
    }
    return count;
}

SkScalar DrawSkiaText::MeasureText(const SkFont& font, const SkiaTextData& textData,
                                   SkRect* bounds, const SkPaint* paint,
                                   const IFont* pFont,
                                   MeasureTextTempData& tempData)
{
    return MeasureText(font, textData.GetText(), textData.GetByteLength(), textData.GetTextEncoding(),
                       bounds, paint, pFont, tempData);
}

SkScalar DrawSkiaText::MeasureText(const SkFont& font, const SkiaTextData& textData,
                                   SkRect* bounds, const SkPaint* paint,
                                   const FallbackFontCreator& fallbackFontCreator,
                                   MeasureTextTempData& tempData)
{
    return MeasureText(font, textData.GetText(), textData.GetByteLength(), textData.GetTextEncoding(),
                       bounds, paint, fallbackFontCreator, tempData);
}

void DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, const SkiaTextData& textData,
                                   SkScalar x, SkScalar y,
                                   const SkFont& font, const SkPaint& paint,
                                   const IFont* pFont)
{
    DrawSimpleText(skCanvas, textData.GetText(), textData.GetByteLength(), textData.GetTextEncoding(),
                   x, y, font, paint, pFont);
}

void DrawSkiaText::DrawSimpleText(SkCanvas* skCanvas, const SkiaTextData& textData,
                                   SkScalar x, SkScalar y,
                                   const SkFont& font, const SkPaint& paint,
                                   const FallbackFontCreator& fallbackFontCreator)
{
    DrawSimpleText(skCanvas, textData.GetText(), textData.GetByteLength(), textData.GetTextEncoding(),
                   x, y, font, paint, fallbackFontCreator);
}

size_t DrawSkiaText::BreakText(const SkiaTextData& textData,
                               const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                               const SkPaint& paint, SkScalar maxWidth,
                               SkScalar* measuredWidth, MeasureTextTempData& tempData)
{
    return BreakText(textData.GetText(), textData.GetByteLength(), textData.GetTextEncoding(),
                     font, fallbackFontCreator, paint, maxWidth, measuredWidth, tempData);
}

int32_t DrawSkiaText::CountLines(const SkiaTextData& textData,
                                  const SkFont& font, const FallbackFontCreator& fallbackFontCreator,
                                  const SkPaint& paint, SkScalar width, TextBoxLineMode lineMode,
                                  std::vector<size_t>* lineLenList,
                                  std::vector<SkScalar>* lineWidthList)
{
    const char* text = static_cast<const char*>(textData.GetText());
    return CountLines(text, textData.GetByteLength(), textData.GetTextEncoding(),
                      font, fallbackFontCreator, paint, width, lineMode, lineLenList, lineWidthList);
}

size_t DrawSkiaText::Linebreak(const SkiaTextData& textData, const char* stop,
                                const SkFont& font, const FallbackFontCreator& fallbackFontCreator, const SkPaint& paint,
                                SkScalar margin, TextBoxLineMode lineMode, MeasureTextTempData& tempData,
                                size_t* trailing, BreakTextTempData* pBreakTextData)
{
    const char* text = static_cast<const char*>(textData.GetText());
    return Linebreak(text, stop, textData.GetTextEncoding(),
                     font, fallbackFontCreator, paint, margin, lineMode, tempData, trailing, pBreakTextData);
}

} // namespace ui

#include "dui/Render/BitmapAlpha.h"

#include <algorithm>
#include <cstring>

//x64/MSVC and common GCC/Clang targets have SSE2 by default, processing 4 pixels at a time;
//Other platforms (such as ARM64) keep the scalar implementation with identical behavior
#if defined(_M_X64) || defined(_M_AMD64) || defined(__SSE2__) || (defined(_M_IX86_FP) && (_M_IX86_FP >= 2))
    #include <emmintrin.h>
    #define DUI_BITMAP_ALPHA_SSE2 1
#else
    #define DUI_BITMAP_ALPHA_SSE2 0
#endif

namespace ui
{

namespace
{
/** Alpha channel mask (32-bit pixels with Alpha in the 4th byte) */
constexpr uint32_t kAlphaMask = 0xFF000000u;

/** RGB channel mask */
constexpr uint32_t kRgbMask = 0x00FFFFFFu;

/** Restore Alpha for a contiguous span of pixels (pixels with Alpha 0 are restored to 255; RGB channels remain unchanged)
* @param [in,out] pPixel Start address of the pixels
* @param [in] nCount Number of pixels
*/
void RestoreAlphaZeroSpan(uint32_t* pPixel, int32_t nCount)
{
    int32_t i = 0;
#if DUI_BITMAP_ALPHA_SSE2
    const __m128i alphaMask = _mm_set1_epi32((int32_t)kAlphaMask);
    const __m128i zero = _mm_setzero_si128();
    for (; i + 4 <= nCount; i += 4) {
        __m128i value = _mm_loadu_si128((const __m128i*)(pPixel + i));
        //When Alpha == 0, set the Alpha byte to 0xFF (branchless single instruction, vectorizable)
        const __m128i isZero = _mm_cmpeq_epi32(_mm_and_si128(value, alphaMask), zero);
        value = _mm_or_si128(value, _mm_and_si128(isZero, alphaMask));
        _mm_storeu_si128((__m128i*)(pPixel + i), value);
    }
#endif
    for (; i < nCount; ++i) {
        if ((pPixel[i] & kAlphaMask) == 0) {
            pPixel[i] |= kAlphaMask;    //Alpha byte: 0 -> 255, RGB unchanged
        }
    }
}

/** Restore Alpha for a contiguous span of pixels according to the specified alpha value (RGB channels remain unchanged)
* Rules: pixels with Alpha equal to alpha are restored to 0; pixels with Alpha 0 are restored to 255; others keep their original values
*/
void RestoreAlphaValueSpan(uint32_t* pPixel, int32_t nCount, uint8_t alpha)
{
    const uint32_t nAlphaValue = (uint32_t)alpha << 24;
    int32_t i = 0;
#if DUI_BITMAP_ALPHA_SSE2
    const __m128i alphaMask = _mm_set1_epi32((int32_t)kAlphaMask);
    const __m128i alphaValue = _mm_set1_epi32((int32_t)nAlphaValue);
    const __m128i rgbMask = _mm_set1_epi32((int32_t)kRgbMask);
    const __m128i zero = _mm_setzero_si128();
    for (; i + 4 <= nCount; i += 4) {
        __m128i value = _mm_loadu_si128((const __m128i*)(pPixel + i));
        const __m128i pixelAlpha = _mm_and_si128(value, alphaMask);
        const __m128i isAlphaValue = _mm_cmpeq_epi32(pixelAlpha, alphaValue);
        const __m128i isZero = _mm_cmpeq_epi32(pixelAlpha, zero);
        //Pixels not equal to alpha keep their original value; pixels equal to alpha get Alpha 0; pixels equal to 0 get Alpha 255
        __m128i result = _mm_andnot_si128(isAlphaValue, value);
        result = _mm_or_si128(result, _mm_and_si128(isAlphaValue, _mm_and_si128(value, rgbMask)));
        result = _mm_or_si128(result, _mm_and_si128(isZero, alphaMask));
        _mm_storeu_si128((__m128i*)(pPixel + i), result);
    }
#endif
    for (; i < nCount; ++i) {
        const uint32_t pixel = pPixel[i];
        const uint32_t pixelAlpha = pixel & kAlphaMask;
        if (pixelAlpha == nAlphaValue) {
            pPixel[i] = pixel & kRgbMask;       //Alpha byte: alpha -> 0, RGB unchanged
        }
        else if (pixelAlpha == 0) {
            pPixel[i] = pixel | kAlphaMask;     //Alpha byte: 0 -> 255, RGB unchanged
        }
    }
}

/** Restore Alpha for a contiguous span of pixels (unconditionally set to 255; RGB channels remain unchanged)
    Note: Uses a simple scalar loop that the compiler can optimize into vector stores (performance comparable to memset).
*/
void RestoreAlphaOpaqueSpan(uint32_t* pPixel, int32_t nCount)
{
    uint32_t* pEnd = pPixel + nCount;
    while (pPixel < pEnd) {
        *pPixel++ |= kAlphaMask;
    }
}

} // namespace

BitmapAlpha::BitmapAlpha(uint8_t* pPixel, int32_t nWidth, int32_t nHeight, int32_t nChannels):
    m_pPixel(pPixel),
    m_nWidth(nWidth),
    m_nHeight(nHeight),
    m_nChannels(nChannels)
{
    ASSERT(nChannels == 4);
    ASSERT(nWidth > 0);
    ASSERT(nHeight > 0);
    ASSERT(pPixel != nullptr);
}

BitmapAlpha::~BitmapAlpha()
{
}

/** Set the image Alpha in a rectangle to the specified value alpha (0 - 255) and also clear the image data by setting it to alpha
    Note: This function must be called, otherwise semi-transparent UI may behave incorrectly; currently it is always called with alpha 0.
    Implementation: overwrites the entire region byte by byte (both RGB and Alpha channels are set to alpha), clearing the image content in the region;
          clears the whole image with one memset, or clears a partial region row by row with memset for performance.
*/
void BitmapAlpha::ClearAlpha(const UiRect& rcDirty, uint8_t alpha) const
{
    ASSERT((m_pPixel != nullptr) && (m_nChannels == 4) && (m_nWidth > 0) && (m_nHeight > 0));
    if ((m_pPixel == nullptr) || (m_nChannels != 4) || (m_nWidth <= 0) ||(m_nHeight <= 0)){
        return;
    }
    //Pixel count and total byte count: computed with size_t to avoid int32_t overflow (e.g. 32768*32768*4 > INT32_MAX)
    const size_t nPixelCount = (size_t)m_nWidth * (size_t)m_nHeight;
    if ((rcDirty.left == 0) && (rcDirty.top == 0) && (rcDirty.Width() == m_nWidth) && (rcDirty.Height() == m_nHeight)) {
        //Full clear: a single memset is already optimal; no further optimization needed
        ::memset(m_pPixel, alpha, nPixelCount * (size_t)m_nChannels);
        return;
    }

    int32_t nTop = std::max(rcDirty.top, 0);
    int32_t nBottom = std::min(rcDirty.bottom, m_nHeight);
    int32_t nLeft = std::max(rcDirty.left, 0);
    int32_t nRight = std::min(rcDirty.right, m_nWidth);
    if ((nRight <= nLeft) || (nBottom <= nTop)) {
        //Empty region; nothing to do
        return;
    }
    //Performance optimizations:
    //1. Precompute the per-row byte stride rowStrideBytes (size_t, avoiding row-index multiplication overflow);
    //2. Advance the row start pointer row by row instead of repeating "i * rowStrideBytes" in the loop;
    //3. When the region spans full rows horizontally, merge those rows into a single memset call.
    const size_t rowStrideBytes = (size_t)m_nWidth * (size_t)m_nChannels;
    const size_t nBytes = (size_t)(nRight - nLeft) * (size_t)m_nChannels;
    //Start position: row nTop, pixel nLeft
    uint8_t* pRowStart = m_pPixel + (size_t)nTop * rowStrideBytes + (size_t)nLeft * (size_t)m_nChannels;
    if (nBytes == rowStrideBytes) {
        //When spanning full rows horizontally, rows are contiguous in memory, so merge into a single memset
        ::memset(pRowStart, alpha, (size_t)(nBottom - nTop) * rowStrideBytes);
        return;
    }
    for (int32_t i = nTop; i < nBottom; ++i) {
        //Each row is filled with nBytes bytes starting at pRowStart; advance rowStrideBytes after each row
        ::memset(pRowStart, alpha, nBytes);
        pRowStart += rowStrideBytes;
    }
}

/** Restore the image Alpha values in a rectangle (restoring according to the alpha value used in ClearAlpha)
    Note: This function currently affects the RichEdit control; other controls are unaffected if it is not called.
    Use case: rendering a bitmap with APIs such as GDI loses the Alpha channel; this function restores it.
              However, if a semi-transparent Alpha channel was set while rendering the bitmap via APIs such as GDI+ or AlphaBlend,
              the Alpha channel may not be corrected properly.
    Restore rules (only the Alpha channel is modified; RGB channels remain unchanged):
    - When alpha is 0: pixels with Alpha 0 are restored to 255; other pixels keep their original values;
    - When alpha is not 0: pixels with Alpha equal to alpha are restored to 0, pixels with Alpha 0 are restored to 255, and other pixels keep their original values.
*/
void BitmapAlpha::RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding, uint8_t alpha) const
{
    //This function handles Alpha channel loss caused by rendering bitmaps with GDI and similar APIs, restoring the Alpha channel
    ASSERT((m_pPixel != nullptr) && (m_nChannels == 4) && (m_nWidth > 0) && (m_nHeight > 0));
    if ((m_pPixel == nullptr) || (m_nChannels != 4) || (m_nWidth <= 0) || (m_nHeight <= 0)) {
        return;
    }

    uint32_t* pBmpBits = (uint32_t*)m_pPixel;
    int32_t nTop = std::max(rcDirty.top, 0);
    int32_t nBottom = std::min(rcDirty.bottom, m_nHeight);
    int32_t nLeft = std::max(rcDirty.left, 0);
    int32_t nRight = std::min(rcDirty.right, m_nWidth);

    nLeft = std::max(nLeft, rcShadowPadding.left);
    nRight = std::min(nRight, m_nWidth - rcShadowPadding.right);
    nTop = std::max(nTop, rcShadowPadding.top);
    nBottom = std::min(nBottom, m_nHeight - rcShadowPadding.bottom);

    if ((nRight <= nLeft) || (nBottom <= nTop)) {
        return;
    }

    //Performance optimizations:
    //1. Read and write whole 32-bit pixels: one access reads/writes the Alpha byte, avoiding per-byte pointer arithmetic;
    //2. Advance the row start pointer row by row, avoiding repeating "i * m_nWidth" for each row;
    //3. Hand each row's contiguous pixels to the SSE2/scalar implementation as a whole span, so branching is no longer per pixel;
    //4. Preserve the original conditional semantics (modify only the pixels that need it; no unnecessary full write-back).
    const int32_t nCount = nRight - nLeft;
    uint32_t* pRow = pBmpBits + (size_t)nTop * (size_t)m_nWidth + (size_t)nLeft;
    if (alpha == 0) {
        // Common case: alpha == 0 (ClearAlpha fills with alpha 0)
        // Logic: if (*a == 0) *a = 255;
        // Note: Do not rewrite as "unconditional OR" -- pixels whose Alpha was modified directly by upper layers after ClearAlpha
        //       must keep their original value and must not all be set to 255.
        for (int32_t i = nTop; i < nBottom; ++i) {
            RestoreAlphaZeroSpan(pRow, nCount);
            pRow += (size_t)m_nWidth;
        }
        return;
    }

    // General case: alpha != 0
    // Logic:
    //   if (*a == alpha) *a = 0;
    //   else if (*a == 0) *a = 255;
    for (int32_t i = nTop; i < nBottom; ++i) {
        RestoreAlphaValueSpan(pRow, nCount, alpha);
        pRow += (size_t)m_nWidth;
    }
}

/** Restore the image Alpha values in a rectangle (unconditionally set the Alpha of all pixels in the region to 255, i.e. fully opaque)
    Note: This function currently affects the RichEdit control; other controls are unaffected if it is not called.
    Difference from the previous overload: it ignores each pixel's current Alpha value and sets all to 255, leaving RGB channels unchanged.
*/
void BitmapAlpha::RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding) const
{
    // In all cases, set the alpha channel of this region to 255
    ASSERT((m_pPixel != nullptr) && (m_nChannels == 4) && (m_nWidth > 0) && (m_nHeight > 0));
    if ((m_pPixel == nullptr) || (m_nChannels != 4) || (m_nWidth <= 0) || (m_nHeight <= 0)) {
        return;
    }

    uint32_t* pBmpBits = (uint32_t*)m_pPixel;
    int32_t nTop = std::max(rcDirty.top, 0);
    int32_t nBottom = std::min(rcDirty.bottom, m_nHeight);
    int32_t nLeft = std::max(rcDirty.left, 0);
    int32_t nRight = std::min(rcDirty.right, m_nWidth);

    nLeft = std::max(nLeft, rcShadowPadding.left);
    nRight = std::min(nRight, m_nWidth - rcShadowPadding.right);
    nTop = std::max(nTop, rcShadowPadding.top);
    nBottom = std::min(nBottom, m_nHeight - rcShadowPadding.bottom);

    if ((nRight <= nLeft) || (nBottom <= nTop)) {
        return;
    }

    //Performance optimizations:
    //1. Hand each row's contiguous pixels to the SSE2/scalar implementation as a whole span, writing back 4 pixels at a time;
    //2. Advance the row start pointer row by row, avoiding repeating "i * m_nWidth" for each row;
    //3. Use size_t row offsets inside the loop to avoid int32_t multiplication overflow.
    const int32_t nCount = nRight - nLeft;
    uint32_t* pRow = pBmpBits + (size_t)nTop * (size_t)m_nWidth + (size_t)nLeft;
    for (int32_t i = nTop; i < nBottom; ++i) {
        //Set the Alpha byte to 0xFF, RGB unchanged
        RestoreAlphaOpaqueSpan(pRow, nCount);
        pRow += (size_t)m_nWidth;
    }
}

}

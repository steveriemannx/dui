#ifndef UI_RENDER_BITMAP_ALPHA_H_
#define UI_RENDER_BITMAP_ALPHA_H_

#include "dui/Core/UiRect.h"

namespace ui
{

/** Saves and restores Alpha values of bitmap data

    Use case: drawing a bitmap with APIs that do not support an Alpha channel, such as GDI/GDI+,
    loses or corrupts the Alpha channel. This class clears the Alpha of a specified region to a
    fixed value before drawing, then restores the original Alpha values after drawing completes.

    Pixel format requirements:
    - Each pixel is 32 bits with 4 channels, stored in BGRA or RGBA layout (Alpha is always in the 4th byte);
    - The bitmap only needs to be stored contiguously row by row; this class accesses it by row offset only and does not care whether it is stored top-down or bottom-up;
    - All rectangle coordinates use bitmap coordinates; parts outside the bitmap bounds are clipped.
*/
class DUI_API BitmapAlpha
{
public:
    /** Constructor
    * @param [in] pPixel Start address of the bitmap pixel data; must be valid and contain at least nWidth * nHeight * nChannels bytes
    * @param [in] nWidth Bitmap width in pixels; must be greater than 0
    * @param [in] nHeight Bitmap height in pixels; must be greater than 0
    * @param [in] nChannels Number of channels per pixel; currently only 4 (BGRA/RGBA) is supported
    */
    BitmapAlpha(uint8_t* pPixel, int32_t nWidth, int32_t nHeight, int32_t nChannels);
    ~BitmapAlpha();

public:
    /** Set the image Alpha in a rectangle to the specified value alpha (0 - 255) and also clear the image data by setting it to alpha
    * Note: This function overwrites the entire region byte by byte, setting both RGB and Alpha channels to alpha,
    *       so no original image content remains in the region after the call. It is typically used to clear a region before drawing,
    *       and then restore the Alpha channel with RestoreAlpha after drawing completes.
    * @param [in] rcDirty Rectangle region to clear (bitmap coordinates; parts outside the bitmap bounds are clipped)
    * @param [in] alpha Value to set (0 - 255); 0 means fully transparent
    */
    void ClearAlpha(const UiRect& rcDirty, uint8_t alpha) const;

    /** Restore the image Alpha values in a rectangle (restoring according to the alpha value used in ClearAlpha)
    * Restore rules (only the Alpha channel is modified; RGB channels remain unchanged):
    * - When alpha is 0: pixels with Alpha 0 are restored to 255 (opaque); other pixels keep their original values;
    * - When alpha is not 0: pixels with Alpha equal to alpha are restored to 0, pixels with Alpha 0 are restored to 255, and other pixels keep their original values.
    * Note: This function suits the case where rendering a bitmap with GDI and similar APIs loses the Alpha channel, restoring that channel.
    *       If a semi-transparent Alpha channel was set while rendering the bitmap via APIs such as GDI+ or AlphaBlend,
    *       the Alpha channel may not be corrected properly.
    * @param [in] rcDirty Rectangle region to restore (bitmap coordinates; parts outside the bitmap bounds are clipped)
    * @param [in] rcShadowPadding Shadow padding (Padding values for the rectangle's left/right/top/bottom edges respectively);
    *                             this padding is excluded from the clipped rcDirty region and that area is not restored
    * @param [in] alpha Alpha value to restore; must be the same as the alpha value passed to ClearAlpha
    */
    void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding, uint8_t alpha) const;

    /** Restore the image Alpha values in a rectangle (unconditionally sets the Alpha of all pixels in the region to 255)
    * Note: Unlike the previous overload, this function ignores each pixel's current Alpha value and sets it uniformly to 255 (opaque),
    *       leaving RGB channels unchanged; it suits cases where all pixels in the region must be restored to fully opaque.
    * @param [in] rcDirty Rectangle region to restore (bitmap coordinates; parts outside the bitmap bounds are clipped)
    * @param [in] rcShadowPadding Shadow padding (Padding values for the rectangle's left/right/top/bottom edges respectively);
    *                             this padding is excluded from the clipped rcDirty region and that area is not restored
    */
    void RestoreAlpha(const UiRect& rcDirty, const UiPadding& rcShadowPadding) const;

private:
    /** Image data
    */
    uint8_t* m_pPixel;

    /** Image width
    */
    int32_t m_nWidth;

    /** Image height
    */
    int32_t m_nHeight;

    /** Number of channels; currently only 4 (BGRA/RGBA, Alpha in the 4th byte) is supported
    */
    int32_t m_nChannels;
};
} // namespace ui

#endif // UI_RENDER_BITMAP_ALPHA_H_

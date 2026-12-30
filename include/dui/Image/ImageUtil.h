#ifndef UI_IMAGE_IMAGE_UTIL_H_
#define UI_IMAGE_IMAGE_UTIL_H_

#include "dui/Core/UiTypes.h"
#include "dui/Utils/FilePath.h"
#include "dui/Render/IRender.h"

namespace ui
{

/** SVG vector image interface
*/
class DUI_API ImageUtil
{
public:
    /** Determine whether the image needs to be resized at this image scale
    * @param [in] fImageSizeScale Image scale, 1.0f means the original size
    */
    static bool NeedResizeImage(float fImageSizeScale);

    /** Determine whether two image scales are the same
    */
    static bool IsSameImageScale(float fImageSizeScale1, float fImageSizeScale2);

    /** Determine whether a scale value is valid
    */
    static bool IsValidImageScale(float fImageSizeScale);

    /** Calculate the proportionally scaled image size
    * @param [in] nImageSize Original image size, width or height
    * @param [in] fImageSizeScale Image scale, 1.0f means the original size
    */
    static uint32_t GetScaledImageSize(uint32_t nImageSize, float fImageSizeScale);

    /** Calculate the proportionally scaled offset
    * @param [in] nImageOffset Offset of the original image position
    * @param [in] fImageSizeScale Image scale, 1.0f means the original size
    */
    static int32_t GetScaledImageOffset(int32_t nImageOffset, float fImageSizeScale);

    /** Calculate the image size scaled by the DPI display percentage
    * @param [in] nImageSize Original image size, width or height
    * @param [in] nNewDpiScale New DPI scale percentage, 100 means original size, 200 means 200% scaling
    * @param [in] nOrgDpiScale DPI scale percentage corresponding to the nImageSize value
    */
    static uint32_t GetScaledImageSize(uint32_t nImageSize, uint32_t nNewDpiScale, uint32_t nOrgDpiScale = 100);

    /** Get the best loading scale
    * @param [in] rcMaxDestRectSize Drawing target size
    * @param [in] nImageWidth Original image width
    * @param [in] nImageHeight Original image height
    * @param [in] fMaxScale Maximum scale (to avoid using too much memory)
    * @param [out] fScale Returns the best loading scale
    */
    static bool GetBestImageScale(const UiSize& rcMaxDestRectSize,
                                  int32_t nImageWidth,
                                  int32_t nImageHeight,
                                  float fMaxScale,
                                  float& fScale);

    /** Flip a 32-bit pixel format image (RGBA/ARGB, etc., 4 bytes/pixel) vertically (top to bottom)
    * @param [in] pPixelBits Start address of the image data (must be writable)
    * @param [in] nPixelBitsLen Total byte count of the pixel data (must equal nHeight * nWidth * 4)
    * @param [in] nWidth Image data width
    * @param [in] nHeight Image data height
    * @return Returns true on success, false if parameters are invalid
    */
    static bool FlipPixelBits(uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight);

    /** Resize the image
    * @param [in] pPixelBits Start address of the image data
    * @param [in] nPixelBitsLen Total byte count of the pixel data (must equal nHeight * nWidth * 4)
    * @param [in] nWidth Image data width
    * @param [in] nHeight Image data height
    * @param [in] fImageSizeScale Image scale, 1.0f means the original size
    * @param [out] outPixelBits Resized image data (data length equals nImageHeight * nNewWidth * 4)
    * @param [out] nNewWidth Resized image width
    * @param [out] nNewHeight Resized image height
    * @param [in] alphaType Alpha type of the pixel data, used to select the correct resampling method (premultiplied / unpremultiplied)
    */
    static bool ResizeImageData(const uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight,
                                float fImageSizeScale,
                                std::vector<uint8_t>& outPixelBits, uint32_t& nNewWidth, uint32_t& nNewHeight,
                                AlphaType alphaType = AlphaType::kPremul);

    /** Resize the image
    * @param [in] pPixelBits Start address of the image data
    * @param [in] nPixelBitsLen Total byte count of the pixel data (must equal nHeight * nWidth * 4)
    * @param [in] nWidth Image data width
    * @param [in] nHeight Image data height
    * @param [in] pOutPixelBits Outputs the resized image data (writable; data length equals nImageHeight * nNewWidth * 4)
    * @param [in] nNewWidth Resized image width
    * @param [in] nNewHeight Resized image height
    * @param [in] alphaType Alpha type of the pixel data, used to select the correct resampling method (premultiplied / unpremultiplied)
    */
    static bool ResizeImageData(const uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight,
                                uint8_t* pOutPixelBits, size_t nOutPixelBitsLen, uint32_t nNewWidth, uint32_t nNewHeight,
                                AlphaType alphaType = AlphaType::kPremul);

    /** Resize the bitmap
    * @param [in] pBitmap Bitmap interface to resize
    * @param [in] nNewWidth Resized image width
    * @param [in] nNewHeight Resized image height
    */
    static std::unique_ptr<IBitmap> ResizeImageBitmap(IBitmap* pBitmap, int32_t nNewWidth, int32_t nNewHeight);

    /** Export the bitmap as a BMP image file (32-bit ARGB, without depending on a third-party encoder)
    * @param [in] pBitmap Bitmap interface to export (must be initialized successfully)
    * @param [in] filePath Target file path (using the .bmp extension is recommended)
    * @return Returns true on success; returns false when the bitmap is invalid, pixel data cannot be accessed, or writing the file fails
    * @note Bitmaps with premultiplied alpha are first restored to unpremultiplied RGB values, ensuring correct colors in viewers that ignore alpha
    */
    static bool SaveBitmapToBmpFile(IBitmap* pBitmap, const FilePath& filePath);
};

} //namespace ui

#endif //UI_IMAGE_IMAGE_UTIL_H_

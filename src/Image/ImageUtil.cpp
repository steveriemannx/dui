#include "dui/Image/ImageUtil.h"
#include "dui/Render/IRender.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/FileUtil.h"
#include <cmath>
#include <cstdint>
#include <cstring>

#pragma warning (push)
#pragma warning (disable: 4505)
    #define STBIR_DEFAULT_FILTER_UPSAMPLE STBIR_FILTER_TRIANGLE
    #include "third_party/stb_image/stb_image_resize2.h"
#pragma warning (pop)

namespace ui
{

bool ImageUtil::NeedResizeImage(float fImageSizeScale)
{
    if (fImageSizeScale < 0.001f) {
        return false;
    }
    else if (std::fabs(fImageSizeScale - 1.0f) < 0.001f) {
        return false;
    }
    return true;
}

bool ImageUtil::IsValidImageScale(float fImageSizeScale)
{
    if (fImageSizeScale < 0.001f) {
        return false;
    }
    return true;
}

uint32_t ImageUtil::GetScaledImageSize(uint32_t nImageSize, float fImageSizeScale)
{
    if (NeedResizeImage(fImageSizeScale)) {
        nImageSize = static_cast<uint32_t>(std::ceil(nImageSize * fImageSizeScale));
    }
    return nImageSize;
}

int32_t ImageUtil::GetScaledImageOffset(int32_t nImageOffset, float fImageSizeScale)
{
    if (NeedResizeImage(fImageSizeScale)) {
        // After computing, round to nearest (using lround so negative values round symmetrically)
        nImageOffset = static_cast<int32_t>(std::lround(nImageOffset * fImageSizeScale));
    }
    return nImageOffset;
}

bool ImageUtil::IsSameImageScale(float fImageSizeScale1, float fImageSizeScale2)
{
    if (std::fabs(fImageSizeScale1 - fImageSizeScale2) < 0.001f) {
        return true;
    }
    return false;
}

uint32_t ImageUtil::GetScaledImageSize(uint32_t nImageSize, uint32_t nNewDpiScale, uint32_t nOrgDpiScale)
{
    if ((nNewDpiScale != nOrgDpiScale) && (nOrgDpiScale != 0)) {
        nImageSize = static_cast<uint32_t>(std::ceil(nImageSize * static_cast<float>(nNewDpiScale) / static_cast<float>(nOrgDpiScale)));
    }
    return nImageSize;
}

bool ImageUtil::FlipPixelBits(uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight)
{
    ASSERT((pPixelBits != nullptr) && (nPixelBitsLen > 0));
    if ((pPixelBits == nullptr) || (nPixelBitsLen == 0)) {
        return false;
    }
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }
    const size_t expectedLen = static_cast<size_t>(nHeight) * nWidth * 4;
    ASSERT(nPixelBitsLen == expectedLen);
    if (nPixelBitsLen != expectedLen) {
        return false;
    }

    const uint32_t rowBytes = nWidth * 4;
    std::vector<uint8_t> tempRow(rowBytes); // Temporary row buffer

    // Swap by row
    for (uint32_t i = 0; i < nHeight / 2; ++i) {
        uint8_t* topRow = pPixelBits + i * rowBytes;
        uint8_t* bottomRow = pPixelBits + (nHeight - 1 - i) * rowBytes;

        // Swap by copying entire rows
        memcpy(tempRow.data(), topRow, rowBytes);
        memcpy(topRow, bottomRow, rowBytes);
        memcpy(bottomRow, tempRow.data(), rowBytes);
    }
    return true;
}

bool ImageUtil::ResizeImageData(const uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight,
                                float fImageSizeScale,
                                std::vector<uint8_t>& outPixelBits, uint32_t& nNewWidth, uint32_t& nNewHeight,
                                AlphaType alphaType)
{
    ASSERT((pPixelBits != nullptr) && (nPixelBitsLen > 0));
    if ((pPixelBits == nullptr) || (nPixelBitsLen == 0)) {
        return false;
    }
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }
    const size_t expectedLen = static_cast<size_t>(nHeight) * nWidth * 4;
    ASSERT(nPixelBitsLen == expectedLen);
    if (nPixelBitsLen != expectedLen) {
        return false;
    }

    nNewWidth = GetScaledImageSize(nWidth, fImageSizeScale);
    nNewHeight = GetScaledImageSize(nHeight, fImageSizeScale);
    size_t nOutPixelBitsLen = static_cast<size_t>(nNewHeight) * nNewWidth * 4;
    outPixelBits.resize(nOutPixelBitsLen);
    uint8_t* pOutPixelBits = outPixelBits.data();
    return ResizeImageData(pPixelBits, nPixelBitsLen, nWidth, nHeight,
                           pOutPixelBits, nOutPixelBitsLen, nNewWidth, nNewHeight, alphaType);
}

bool ImageUtil::ResizeImageData(const uint8_t* pPixelBits, size_t nPixelBitsLen, uint32_t nWidth, uint32_t nHeight,
                                uint8_t* pOutPixelBits, size_t nOutPixelBitsLen, uint32_t nNewWidth, uint32_t nNewHeight,
                                AlphaType alphaType)
{
    ASSERT((pPixelBits != nullptr) && (nPixelBitsLen > 0));
    if ((pPixelBits == nullptr) || (nPixelBitsLen == 0)) {
        return false;
    }
    ASSERT((nWidth > 0) && (nHeight > 0));
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }
    const size_t expectedLen = static_cast<size_t>(nHeight) * nWidth * 4;
    ASSERT(nPixelBitsLen == expectedLen);
    if (nPixelBitsLen != expectedLen) {
        return false;
    }

    ASSERT((pOutPixelBits != nullptr) && (nOutPixelBitsLen > 0));
    if ((pOutPixelBits == nullptr) || (nOutPixelBitsLen == 0)) {
        return false;
    }
    ASSERT((nNewWidth > 0) && (nNewHeight > 0));
    if ((nNewWidth == 0) || (nNewHeight == 0)) {
        return false;
    }
    const size_t outExpectedLen = static_cast<size_t>(nNewHeight) * nNewWidth * 4;
    ASSERT(nOutPixelBitsLen == outExpectedLen);
    if (nOutPixelBitsLen != outExpectedLen) {
        return false;
    }

    if ((nWidth == nNewWidth) && (nHeight == nNewHeight)) {
        memcpy(pOutPixelBits, pPixelBits, outExpectedLen);
        return true;
    }
    // Resize the image data
    // Implemented with stb_image: choose the premultiplied/non-premultiplied pixel layout according to the alpha type,
    // avoiding resampling non-premultiplied pixel data as premultiplied data, which would skew colors in semi-transparent areas
    const stbir_pixel_layout pixelLayout = (alphaType == AlphaType::kUnpremul) ? STBIR_RGBA : STBIR_RGBA_PM;
    STBIR_RESIZE resizeInfo;
    stbir_resize_init(&resizeInfo,
                      pPixelBits, (int)nWidth, (int)nHeight, 0,
                      pOutPixelBits, (int)nNewWidth, (int)nNewHeight, 0,
                      pixelLayout, STBIR_TYPE_UINT8);
    // Use Catmull-Rom filtering when upscaling (keeps enlarged small icons sharper) and Mitchell filtering when downscaling (reduces moire)
    if (((int)nNewWidth > (int)nWidth) || ((int)nNewHeight > (int)nHeight)) {
        stbir_set_filters(&resizeInfo, STBIR_FILTER_CATMULLROM, STBIR_FILTER_CATMULLROM);
    }
    else {
        stbir_set_filters(&resizeInfo, STBIR_FILTER_MITCHELL, STBIR_FILTER_MITCHELL);
    }
    return stbir_resize_extended(&resizeInfo) != 0;
}

std::unique_ptr<IBitmap> ImageUtil::ResizeImageBitmap(IBitmap* pBitmap, int32_t nNewWidth, int32_t nNewHeight)
{
    if ((pBitmap == nullptr) || (pBitmap->GetWidth() < 1) || (pBitmap->GetHeight() < 1)) {
        return nullptr;
    }
    if ((nNewWidth < 1) || (nNewHeight < 1)) {
        return nullptr;
    }

    // Alpha type of the source bitmap: the new bitmap must match it, and resampling must handle it according to this type
    const AlphaType alphaType = pBitmap->GetAlphaType();

    std::unique_ptr<IBitmap> pNewBitmap;
    IRenderFactory* pRenderFactory = GlobalManager::Instance().GetRenderFactory();
    ASSERT(pRenderFactory != nullptr);
    if (pRenderFactory != nullptr) {
        pNewBitmap.reset(pRenderFactory->CreateBitmap());
    }
    ASSERT(pNewBitmap != nullptr);
    if (pNewBitmap == nullptr) {
        return nullptr;
    }
    if (!pNewBitmap->Init((uint32_t)nNewWidth, (uint32_t)nNewHeight, nullptr, 1.0f, alphaType)) {
        ASSERT(0);
        return nullptr;
    }
    void* pOutPixelBits = pNewBitmap->LockPixelBits();
    if (pOutPixelBits == nullptr) {
        return nullptr;
    }
    // Compute the buffer size safely (avoid int32_t / uint32_t multiplication overflow)
    // Promote to size_t before multiplying to ensure intermediate results are not truncated
    if (nNewHeight > 0 && (size_t)nNewWidth > (SIZE_MAX / 4 / (size_t)nNewHeight)) {
        // Overflow protection
        ASSERT(!"ResizeImageBitmap: image too large");
        pNewBitmap->UnLockPixelBits();
        return nullptr;
    }
    size_t nOutPixelBitsLen = (size_t)nNewWidth * (size_t)nNewHeight * 4;
    if (nOutPixelBitsLen == 0) {
        pNewBitmap->UnLockPixelBits();
        return nullptr;
    }

    const void* pPixelBits = pBitmap->GetPixelBits();
    if (pPixelBits == nullptr) {
        pNewBitmap->UnLockPixelBits();
        return nullptr;
    }
    uint32_t nWidth = pBitmap->GetWidth();
    uint32_t nHeight = pBitmap->GetHeight();
    // Same overflow protection
    if (nHeight > 0 && nWidth > (SIZE_MAX / 4 / (size_t)nHeight)) {
        ASSERT(!"ResizeImageBitmap: source image too large");
        pNewBitmap->UnLockPixelBits();
        return nullptr;
    }
    size_t nPixelBitsLen = (size_t)nWidth * (size_t)nHeight * 4;
    if (nPixelBitsLen == 0) {
        pNewBitmap->UnLockPixelBits();
        return nullptr;
    }

    const bool bResized = ResizeImageData((const uint8_t*)pPixelBits, nPixelBitsLen, nWidth, nHeight,
                                          (uint8_t*)pOutPixelBits, nOutPixelBitsLen, (uint32_t)nNewWidth, (uint32_t)nNewHeight,
                                          alphaType);
    if (bResized) {
        pNewBitmap->UnLockPixelBits();
    }
    else {
        pNewBitmap.reset();
    }
    ASSERT(pNewBitmap != nullptr);
    return pNewBitmap;
}

bool ImageUtil::GetBestImageScale(const UiSize& rcMaxDestRectSize,
                                  int32_t nImageWidth,
                                  int32_t nImageHeight,
                                  float fMaxScale,
                                  float& fScale)
{
    if ((nImageWidth <= 0) || (nImageHeight <= 0)) {
        return false;
    }
    if ((rcMaxDestRectSize.cx > 0) && (rcMaxDestRectSize.cy > 0)) {
        // Both width and height are set
        if ((nImageWidth <= rcMaxDestRectSize.cx) && (nImageHeight <= rcMaxDestRectSize.cy)) {
            // When the image is smaller than the target area, compute a suitable scale (upscale as appropriate)
            float fScaleX = static_cast<float>(rcMaxDestRectSize.cx) / nImageWidth;
            float fScaleY = static_cast<float>(rcMaxDestRectSize.cy) / nImageHeight;
            fScale = std::max(fScaleX, fScaleY);
        }
        else {
            // When the image is larger than the target area, compute a suitable scale (downscale as appropriate)
            float fScaleX = static_cast<float>(rcMaxDestRectSize.cx) / nImageWidth;
            float fScaleY = static_cast<float>(rcMaxDestRectSize.cy) / nImageHeight;
            fScale = std::min(fScaleX, fScaleY);
        }
    }
    else if (rcMaxDestRectSize.cx > 0) {
        // Only width is set
        fScale = static_cast<float>(rcMaxDestRectSize.cx) / nImageWidth;
    }
    else if (rcMaxDestRectSize.cy > 0) {
        // Only height is set
        fScale = static_cast<float>(rcMaxDestRectSize.cy) / nImageHeight;
    }
    else {
        return false;
    }

    if (fMaxScale > 0.99f) {
        // Clamp to the maximum value
        if (fScale > fMaxScale) {
            fScale = fMaxScale;
        }
    }

    // Clamp to the minimum value to avoid over-shrinking
    const float fMinScale = 1.0f / 16;
    if (fScale < fMinScale) {
        fScale = fMinScale;
    }
    const int32_t minImageSize = GlobalManager::Instance().Dpi().GetScaleInt(12);
    if ((int32_t)(nImageWidth * fScale) < minImageSize) {
        fScale = static_cast<float>(minImageSize) / nImageWidth;
    }
    if ((int32_t)(nImageHeight * fScale) < minImageSize) {
        fScale = static_cast<float>(minImageSize) / nImageHeight;
    }
    return true;
}

namespace
{
/** Writes a 16-bit little-endian integer to the buffer
*/
void WriteUint16LE(std::vector<uint8_t>& data, size_t offset, uint16_t value)
{
    data[offset] = (uint8_t)(value & 0xFF);
    data[offset + 1] = (uint8_t)((value >> 8) & 0xFF);
}

/** Writes a 32-bit little-endian integer to the buffer
*/
void WriteUint32LE(std::vector<uint8_t>& data, size_t offset, uint32_t value)
{
    data[offset] = (uint8_t)(value & 0xFF);
    data[offset + 1] = (uint8_t)((value >> 8) & 0xFF);
    data[offset + 2] = (uint8_t)((value >> 16) & 0xFF);
    data[offset + 3] = (uint8_t)((value >> 24) & 0xFF);
}
} //namespace

bool ImageUtil::SaveBitmapToBmpFile(IBitmap* pBitmap, const FilePath& filePath)
{
    if ((pBitmap == nullptr) || !pBitmap->IsValid()) {
        return false;
    }
    const uint32_t nWidth = pBitmap->GetWidth();
    const uint32_t nHeight = pBitmap->GetHeight();
    const uint32_t nRowBytes = pBitmap->GetRowBytes();
    if ((nWidth == 0) || (nHeight == 0)) {
        return false;
    }
    // Each pixel row needs at least nWidth * 4 bytes
    if ((uint64_t)nRowBytes < ((uint64_t)nWidth * 4)) {
        return false;
    }
    // Compute the pixel data length and file length, avoiding integer overflow
    const uint64_t nImageSize64 = (uint64_t)nWidth * (uint64_t)nHeight * 4;
    const uint64_t nFileSize64 = 54 + nImageSize64;
    if (nFileSize64 > (uint64_t)0xFFFFFFFF) {
        return false;
    }
    const uint32_t nImageSize = (uint32_t)nImageSize64;
    const uint32_t nFileSize = (uint32_t)nFileSize64;

    const void* pPixelBits = pBitmap->GetPixelBits();
    if (pPixelBits == nullptr) {
        return false;
    }

    std::vector<uint8_t> fileData((size_t)nFileSize, 0);
    // BITMAPFILEHEADER (14 bytes)
    fileData[0] = 'B';
    fileData[1] = 'M';
    WriteUint32LE(fileData, 2, nFileSize);      // Total file length
    WriteUint32LE(fileData, 6, 0);              // Reserved field
    WriteUint32LE(fileData, 10, 54);            // Pixel data offset
    // BITMAPINFOHEADER (40 bytes)
    WriteUint32LE(fileData, 14, 40);            // Header length
    WriteUint32LE(fileData, 18, nWidth);        // Width
    WriteUint32LE(fileData, 22, nHeight);       // Height (positive means bottom-up storage)
    WriteUint16LE(fileData, 26, 1);             // Number of color planes
    WriteUint16LE(fileData, 28, 32);            // Bits per pixel
    WriteUint32LE(fileData, 30, 0);             // Compression: BI_RGB
    WriteUint32LE(fileData, 34, nImageSize);    // Pixel data length
    WriteUint32LE(fileData, 38, 0);             // Horizontal resolution
    WriteUint32LE(fileData, 42, 0);             // Vertical resolution
    WriteUint32LE(fileData, 46, 0);             // Number of palette colors
    WriteUint32LE(fileData, 50, 0);             // Number of important colors

    // Pixel data: BMP stores bottom-up; in-memory byte order is BGRA, matching the bitmap (ARGB) on little-endian platforms
    const bool bPremul = (pBitmap->GetAlphaType() == AlphaType::kPremul);
    const size_t nDestRowBytes = (size_t)nWidth * 4;
    for (uint32_t y = 0; y < nHeight; ++y) {
        const uint8_t* pSrcRow = (const uint8_t*)pPixelBits + (size_t)(nHeight - 1 - y) * nRowBytes;
        uint8_t* pDstRow = fileData.data() + 54 + (size_t)y * nDestRowBytes;
        for (uint32_t x = 0; x < nWidth; ++x) {
            uint32_t nColor = 0;
            ::memcpy(&nColor, pSrcRow + (size_t)x * 4, sizeof(nColor));
            const uint8_t nAlpha = (uint8_t)((nColor >> 24) & 0xFF);
            if (bPremul && (nAlpha > 0) && (nAlpha < 255)) {
                // Convert back to non-premultiplied RGB values so colors are correct in viewers that ignore the alpha channel
                uint8_t nBlue  = (uint8_t)((nColor >> 0) & 0xFF);
                uint8_t nGreen = (uint8_t)((nColor >> 8) & 0xFF);
                uint8_t nRed   = (uint8_t)((nColor >> 16) & 0xFF);
                nBlue  = (uint8_t)(((uint32_t)nBlue * 255 + nAlpha / 2) / nAlpha);
                nGreen = (uint8_t)(((uint32_t)nGreen * 255 + nAlpha / 2) / nAlpha);
                nRed   = (uint8_t)(((uint32_t)nRed * 255 + nAlpha / 2) / nAlpha);
                nColor = ((uint32_t)nAlpha << 24) | ((uint32_t)nRed << 16) | ((uint32_t)nGreen << 8) | nBlue;
            }
            ::memcpy(pDstRow + (size_t)x * 4, &nColor, sizeof(nColor));
        }
    }
    return FileUtil::WriteFileData(filePath, fileData);
}

} //namespace ui

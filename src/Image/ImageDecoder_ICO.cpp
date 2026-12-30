#include "dui/Image/ImageDecoder_ICO.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Image/Image_DelayBitmap.h"
#include "dui/Image/ImageDecoderUtil.h"
#include "dui/Image/ImageUtil.h"
#include "dui/Image/Image_ICO.h"
#include "dui/Image/Image_Animation.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/FileUtil.h"
#include <cstring>
#include <algorithm>

namespace ui
{
/** Check whether the number and size of ICO directory entries exceed limits
* @param [in] loadLimits Image loading limits
* @param [in] iconInfoList Icon item information list
* @param [in] imageFilePath Image path (for logging only)
* @return Returns true if the limits are not exceeded
*/
static bool CheckIcoLimit(const ImageLoadLimits& loadLimits,
                          const std::vector<ImageDecoderUtil::IcoImageInfo>& iconInfoList,
                          const FilePath& imageFilePath)
{
    if (iconInfoList.empty()) {
        return true;
    }
    uint32_t nMaxWidth = 0;
    uint32_t nMaxHeight = 0;
    for (const ImageDecoderUtil::IcoImageInfo& iconInfo : iconInfoList) {
        nMaxWidth = std::max(nMaxWidth, iconInfo.m_nWidth);
        nMaxHeight = std::max(nMaxHeight, iconInfo.m_nHeight);
    }
    // Treat the directory entry count using the frame count limit
    return CheckImageSizeLimit(loadLimits, nMaxWidth, nMaxHeight,
                               (uint32_t)iconInfoList.size(), imageFilePath, "ICO/CUR");
}
ImageDecoder_ICO::ImageDecoder_ICO()
{
}

ImageDecoder_ICO::~ImageDecoder_ICO()
{
}

std::string ImageDecoder_ICO::GetFormatName() const
{
    return "ICO/CUR";
}

bool ImageDecoder_ICO::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if ((fileExt == "ICO") || (fileExt == "CUR")) {
        return true;
    }
    return false;
}

bool ImageDecoder_ICO::CanDecode(const uint8_t* data, size_t dataLen) const
{
    // ICO/CUR format signatures
    static const uint8_t icoSignature[] = { 0x00, 0x00, 0x01, 0x00 };
    static const uint8_t curSignature[] = { 0x00, 0x00, 0x02, 0x00 };
    if ((data == nullptr) || (dataLen < sizeof(icoSignature))) {
        return false;
    }
    return (memcmp(data, icoSignature, sizeof(icoSignature)) == 0) ||
           (memcmp(data, curSignature, sizeof(curSignature)) == 0);
}

std::unique_ptr<IImage> ImageDecoder_ICO::LoadImageData(const ImageDecodeParam& decodeParam)
{
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    uint32_t nIconSize = decodeParam.m_nIconSize;
    int32_t nFrameDelayMs = decodeParam.m_nIconFrameDelayMs; // Time interval per frame, in milliseconds
    bool bIconAsAnimation = decodeParam.m_bIconAsAnimation;
    if (nIconSize == 0) {
        nIconSize = bIconAsAnimation ? 48 : 32;
    }

    std::unique_ptr<IImage> pImage;
    std::vector<UiImageData> imageData;
    // Calculate the desired size
    const uint32_t nIconSizeScaled = ImageUtil::GetScaledImageSize(nIconSize, fImageSizeScale);

    if (decodeParam.m_bAsyncDecode && !bIconAsAnimation && (nIconSizeScaled > 0)) {
        // Asynchronous decoding: loading only parses the ICO file directory; pixel decoding runs on a decoding thread
        pImage = LoadImageDataAsync(decodeParam, nIconSizeScaled);
        if (pImage != nullptr) {
            return pImage;
        }
        // Fall back to synchronous decoding if parsing fails
    }

    // Synchronous decoding: parse directory information and check limits first, avoiding large memory allocations from too many directory entries
    std::vector<uint8_t> localFileData;
    const std::vector<uint8_t>* pIcoFileData = nullptr;
    if ((decodeParam.m_pFileData != nullptr) && !decodeParam.m_pFileData->empty()) {
        pIcoFileData = decodeParam.m_pFileData.get();
    }
    else if (!decodeParam.m_imageFilePath.IsEmpty()) {
        FileUtil::ReadFileData(decodeParam.m_imageFilePath, localFileData);
        if (!localFileData.empty()) {
            pIcoFileData = &localFileData;
        }
    }
    if (pIcoFileData != nullptr) {
        std::vector<ImageDecoderUtil::IcoImageInfo> iconInfoList;
        if (ImageDecoderUtil::GetIcoImageInfo(*pIcoFileData, iconInfoList) &&
            !CheckIcoLimit(decodeParam.m_loadLimits, iconInfoList, decodeParam.m_imageFilePath)) {
            decodeParam.m_bLoadLimitExceeded = true;
            return nullptr;
        }
    }

    bool bLoaded = false;
    if (pIcoFileData != nullptr) {
        bLoaded = ImageDecoderUtil::LoadIcoFromMemory(*pIcoFileData, bIconAsAnimation, nIconSizeScaled, imageData);
    }
    else {
        ASSERT(0);
    }
    
    if (bLoaded) {
        ASSERT(!imageData.empty());
        // Check whether the count and size of loaded results exceed limits
        {
            uint32_t nMaxWidth = 0;
            uint32_t nMaxHeight = 0;
            for (const UiImageData& item : imageData) {
                nMaxWidth = std::max(nMaxWidth, item.m_imageWidth);
                nMaxHeight = std::max(nMaxHeight, item.m_imageHeight);
            }
            if (!CheckImageSizeLimit(decodeParam.m_loadLimits, nMaxWidth, nMaxHeight,
                                     (uint32_t)imageData.size(), decodeParam.m_imageFilePath,
                                     "ICO/CUR")) {
                decodeParam.m_bLoadLimitExceeded = true;
                return nullptr;
            }
        }
        if (imageData.size() == 1) {
            UiImageData& bitmapData = imageData[0];
            ASSERT(bitmapData.m_imageHeight > 0);
            ASSERT(bitmapData.m_imageWidth > 0);
            ASSERT(bitmapData.m_imageWidth == bitmapData.m_imageHeight);
            ASSERT(bitmapData.m_imageData.size() == bitmapData.m_imageHeight* bitmapData.m_imageWidth*4);
            if ((bitmapData.m_imageHeight > 0) && (bitmapData.m_imageWidth > 0) &&
                (bitmapData.m_imageData.size() == bitmapData.m_imageHeight * bitmapData.m_imageWidth * 4)) {
                float fNewImageSizeScale = static_cast<float>(nIconSizeScaled) / bitmapData.m_imageWidth;
                pImage = Image_Bitmap::MakeImage(bitmapData.m_imageWidth, bitmapData.m_imageHeight, bitmapData.m_imageData.data(), fNewImageSizeScale);
            }
        }
        else {
            Image_ICO* pImageICO = new Image_ICO;
            std::shared_ptr<IAnimationImage> pAnimationImage(pImageICO);
            if (pImageICO->LoadImageFromMemory(imageData, fImageSizeScale, nIconSize, nFrameDelayMs)) {
                pImage.reset(new Image_Animation(pAnimationImage));
            }
        }
    }
    return pImage;
}

std::unique_ptr<IImage> ImageDecoder_ICO::LoadImageDataAsync(const ImageDecodeParam& decodeParam,
                                                            uint32_t nIconSizeScaled)
{
    // Get ICO file data (for file paths, read into memory to parse directory information)
    std::shared_ptr<std::vector<uint8_t>> pFileData;
    if ((decodeParam.m_pFileData != nullptr) && !decodeParam.m_pFileData->empty()) {
        pFileData = decodeParam.m_pFileData;
    }
    else if (!decodeParam.m_imageFilePath.IsEmpty()) {
        pFileData = std::make_shared<std::vector<uint8_t>>();
        FileUtil::ReadFileData(decodeParam.m_imageFilePath, *pFileData);
        if (pFileData->empty()) {
            pFileData.reset();
        }
    }
    if (pFileData == nullptr) {
        return nullptr;
    }

    // Parse only directory information and select the icon item to display
    std::vector<ImageDecoderUtil::IcoImageInfo> iconInfoList;
    if (!ImageDecoderUtil::GetIcoImageInfo(*pFileData, iconInfoList)) {
        return nullptr;
    }
    // Check whether the count and size of directory entries exceed limits (must happen before pixel decoding)
    if (!CheckIcoLimit(decodeParam.m_loadLimits, iconInfoList, decodeParam.m_imageFilePath)) {
        decodeParam.m_bLoadLimitExceeded = true;
        return nullptr;
    }
    const int32_t nIconIndex = ImageDecoderUtil::SelectIcoImageInfo(iconInfoList, nIconSizeScaled);
    if ((nIconIndex < 0) || (nIconIndex >= (int32_t)iconInfoList.size())) {
        return nullptr;
    }
    const ImageDecoderUtil::IcoImageInfo& iconInfo = iconInfoList[(size_t)nIconIndex];
    if ((iconInfo.m_nWidth == 0) || (iconInfo.m_nHeight == 0)) {
        return nullptr;
    }

    // Calculate the image scaling ratio (consistent with the original implementation)
    const float fImageSizeScale = static_cast<float>(nIconSizeScaled) / iconInfo.m_nWidth;
    std::shared_ptr<Image_DelayBitmap> pDelayBitmap = std::make_shared<Image_DelayBitmap>();
    Image_DelayBitmap::DecodeFunction decodeFunction =
        [pFileData, nIconSizeScaled](UiImageData& imageData) -> bool {
            std::vector<UiImageData> imageDataList;
            if (!ImageDecoderUtil::LoadIcoFromMemory(*pFileData, false, nIconSizeScaled, imageDataList) ||
                imageDataList.empty()) {
                return false;
            }
            imageData = std::move(imageDataList[0]);
            return true;
        };
    if (!pDelayBitmap->InitImage(iconInfo.m_nWidth, iconInfo.m_nHeight, fImageSizeScale, true, decodeFunction)) {
        return nullptr;
    }
    return Image_Bitmap::MakeImage(pDelayBitmap);
}

} //namespace ui

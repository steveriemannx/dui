#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Image/Image_WEBP.h"
#include "dui/Image/Image_Animation.h"
#include "dui/Utils/FilePathUtil.h"

#include <memory>

namespace ui
{
ImageDecoder_WEBP::ImageDecoder_WEBP()
{
}

ImageDecoder_WEBP::~ImageDecoder_WEBP()
{
}

std::string ImageDecoder_WEBP::GetFormatName() const
{
    return "WEBP";
}

bool ImageDecoder_WEBP::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "WEBP") {
        return true;
    }
    return false;
}

bool ImageDecoder_WEBP::CanDecode(const uint8_t* data, size_t dataLen) const
{
    //WEBP format signature
    //std::vector<uint8_t> webpSignature = { 0x52, 0x49, 0x46, 0x46, 0x00, 0x00, 0x00, 0x00, 0x57, 0x45, 0x42, 0x50 };
    if (dataLen >= 12 && (data != nullptr) &&
        data[0] == 0x52 && data[1] == 0x49 && data[2] == 0x46 && data[3] == 0x46 &&
        data[8] == 0x57 && data[9] == 0x45 && data[10] == 0x42 && data[11] == 0x50) {
        return true;
    }
    return false;
}

std::unique_ptr<IImage> ImageDecoder_WEBP::LoadImageData(const ImageDecodeParam& decodeParam)
{
    bool bLoadAllFrames = decodeParam.m_bLoadAllFrames;
    bool bAsyncDecode = decodeParam.m_bAsyncDecode;
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    const UiSize& rcMaxDestRectSize = decodeParam.m_rcMaxDestRectSize;
    bool bAssertEnabled = decodeParam.m_bAssertEnabled;
    std::vector<uint8_t> emptyFileData;
    std::vector<uint8_t>& fileData = (decodeParam.m_pFileData != nullptr) ? *decodeParam.m_pFileData : emptyFileData;
    const FilePath& imageFilePath = decodeParam.m_imageFilePath;

    std::shared_ptr<Image_WEBP> pImageWEBP = std::make_shared<Image_WEBP>();
    std::shared_ptr<IAnimationImage> pAnimationImage = pImageWEBP;

    if (!pImageWEBP->LoadImageFile(fileData,
                                   imageFilePath,
                                   bLoadAllFrames,
                                   bAsyncDecode,
                                   fImageSizeScale,
                                   rcMaxDestRectSize,
                                   bAssertEnabled,
                                   decodeParam.m_loadLimits,
                                   &decodeParam.m_bLoadLimitExceeded)) {
        return nullptr;
    }

    if (!bLoadAllFrames || (pImageWEBP->GetFrameCount() == 1)) {
        //Single frame, load as a bitmap image
        return Image_Bitmap::MakeImage(pAnimationImage);
    }
    else {
        //Multi-frame image
        std::unique_ptr<IImage> pImage = std::make_unique<Image_Animation>(pAnimationImage);
        return pImage;
    }
}

} //namespace ui

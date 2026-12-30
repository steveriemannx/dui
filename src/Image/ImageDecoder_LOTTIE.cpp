#include "dui/Image/ImageDecoder_LOTTIE.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Image/Image_LOTTIE.h"
#include "dui/Image/Image_Animation.h"
#include "dui/Utils/FilePathUtil.h"
#include <memory>

namespace ui
{
ImageDecoder_LOTTIE::ImageDecoder_LOTTIE()
{
}

ImageDecoder_LOTTIE::~ImageDecoder_LOTTIE()
{
}

std::string ImageDecoder_LOTTIE::GetFormatName() const
{
    return "LOTTIE-JSON";
}

bool ImageDecoder_LOTTIE::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "JSON") {
        return true;
    }
    return false;
}

bool ImageDecoder_LOTTIE::CanDecode(const uint8_t* data, size_t dataLen) const
{
    if ((data == nullptr) || (dataLen == 0)) {
        return false;
    }
    // LOTTIE is JSON format: after skipping the UTF-8 BOM and whitespace, the first valid character should be '{'
    // This avoids misclassifying image data of other formats (such as BMP) as LOTTIE and reduces useless decode attempts
    size_t nPos = 0;
    if ((dataLen >= 3) && (data[0] == 0xEF) && (data[1] == 0xBB) && (data[2] == 0xBF)) {
        nPos = 3;
    }
    while ((nPos < dataLen) &&
           ((data[nPos] == ' ') || (data[nPos] == '\t') || (data[nPos] == '\r') || (data[nPos] == '\n'))) {
        ++nPos;
    }
    return (nPos < dataLen) && (data[nPos] == '{');
}

std::unique_ptr<IImage> ImageDecoder_LOTTIE::LoadImageData(const ImageDecodeParam& decodeParam)
{
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    const UiSize& rcMaxDestRectSize = decodeParam.m_rcMaxDestRectSize;
    bool bAssertEnabled = decodeParam.m_bAssertEnabled;
    std::vector<uint8_t> emptyFileData;
    std::vector<uint8_t>& fileData = (decodeParam.m_pFileData != nullptr) ? *decodeParam.m_pFileData : emptyFileData;
    const FilePath& imageFilePath = decodeParam.m_imageFilePath;

    std::shared_ptr<Image_LOTTIE> pImageLOTTIE = std::make_shared<Image_LOTTIE>();
    std::shared_ptr<IAnimationImage> pAnimationImage = pImageLOTTIE;

    if (!pImageLOTTIE->LoadImageFile(fileData,
                                     imageFilePath,
                                     fImageSizeScale,
                                     rcMaxDestRectSize,
                                     bAssertEnabled)) {
        return nullptr;
    }
    
    if (!decodeParam.m_bLoadAllFrames || (pImageLOTTIE->GetFrameCount() == 1)) {
        // Single frame, load bitmap image
        return Image_Bitmap::MakeImage(pAnimationImage);
    }
    else {
        // Multi-frame image
        return std::make_unique<Image_Animation>(pAnimationImage);
    }
}

} //namespace ui

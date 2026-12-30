#include "dui/Image/ImageDecoder_GIF.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Image/Image_GIF.h"
#include "dui/Image/Image_Animation.h"
#include "dui/Utils/FilePathUtil.h"
#include <cstring>

namespace ui
{
ImageDecoder_GIF::ImageDecoder_GIF()
{
}

ImageDecoder_GIF::~ImageDecoder_GIF()
{
}

std::string ImageDecoder_GIF::GetFormatName() const
{
    return "GIF";
}

bool ImageDecoder_GIF::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "GIF") {
        return true;
    }
    return false;
}

bool ImageDecoder_GIF::CanDecode(const uint8_t* data, size_t dataLen) const
{
    //GIF87a/GIF89a format signature
    static const uint8_t gifSignature1[] = { 0x47, 0x49, 0x46, 0x38, 0x37, 0x61 };
    static const uint8_t gifSignature2[] = { 0x47, 0x49, 0x46, 0x38, 0x39, 0x61 };
    if ((data == nullptr) || (dataLen < sizeof(gifSignature1))) {
        return false;
    }
    return (memcmp(data, gifSignature1, sizeof(gifSignature1)) == 0) ||
           (memcmp(data, gifSignature2, sizeof(gifSignature2)) == 0);
}

std::unique_ptr<IImage> ImageDecoder_GIF::LoadImageData(const ImageDecodeParam& decodeParam)
{
    bool bLoadAllFrames = decodeParam.m_bLoadAllFrames;
    bool bAsyncDecode = decodeParam.m_bAsyncDecode;
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    const UiSize& rcMaxDestRectSize = decodeParam.m_rcMaxDestRectSize;
    bool bAssertEnabled = decodeParam.m_bAssertEnabled;
    std::vector<uint8_t> emptyFileData;
    std::vector<uint8_t>& fileData = (decodeParam.m_pFileData != nullptr) ? *decodeParam.m_pFileData : emptyFileData;
    const FilePath& imageFilePath = decodeParam.m_imageFilePath;

    Image_GIF* pImageGIF = new Image_GIF;
    std::shared_ptr<IAnimationImage> pAnimationImage(pImageGIF);

    if (!pImageGIF->LoadImageFile(fileData,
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
    if (!bLoadAllFrames || (pImageGIF->GetFrameCount() == 1)) {
        //Single frame: load as a bitmap image
        return Image_Bitmap::MakeImage(pAnimationImage);
    }
    else {
        //Multi-frame image
        std::unique_ptr<IImage> pImage(new Image_Animation(pAnimationImage));
        return pImage;
    }
}

} //namespace ui

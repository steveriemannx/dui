#include "dui/Image/ImageDecoder_JPEG.h"
#include "dui/Image/Image_JPEG.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringUtil.h"
#include <cstring>

#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO

namespace ui
{
ImageDecoder_JPEG::ImageDecoder_JPEG()
{
}

ImageDecoder_JPEG::~ImageDecoder_JPEG()
{
}

std::string ImageDecoder_JPEG::GetFormatName() const
{
    return "JPEG";
}

bool ImageDecoder_JPEG::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    return (fileExt == "JPG") || (fileExt == "JPEG") || (fileExt == "JPE") ||
           (fileExt == "JIF") || (fileExt == "JFIF") || (fileExt == "JFI");
}

bool ImageDecoder_JPEG::CanDecode(const uint8_t* data, size_t dataLen) const
{
    // JPEG format signature
    static const uint8_t jpegSignature[] = { 0xFF, 0xD8, 0xFF };
    if ((data == nullptr) || (dataLen < sizeof(jpegSignature))) {
        return false;
    }
    return memcmp(data, jpegSignature, sizeof(jpegSignature)) == 0;
}

std::unique_ptr<IImage> ImageDecoder_JPEG::LoadImageData(const ImageDecodeParam& decodeParam)
{
    bool bAsyncDecode = decodeParam.m_bAsyncDecode;
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    const UiSize& rcMaxDestRectSize = decodeParam.m_rcMaxDestRectSize;
    bool bAssertEnabled = decodeParam.m_bAssertEnabled;
    std::vector<uint8_t> emptyFileData;
    std::vector<uint8_t>& fileData = (decodeParam.m_pFileData != nullptr) ? *decodeParam.m_pFileData : emptyFileData;
    const FilePath& imageFilePath = decodeParam.m_imageFilePath;

    Image_JPEG* pImageJPEG = new Image_JPEG;
    std::shared_ptr<IBitmapImage> pImage(pImageJPEG);

    if (pImageJPEG->LoadImageFile(fileData,
                                  imageFilePath,
                                  fImageSizeScale,
                                  bAsyncDecode,
                                  rcMaxDestRectSize,
                                  bAssertEnabled,
                                  decodeParam.m_loadLimits,
                                  &decodeParam.m_bLoadLimitExceeded)) {
        return Image_Bitmap::MakeImage(pImage);
    }
    return nullptr;
}

} //namespace ui

#endif //DUI_IMAGE_SUPPORT_JPEG_TURBO

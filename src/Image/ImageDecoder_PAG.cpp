#include "dui/Image/ImageDecoder_PAG.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"
#include "dui/Image/Image_PAG.h"
#include "dui/Image/Image_Animation.h"
#include "dui/Utils/FilePathUtil.h"
#include <memory>

#ifdef DUI_IMAGE_SUPPORT_LIB_PAG

namespace ui
{
ImageDecoder_PAG::ImageDecoder_PAG()
{
}

ImageDecoder_PAG::~ImageDecoder_PAG()
{
}

std::string ImageDecoder_PAG::GetFormatName() const
{
    return "PAG";
}

bool ImageDecoder_PAG::CanDecode(const std::string& imageFilePath) const
{
    std::string fileExt = FilePathUtil::GetFileExtension(imageFilePath);
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "PAG") {
        return true;
    }
    return false;
}

bool ImageDecoder_PAG::CanDecode(const uint8_t* data, size_t dataLen) const
{
    //PAG format, no data signature
    return (data != nullptr) && (dataLen > 0);
}

std::unique_ptr<IImage> ImageDecoder_PAG::LoadImageData(const ImageDecodeParam& decodeParam)
{
    bool bLoadAllFrames = decodeParam.m_bLoadAllFrames;
    float fPagMaxFrameRate = decodeParam.m_fPagMaxFrameRate;
    float fImageSizeScale = decodeParam.m_fImageSizeScale;
    const UiSize& rcMaxDestRectSize = decodeParam.m_rcMaxDestRectSize;
    bool bAssertEnabled = decodeParam.m_bAssertEnabled;
    std::vector<uint8_t> emptyFileData;
    std::vector<uint8_t>& fileData = (decodeParam.m_pFileData != nullptr) ? *decodeParam.m_pFileData : emptyFileData;
    const FilePath& imageFilePath = decodeParam.m_imageFilePath;

    std::shared_ptr<Image_PAG> pImagePAG = std::make_shared<Image_PAG>();
    std::shared_ptr<IAnimationImage> pAnimationImage = pImagePAG;

    if (!pImagePAG->LoadImageFile(fileData,
                                  imageFilePath,
                                  bLoadAllFrames,
                                  fPagMaxFrameRate,
                                  fImageSizeScale,
                                  rcMaxDestRectSize,
                                  bAssertEnabled)) {
        return nullptr;
    }
    
    if (!bLoadAllFrames || (pImagePAG->GetFrameCount() == 1)) {
        //Single frame, load as a bitmap image
        return Image_Bitmap::MakeImage(pAnimationImage);
    }
    else {
        //Multi-frame image
        return std::make_unique<Image_Animation>(pAnimationImage);
    }
}

} //namespace ui

#endif //DUI_IMAGE_SUPPORT_LIB_PAG

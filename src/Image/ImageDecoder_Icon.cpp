#include "dui/Image/ImageDecoder_Icon.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Image/Image_Bitmap.h"

namespace ui
{
ImageDecoder_Icon::ImageDecoder_Icon()
{
}

ImageDecoder_Icon::~ImageDecoder_Icon()
{
}

std::string ImageDecoder_Icon::GetFormatName() const
{
    return "ICON";
}

bool ImageDecoder_Icon::CanDecode(const std::string& imageFilePath) const
{
    IconManager& iconManager = GlobalManager::Instance().Icon();
    if (iconManager.IsIconString(imageFilePath)) {
        uint32_t nIconID = iconManager.GetIconID(imageFilePath);
        if (!iconManager.IsImageString(nIconID)) {
            return true;
        }
    }
    return false;
}

bool ImageDecoder_Icon::CanDecode(const uint8_t* /*data*/, size_t /*dataLen*/) const
{
    return false;
}

std::unique_ptr<IImage> ImageDecoder_Icon::LoadImageData(const ImageDecodeParam& decodeParam)
{
    std::unique_ptr<IImage> pImage;
    IconManager& iconManager = GlobalManager::Instance().Icon();
    // Image file path: use ToString() to keep encoding consistent with std::string (UTF-8 when not Unicode),
    // avoiding mismatch between the local ANSI string returned by NativePathA() and internal string encoding
    const std::string imageFilePath = decodeParam.m_imageFilePath.ToString();
    if (iconManager.IsIconString(imageFilePath)) {
        uint32_t nIconID = iconManager.GetIconID(imageFilePath);
        if (!iconManager.IsImageString(nIconID)) {
            IconBitmapData bitmapData;
            if (iconManager.GetIconBitmapData(nIconID, bitmapData) && !bitmapData.m_bitmapData.empty() &&
                (bitmapData.m_nBitmapWidth > 0) && (bitmapData.m_nBitmapHeight > 0)) {
                float fImageSizeScale = decodeParam.m_fImageSizeScale;
                pImage = Image_Bitmap::MakeImage(bitmapData.m_nBitmapWidth, bitmapData.m_nBitmapHeight, bitmapData.m_bitmapData.data(), fImageSizeScale);
            }
        }
    }
    return pImage;
}

} //namespace ui

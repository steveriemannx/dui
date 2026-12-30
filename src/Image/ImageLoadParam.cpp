#include "dui/Image/ImageLoadParam.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"

namespace ui 
{
ImageLoadParam::ImageLoadParam():
    m_bImageDpiScaleEnabled(true),
    m_nLoadDpiScale(100),
    m_bAsyncDecode(false),
    m_bIconAsAnimation(false),
    m_nIconFrameDelayMs(1000),
    m_nIconSize(0),
    m_fPagMaxFrameRate(30.0f),
    m_bAssertEnabled(true)
{
}

ImageLoadParam::ImageLoadParam(std::string srcWidth,
                               std::string srcHeight,
                               bool bImageDpiScaleEnabled,
                               uint32_t nLoadDpiScale,
                               bool bAsyncDecode,
                               bool bIconAsAnimation,
                               int32_t nIconFrameDelayMs,
                               uint32_t nIconSize,
                               float fPagMaxFrameRate,
                               bool bAssertEnabled,
                               const std::string& svgReplaceColors):
    m_bImageDpiScaleEnabled(bImageDpiScaleEnabled),
    m_nLoadDpiScale(nLoadDpiScale),
    m_bAsyncDecode(bAsyncDecode),
    m_bIconAsAnimation(bIconAsAnimation),
    m_nIconFrameDelayMs(nIconFrameDelayMs),
    m_nIconSize(nIconSize),
    m_fPagMaxFrameRate(fPagMaxFrameRate),
    m_bAssertEnabled(bAssertEnabled),
    m_svgReplaceColors(svgReplaceColors)
{
    StringUtil::Trim(srcWidth);
    StringUtil::Trim(srcHeight);
    m_srcWidth = srcWidth;
    m_srcHeight = srcHeight;
}

void ImageLoadParam::SetImageLoadPath(const ImageLoadPath& imageLoadPath)
{
    m_srcImageLoadPath = imageLoadPath;
    m_srcImageLoadPath.m_imageFullPath.NormalizeFilePath();// Normalize path
}

const ImageLoadPath& ImageLoadParam::GetImageLoadPath() const
{
    ASSERT(!m_srcImageLoadPath.m_imageFullPath.IsEmpty());
    return m_srcImageLoadPath;
}

bool ImageLoadParam::IsSvgImageFile() const
{
    if (m_srcImageLoadPath.m_imageFullPath.IsEmpty()) {
        return false;
    }
    std::string fileExt = FilePathUtil::GetFileExtension(m_srcImageLoadPath.m_imageFullPath.ToString());
    StringUtil::MakeUpperString(fileExt);
    if (fileExt == "SVG") {
        return true;
    }
    return false;
}

namespace
{
    /** Append a variable-length field to the key
    * @param [in,out] key The key to append to
    * @param [in] field The field content
    * Uses a "length:content" format so that different parameter values cannot produce the same key when a field itself contains a delimiter
    */
    template<typename StringType>
    void AppendKeyField(std::string& key, const StringType& field)
    {
        const size_t nLen = StringUtil::StringLen(field.c_str());
        key += StringUtil::UInt32ToString((uint32_t)nLen);
        key += ':';
        key.append(field.c_str(), nLen);
    }
}

std::string ImageLoadParam::GetLoadKey(uint32_t nLoadDpiScale) const
{
    // Format (bracketed parts are optional): <image path>[@nLoadDpiScale]#IsImageDpiScaleEnabled()[$srcWidth:srcHeight][&svgReplaceColors]
    // Variable-length fields (image path, srcWidth, srcHeight, svgReplaceColors) are concatenated in "length:content" format
    ASSERT(!m_srcImageLoadPath.m_imageFullPath.IsEmpty());
    std::string fullPath;
    AppendKeyField(fullPath, m_srcImageLoadPath.m_imageFullPath.ToString());
    if ((nLoadDpiScale != 0) && (nLoadDpiScale != 100)) {
        // Append the scale percentage
        fullPath += "@";
        fullPath += StringUtil::UInt32ToString(nLoadDpiScale);
    }
    fullPath += IsImageDpiScaleEnabled() ? "#1" : "#0";
    if (!m_srcWidth.empty() || !m_srcHeight.empty()) {
        fullPath += "$";
        AppendKeyField(fullPath, m_srcWidth);
        AppendKeyField(fullPath, m_srcHeight);
    }
    if (!m_svgReplaceColors.empty()) {
        fullPath += "&";
        AppendKeyField(fullPath, m_svgReplaceColors);
    }
    return fullPath;
}

void ImageLoadParam::SetImageDpiScaleEnabled(bool bImageDpiScaleEnabled)
{
    m_bImageDpiScaleEnabled = bImageDpiScaleEnabled;
}

bool ImageLoadParam::IsImageDpiScaleEnabled() const
{
    return m_bImageDpiScaleEnabled;
}

void ImageLoadParam::SetLoadDpiScale(uint32_t nLoadDpiScale)
{
    m_nLoadDpiScale = nLoadDpiScale;    
}

uint32_t ImageLoadParam::GetLoadDpiScale() const
{
    if (m_nLoadDpiScale == 0) {
        return 100;
    }
    return m_nLoadDpiScale;
}

bool ImageLoadParam::IsIconAsAnimation() const
{
    return m_bIconAsAnimation;
}

uint32_t ImageLoadParam::GetIconSize() const
{
    return m_nIconSize;
}

int32_t ImageLoadParam::GetIconFrameDelayMs() const
{
    return m_nIconFrameDelayMs;
}

float ImageLoadParam::GetPagMaxFrameRate() const
{
    return m_fPagMaxFrameRate;
}

bool ImageLoadParam::IsAsyncDecodeEnabled() const
{
    return m_bAsyncDecode;
}

bool ImageLoadParam::IsAssertEnabled() const
{
    return m_bAssertEnabled;
}

std::string ImageLoadParam::GetSvgReplaceColors() const
{
    return m_svgReplaceColors.c_str();
}

bool ImageLoadParam::HasImageFixedSize(void) const
{
    uint32_t nImageFixedWidth = 0;
    uint32_t nImageFixedHeight = 0;
    return GetImageFixedSize(nImageFixedWidth, nImageFixedHeight);
}

bool ImageLoadParam::GetImageFixedSize(uint32_t& nImageWidth, uint32_t& nImageHeight) const
{
    if (!GetScaledFixedSize(m_srcWidth.c_str(), nImageWidth)) {
        nImageWidth = 0;
    }
    if (!GetScaledFixedSize(m_srcHeight.c_str(), nImageHeight)) {
        nImageHeight = 0;
    }
    return (nImageHeight > 0) || (nImageWidth > 0);
}

bool ImageLoadParam::GetScaledFixedSize(const std::string& srcSize, uint32_t& nScaledSize) const
{
    nScaledSize = 0;
    if (!srcSize.empty()) {
        if (srcSize.back() == '%') {
            // Scale by percentage
            nScaledSize = 0;
        }
        else {
            // Set a fixed value
            const int32_t nValue = StringUtil::StringToInt32(srcSize.c_str());
            if (nValue > 0) {
                nScaledSize = (uint32_t)nValue;
                uint32_t nLoadDpiScale = GetLoadDpiScale();
                if ((nLoadDpiScale > 0) && (nLoadDpiScale != 100)) {
                    if (IsImageDpiScaleEnabled()) {
                        // This image supports DPI adaptation
                        nScaledSize = static_cast<uint32_t>(nScaledSize * nLoadDpiScale * 1.0 / 100.0 + 0.5);
                    }
                }
            }
        }
    }
    return nScaledSize > 0;
}

bool ImageLoadParam::HasImageFixedPercent() const
{
    float fImageFixedWidthPercent = 1.0f;
    float fImageFixedHeightPercent = 1.0f;
    return GetImageFixedPercent(fImageFixedWidthPercent, fImageFixedHeightPercent);
}

bool ImageLoadParam::GetImageFixedPercent(float& fImageWidthPercent, float& fImageHeightPercent) const
{
    bool bRetWidth = GetScaledFixedPercent(m_srcWidth.c_str(), fImageWidthPercent);
    if (!bRetWidth) {
        fImageWidthPercent = 1.0f;
    }
    bool bRetHeight = GetScaledFixedPercent(m_srcHeight.c_str(), fImageHeightPercent);
    if (!bRetHeight) {
        fImageHeightPercent = 1.0f;
    }
    return bRetWidth || bRetHeight;
}

bool ImageLoadParam::GetScaledFixedPercent(const std::string& srcSize, float& fScaledPercent) const
{
    bool bRet = false;
    fScaledPercent = 1.0f;
    if (!srcSize.empty()) {
        if (srcSize.back() == '%') {
            // Scale by percentage (the actual value must be divided by 100)
            double fRatio = StringUtil::StringToDouble(srcSize);            
            if (fRatio > 1) {// Minimum value is 1%
                bRet = true;                
                fRatio /= 100;
                fScaledPercent = static_cast<float>(fRatio);
            }
        }
    }
    return bRet && !ImageUtil::IsSameImageScale(fScaledPercent, 1.0f);
}

void ImageLoadParam::SetMaxDestRectSize(const UiSize& rcMaxDestRectSize)
{
    m_rcMaxDestRectSize = rcMaxDestRectSize;
}

UiSize ImageLoadParam::GetMaxDestRectSize() const
{
    return m_rcMaxDestRectSize;
}

} //namespace ui

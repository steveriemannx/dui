#include "dui/Image/ImageDecoderFactory.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringUtil.h"

namespace ui 
{
ImageDecoderFactory::ImageDecoderFactory()
{
}

ImageDecoderFactory::~ImageDecoderFactory()
{
}

bool ImageDecoderFactory::AddImageDecoder(const std::shared_ptr<IImageDecoder>& pImageDecoder)
{
    ASSERT(pImageDecoder != nullptr);
    if (pImageDecoder == nullptr) {
        return false;
    }
    auto iter = std::find(m_imageDecoders.begin(), m_imageDecoders.end(), pImageDecoder);
    if (iter == m_imageDecoders.end()) {
        m_imageDecoders.push_back(pImageDecoder);
        return true;
    }
    return false;
}

bool ImageDecoderFactory::RemoveImageDecoder(const std::shared_ptr<IImageDecoder>& pImageDecoder)
{
    ASSERT(pImageDecoder != nullptr);
    if (pImageDecoder == nullptr) {
        return false;
    }
    auto iter = std::find(m_imageDecoders.begin(), m_imageDecoders.end(), pImageDecoder);
    if (iter != m_imageDecoders.end()) {
        m_imageDecoders.erase(iter);
        return true;
    }
    return false;
}

void ImageDecoderFactory::Clear()
{
    m_imageDecoders.clear();
}

std::unique_ptr<IImage> ImageDecoderFactory::LoadImageData(const ImageDecodeParam& decodeParam)
{
    PerformanceUtil statPerformance("ImageDecoderFactory::LoadImageData");
    const bool bHasFileData = (decodeParam.m_pFileData != nullptr) && !decodeParam.m_pFileData->empty(); //Image file data
    //Image file path: must use ToString() (encoding follows std::string, UTF-8 when non-Unicode),
    //cannot use NativePathA() (local ANSI encoding when non-Unicode), otherwise paths containing Chinese or other characters are handled incorrectly
    const std::string imageFilePath = decodeParam.m_imageFilePath.ToString();
    ASSERT(!imageFilePath.empty() || bHasFileData);
    if (imageFilePath.empty() && !bHasFileData) {
        return nullptr;
    }

    //Check whether the image file byte count exceeds the limit (prevents image decompression bombs; checked before decoding to avoid reading oversized files)
    uint64_t nFileSize = bHasFileData ? (uint64_t)decodeParam.m_pFileData->size() : 0;
    if ((nFileSize == 0) && !imageFilePath.empty()) {
        nFileSize = decodeParam.m_imageFilePath.GetFileSize();
    }
    if (nFileSize > 0) {
        std::string formatName = FilePathUtil::GetFileExtension(imageFilePath);
        StringUtil::MakeUpperString(formatName);
        if (!CheckImageFileSizeLimit(decodeParam.m_loadLimits, nFileSize,
                                     decodeParam.m_imageFilePath, formatName)) {
            return nullptr;
        }
    }

    //File header data, used for image format signature validation
    const std::vector<uint8_t>& signatureData = bHasFileData ? *decodeParam.m_pFileData : decodeParam.m_fileHeaderData; 
    std::vector<std::shared_ptr<IImageDecoder>> untriedDecoders;//Decoders not yet tried

    std::unique_ptr<IImage> pImageData;
    for (std::shared_ptr<IImageDecoder> pImageDecoder : m_imageDecoders) {
        ASSERT(pImageDecoder != nullptr);
        if (pImageDecoder == nullptr) {
            continue;
        }
        bool bCanDecode = false;
        if (!imageFilePath.empty()) {
            //File name is not empty; match decoders by file extension first
            if (pImageDecoder->CanDecode(imageFilePath)) {
                if (signatureData.empty()) {
                    bCanDecode = true;
                }
                else if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {                    
                    bCanDecode = true;
                }
            }
        }
        else if (!signatureData.empty()) {
            //File name is empty; match decoders by file data signature
            if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {
                bCanDecode = true;
            }
        }
        if (bCanDecode) {
            pImageData = pImageDecoder->LoadImageData(decodeParam);
            if (pImageData != nullptr) {
                break;
            }
            else if (bHasFileData && decodeParam.m_pFileData->empty()) {
                //Error loading image file using file data; do not try further (usually a problem with the image file data)
                return nullptr;
            }
        }
        else {
            untriedDecoders.push_back(pImageDecoder);
        }
    }
    if ((pImageData == nullptr) && !signatureData.empty() && !untriedDecoders.empty()) {
        //If matching by extension fails, try loading by the image data stream (so images can still be loaded when the extension does not match the file format)
        for (std::shared_ptr<IImageDecoder> pImageDecoder : untriedDecoders) {
            if (pImageDecoder->CanDecode(signatureData.data(), signatureData.size())) {
                pImageData = pImageDecoder->LoadImageData(decodeParam);
                if (pImageData != nullptr) {
                    break;
                }
                else if (bHasFileData && decodeParam.m_pFileData->empty()) {
                    //Error loading image file using file data; do not try further (usually a problem with the image file data)
                    break;
                }
            }
        }
    }
    return pImageData;
}

std::shared_ptr<IBitmap> ImageDecoderFactory::DecodeImageData(const ImageDecodeParam& decodeParam)
{
    std::shared_ptr<IBitmap> pBitmap;
    ImageDecodeParam newDecodeParam = decodeParam;
    newDecodeParam.m_bLoadAllFrames = false;//Load only a single frame; multi-frame is not supported
    newDecodeParam.m_bAsyncDecode = false;  //Asynchronous thread decoding is not supported
    std::shared_ptr<IImage> pImage = LoadImageData(newDecodeParam);
    if (!newDecodeParam.m_bLoadLimitExceeded) {
        ASSERT(pImage != nullptr); //Assert when image loading fails (not asserted when rejected for exceeding the image load limit)
    }
    if (pImage != nullptr) {
        ASSERT((pImage->GetImageType() == ImageType::kImageBitmap) || (pImage->GetImageType() == ImageType::kImageSvg));
        if (pImage->GetImageType() == ImageType::kImageBitmap) {
            std::shared_ptr<IBitmapImage> pBitmapImage = pImage->GetImageBitmap();
            ASSERT(pBitmapImage != nullptr);
            if (pBitmapImage != nullptr) {
                pBitmap = pBitmapImage->GetBitmap(nullptr);
            }
        }
        else if (pImage->GetImageType() == ImageType::kImageSvg) {
            std::shared_ptr<ISvgImage> pSvgImage = pImage->GetImageSvg();
            ASSERT(pSvgImage != nullptr);
            if (pSvgImage != nullptr) {
                UiSize szImageSize(pImage->GetWidth(), pImage->GetHeight());                
                float fRealScaleX = 1.0f;
                float fRealScaleY = 1.0f;
                if ((newDecodeParam.m_rcMaxDestRectSize.cx > 0) && (pImage->GetWidth() > 0)) {
                    fRealScaleX = (float)newDecodeParam.m_rcMaxDestRectSize.cx / (float)pImage->GetWidth();
                }
                if ((newDecodeParam.m_rcMaxDestRectSize.cy > 0) && (pImage->GetHeight() > 0)) {
                    fRealScaleY = (float)newDecodeParam.m_rcMaxDestRectSize.cy / (float)pImage->GetHeight();
                }
                float fRealScale = std::max(fRealScaleX, fRealScaleY);
                if (!ui::IsFloatEqual(fRealScale, 1.0f)) {
                    szImageSize.cx = (int32_t)std::round(szImageSize.cx * fRealScale);
                    szImageSize.cy = (int32_t)std::round(szImageSize.cy * fRealScale);
                }
                pBitmap = pSvgImage->GetBitmap(szImageSize, decodeParam.m_svgReplaceColorCallback);
            }
        }
    }
    return pBitmap;
}

} // namespace ui

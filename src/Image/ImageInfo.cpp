#include "dui/Image/ImageInfo.h"
#include "dui/Image/ImageUtil.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Control.h"
#include "dui/Core/Callback.h"
#include "dui/Utils/PerformanceUtil.h"
#include <cmath>
#include <cstdlib>

namespace ui 
{

/** Maximum pixel count for inline bitmap scaling on the UI thread:
*   Above this value, scaling is dispatched to an image decoding thread to avoid blocking the UI thread with large-image scaling
*/
constexpr uint32_t kInlineResizeMaxPixelCount = 512 * 512;

/** Allowed difference between bitmap size and ImageInfo size (pixels): within this range sizes are considered equal, avoiding a full-image resize for rounding differences
*/
constexpr int32_t kResizeSizeTolerance = 1;

ImageInfo::ImageInfo():    
    m_nLoopCount(-1),
    m_nFrameCount(0),
    m_nImageInfoWidth(0),
    m_nImageInfoHeight(0),
    m_imageType(ImageType::kImageBitmap),
    m_bEnableImageDpiScale(true),
    m_bHasCustomSizeScale(false),
    m_fCustomSizeScaleX(0),
    m_fCustomSizeScaleY(0),
    m_nImageFileDpiScale(100),
    m_nLastFrameIndex((uint32_t)-1),
    m_fImageSizeScale(1.0f),
    m_bResizeBitmapPending(false),
    m_bResizeBitmapError(false),
    m_nResizeRequestId(0),
    m_pWeakFlag(std::make_shared<WeakFlag>())
{
}

ImageInfo::~ImageInfo()
{
    //Release the original image lazily
    ReleaseImage();
}

void ImageInfo::ReleaseImage()
{
    if (m_pImageData != nullptr) {
        std::string imageFullPath = m_loadParam.GetImageLoadPath().m_imageFullPath.ToString();
        GlobalManager::Instance().Image().ReleaseImage(m_pImageData, imageFullPath);
        m_pImageData.reset();
    }
}

bool ImageInfo::IsSvgImage() const
{
    return (m_imageType == ImageType::kImageSvg);
}

std::shared_ptr<IBitmap> ImageInfo::GetSvgBitmap(const UiRect& rcDest, UiRect& rcSource, Control* pControl)
{
    std::shared_ptr<IImage> pImageData = m_pImageData;
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        return nullptr;
    }
    std::shared_ptr<ISvgImage> pSvgImage;
    if (m_imageType == ImageType::kImageSvg) {
        pSvgImage = pImageData->GetImageSvg();        
    }
    ASSERT(pSvgImage != nullptr);
    if (pSvgImage == nullptr) {
        return nullptr;
    }
    ASSERT((rcSource.Width() > 0) && (rcSource.Height() > 0));
    if ((rcSource.Width() <= 0) || (rcSource.Height() <= 0)) {
        return nullptr;
    }
    ASSERT((pSvgImage->GetWidth() > 0) && (pSvgImage->GetHeight() > 0));
    if ((pSvgImage->GetWidth() == 0) || (pSvgImage->GetHeight() == 0)) {
        return nullptr;
    }
    ASSERT((m_nImageInfoWidth > 0) && (m_nImageInfoHeight > 0));
    if ((m_nImageInfoWidth <= 0) || (m_nImageInfoHeight <= 0)) {
        return nullptr;
    }

    float fSizeScaleX = static_cast<float>(rcDest.Width()) / rcSource.Width();
    float fSizeScaleY = static_cast<float>(rcDest.Height()) / rcSource.Height();
    //Take the larger scale factor of the two directions: ensures the rasterized bitmap is not lower than the resolution required for drawing in either direction,
    //avoiding blur caused by rasterizing at the smaller scale during non-uniform stretching and then scaling it up for drawing
    float fImageSizeScale = fSizeScaleX > fSizeScaleY ? fSizeScaleX  : fSizeScaleY ;
    std::shared_ptr<IBitmap> pBitmap = GetSvgBitmap(fImageSizeScale, pControl);
    return pBitmap;
}

std::shared_ptr<IBitmap> ImageInfo::GetSvgBitmap(float fImageSizeScale, Control* pControl)
{
    GlobalManager::Instance().AssertUIThread();
    //SVG image: the bitmap cache is maintained internally by the SVG image object per size
    std::shared_ptr<IImage> pImageData = m_pImageData;
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        return nullptr;
    }
    ASSERT((m_nImageInfoWidth > 0) && (m_nImageInfoHeight > 0));
    if ((m_nImageInfoWidth <= 0) || (m_nImageInfoHeight <= 0)) {
        return nullptr;
    }

    std::shared_ptr<IBitmap> pBitmap;
    if (m_imageType == ImageType::kImageSvg) {
        std::shared_ptr<ISvgImage> pSvgImage = pImageData->GetImageSvg();
        ASSERT(pSvgImage != nullptr);
        if (pSvgImage == nullptr) {
            return nullptr;
        }
        int32_t nWidth = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)m_nImageInfoWidth, fImageSizeScale);
        int32_t nHeight = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)m_nImageInfoHeight, fImageSizeScale);

        SvgReplaceColorCallbackFunction svgReplaceColorCallback;
        if (pControl != nullptr) {
            std::weak_ptr<WeakFlag> controlFlag = pControl->GetWeakFlag();
            svgReplaceColorCallback = [controlFlag, pControl](const std::string& strColor) {
                UiColor color;
                if (!controlFlag.expired() && (pControl != nullptr)) {
                    color = pControl->GetUiColor(strColor);
                }
                return color;
                };
        }
        pBitmap = pSvgImage->GetBitmap(UiSize(nWidth, nHeight), svgReplaceColorCallback);
    }
    return pBitmap;
}

std::shared_ptr<IBitmap> ImageInfo::GetBitmap(bool* bDecodeError, Control* pControl)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_imageType == ImageType::kImageBitmap) {
        //Bitmap image: prefer the cached image
        if (m_pBitmap != nullptr) {
            return m_pBitmap;
        }
    }
    else if (m_imageType == ImageType::kImageSvg) {
        //SVG image
        std::shared_ptr<IBitmap> pBitmap = GetSvgBitmap(IMAGE_SIZE_SCALE_NONE, pControl);
        if (pBitmap == nullptr) {
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
        }
        return pBitmap;
    }
    else {
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        ASSERT(0);
        return nullptr;
    }

    //Set image internal data (delayed decoding)
    std::shared_ptr<IImage> pImageData = m_pImageData;
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        return nullptr;
    }

    ImageType imageType = pImageData->GetImageType();
    if (imageType == ImageType::kImageBitmap) {
        //Asynchronous bitmap scaling in progress: return nullptr without setting a decode error; the paint module registers deferred painting and waits for a repaint notification after scaling completes
        if (m_bResizeBitmapPending) {
            return nullptr;
        }
        if (m_bResizeBitmapError) {
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
            return nullptr;
        }
        std::shared_ptr<IBitmapImage> pBitmapImage = pImageData->GetImageBitmap();
        ASSERT(pBitmapImage != nullptr);
        if (pBitmapImage == nullptr) {
            if (bDecodeError != nullptr) {
                *bDecodeError = true;
            }
            return nullptr;
        }
        std::shared_ptr<IBitmap> pBitmap = pBitmapImage->GetBitmap(bDecodeError);
        if (pBitmap == nullptr) {
            return nullptr;
        }
        const int32_t nBitmapWidth = (int32_t)pBitmap->GetWidth();
        const int32_t nBitmapHeight = (int32_t)pBitmap->GetHeight();
        if ((std::abs(nBitmapWidth - m_nImageInfoWidth) <= kResizeSizeTolerance) &&
            (std::abs(nBitmapHeight - m_nImageInfoHeight) <= kResizeSizeTolerance)) {
            //Sizes match (within allowed rounding tolerance): use directly to avoid a full-image resize for pixel-level rounding differences
            m_pBitmap = pBitmap;
        }
        else if (NeedAsyncResizeBitmap(pBitmap) && RequestAsyncResizeBitmap(pBitmap)) {
            //Large-image scaling has been submitted to an image decoding thread, avoiding time-consuming work on the UI thread
            return nullptr;
        }
        else {
            //If sizes differ, generate a cached bitmap and then release the original image
            m_pBitmap = ImageUtil::ResizeImageBitmap(pBitmap.get(), m_nImageInfoWidth, m_nImageInfoHeight);
            ASSERT(m_pBitmap != nullptr);
            ReleaseImage();
            if (m_pBitmap == nullptr) {
                if (bDecodeError != nullptr) {
                    *bDecodeError = true;
                }
            }
        }
        return m_pBitmap;
    }
    else {
        //Unknown error
        if (bDecodeError != nullptr) {
            *bDecodeError = true;
        }
        ASSERT(0);
    }
    return nullptr;
}

bool ImageInfo::NeedAsyncResizeBitmap(const std::shared_ptr<IBitmap>& pBitmap) const
{
    GlobalManager::Instance().AssertUIThread();
    if (pBitmap == nullptr) {
        return false;
    }
    //When the bitmap has many pixels, scaling is expensive, so dispatch it to an image decoding thread
    const uint64_t nPixelCount = (uint64_t)pBitmap->GetWidth() * (uint64_t)pBitmap->GetHeight();
    return nPixelCount > kInlineResizeMaxPixelCount;
}

bool ImageInfo::RequestAsyncResizeBitmap(const std::shared_ptr<IBitmap>& pBitmap)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(pBitmap != nullptr);
    if (pBitmap == nullptr) {
        return false;
    }
    m_bResizeBitmapPending = true;
    m_bResizeBitmapError = false;
    const uint32_t nRequestId = ++m_nResizeRequestId;

    const int32_t nWidth = m_nImageInfoWidth;
    const int32_t nHeight = m_nImageInfoHeight;
    const std::string imageKey = GetImageKey();
    std::weak_ptr<WeakFlag> weakFlag = m_pWeakFlag;
    ImageInfo* pThis = this;

    //Perform scaling on an image decoding thread, then return to the UI thread to update the cache when complete
    auto resizeBitmapFunction = [weakFlag, pThis, nRequestId, imageKey, nWidth, nHeight, pBitmap]() {
        std::shared_ptr<IBitmap> pNewBitmap = ImageUtil::ResizeImageBitmap(pBitmap.get(), nWidth, nHeight);
        GlobalManager::Instance().Thread().PostTask(ui::kThreadUI,
                                                    [weakFlag, pThis, nRequestId, imageKey, pNewBitmap]() {
            if (weakFlag.expired()) {
                //The ImageInfo object has been destroyed; discard the scaling result
                return;
            }
            pThis->OnAsyncResizeBitmapFinished(nRequestId, imageKey, pNewBitmap);
        });
    };

    //Select an image decoding thread (shares the same thread pool as image decoding, round-robin load balancing); fall back to a worker thread if unavailable
    GlobalManager& globalManager = GlobalManager::Instance();
    int32_t nThreadIdentifier = globalManager.GetNextImageDecodeThread();
    if ((nThreadIdentifier == ui::kThreadNone) && globalManager.Thread().HasThread(ui::kThreadWorker)) {
        nThreadIdentifier = ui::kThreadWorker;
    }
    size_t nTaskId = 0;
    if (nThreadIdentifier != ui::kThreadNone) {
        nTaskId = globalManager.Thread().PostTask(nThreadIdentifier, resizeBitmapFunction);
    }
    if (nTaskId == 0) {
        //No available child thread: the caller handles it synchronously on the UI thread
        m_bResizeBitmapPending = false;
        return false;
    }
    return true;
}

void ImageInfo::OnAsyncResizeBitmapFinished(uint32_t nRequestId,
                                            const std::string& imageKey,
                                            const std::shared_ptr<IBitmap>& pBitmap)
{
    GlobalManager::Instance().AssertUIThread();
    if (!m_bResizeBitmapPending || (nRequestId != m_nResizeRequestId)) {
        //Stale result (the image data has changed); discard it
        return;
    }
    m_bResizeBitmapPending = false;
    if (pBitmap != nullptr) {
        m_pBitmap = pBitmap;
    }
    else {
        m_bResizeBitmapError = true;
    }
    //Consistent with the synchronous scaling path: generate a cached bitmap and then release the original image
    ReleaseImage();
    //Notify the UI to redraw (deferred painting was registered during previous painting)
    GlobalManager::Instance().Image().DelayPaintImage(imageKey);
}

std::shared_ptr<IAnimationImage> ImageInfo::GetAnimationImage(uint32_t nFrameIndex) const
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(m_imageType == ImageType::kImageAnimation);
    if (m_imageType != ImageType::kImageAnimation) {
        //Animated image
        return nullptr;
    }
    const uint32_t nFrameCount = GetFrameCount();
    ASSERT(nFrameCount > 0);
    if (nFrameCount == 0) {
        return nullptr;
    }
    ASSERT(nFrameIndex < nFrameCount);
    if (nFrameIndex >= nFrameCount) {
        return nullptr;
    }
    std::shared_ptr<IImage> pImageData = m_pImageData;
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        return nullptr;
    }

    std::shared_ptr<IAnimationImage> pAnimationImage;
    ImageType imageType = pImageData->GetImageType();
    if (imageType == ImageType::kImageAnimation) {
        pAnimationImage = pImageData->GetImageAnimation();
        ASSERT(pAnimationImage != nullptr);
    }
    return pAnimationImage;
}

AnimationFramePtr ImageInfo::GetFrame(uint32_t nFrameIndex, const UiSize& szDestRectSize)
{
#if DUI_PERFORMANCE_STAT_ENABLED
    //Performance statistics
    static size_t statNameHash = 0;
    if (statNameHash == 0) {
        std::string statName = "ImageInfo::GetFrame";
        statNameHash = std::hash<std::string>{}(statName);
        PerformanceUtilHelper::Instance().AddStat(statName);
    }
    PerformanceUtilFast statPerformance(statNameHash);
#endif //  DUI_PERFORMANCE_STAT_ENABLED

    GlobalManager::Instance().AssertUIThread();

    //Reuse the previous frame data: when neither the frame index nor the target area size has changed, return the cached object directly to avoid re-reading frame data and creating objects
    if ((m_pLastFrame != nullptr) &&
        (m_nLastFrameIndex == nFrameIndex) &&
        (m_lastFrameDestSize == szDestRectSize)) {
        return m_pLastFrame;
    }

    std::shared_ptr<IAnimationImage> pAnimationImage = GetAnimationImage(nFrameIndex);
    ASSERT(pAnimationImage != nullptr);
    if (pAnimationImage == nullptr) {
        //Animated image interface error
        return nullptr;
    }
    const uint32_t nFrameCount = GetFrameCount();
    ASSERT(nFrameCount > 0);
    if (nFrameCount == 0) {
        //Animated image frame count error
        return nullptr;
    }

    AnimationFramePtr pAnimationFrame;
    if ((m_pPendingFrame != nullptr) &&
        (m_pPendingFrame->m_nFrameIndex == (int32_t)nFrameIndex) &&
        (m_pendingFrameDestSize == szDestRectSize)) {
        //This frame's data is still being decoded asynchronously; reuse the pending frame object to avoid reallocating on every paint
        pAnimationFrame = m_pPendingFrame;
    }
    else {
        pAnimationFrame = std::make_shared<IAnimationImage::AnimationFrame>();
    }
    if (pAnimationImage->ReadFrameData(nFrameIndex, szDestRectSize, pAnimationFrame.get())) {
        pAnimationFrame->m_nFrameIndex = nFrameIndex;
        if (pAnimationFrame->m_bDataPending) {
            //Data decoding is incomplete; return directly (data must still be re-read next time, but this frame object is reused while waiting for decoding to complete)
            ASSERT(pAnimationFrame->m_pBitmap == nullptr);
            m_pPendingFrame = pAnimationFrame;
            m_pendingFrameDestSize = szDestRectSize;
            m_pLastFrame.reset();
            m_nLastFrameIndex = (uint32_t)-1;
            return pAnimationFrame;
        }
        //Data is ready; clear the pending frame object cache
        m_pPendingFrame.reset();
        ASSERT(pAnimationFrame->GetDelayMs() > 0);
        ASSERT(pAnimationFrame->m_pBitmap != nullptr);
        if (!pAnimationFrame->m_bDataError && (pAnimationFrame->m_pBitmap != nullptr)) {
            //Data reading complete; cache this frame's data for reuse on the next paint
            m_pLastFrame = pAnimationFrame;
            m_nLastFrameIndex = nFrameIndex;
            m_lastFrameDestSize = szDestRectSize;
        }
    }
    if (m_pLastFrame != pAnimationFrame) {
        //The frame read this time was not cached; clear old cached data
        m_pLastFrame.reset();
        m_nLastFrameIndex = (uint32_t)-1;
    }
    return pAnimationFrame;
}

bool ImageInfo::IsFrameDataReady(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    std::shared_ptr<IAnimationImage> pAnimationImage = GetAnimationImage(nFrameIndex);
    ASSERT(pAnimationImage != nullptr);
    if (pAnimationImage != nullptr) {
        return pAnimationImage->IsFrameDataReady(nFrameIndex);
    }
    return false;
}

int32_t ImageInfo::GetFrameDelayMs(uint32_t nFrameIndex)
{
    GlobalManager::Instance().AssertUIThread();
    std::shared_ptr<IAnimationImage> pAnimationImage = GetAnimationImage(nFrameIndex);
    ASSERT(pAnimationImage != nullptr);
    if (pAnimationImage != nullptr) {
        return pAnimationImage->GetFrameDelayMs(nFrameIndex);
    }
    //Avoid returning 0, otherwise external business logic will misbehave
    return IMAGE_ANIMATION_DELAY_MS;
}

bool ImageInfo::SetImageData(const ImageLoadParam& loadParam,
                             const std::shared_ptr<IImage>& pImageData,                             
                             bool bImageDpiScaleEnabled,
                             uint32_t nImageFileDpiScale)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        return false;
    }
    ASSERT(nImageFileDpiScale > 0);
    if (nImageFileDpiScale == 0) {
        return false;
    }

    //Compute the ImageInfo size
    int32_t nImageInfoWidth = 0;
    int32_t nImageInfoHeight = 0;
    CalcImageInfoSize(loadParam, pImageData, bImageDpiScaleEnabled, nImageFileDpiScale, nImageInfoWidth, nImageInfoHeight);

    ASSERT((nImageInfoWidth > 0) && (nImageInfoHeight > 0));
    if ((nImageInfoWidth <= 0) || (nImageInfoHeight <= 0)) {
        return false;
    }

    const int32_t nImageWidth = pImageData->GetWidth();
    const int32_t nImageHeight = pImageData->GetHeight();
    ASSERT((nImageWidth > 0) && (nImageHeight > 0));
    if ((nImageWidth <= 0) || (nImageHeight <= 0)) {
        return false;
    }
    
    //Set width and height
    m_nImageInfoWidth = nImageInfoWidth;
    m_nImageInfoHeight = nImageInfoHeight;
    m_fImageSizeScale = pImageData->GetImageSizeScale();
    m_bEnableImageDpiScale = bImageDpiScaleEnabled;
    m_nImageFileDpiScale = nImageFileDpiScale;

    m_bHasCustomSizeScale = false;
    m_fCustomSizeScaleX = 1.0f;
    m_fCustomSizeScaleY = 1.0f;
    if (nImageInfoWidth != nImageWidth) {
        m_fCustomSizeScaleX = static_cast<float>(nImageInfoWidth) / nImageWidth;
        m_bHasCustomSizeScale = true;
    }
    if (nImageInfoHeight != nImageHeight) {
        m_fCustomSizeScaleY = static_cast<float>(nImageInfoHeight) / nImageHeight;
        m_bHasCustomSizeScale = true;
    }

    //After image data changes, previously cached image data, bitmaps and animation frame objects are no longer valid and must be cleared
    ReleaseImage(); //Lazily release old image data (must be called before updating m_loadParam)
    m_pBitmap.reset();
    //Invalidate the result of any in-progress asynchronous scaling task
    m_bResizeBitmapPending = false;
    m_bResizeBitmapError = false;
    ++m_nResizeRequestId;
    m_pLastFrame.reset();
    m_pPendingFrame.reset();
    m_nLastFrameIndex = (uint32_t)-1;

    m_loadParam = loadParam;
    m_pImageData = pImageData;    

    //Set image internal data
    ImageType imageType = pImageData->GetImageType();
    m_imageType = imageType;
    if (imageType == ImageType::kImageBitmap) {
        m_nFrameCount = 1;
        m_nLoopCount = -1;
    }
    else if (imageType == ImageType::kImageSvg) {
        m_nFrameCount = 1;
        m_nLoopCount = -1;
    }
    else if (imageType == ImageType::kImageAnimation) {
        std::shared_ptr<IAnimationImage> pAnimationImage = pImageData->GetImageAnimation();
        ASSERT(pAnimationImage != nullptr);
        if (pAnimationImage == nullptr) {
            return false;
        }
        m_nFrameCount = pAnimationImage->GetFrameCount();
        m_nLoopCount = pAnimationImage->GetLoopCount();
        ASSERT(m_nFrameCount != 0);
        if (m_nFrameCount == 0) {
            return false;
        }
        if (m_nLoopCount == 0) {
            m_nLoopCount = -1;
        }
    }
    else {
        ASSERT(0);
        return false;
    }
    return true;
}

void ImageInfo::CalcImageInfoSize(const ImageLoadParam& loadParam,
                                  const std::shared_ptr<IImage>& pImageData,
                                  bool bImageDpiScaleEnabled,
                                  uint32_t nImageFileDpiScale,
                                  int32_t& nImageInfoWidth,
                                  int32_t& nImageInfoHeight) const
{
    nImageInfoWidth = 0;
    nImageInfoHeight = 0;
    ASSERT(pImageData != nullptr);
    if (pImageData == nullptr) {
        return;
    }
    ASSERT(nImageFileDpiScale > 0);
    if (nImageFileDpiScale == 0) {
        return;
    }
    if (!bImageDpiScaleEnabled) {
        //When image DPI adaptation is disabled, if a DPI-variant image file is loaded, use the file's actual size directly without DPI conversion
        ASSERT(nImageFileDpiScale == 100);
    }

    //Compute the ImageInfo width and height (note: may differ from the image's actual width and height)
    //ImageInfo width and height: affect layout
    //Image width and height: used for drawing
    nImageInfoWidth = pImageData->GetWidth();
    nImageInfoHeight = pImageData->GetHeight();
    ASSERT((nImageInfoWidth > 0) && (nImageInfoHeight > 0));
    if ((nImageInfoWidth <= 0) || (nImageInfoHeight <= 0)) {
        return;
    }    
    if (bImageDpiScaleEnabled && (nImageFileDpiScale != 100) && ImageUtil::IsValidImageScale(pImageData->GetImageSizeScale())) {
        const float fRealImageSizeScale = pImageData->GetImageSizeScale(); //Actual loaded scale factor (not necessarily the same as the scale factor passed in at load time)
        //Example: the original file is "autumn.png"; if the DPI-adaptive file "autumn@175.png" is matched, nImageFileDpiScale is 175
        const float fSizeScale = static_cast<float>(loadParam.GetLoadDpiScale()) / 100.0f;
        //An adaptive image (not the original) was used, so the original image size is needed to calculate the ImageInfo size
        int32_t nImageOrgWidth = static_cast<int32_t>(std::ceil(nImageInfoWidth * 1.0f / fRealImageSizeScale));
        nImageOrgWidth = static_cast<int32_t>(std::ceil(nImageOrgWidth * 100.0f / nImageFileDpiScale));    //Original image size
        nImageOrgWidth = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageOrgWidth, fSizeScale); //Recalculate the ImageInfo size from the original image size

        int32_t nImageOrgHeight = static_cast<int32_t>(std::ceil(nImageInfoHeight * 1.0f / fRealImageSizeScale));
        nImageOrgHeight = static_cast<int32_t>(std::ceil(nImageOrgHeight * 100.0f / nImageFileDpiScale));    //Original image size
        nImageOrgHeight = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageOrgHeight, fSizeScale); //Recalculate the ImageInfo size from the original image size

        if ((nImageOrgWidth > 0) && (nImageOrgHeight > 0)) {
            nImageInfoWidth = nImageOrgWidth;
            nImageInfoHeight = nImageOrgHeight;
        }
    }

    //Compute the configured scale, affecting the load scaling percentage (image attributes set via width='300' or width='300%')
    uint32_t nImageFixedWidth = 0;
    uint32_t nImageFixedHeight = 0;
    const bool bHasFixedSize = loadParam.GetImageFixedSize(nImageFixedWidth, nImageFixedHeight); //Absolute values, already DPI-adapted

    float fImageFixedWidthPercent = 1.0f;
    float fImageFixedHeightPercent = 1.0f;
    const bool bHasFixedPercent = loadParam.GetImageFixedPercent(fImageFixedWidthPercent, fImageFixedHeightPercent);//Percentages

    if (bHasFixedSize || bHasFixedPercent) {
        //Image attributes are set: attributes configured via width='300' or width='300%'
        bool bFixedWidthSet = (nImageFixedWidth > 0) || ImageUtil::NeedResizeImage(fImageFixedWidthPercent);
        bool bFixedHeightSet = (nImageFixedHeight > 0) || ImageUtil::NeedResizeImage(fImageFixedHeightPercent);
        if (bFixedWidthSet && bFixedHeightSet) {
            //Both width and height are set
            if (nImageFixedWidth > 0) {
                nImageInfoWidth = nImageFixedWidth;
            }
            else if (ImageUtil::NeedResizeImage(fImageFixedWidthPercent)) {
                nImageInfoWidth = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoWidth, fImageFixedWidthPercent);
            }

            if (nImageFixedHeight > 0) {
                nImageInfoHeight = nImageFixedHeight;
            }
            else if (ImageUtil::NeedResizeImage(fImageFixedHeightPercent)) {
                nImageInfoHeight = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoHeight, fImageFixedHeightPercent);
            }
        }
        else if (bFixedWidthSet) {
            //Only width is set; scale height proportionally
            int32_t nOldImageInfoWidth = nImageInfoWidth;
            if (nImageFixedWidth > 0) {
                nImageInfoWidth = nImageFixedWidth;
            }
            else if (ImageUtil::NeedResizeImage(fImageFixedWidthPercent)) {
                nImageInfoWidth = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoWidth, fImageFixedWidthPercent);
            }
            float fNewScale = static_cast<float>(nImageInfoWidth) / nOldImageInfoWidth;
            nImageInfoHeight = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoHeight, fNewScale);
        }
        else if (bFixedHeightSet) {
            //Only height is set; scale width proportionally
            int32_t nOldImageInfoHeight = nImageInfoHeight;
            if (nImageFixedHeight > 0) {
                nImageInfoHeight = nImageFixedHeight;
            }
            else if (ImageUtil::NeedResizeImage(fImageFixedHeightPercent)) {
                nImageInfoHeight = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoHeight, fImageFixedHeightPercent);
            }
            float fNewScale = static_cast<float>(nImageInfoHeight) / nOldImageInfoHeight;
            nImageInfoWidth = (int32_t)ImageUtil::GetScaledImageSize((uint32_t)nImageInfoWidth, fNewScale);
        }
    }
}

void ImageInfo::ScaleImageSourceRect(const DpiManager& dpi, UiRect& rcSource, UiRect& rcSourceCorners)
{
    int32_t nImageInfoWidth = GetWidth();
    int32_t nImageInfoHeight = GetHeight();
    ASSERT((nImageInfoWidth > 0) && (nImageInfoHeight > 0));
    if ((nImageInfoWidth == 0) || (nImageInfoHeight == 0)) {
        return;
    }

    //Process rcSourceCorners: apply tolerance handling to corner values (the four sides represent inset margins, not a rectangular area)
    //DPI adaptation is not performed during XML parsing/loading;
    //At draw time, if the image has been DPI-adapted, apply DPI adaptation here as well; if it has not, none is needed.
    if ((rcSourceCorners.left < 0) || (rcSourceCorners.top < 0) ||
        (rcSourceCorners.right < 0) || (rcSourceCorners.bottom < 0)) {
        rcSourceCorners.Clear();
    }
    else if (m_bEnableImageDpiScale) {
        dpi.ScaleRect(rcSourceCorners);
    }

    // If the source bitmap has already been scaled by DPI, the corresponding rcImageSource also needs scaling
    if ((rcSource.left < 0) || (rcSource.top < 0) ||
        (rcSource.right < 0) || (rcSource.bottom < 0) ||
        (rcSource.Width() <= 0) || (rcSource.Height() <= 0)) {
        //If invalid, reset to the full image size
        rcSource.left = 0;
        rcSource.top = 0;
        rcSource.right = (int32_t)nImageInfoWidth;
        rcSource.bottom = (int32_t)nImageInfoHeight;
    }
    else if (m_bEnableImageDpiScale) {
        //If set externally, perform DPI adaptation
        dpi.ScaleRect(rcSource);
    }

    //Image source tolerance handling
    if (rcSource.right > (int32_t)nImageInfoWidth) {
        rcSource.right = (int32_t)nImageInfoWidth;
    }
    if (rcSource.bottom > (int32_t)nImageInfoHeight) {
        rcSource.bottom = (int32_t)nImageInfoHeight;
    }
}

void ImageInfo::ScaleImageSourceRect(const DpiManager& dpi, UiRect& rcSource)
{
    UiRect rcSourceCorners;
    ScaleImageSourceRect(dpi, rcSource, rcSourceCorners);
}

std::shared_ptr<IImage> ImageInfo::GetImageData() const
{
    return m_pImageData;
}

int32_t ImageInfo::GetWidth() const
{
    return m_nImageInfoWidth;
}

int32_t ImageInfo::GetHeight() const
{
    return m_nImageInfoHeight;
}

float ImageInfo::GetImageSizeScale() const
{
    return m_fImageSizeScale;
}

uint32_t ImageInfo::GetFrameCount() const
{
    return m_nFrameCount;
}

bool ImageInfo::IsMultiFrameImage() const
{
    return GetFrameCount() > 1;
}

int32_t ImageInfo::GetLoopCount() const
{
    return m_nLoopCount;
}

std::string ImageInfo::GetLoadKey() const
{
    return m_loadParam.GetLoadKey(m_loadParam.GetLoadDpiScale());
}

uint32_t ImageInfo::GetLoadDpiScale() const
{
    return m_loadParam.GetLoadDpiScale();
}

uint32_t ImageInfo::GetImageFileDpiScale() const
{
    return m_nImageFileDpiScale;
}

void ImageInfo::SetImageKey(const std::string& imageKey)
{
    m_imageKey = imageKey;
}

std::string ImageInfo::GetImageKey() const
{
    return m_imageKey.c_str();
}

}

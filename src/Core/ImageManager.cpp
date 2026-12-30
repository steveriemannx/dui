#include "dui/Core/ImageManager.h"
#include "dui/Image/Image.h"
#include "dui/Image/ImageLoadParam.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/DpiManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FileUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/LogUtil.h"

#ifdef DUI_BUILD_FOR_WIN
    //#define OUTPUT_IMAGE_LOG 1
#endif

namespace ui 
{
ImageManager::ImageManager():
    m_bAutoMatchScaleImage(true),
    m_bImageAsyncLoad(true),
    m_releaseImageCallback(nullptr)
{
}

ImageManager::~ImageManager()
{
}

std::shared_ptr<ImageInfo> ImageManager::GetImage(const ImageLoadParam& loadParam,
                                                  SvgReplaceColorCallbackFunction svgReplaceColorCallback,
                                                  bool& bImageDataFromCache)
{
    ASSERT(ui::GlobalManager::Instance().IsInUIThread());
    bImageDataFromCache = false;
    const std::string loadKey = loadParam.GetLoadKey(loadParam.GetLoadDpiScale());
    auto iter = m_imageInfoMap.find(loadKey);
    if (iter != m_imageInfoMap.end()) {
        std::shared_ptr<ImageInfo> spImageInfo = iter->second.m_pImageInfo.lock();
        if (spImageInfo != nullptr) {
            //Find a valid image resource in the cache and return it directly
            bImageDataFromCache = true;
            return spImageInfo;
        }
    }

    //Reload the resource
    const ImageLoadPath& imageLoadPath = loadParam.GetImageLoadPath();
    std::string imageFullPath = imageLoadPath.m_imageFullPath.ToString();   //Image path (local path or relative path inside an archive)
    uint32_t nImageFileDpiScale = 100;                                  //Original image; before DPI scaling the DPI scale is 100
    const bool isMemoryArchive = GlobalManager::Instance().MemoryResources().IsOpen();
    const bool bImageDpiScaleEnabled = loadParam.IsImageDpiScaleEnabled();//Image property: load_scale="false" uses only the original image, no scaling needed
    if (bImageDpiScaleEnabled && 
        ((imageLoadPath.m_pathType == ImageLoadPathType::kLocalResPath) ||
         (imageLoadPath.m_pathType == ImageLoadPathType::kZipResPath))) {
        //Only files in the resource directory use the DPI-adapted image lookup
        std::string dpiImageFullPath;
        uint32_t dpiImageDpiScale = nImageFileDpiScale;
        if (GetDpiScaleImageFullPath(loadParam.GetLoadDpiScale(), isMemoryArchive, imageFullPath, dpiImageFullPath, dpiImageDpiScale)) {
            //Mark the DPI-adapted image property; if the path differs, the file for the corresponding DPI has been selected
            ASSERT((dpiImageDpiScale != 0) && !dpiImageFullPath.empty());
            if ((dpiImageDpiScale != 0) && !dpiImageFullPath.empty()) {
                imageFullPath = dpiImageFullPath;
                nImageFileDpiScale = dpiImageDpiScale;
                ASSERT(!imageFullPath.empty());
            }
        }
    }

    float fImageSizeScale = 1.0f;
    //Calculate the configured ratio, affecting the load scaling percentage (image properties configured via width='300' or width='300%')
    const bool bHasFixedSize = loadParam.HasImageFixedSize();
    if (bImageDpiScaleEnabled && !bHasFixedSize) {
        //Load ratio (calculated relative to the original image to ensure consistent display across DPI variants)
        //1. If the image width/height is used to estimate display space, it must scale by the DPI scale so the UI looks the same at different DPIs
        //2. If the image width and height are not used to estimate display space, this load ratio only affects image display and not layout
        //3. If the image width or height property is set, use only the original image without scaling (scaling is performed after loading)
        fImageSizeScale = static_cast<float>(loadParam.GetLoadDpiScale()) / static_cast<float>(nImageFileDpiScale);
    }

    std::shared_ptr<IImage> spImageData;
    //Query the cache; if present, share the image resource without reloading
    const std::string imageKey = CreateImageKey(imageFullPath, loadParam.GetSvgReplaceColors());
    auto iterImageData = m_imageDataMap.find(imageKey);
    if (iterImageData != m_imageDataMap.end()) {
        spImageData = iterImageData->second.m_pImage.lock();
#ifdef OUTPUT_IMAGE_LOG
        std::string log = "Lock ImageData(reuse): " + imageKey + "\n";
        ::OutputDebugStringW(StringConvert::TToWString(log).c_str());
#endif
        if (spImageData != nullptr) {
            if (!ImageUtil::IsSameImageScale(iterImageData->second.m_fImageSizeScale, fImageSizeScale)) {
                //After a dynamic DPI switch the ratio changes, so reloading is required and the previously loaded image cannot be shared
                m_imageDataMap.erase(iterImageData);
                spImageData.reset();
            }
        }
    }
    bImageDataFromCache = spImageData != nullptr ? true : false; //Mark whether the ImageData obtained from cache shares the image resource
    if (spImageData == nullptr) {
        //Load image from memory data
        ImageDecoderFactory& ImageDecoders = GlobalManager::Instance().ImageDecoders();
        std::vector<uint8_t> fileData;
        std::vector<uint8_t> fileHeaderData;
        if (imageLoadPath.m_pathType != ImageLoadPathType::kVirtualPath) {
            //Concrete image file; image data is required to decode it
            FilePath imageFilePath(imageFullPath);
            if (isMemoryArchive && !imageFilePath.IsAbsolutePath()) {
                GlobalManager::Instance().MemoryResources().GetData(imageFilePath, fileData);
                if (fileData.empty()) {
                    DUI_LOG_WARN(StringUtil::Printf("image \"%s\" is not in the embedded resources; the control draws without it",
                                                    imageFullPath.c_str()));
                    //Load failed
                    return nullptr;
                }
            }
            else {
                bool bReadFileData = true;//Whether to read the full file content into memory (by default all image file data is read into memory before loading and decoding)
                if (imageLoadPath.m_pathType == ImageLoadPathType::kLocalPath) {
                    //Local file (outside the program resources directory; may be large, e.g. several MB or more)
                    uint64_t nFileSize = imageFilePath.GetFileSize();
                    if (nFileSize > 128 * 1024) {//128KB
                        //Large file
                        bReadFileData = false;
                    }
                }
                if (bReadFileData) {
                    //Small files or files in the program resources directory, etc.: read all file data
                    FileUtil::ReadFileData(imageFilePath, fileData);
                    if (loadParam.IsAssertEnabled()) {
                        ASSERT(!fileData.empty());
                    }                    
                    if (fileData.empty()) {
                        DUI_LOG_WARN(StringUtil::Printf("image file \"%s\" could not be read; the control draws without the image",
                                                        imageFilePath.ToString().c_str()));
                        //Load failed
                        return nullptr;
                    }
                }
                else {
                    //Large file: read only part of the file header for signature verification (read 4KB)
                    FileUtil::ReadFileHeaderData(imageFilePath, 4 * 1024, fileHeaderData);
                    if (loadParam.IsAssertEnabled()) {
                        ASSERT(!fileHeaderData.empty());
                    }
                    if (fileHeaderData.empty()) {
                        DUI_LOG_WARN(StringUtil::Printf("image file \"%s\" could not be read (its header is missing); the control draws without the image",
                                                        imageFilePath.ToString().c_str()));
                        //Load failed
                        return nullptr;
                    }
                }
            }           
        }
        ImageDecodeParam decodeParam;
        decodeParam.m_imageFilePath = imageFullPath;//Earlier steps already ensured the file exists for local files
        if (!fileData.empty()) {
            decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>();
            decodeParam.m_pFileData->swap(fileData);
        }
        else if (!fileHeaderData.empty()) {
            decodeParam.m_fileHeaderData.swap(fileHeaderData);
        }
        if (nImageFileDpiScale == 100) {//For DPI-adapted original images, do not enable this optimization to avoid anomalies when calculating original image size
            decodeParam.m_rcMaxDestRectSize = loadParam.GetMaxDestRectSize();
        }
        decodeParam.m_fImageSizeScale = fImageSizeScale;

        decodeParam.m_bAsyncDecode = loadParam.IsAsyncDecodeEnabled();    //Whether multi-threaded image decoding is supported
        decodeParam.m_bIconAsAnimation = loadParam.IsIconAsAnimation();   //ICO format-related parameter
        decodeParam.m_nIconSize = loadParam.GetIconSize();                //ICO format-related parameter
        decodeParam.m_nIconFrameDelayMs = loadParam.GetIconFrameDelayMs();//ICO format-related parameter
        decodeParam.m_fPagMaxFrameRate = loadParam.GetPagMaxFrameRate();  //PAG format-related parameter
        decodeParam.m_bLoadAllFrames = true; //Parameter for all multi-frame images
        decodeParam.m_bAssertEnabled = loadParam.IsAssertEnabled();       //Whether assertions are allowed when image loading fails (generally only affects issues caused by corrupted image data)
        decodeParam.m_svgReplaceColors = loadParam.GetSvgReplaceColors(); //SVG color replacement parameter (supports replacing color A with color B, avoiding configuring a separate SVG file per color theme; now one SVG suffices)
        decodeParam.m_svgReplaceColorCallback = svgReplaceColorCallback;  //Callback function for replacing SVG color value parameters
        decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); //Image load limits (prevents image decompression bombs)

        //Load image
        std::unique_ptr<IImage> pImageData = ImageDecoders.LoadImageData(decodeParam);
        bool bEnableAssert = true;
#ifndef DUI_IMAGE_SUPPORT_LIB_PAG        
        if (pImageData == nullptr) {
            std::string fileExt = FilePathUtil::GetFileExtension(decodeParam.m_imageFilePath.ToString());
            StringUtil::MakeUpperString(fileExt);
            if (fileExt == "PAG") {
                //When PAG is not supported, suppress assertion errors
                bEnableAssert = false;
            }
        }
#endif
        if (loadParam.IsAssertEnabled() && bEnableAssert && !decodeParam.m_bLoadLimitExceeded) {
            ASSERT(pImageData != nullptr); //Assert when image loading fails (do not assert when rejected due to exceeding image load limits)
        }        
        if (pImageData == nullptr) {
            DUI_LOG_WARN(StringUtil::Printf("image \"%s\" could not be decoded (no decoder accepted its format, or the data is damaged); the control draws without it",
                                            imageFullPath.c_str()));
            //Load failed
            return nullptr;
        }

        ASSERT((pImageData->GetWidth() > 0) && (pImageData->GetHeight() > 0));
        if ((pImageData->GetWidth() <= 0) || (pImageData->GetHeight() <= 0)) {
            DUI_LOG_WARN(StringUtil::Printf("image \"%s\" decoded to an invalid size (%d x %d); the control draws without it",
                                            imageFullPath.c_str(),
                                            pImageData->GetWidth(),
                                            pImageData->GetHeight()));
            //Load failed
            return nullptr;
        }
        //Assign and add to the container (replaces the delete function)
        ASSERT(imageKey == CreateImageKey(imageFullPath, loadParam.GetSvgReplaceColors()));
        spImageData.reset(pImageData.release(), ImageManager::CallImageDataDestroy);//TODO: To be verified; there may be platform compatibility issues
        OnImageDataCreate(imageKey, spImageData, fImageSizeScale);        
    }
    if (spImageData != nullptr) {
        std::shared_ptr<ImageInfo> imageInfo(new ImageInfo, &ImageManager::CallImageInfoDestroy);
        imageInfo->SetImageKey(imageKey);
        bool bRet = imageInfo->SetImageData(loadParam, spImageData, bImageDpiScaleEnabled, nImageFileDpiScale);
        ASSERT(bRet);
        if (bRet) {
            ASSERT(loadKey == imageInfo->GetLoadKey());
            OnImageInfoCreate(imageInfo);

            if (bImageDataFromCache) {
                //If reusing ImageData from cache, remove the data from the pending deletion queue
                CancelReleaseImage(spImageData);
            }
            return imageInfo;
        }
    }
    return nullptr;
}

std::string ImageManager::CreateImageKey(const std::string& imageFullPath, const std::string& svgReplaceColors) const
{
    if (svgReplaceColors.empty()) {
        return imageFullPath;
    }
    else {
        return imageFullPath + "&" + svgReplaceColors;
    }    
}

void ImageManager::CallImageInfoDestroy(ImageInfo* pImageInfo)
{
    ImageManager& imageManager = GlobalManager::Instance().Image();
    imageManager.OnImageInfoDestroy(pImageInfo);
}

void ImageManager::CallImageDataDestroy(IImage* pImage)
{
    ImageManager& imageManager = GlobalManager::Instance().Image();
    imageManager.OnImageDataDestroy(pImage);
}

void ImageManager::OnImageInfoCreate(std::shared_ptr<ImageInfo>& pImageInfo)
{
    ASSERT(pImageInfo != nullptr);
    if (pImageInfo != nullptr) {
        std::string loadKey = pImageInfo->GetLoadKey();
        ASSERT(!loadKey.empty());
        if (!loadKey.empty()) {
            TImageInfoCacheEntry& cacheEntry = m_imageInfoMap[loadKey];
            cacheEntry.m_pImageInfo = pImageInfo;
            cacheEntry.m_pImageInfoRaw = pImageInfo.get();
#ifdef OUTPUT_IMAGE_LOG
            std::string log = "Created ImageInfo: " + loadKey + "\n";
            ::OutputDebugStringW(StringConvert::TToWString(log).c_str());
#endif
        }
    }
}

void ImageManager::OnImageInfoDestroy(ImageInfo* pImageInfo)
{
    ASSERT(ui::GlobalManager::Instance().IsInUIThread());
    ASSERT(pImageInfo != nullptr);
    if (pImageInfo != nullptr) {
        std::string loadKey = pImageInfo->GetLoadKey();
        ASSERT(!loadKey.empty());
        if (!loadKey.empty()) {            
            auto iter = m_imageInfoMap.find(loadKey);
            // Only remove the cache slot if it still points at this exact
            // ImageInfo. After RemoveAllImages or cache replacement, destroying
            // a stale retained owner must not evict the newer live entry.
            if ((iter != m_imageInfoMap.end()) &&
                (iter->second.m_pImageInfoRaw == pImageInfo)) {
                m_imageInfoMap.erase(iter);
            }
        }
        delete pImageInfo;
#ifdef OUTPUT_IMAGE_LOG
        std::string log = "Removed ImageInfo: " + loadKey + "\n";
        ::OutputDebugStringW(StringConvert::TToWString(log).c_str());
#endif
    }
}

void ImageManager::OnImageDataCreate(const std::string& imageKey, std::shared_ptr<IImage>& pImage, float fImageSizeScale)
{
    ASSERT(!imageKey.empty() && (pImage != nullptr));
    if (!imageKey.empty() && (pImage != nullptr)) {
        m_imageDataMap[imageKey] = TImageData(pImage, fImageSizeScale);
#ifdef OUTPUT_IMAGE_LOG
        std::string log = "Created ImageData: " + imageKey + "\n";
        ::OutputDebugStringW(StringConvert::TToWString(log).c_str());
#endif
    }
}

void ImageManager::OnImageDataDestroy(IImage* pImage)
{
    ASSERT(ui::GlobalManager::Instance().IsInUIThread());
    ASSERT(pImage != nullptr);
    if (pImage != nullptr) {
        auto iter = m_imageDataMap.begin();
        while (iter != m_imageDataMap.end()) {
            if (iter->second.m_pImage.expired()) {
#ifdef OUTPUT_IMAGE_LOG
                std::string log = "Removed ImageData: " + iter->first + "\n";
                ::OutputDebugStringW(StringConvert::TToWString(log).c_str());
#endif
                iter = m_imageDataMap.erase(iter);
            }
            else {
                ++iter;
            }
        }
        delete pImage;
    }
}

void ImageManager::RemoveAllImages()
{
    m_imageDataMap.clear();
    m_delayReleaseImageMap.clear();
    m_delayReleaseImageTimeMap.clear();
    m_imageInfoMap.clear();
}

/** Wait time for deferred image release (seconds): timed from the last release request; image data is actually released only on expiry
*   Note: This delay is required by the application to avoid repeatedly releasing and reloading image resources when images switch quickly between cells in virtual lists and similar scenarios
*/
constexpr int32_t kImageReleaseDelaySeconds = 30;

/** Margin reserved for timer precision when posting a deferred release task (milliseconds): ensures data has expired when the task runs
*/
constexpr int32_t kImageReleaseTimerMarginMs = 50;

void ImageManager::ReleaseImage(const std::shared_ptr<IImage>& pImageData, const std::string& imageFullPath)
{
    //Remove the element from the queue first: ensure only one entry per image exists and refresh its release time (restart the timer)
    CancelReleaseImage(pImageData);

    //A callback can be used to avoid placing it into the deferred release queue
    if (m_releaseImageCallback != nullptr) {
        bool bAllowRelease = m_releaseImageCallback(pImageData, imageFullPath);
        if (!bAllowRelease) {
            return;
        }
    }

    if (pImageData != nullptr) {
        TReleaseImageData imageData;
        imageData.m_pImage = pImageData;
        imageData.m_releaseTime = std::chrono::steady_clock::now();
        const std::chrono::steady_clock::time_point expireTime =
            imageData.m_releaseTime + std::chrono::seconds(kImageReleaseDelaySeconds);
        m_delayReleaseImageMap.emplace(pImageData.get(), std::move(imageData));
        m_delayReleaseImageTimeMap.emplace(expireTime, pImageData.get());
    }

    //Post a deferred release task only once when there are no pending tasks:
    //Data added later expires no earlier than the currently scheduled processing time, so no duplicate posting is needed
    if (!m_bReleaseImageTaskPosted) {
        PostDelayReleaseImageTask();
    }
}

void ImageManager::CancelReleaseImage(const std::shared_ptr<IImage>& pImageData)
{
    if (pImageData == nullptr) {
        return;
    }
    auto iter = m_delayReleaseImageMap.find(pImageData.get());
    if (iter == m_delayReleaseImageMap.end()) {
        return;
    }
    //Remove the corresponding data from the time index
    const std::chrono::steady_clock::time_point expireTime =
        iter->second.m_releaseTime + std::chrono::seconds(kImageReleaseDelaySeconds);
    auto timeRange = m_delayReleaseImageTimeMap.equal_range(expireTime);
    for (auto timeIter = timeRange.first; timeIter != timeRange.second; ++timeIter) {
        if (timeIter->second == pImageData.get()) {
            m_delayReleaseImageTimeMap.erase(timeIter);
            break;
        }
    }
    m_delayReleaseImageMap.erase(iter);
}

void ImageManager::ProcessDelayReleaseImage()
{
    GlobalManager::Instance().AssertUIThread();
    m_bReleaseImageTaskPosted = false;

    //Release all expired image data in chronological order
    const auto nowTime = std::chrono::steady_clock::now();
    auto iter = m_delayReleaseImageTimeMap.begin();
    while ((iter != m_delayReleaseImageTimeMap.end()) && (iter->first <= nowTime)) {
        IImage* pImageKey = iter->second;
        iter = m_delayReleaseImageTimeMap.erase(iter);
        //Remove from the main table: after the last reference is released, the image data is truly destroyed
        m_delayReleaseImageMap.erase(pImageKey);
    }

    //When more data awaits release, schedule the next processing at the earliest expiry time
    if (!m_delayReleaseImageTimeMap.empty()) {
        PostDelayReleaseImageTask();
    }
}

void ImageManager::PostDelayReleaseImageTask()
{
    if (m_bReleaseImageTaskPosted || m_delayReleaseImageTimeMap.empty()) {
        return;
    }
    // Unit tests and headless startup may use the image manager without a UI
    // thread; deferred release is optional in that case and must not assert.
    if (!GlobalManager::Instance().Thread().HasThread(ui::kThreadUI)) {
        return;
    }
    m_bReleaseImageTaskPosted = true;

    const auto nowTime = std::chrono::steady_clock::now();
    const std::chrono::steady_clock::time_point expireTime = m_delayReleaseImageTimeMap.begin()->first;
    int64_t nDelayMs = 0;
    if (expireTime > nowTime) {
        nDelayMs = std::chrono::duration_cast<std::chrono::milliseconds>(expireTime - nowTime).count();
    }
    nDelayMs += kImageReleaseTimerMarginMs;
    if (nDelayMs > INT32_MAX) {
        nDelayMs = INT32_MAX;
    }

    auto delayReleaseImage = []() {
        ImageManager& imageManager = GlobalManager::Instance().Image();
        imageManager.ProcessDelayReleaseImage();
    };
    size_t nTaskId = GlobalManager::Instance().Thread().PostDelayedTask(ui::kThreadUI, delayReleaseImage, (int32_t)nDelayMs);
    if (nTaskId == 0) {
        //Task post failed: reset state to avoid no longer posting deferred release tasks
        m_bReleaseImageTaskPosted = false;
    }
}

void ImageManager::SetReleaseImageCallback(ReleaseImageCallback callback)
{
    m_releaseImageCallback = callback;
}

void ImageManager::SetAutoMatchScaleImage(bool bAutoMatchScaleImage)
{
    m_bAutoMatchScaleImage = bAutoMatchScaleImage;
}

bool ImageManager::IsAutoMatchScaleImage() const
{
    return m_bAutoMatchScaleImage;
}

void ImageManager::SetImageAsyncLoad(bool bImageAsyncLoad)
{
    m_bImageAsyncLoad = bImageAsyncLoad;
}

bool ImageManager::IsImageAsyncLoad() const
{
    return m_bImageAsyncLoad;
}

bool ImageManager::GetDpiScaleImageFullPath(uint32_t dpiScale,
                                            bool bIsMemoryArchive,
                                            const std::string& imageFullPath,
                                            std::string& dpiImageFullPath,
                                            uint32_t& nImageFileDpiScale) const
{
    nImageFileDpiScale = 0;
    if (FindDpiScaleImageFullPath(dpiScale, bIsMemoryArchive, imageFullPath, dpiImageFullPath)) {
        nImageFileDpiScale = dpiScale;
        return true;
    }
    dpiImageFullPath.clear();
    if (!IsAutoMatchScaleImage() || (dpiScale < 115)) {
        //Smart matching disabled, or the current DPI needs no smart scale matching
        return false;
    }

    std::string dpiFullPath;
    std::vector<uint32_t> allScales = {125, 150, 175, 200, 225, 250, 300};
    std::vector<std::pair<uint32_t, std::string>> allDpiImagePath;
    for (auto scale : allScales) {
        if (FindDpiScaleImageFullPath(scale, bIsMemoryArchive, imageFullPath, dpiFullPath)) {
            allDpiImagePath.push_back({ scale, dpiFullPath });
        }
    }

    dpiImageFullPath.clear();
    size_t nCount = allDpiImagePath.size();
    for (size_t index = 0; index < nCount; ++index) {
        uint32_t nScale = allDpiImagePath[index].first;
        const std::string& sPath = allDpiImagePath[index].second;
        if (nScale > dpiScale) {
            if (index == 0) {
                //First
                dpiImageFullPath = sPath;
                nImageFileDpiScale = nScale;
                break;
            }
            else {
                //Between two, choose the closest one
                uint32_t nLastScale = allDpiImagePath[index - 1].first;
                ASSERT(nLastScale <= dpiScale);
                float diffScaleLast = ((float)dpiScale - (float)nLastScale) / (float)nLastScale;
                float diffScale = ((float)nScale - (float)dpiScale) / (float)nScale;
                if (diffScaleLast < diffScale) {
                    dpiImageFullPath = allDpiImagePath[index - 1].second;
                    nImageFileDpiScale = allDpiImagePath[index - 1].first;
                }
                else {
                    dpiImageFullPath = sPath;
                    nImageFileDpiScale = nScale;
                }
                break;
            }
        }
        else if (index == (nCount - 1)) {
            //Last
            dpiImageFullPath = sPath;
            nImageFileDpiScale = nScale;
        }
    }
    return !dpiImageFullPath.empty();
}

bool ImageManager::FindDpiScaleImageFullPath(uint32_t dpiScale,
                                             bool bIsMemoryArchive,
                                             const std::string& imageFullPath,
                                             std::string& dpiImageFullPath) const
{
    dpiImageFullPath.clear();
    if ((dpiScale == 100) || (dpiScale == 0)) {
        //Current DPI needs no scaling
        return false;
    }
    dpiImageFullPath = GetDpiScaledPath(dpiScale, imageFullPath);
    if (dpiImageFullPath.empty()) {
        return false;
    }

    bool bExists = false;
    if (bIsMemoryArchive) {
        bExists = GlobalManager::Instance().MemoryResources().IsDataExist(FilePath(dpiImageFullPath));
    }
    else {
        bExists = FilePath(dpiImageFullPath).IsExistsPath();
    }
    if (!bExists) {
        dpiImageFullPath.clear();
    }
    return bExists;
}

std::string ImageManager::GetDpiScaledPath(uint32_t dpiScale, const std::string& imageFullPath) const
{
    std::string strPathDir;
    std::string strPathFileName;
    std::vector<std::string> strPathList = StringUtil::Split(imageFullPath, "\\");
    for (auto it = strPathList.begin(); it != strPathList.end(); ++it) {
        auto itTemp = it;
        if (++itTemp == strPathList.end()) {
            strPathFileName = *it;
        }
        else {
            strPathDir += *it + "\\";
        }
    }

    size_t iPointPos = strPathFileName.rfind('.');
    ASSERT(iPointPos != std::string::npos);
    if (iPointPos == std::string::npos) {
        return std::string();
    }
    std::string strFileExtension = strPathFileName.substr(iPointPos, strPathFileName.size() - iPointPos);
    std::string strFile = strPathFileName.substr(0, iPointPos);
    //Return the image for the specified DPI; e.g. for DPI scale 120% (enlarged to 120%), "image.png" corresponds to "image@120.png"
    strPathFileName = StringUtil::Printf("%s%s%d%s", strFile.c_str(), "@", dpiScale, strFileExtension.c_str());
    std::string strNewFilePath = strPathDir + strPathFileName;
    return strNewFilePath;
}

void ImageManager::AddDelayPaintData(Control* pControl, Image* pImage, const std::string& imageKey)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT((pControl != nullptr) && (pImage != nullptr) && !imageKey.empty());
    if ((pControl == nullptr) || (pImage == nullptr) || imageKey.empty()) {
        return;
    }
    //An Image resource keeps only one record: deduplicate in O(1) via index (update data on duplicate add and move to the tail to preserve order)
    auto imageIter = m_delayPaintImageMap.find(pImage);
    if (imageIter != m_delayPaintImageMap.end()) {
        EraseDelayPaintImage(imageIter->second);
    }

    TImageDelayPaintData delayPaint;
    delayPaint.m_pControl = pControl;
    delayPaint.m_pImage = pImage;
    delayPaint.m_pImageRaw = pImage;
    delayPaint.m_imageKey = imageKey;
    m_delayPaintImageList.push_back(std::move(delayPaint));
    m_delayPaintImageMap.emplace(pImage, std::prev(m_delayPaintImageList.end()));
}

void ImageManager::RemoveDelayPaintData(Control* pControl)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    auto iter = m_delayPaintImageList.begin();
    while (iter != m_delayPaintImageList.end()) {
        if ((iter->m_pControl == pControl) || (iter->m_pControl == nullptr)) {
            auto eraseIter = iter;
            ++iter;
            EraseDelayPaintImage(eraseIter);
        }
        else {
            ++iter;
        }
    }
}

void ImageManager::RemoveDelayPaintData(Image* pImage)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT((pImage != nullptr));
    if (pImage == nullptr) {
        return;
    }
    //Remove in O(1) via index
    auto imageIter = m_delayPaintImageMap.find(pImage);
    if (imageIter != m_delayPaintImageMap.end()) {
        EraseDelayPaintImage(imageIter->second);
    }
}

void ImageManager::DelayPaintImage(const std::string& imageKey)
{
    GlobalManager::Instance().AssertUIThread();
    ASSERT(!imageKey.empty());
    if (imageKey.empty()) {
        return;
    }
    auto iter = m_delayPaintImageList.begin();
    while (iter != m_delayPaintImageList.end()) {
        if ((iter->m_pControl == nullptr) || (iter->m_pImage == nullptr) || (iter->m_imageKey == imageKey)) {
            ControlPtrT<Image> pImage = iter->m_pImage;
            auto eraseIter = iter;
            ++iter;
            EraseDelayPaintImage(eraseIter);
            if (pImage != nullptr) {
                pImage->RedrawImage();
            }
        }
        else {
            ++iter;
        }
    }
}

void ImageManager::EraseDelayPaintImage(std::list<TImageDelayPaintData>::iterator iter)
{
    ASSERT(iter != m_delayPaintImageList.end());
    if (iter == m_delayPaintImageList.end()) {
        return;
    }
    const Image* pImageRaw = iter->m_pImageRaw;
    //Remove the index first (iterators remain valid), then remove the data from the list
    auto imageIter = m_delayPaintImageMap.find(const_cast<Image*>(pImageRaw));
    if ((imageIter != m_delayPaintImageMap.end()) && (imageIter->second == iter)) {
        m_delayPaintImageMap.erase(imageIter);
    }
    m_delayPaintImageList.erase(iter);
}

} //namespace ui

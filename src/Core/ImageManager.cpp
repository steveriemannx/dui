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
        std::shared_ptr<ImageInfo> spImageInfo = iter->second.lock();
        if (spImageInfo != nullptr) {
            //从缓存中，找到有效图片资源，直接返回
            bImageDataFromCache = true;
            return spImageInfo;
        }
    }

    //重新加载资源
    const ImageLoadPath& imageLoadPath = loadParam.GetImageLoadPath();
    std::string imageFullPath = imageLoadPath.m_imageFullPath.ToString();   //图片的路径（本地路径或者压缩包内相对路径）
    uint32_t nImageFileDpiScale = 100;                                  //原始图片，未经DPI缩放时，DPI缩放比例是100
    const bool isMemoryArchive = GlobalManager::Instance().MemoryResources().IsOpen();
    const bool bImageDpiScaleEnabled = loadParam.IsImageDpiScaleEnabled();//图片属性：load_scale="false"，只使用原图，不需要缩放
    if (bImageDpiScaleEnabled && 
        ((imageLoadPath.m_pathType == ImageLoadPathType::kLocalResPath) ||
         (imageLoadPath.m_pathType == ImageLoadPathType::kZipResPath))) {
        //只有在资源目录下的文件，才执行查找适配DPI图片的功能
        std::string dpiImageFullPath;
        uint32_t dpiImageDpiScale = nImageFileDpiScale;
        if (GetDpiScaleImageFullPath(loadParam.GetLoadDpiScale(), isMemoryArchive, imageFullPath, dpiImageFullPath, dpiImageDpiScale)) {
            //标记DPI自适应图片属性，如果路径不同，说明已经选择了对应DPI下的文件            
            ASSERT((dpiImageDpiScale != 0) && !dpiImageFullPath.empty());
            if ((dpiImageDpiScale != 0) && !dpiImageFullPath.empty()) {
                imageFullPath = dpiImageFullPath;
                nImageFileDpiScale = dpiImageDpiScale;
                ASSERT(!imageFullPath.empty());
            }
        }
    }

    float fImageSizeScale = 1.0f;
    //计算设置的比例, 影响加载的缩放百分比（通过width='300'或者width='300%'这种形式设置的图片属性）
    const bool bHasFixedSize = loadParam.HasImageFixedSize();
    if (bImageDpiScaleEnabled && !bHasFixedSize) {
        //加载的比例（按相对原图来计算，确保各个DPI适配图的显示效果相同）
        //1.如果图片宽高用于评估显示空间的大小：必须按照DPI缩放比来缩放，这样才能在不同DPI下界面显示效果相同
        //2.如果不需要用图片的宽度和高度评估显示空间大小，那么这个加载比例只影响图片显示效果，不影响布局
        //3.如果设置了图片的width或者height属性，只使用原图，不需要缩放（因为加载后要执行缩放操作）
        fImageSizeScale = static_cast<float>(loadParam.GetLoadDpiScale()) / static_cast<float>(nImageFileDpiScale);
    }

    std::shared_ptr<IImage> spImageData;
    //查询缓存，如果缓存存在，则可共享图片资源，无需重复加载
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
                //在动态切换DPI后，比例会发生变化，需要重新加载，不可共享原来加载的图片
                m_imageDataMap.erase(iterImageData);
                spImageData.reset();
            }
        }
    }
    bImageDataFromCache = spImageData != nullptr ? true : false; //标记是否从缓存中获取的ImageData共享图片资源
    if (spImageData == nullptr) {
        //从内存数据加载图片
        ImageDecoderFactory& ImageDecoders = GlobalManager::Instance().ImageDecoders();
        std::vector<uint8_t> fileData;
        std::vector<uint8_t> fileHeaderData;
        if (imageLoadPath.m_pathType != ImageLoadPathType::kVirtualPath) {
            //实体图片文件，必须有图片数据用于解码图片
            FilePath imageFilePath(imageFullPath);
            if (isMemoryArchive && !imageFilePath.IsAbsolutePath()) {
                GlobalManager::Instance().MemoryResources().GetData(imageFilePath, fileData);
                if (fileData.empty()) {
                    DUI_LOG_WARN(StringUtil::Printf("image \"%s\" is not in the embedded resources; the control draws without it",
                                                    imageFullPath.c_str()));
                    //加载失败
                    return nullptr;
                }
            }
            else {
                bool bReadFileData = true;//是否读取完整文件内容到内存（默认将图片文件的数据全部读取到内存，然后再加载并解码图片数据）
                if (imageLoadPath.m_pathType == ImageLoadPathType::kLocalPath) {
                    //本地文件（非程序的resources目录，可能存在较大的文件，比如几MB或者更大的文件）
                    uint64_t nFileSize = imageFilePath.GetFileSize();
                    if (nFileSize > 128 * 1024) {//128KB
                        //大文件
                        bReadFileData = false;
                    }
                }
                if (bReadFileData) {
                    //小文件/程序的resources目录文件等，读取文件全部数据
                    FileUtil::ReadFileData(imageFilePath, fileData);
                    if (loadParam.IsAssertEnabled()) {
                        ASSERT(!fileData.empty());
                    }                    
                    if (fileData.empty()) {
                        DUI_LOG_WARN(StringUtil::Printf("image file \"%s\" could not be read; the control draws without the image",
                                                        imageFilePath.ToString().c_str()));
                        //加载失败
                        return nullptr;
                    }
                }
                else {
                    //大文件，只读取文件头的部分数据，用作签名校验(读取4KB数据)
                    FileUtil::ReadFileHeaderData(imageFilePath, 4 * 1024, fileHeaderData);
                    if (loadParam.IsAssertEnabled()) {
                        ASSERT(!fileHeaderData.empty());
                    }
                    if (fileHeaderData.empty()) {
                        DUI_LOG_WARN(StringUtil::Printf("image file \"%s\" could not be read (its header is missing); the control draws without the image",
                                                        imageFilePath.ToString().c_str()));
                        //加载失败
                        return nullptr;
                    }
                }
            }           
        }
        ImageDecodeParam decodeParam;
        decodeParam.m_imageFilePath = imageFullPath;//前面的流程，当是本地文件时，已经确保文件存在
        if (!fileData.empty()) {
            decodeParam.m_pFileData = std::make_shared<std::vector<uint8_t>>();
            decodeParam.m_pFileData->swap(fileData);
        }
        else if (!fileHeaderData.empty()) {
            decodeParam.m_fileHeaderData.swap(fileHeaderData);
        }
        if (nImageFileDpiScale == 100) {//针对DPI自适应的原图，不开启该项优化，避免计算原图大小时出现异常
            decodeParam.m_rcMaxDestRectSize = loadParam.GetMaxDestRectSize();
        }
        decodeParam.m_fImageSizeScale = fImageSizeScale;

        decodeParam.m_bAsyncDecode = loadParam.IsAsyncDecodeEnabled();    //是否支持多线程图片解码 
        decodeParam.m_bIconAsAnimation = loadParam.IsIconAsAnimation();   //ICO格式相关参数
        decodeParam.m_nIconSize = loadParam.GetIconSize();                //ICO格式相关参数
        decodeParam.m_nIconFrameDelayMs = loadParam.GetIconFrameDelayMs();//ICO格式相关参数
        decodeParam.m_fPagMaxFrameRate = loadParam.GetPagMaxFrameRate();  //PAG格式相关参数
        decodeParam.m_bLoadAllFrames = true; //所有多帧图片相关参数
        decodeParam.m_bAssertEnabled = loadParam.IsAssertEnabled();       //加载图片失败时是否允许断言（一般只影响图片数据错误导致的问题）
        decodeParam.m_svgReplaceColors = loadParam.GetSvgReplaceColors(); //SVG格式的颜色替换参数(支持将颜色A替换为颜色B，从而避免每个颜色主题下，都要单独配置一个svg文件，现在只要一个svg就够了)
        decodeParam.m_svgReplaceColorCallback = svgReplaceColorCallback;  //用于替换SVG格式颜色值参数的回调函数
        decodeParam.m_loadLimits = GlobalManager::Instance().GetImageLoadLimits(); //图片加载限制（防止图片解压炸弹）

        //加载图片     
        std::unique_ptr<IImage> pImageData = ImageDecoders.LoadImageData(decodeParam);
        bool bEnableAssert = true;
#ifndef DUI_IMAGE_SUPPORT_LIB_PAG        
        if (pImageData == nullptr) {
            std::string fileExt = FilePathUtil::GetFileExtension(decodeParam.m_imageFilePath.ToString());
            StringUtil::MakeUpperString(fileExt);
            if (fileExt == "PAG") {
                //当不支持PAG时，禁止断言报错
                bEnableAssert = false;
            }
        }
#endif
        if (loadParam.IsAssertEnabled() && bEnableAssert && !decodeParam.m_bLoadLimitExceeded) {
            ASSERT(pImageData != nullptr); //图片加载失败时，断言（因超过图片加载限制被拒绝时不断言）
        }        
        if (pImageData == nullptr) {
            DUI_LOG_WARN(StringUtil::Printf("image \"%s\" could not be decoded (no decoder accepted its format, or the data is damaged); the control draws without it",
                                            imageFullPath.c_str()));
            //加载失败
            return nullptr;
        }

        ASSERT((pImageData->GetWidth() > 0) && (pImageData->GetHeight() > 0));
        if ((pImageData->GetWidth() <= 0) || (pImageData->GetHeight() <= 0)) {
            DUI_LOG_WARN(StringUtil::Printf("image \"%s\" decoded to an invalid size (%d x %d); the control draws without it",
                                            imageFullPath.c_str(),
                                            pImageData->GetWidth(),
                                            pImageData->GetHeight()));
            //加载失败
            return nullptr;
        }
        //赋值, 添加到容器(替换删除函数)
        ASSERT(imageKey == CreateImageKey(imageFullPath, loadParam.GetSvgReplaceColors()));
        spImageData.reset(pImageData.release(), ImageManager::CallImageDataDestroy);//TODO：待验证，或许有平台兼容性问题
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
                //如果是重用缓存中的ImageData数据，需要移除待删除队列的数据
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
            m_imageInfoMap[loadKey] = pImageInfo;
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
            if (iter != m_imageInfoMap.end()) {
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

/** 延迟释放图片的等待时间(秒)：从最后一次释放请求开始计时，到期后才真正释放图片数据
*   说明：该延迟是业务需要，用于虚表等场景下图片在格子间快速切换时，避免图片资源被反复释放后重新加载
*/
constexpr int32_t kImageReleaseDelaySeconds = 30;

/** 投递延迟释放任务时，为定时器精度预留的余量(毫秒)：确保任务执行时数据已经到期
*/
constexpr int32_t kImageReleaseTimerMarginMs = 50;

void ImageManager::ReleaseImage(const std::shared_ptr<IImage>& pImageData, const std::string& imageFullPath)
{
    //先移除队列中的元素：确保同一张图片在队列中只有一条数据，并刷新其释放时间(重新开始计时)
    CancelReleaseImage(pImageData);

    //通过回调函数，可以避免放入延迟释放队列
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

    //只在没有待处理任务时投递一次延迟释放任务：
    //后续加入的数据的到期时间一定不早于当前已安排的处理时间，因此无需重复投递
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
    //从时间索引中移除对应的数据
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

    //按时间顺序释放所有已经超时的图片数据
    const auto nowTime = std::chrono::steady_clock::now();
    auto iter = m_delayReleaseImageTimeMap.begin();
    while ((iter != m_delayReleaseImageTimeMap.end()) && (iter->first <= nowTime)) {
        IImage* pImageKey = iter->second;
        iter = m_delayReleaseImageTimeMap.erase(iter);
        //从主表中移除：最后一个引用释放后，图片数据被真正销毁
        m_delayReleaseImageMap.erase(pImageKey);
    }

    //还有待释放的数据时，按最早的超时时间继续安排下一次处理
    if (!m_delayReleaseImageTimeMap.empty()) {
        PostDelayReleaseImageTask();
    }
}

void ImageManager::PostDelayReleaseImageTask()
{
    if (m_bReleaseImageTaskPosted || m_delayReleaseImageTimeMap.empty()) {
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
        //任务投递失败：重置状态，避免后续不再投递延迟释放任务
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
        //智能匹配功能关闭, 或当前DPI无需智能匹配缩放百分比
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
                //第一个
                dpiImageFullPath = sPath;
                nImageFileDpiScale = nScale;
                break;
            }
            else {
                //在两个中间, 选一个最接近的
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
            //最后一个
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
        //当前DPI无需缩放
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
    //返回指定DPI下的图片，举例DPI缩放百分比为120（即放大到120%）的图片："image.png" 对应于 "image@120.png"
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
    //一个Image资源，只保留一条记录：通过索引O(1)去重(重复添加时更新数据，并移到队尾保持原有顺序)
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
    //通过索引O(1)移除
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
    //先移除索引(此时迭代器仍然有效)，再从列表中移除数据
    auto imageIter = m_delayPaintImageMap.find(const_cast<Image*>(pImageRaw));
    if ((imageIter != m_delayPaintImageMap.end()) && (imageIter->second == iter)) {
        m_delayPaintImageMap.erase(imageIter);
    }
    m_delayPaintImageList.erase(iter);
}

} //namespace ui

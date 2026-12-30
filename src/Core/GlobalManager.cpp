#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/LogUtil.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Core/Box.h"

//The render engine
#include "dui/RenderSkia/RenderFactory_Skia.h"

//Image decode interfaces
#include "dui/Image/ImageDecoder_ICO.h"
#include "dui/Image/ImageDecoder_Icon.h"
#include "dui/Image/ImageDecoder_GIF.h"
#include "dui/Image/ImageDecoder_PNG.h"
#include "dui/Image/ImageDecoder_PAG.h"
#include "dui/Image/ImageDecoder_SVG.h"
#include "dui/Image/ImageDecoder_WEBP.h"
#include "dui/Image/ImageDecoder_JPEG.h"
#include "dui/Image/ImageDecoder_LOTTIE.h"
#include "dui/Image/ImageDecoder_Common.h"

#if defined (DUI_BUILD_FOR_WIN)
    //Standard controls such as ToolTip/date time require initializing commctrl
    #include <commctrl.h>
    #include <Objbase.h>
#endif

#include <filesystem>

namespace ui
{
/** Determine whether the value is an internal thread identifier
*/
static bool IsInnerThreadIdentifier(int32_t nThreadIdentifier)
{
    return (nThreadIdentifier == ui::kThreadWorker)  ||
           (nThreadIdentifier == ui::kThreadNetwork) ||
           (nThreadIdentifier == ui::kThreadImage1)  ||
           (nThreadIdentifier == ui::kThreadImage2)  ||
           (nThreadIdentifier == ui::kThreadImage3)  ||
           (nThreadIdentifier == ui::kThreadImage4);
}

/** Calculate the default number of image decoding threads (based on CPU cores: cores/2-1, clamped to 2-4)
*/
static int32_t GetDefaultImageDecodeThreadCount()
{
    const uint32_t nCpuCores = std::thread::hardware_concurrency();
    if (nCpuCores == 0) {
        return kMinImageDecodeThreadCount;
    }
    int32_t nThreadCount = (int32_t)(nCpuCores / 2) - 1;
    if (nThreadCount < kMinImageDecodeThreadCount) {
        nThreadCount = kMinImageDecodeThreadCount;
    }
    if (nThreadCount > kMaxImageDecodeThreadCount) {
        nThreadCount = kMaxImageDecodeThreadCount;
    }
    return nThreadCount;
}

/** The worker thread inside the library
*/
class UiWorkerThread : public ui::FrameworkThread
{
public:
    struct Param
    {
        std::string name;
        int32_t nIdentifier;
    };
public:
    UiWorkerThread(const std::string& threadName, int32_t nThreadIdentifier):
        FrameworkThread(threadName, nThreadIdentifier)
    { }
    virtual ~UiWorkerThread() override {}

private:
    /** Initialization before running, called before entering the message loop
    */
    virtual void OnInit() override
    {
#if defined (DUI_BUILD_FOR_WIN)
        HRESULT hr = ::CoInitialize(nullptr);
        ASSERT_UNUSED_VARIABLE((hr == S_OK) || (hr == S_FALSE));
#endif
    }

    /** Cleanup on exit, called after the message loop exits
    */
    virtual void OnCleanup() override
    {
#if defined (DUI_BUILD_FOR_WIN)
        ::CoUninitialize();
#endif
    }
};

GlobalManager::GlobalManager():
    m_platformData(nullptr),
    m_bGlobalRenderBackendEnabled(false),
    m_globalRenderBackendType(RenderBackendType::kRaster_BackendType),
    m_globalMsaaSampleCount(0),
    m_bGlobalDisableVsync(kDefaultDisableVsync),
    m_bAnimationEnabled(true)
{
    // Default number of image decoding threads (based on CPU cores)
    m_nImageDecodeThreadCount = GetDefaultImageDecodeThreadCount();
}

GlobalManager::~GlobalManager()
{
}

GlobalManager& GlobalManager::Instance()
{
    static GlobalManager self;
    return self;
}

FilePath GlobalManager::GetDefaultResourcePath(bool bMacOsAppBundle)
{
    ui::FilePath resourcePath;
#ifdef DUI_BUILD_FOR_MACOS
    //On the MacOS platform, prefer to use the resource directory of the bundle
    if (bMacOsAppBundle) {
        resourcePath = ui::FilePathUtil::GetBundleResourcesPath();
        if (!resourcePath.IsEmpty()) {
            resourcePath.NormalizeDirectoryPath();
            resourcePath += "dui/";
            if (!resourcePath.IsExistsDirectory()) {
                resourcePath.Clear();
            }
        }
    }
#else
    UNUSED_VARIABLE(bMacOsAppBundle);
#endif
    if (resourcePath.IsEmpty()) {
        resourcePath = ui::FilePathUtil::GetCurrentModuleDirectory();
        resourcePath += "resources/";
    }
    resourcePath.NormalizeDirectoryPath();
    return resourcePath;
}

FilePath GlobalManager::GetResourceRootPath(bool bMacOsAppBundle)
{
    return GetDefaultResourcePath(bMacOsAppBundle);
}

FilePath GlobalManager::GetResourceZipPath(bool bMacOsAppBundle)
{
    FilePath resourcePath;

#ifdef DUI_BUILD_FOR_MACOS
    if (bMacOsAppBundle) {
        // Bundle layout: <App>.app/Contents/Resources/dui/resources.zip
        FilePath bundleResourcePath = FilePathUtil::GetBundleResourcesPath();
        if (!bundleResourcePath.IsEmpty()) {
            bundleResourcePath.NormalizeDirectoryPath();
            bundleResourcePath += "dui/";
            bundleResourcePath += "resources.zip";
            if (bundleResourcePath.IsExistsFile()) {
                bundleResourcePath.NormalizeFilePath();
                resourcePath = bundleResourcePath;
            }
        }
    }
#else
    UNUSED_VARIABLE(bMacOsAppBundle);
#endif

    if (resourcePath.IsEmpty()) {
        resourcePath = FilePathUtil::GetCurrentModuleDirectory();
        resourcePath += "resources.zip";
        resourcePath.NormalizeFilePath();
    }
    return resourcePath;
}

bool GlobalManager::Startup(const ResourceParam& resParam,
                            DpiInitParam dpiInitParam,
                            const CreateControlCallback& callback)
{
    //No assert that startup has not run yet: calling Startup twice is an error the
    //caller is expected to be able to detect, and the check below reports it.
    if (m_renderFactory != nullptr) {
        return false;
    }
    //Initialize COM/OLE
#if defined (DUI_BUILD_FOR_WIN)
    HRESULT hr = ::CoInitialize(nullptr);
    ASSERT_UNUSED_VARIABLE((hr == S_OK) || (hr == S_FALSE));

    hr = ::OleInitialize(nullptr);
    ASSERT_UNUSED_VARIABLE((hr == S_OK) || (hr == S_FALSE));

    //Init Windows Common Controls (for the ToolTip control)
    ::InitCommonControls();
#endif

    //Record the current thread ID
    m_dwUiThreadId = std::this_thread::get_id();

    //Initialize the DPI awareness mode and the DPI value
    DpiManager& dpiManager = Dpi();
    dpiManager.InitDpiAwareness(dpiInitParam);

    //Initialize the image format decoders
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_SVG>());
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_PNG>());
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_GIF>());

#ifdef DUI_IMAGE_SUPPORT_JPEG_TURBO
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_JPEG>());
#endif

    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_WEBP>());
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_ICO>());
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_Icon>());
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_LOTTIE>());

#ifdef DUI_IMAGE_SUPPORT_LIB_PAG
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_PAG>());
#endif

    //The common decoder, placed last
    m_imageDecoderFactory.AddImageDecoder(std::make_shared<ImageDecoder_Common>());
    

    //Initialize the timer manager
    m_timerManager.Initialize(m_platformData);

    //The Skia render engine implementation
    m_renderFactory = std::make_unique<RenderFactory_Skia>();    

    if (m_renderFactory == nullptr) {
        return false;
    }

    //Save the callback function. Legacy callbacks return an owning raw pointer
    //which is adopted immediately into an owning callback adapter.
    if (callback != nullptr) {
        m_pfnCreateControlCallbackList.push_back(
            [callback](const std::string& strControlName) -> std::unique_ptr<Control> {
                return std::unique_ptr<Control>(callback(strControlName));
            });
    }

    //Initialize the thread pool
    if (!StartInnerThread(ThreadIdentifier::kThreadWorker)) {
        //Startup() returns false here, and a caller that ignores the result runs with
        //no worker or image-decode threads at all
        DUI_LOG_ERROR("the internal worker threads could not be started; startup failed");
        Shutdown();
        return false;
    }
    // Start image decoding threads (count is configurable; defaults to a value based on CPU cores)
    for (int32_t nIndex = 0; nIndex < m_nImageDecodeThreadCount; ++nIndex) {
        if (!StartInnerThread((int32_t)ThreadIdentifier::kThreadImage1 + nIndex)) {
            DUI_LOG_ERROR("the image decode threads could not be started; startup failed");
            Shutdown();
            return false;
        }
    }

    //Load the resources
    if (!ReloadResource(resParam, false)) {
        Shutdown();
        return false;
    }
    return true;
}

void GlobalManager::Shutdown()
{
    //Stop the thread pool
    for (std::shared_ptr<FrameworkThread> pThread: m_threadList) {
        if (pThread != nullptr) {
            pThread->Stop();
        }
    }
    m_threadList.clear();

    m_threadManager.Clear();
    m_timerManager.Clear();
    m_imageDecoderFactory.Clear();
    m_colorManager.Clear();    
    m_fontManager.RemoveAllFonts();
    m_fontManager.RemoveAllFontFiles();
    m_imageManager.RemoveAllImages();
    m_memoryResourceManager.Close();
    m_langManager.ClearStringTable();
    m_windowManager.Clear();
    m_themeManager.Clear();
    
    m_renderFactory.reset();
    m_renderFactory = nullptr;
    m_dpiManager.Reset();
    m_pfnCreateControlCallbackList.clear();
    m_globalClass.clear();
    m_aliasMap.clear();
    m_defineMap.clear();
    m_dwUiThreadId = std::thread::id();
    m_resourcePath.Clear();
    m_languagePath.Clear();
    m_fontFilePath.Clear();
    m_builderMap.clear();
    m_platformData = nullptr;

    //Execute the functions that clean up resources on exit
    for (std::function<void()> atExitFunction : m_atExitFunctions) {
        if (atExitFunction != nullptr) {
            atExitFunction();
        }
    }
    m_atExitFunctions.clear();

#if defined (DUI_BUILD_FOR_WIN)
    ::CoUninitialize();
    ::OleUninitialize();
#endif
}

bool GlobalManager::StopInnerThread(int32_t nThreadIdentifier)
{
    AssertUIThread();
    if (!IsInnerThreadIdentifier(nThreadIdentifier)) {
        return false;
    }
    bool bRet = false;
    for (auto iter = m_threadList.begin(); iter != m_threadList.end(); ++iter) {
        auto pThread = *iter;
        if ((pThread != nullptr) && (nThreadIdentifier == pThread->GetThreadIdentifier())) {
            m_threadList.erase(iter);
            pThread->Stop();
            bRet = true;
            break;
        }
    }
    return bRet;
}

bool GlobalManager::StartInnerThread(int32_t nThreadIdentifier)
{
    AssertUIThread();
    if (!IsInnerThreadIdentifier(nThreadIdentifier)) {
        return false;
    }
    bool bRet = false;
    for (auto iter = m_threadList.begin(); iter != m_threadList.end(); ++iter) {
        auto pThread = *iter;
        if ((pThread != nullptr) && (nThreadIdentifier == pThread->GetThreadIdentifier())) {
            bRet = true;
            break;
        }
    }
    if (!bRet) {
        //Initialize the thread pool
        std::vector<UiWorkerThread::Param> threadParams = { {"Worker", ThreadIdentifier::kThreadWorker},
                                                            {"Network", ThreadIdentifier::kThreadNetwork},
                                                            {"Image1", ThreadIdentifier::kThreadImage1},
                                                            {"Image2", ThreadIdentifier::kThreadImage2},
                                                            {"Image3", ThreadIdentifier::kThreadImage3},
                                                            {"Image4", ThreadIdentifier::kThreadImage4} };
        for (const UiWorkerThread::Param& param : threadParams) {
            if (param.nIdentifier != nThreadIdentifier) {
                continue;
            }
            auto pThread = std::make_shared<UiWorkerThread>(param.name, param.nIdentifier);
            m_threadList.push_back(pThread);
            pThread->Start();
            bRet = true;
            break;
        }
    }
    return bRet;
}

void GlobalManager::SetImageDecodeThreadCount(int32_t nThreadCount)
{
    if (nThreadCount < kMinImageDecodeThreadCount) {
        nThreadCount = kMinImageDecodeThreadCount;
    }
    if (nThreadCount > kMaxImageDecodeThreadCount) {
        nThreadCount = kMaxImageDecodeThreadCount;
    }
    if (m_nImageDecodeThreadCount == nThreadCount) {
        return;
    }
    m_nImageDecodeThreadCount = nThreadCount;
    if (m_dwUiThreadId == std::thread::id()) {
        // Before startup, only save the configuration; threads are created during startup according to this count
        return;
    }
    // Adjust the thread count immediately so the actual number matches the configuration
    AssertUIThread();
    for (int32_t nIndex = 0; nIndex < kMaxImageDecodeThreadCount; ++nIndex) {
        const int32_t nThreadIdentifier = (int32_t)ThreadIdentifier::kThreadImage1 + nIndex;
        if (nIndex < nThreadCount) {
            StartInnerThread(nThreadIdentifier);
        }
        else {
            StopInnerThread(nThreadIdentifier);
        }
    }
}

int32_t GlobalManager::GetImageDecodeThreadCount() const
{
    return m_nImageDecodeThreadCount;
}

void GlobalManager::SetImageLoadLimits(const ImageLoadLimits& loadLimits)
{
    m_imageLoadLimits = loadLimits;
}

const FilePath& GlobalManager::GetResourcePath() const
{
    return m_resourcePath;
}

const FilePath& GlobalManager::GetThemeDefaultPath() const
{
    return m_themeDefaultPath;
}

void GlobalManager::SetResourcePath(const FilePath& strPath)
{
    m_resourcePath = strPath;
    m_resourcePath.NormalizeDirectoryPath();
}

void GlobalManager::SetPlatformData(void* pPlatformData)
{
    m_platformData = pPlatformData;
}

void* GlobalManager::GetPlatformData() const
{
    return m_platformData;
}

void GlobalManager::SetFontFilePath(const FilePath& strPath)
{
     m_fontFilePath = strPath;
     m_fontFilePath.NormalizeDirectoryPath();
}

const FilePath& GlobalManager::GetFontFilePath() const
{
    return m_fontFilePath;
}

void GlobalManager::SetLanguagePath(const FilePath& strPath)
{
    m_languagePath = strPath;
    m_languagePath.NormalizeDirectoryPath();
}

const FilePath& GlobalManager::GetLanguagePath() const
{
    return m_languagePath;
}

const std::string& GlobalManager::GetLanguageFileName() const
{
    return m_languageFileName;
}

bool GlobalManager::ReloadResource(const ResourceParam& resParam, bool bInvalidate)
{
    AssertUIThread();
    //Validate the input parameters
    FilePath strResourcePath = resParam.resourcePath;
    if (resParam.GetResType() == ResourceType::kLocalFiles) {
        //In the form of local files, all resources exist as local files
        if (strResourcePath.IsEmpty()) {
            DUI_LOG_ERROR("no resource path was given; no theme, font or image resource can be found");
            return false;
        }
    }
    else if (resParam.GetResType() == ResourceType::kMemoryRes) {
        //Embedded resources, accessed directly from memory.
        const MemoryResParam& param = static_cast<const MemoryResParam&>(resParam);
        bool bResOpenOk = MemoryResources().Open(param.spData.data(), param.spData.size());
        if (!bResOpenOk) {
            //No assert: the check above is the contract, and a bad resource blob
            //is exactly what it exists to report.
            DUI_LOG_ERROR(StringUtil::Printf("the embedded resource data (%u bytes) could not be opened; no theme, font or image resource can be found",
                                             (uint32_t)param.spData.size()));
            return false;
        }
    }
    else {
        ASSERT(false);
        return false;
    }

    //Clear the original resource data (fonts, colors, Class definitions, image resources, etc.)
    m_fontManager.RemoveAllFonts();
    m_fontManager.RemoveAllFontFiles();
    m_colorManager.RemoveAllColors();
    RemoveAllImages();
    RemoveAllClasss();
    ClearAlias();
    ClearVars();

    //Save the resource path
    SetResourcePath(FilePathUtil::JoinFilePath(strResourcePath, resParam.themePath));

    //Keep the generic default-theme fallback only on platforms that use the
    //default theme directly. Native Windows and macOS themes must be
    //self-contained so missing resources are reported instead of silently
    //coming from themes/default.
    m_themeDefaultPath.Clear();
#if !defined(DUI_BUILD_FOR_WIN) && !defined(DUI_BUILD_FOR_MACOS)
    {
        const std::string defaultThemeName = "themes/default";
        std::string activeThemeName = resParam.themePath.ToString();
        StringUtil::ReplaceAll("\\", "/", activeThemeName);
        if (activeThemeName != defaultThemeName) {
            m_themeDefaultPath = FilePathUtil::JoinFilePath(strResourcePath, FilePath(defaultThemeName));
            m_themeDefaultPath.NormalizeDirectoryPath();
        }
    }
#endif

    //Save the path of the font files
    SetFontFilePath(FilePathUtil::JoinFilePath(strResourcePath, resParam.fontFilePath));

    //Initialize the theme manager using the active default theme path.
    //DUI's ResourceParam.themePath is the full relative theme directory
    //(for example "themes/macos26"), while ThemeManager takes the themes
    //root directory and the theme directory name separately.
    FilePath currentThemePath = GetResourcePath();
    currentThemePath.TrimRightPathSeparator();
    const FilePath defaultThemeName(currentThemePath.GetFileName());
    const bool bThemeInitialized = Theme().InitTheme(currentThemePath.GetParentPath(),
                                                     defaultThemeName,
                                                     resParam.globalXmlFileName);

    //Parse the global resource info (by default the "global.xml" file).
    //InitTheme parses the default theme's global.xml itself. Only fall back to
    //the legacy parsing path when ThemeManager cannot resolve the current theme.
    ASSERT(!resParam.globalXmlFileName.empty());
    if (!bThemeInitialized && !resParam.globalXmlFileName.empty()) {
        WindowBuilder dialog_builder;
        Window paint_manager;
        if (dialog_builder.ParseXmlFile(FilePath(resParam.globalXmlFileName))) {
            dialog_builder.CreateControls(&paint_manager);
        }        
    }

    //Load the multi-language file (optional)
    if (!resParam.languagePath.IsEmpty() && !resParam.languageFileName.empty()) {
        FilePath languagePath = FilePathUtil::JoinFilePath(strResourcePath, resParam.languagePath);
        ReloadLanguage(languagePath, resParam.languageFileName, false);
    }
    else if (!resParam.languagePath.IsEmpty()) {
        SetLanguagePath(FilePathUtil::JoinFilePath(strResourcePath, resParam.languagePath));
    }

    //Update the states of all child controls in the windows
    if (bInvalidate) {
        std::vector<WindowPtr> windowList = Windows().GetAllWindowList();
        for (const WindowPtr& pWindow : windowList) {
            if (pWindow != nullptr) {
                Box* pBox = pWindow->GetRoot();
                if (pBox != nullptr) {
                    pBox->Invalidate();
                }
            }
        }
    }
    //The paths that were resolved are the answer to "why is the theme not applied",
    //and they are not visible anywhere else
    DUI_LOG_INFO(StringUtil::Printf("resources loaded: theme root \"%s\", global xml \"%s\", fonts \"%s\"",
                                    GetResourcePath().ToString().c_str(),
                                    resParam.globalXmlFileName.c_str(),
                                    GetFontFilePath().ToString().c_str()));
    return true;
}

bool GlobalManager::ReloadLanguage(const FilePath& languagePath,
                                   const std::string& languageFileName,
                                   bool bInvalidate)
{
    AssertUIThread();
    if (languageFileName.empty()) {
        return false;
    }

    FilePath newLanguagePath = GetLanguagePath();
    if (!languagePath.IsEmpty()) {
        newLanguagePath = languagePath;
        newLanguagePath.NormalizeDirectoryPath();
    }

    //Load the multi-language file from embedded resources when available
    bool bReadOk = false;
    if ( (newLanguagePath.IsEmpty() || !newLanguagePath.IsAbsolutePath()) &&
         m_memoryResourceManager.IsOpen() ) {
        std::vector<unsigned char> fileData;
        FilePath filePath = FilePathUtil::JoinFilePath(newLanguagePath, FilePath(languageFileName));
        if (m_memoryResourceManager.GetData(filePath, fileData)) {
            bReadOk = m_langManager.LoadStringTable(fileData);
        }
        else {
            ASSERT(!"GetData failed!");
        }
    }
    else {
        FilePath filePath = FilePathUtil::JoinFilePath(newLanguagePath, FilePath(languageFileName));
        bReadOk = m_langManager.LoadStringTable(filePath);
    }

    if (bReadOk) {
        //Save the language file path
        if (!newLanguagePath.IsEmpty() && (newLanguagePath != GetLanguagePath())) {
            SetLanguagePath(newLanguagePath);
        }
        //Save the language file name
        m_languageFileName = languageFileName;
    }

    ASSERT(bReadOk && "ReloadLanguage");
    if (bReadOk && bInvalidate) {
        //Refresh the UI display
        std::vector<WindowPtr> windowList = Windows().GetAllWindowList();
        for (const WindowPtr& pWindow : windowList) {
            if (pWindow == nullptr) {
                continue;
            }
            Box* pBox = pWindow->GetRoot();
            //When multi-language is supported, TextId takes priority
            if (!pWindow->GetTextId().empty()) {
                //Update the window title bar text
                pWindow->SetTextId(pWindow->GetTextId());
            }
            if (pBox != nullptr) {
                pBox->OnLanguageChanged();
                pBox->SetPos(pBox->GetPos());
            }
        }
    }
    return bReadOk;
}

bool GlobalManager::GetLanguageList(std::vector<std::pair<std::string, std::string>>& languageList,
                                    const std::string& languageNameID) const
{
    FilePath languagePath = GetLanguagePath();
    if (languagePath.IsEmpty()) {
        return false;
    }

    languageList.clear();
#ifdef DUI_BUILD_FOR_WIN
    //Windows: the path string uses std::wstring::value_type, UTF16
    const std::filesystem::path path{ languagePath.ToStringW()};
#else
    //Windows: the path string uses char, UTF8
    const std::filesystem::path path{ languagePath.ToStringA() };
#endif
    if (path.is_absolute()) {
        //An absolute path, the language files are on the local disk
        for (auto const& dir_entry : std::filesystem::directory_iterator{ path }) {
            if (dir_entry.is_regular_file()) {
                languageList.push_back({ FilePath(dir_entry.path().filename()).ToString(), ""});
            }
        }
        if (!languageNameID.empty()) {
            for (auto& lang : languageList) {
                const std::string& fileName = lang.first;
                std::string& displayName = lang.second;

                FilePath filePath = FilePathUtil::JoinFilePath(languagePath, FilePath(fileName));
                ui::LangManager langManager;
                if (langManager.LoadStringTable(filePath)) {
                    displayName = langManager.GetStringViaID(languageNameID);
                }
            }
        }
    }
    else if(m_memoryResourceManager.IsOpen()){
        //A relative path, the language files should be inside the embedded resources
        std::vector<std::string> fileList;
        m_memoryResourceManager.GetFileList(languagePath, fileList);
        for (auto const& file : fileList) {
            languageList.push_back({ file, "" });
        }

        if (!languageNameID.empty()) {
            for (auto& lang : languageList) {
                const std::string& fileName = lang.first;
                std::string& displayName = lang.second;

                FilePath filePath = FilePathUtil::JoinFilePath(languagePath, FilePath(fileName));
                std::vector<unsigned char> fileData;
                if (m_memoryResourceManager.GetData(filePath, fileData)) {
                    ui::LangManager langManager;
                    if (langManager.LoadStringTable(fileData)) {
                        displayName = langManager.GetStringViaID(languageNameID);
                    }
                }
            }
        }
    }
    else {
        ASSERT(false);
        return false;
    }
    return true;
}

void GlobalManager::CheckImagePath(FilePath& imageFullPath, bool& bLocalPath)
{
    imageFullPath.NormalizeFilePath();
    if (m_memoryResourceManager.IsDataExist(imageFullPath)) {
        bLocalPath = false;
    }
    else if (imageFullPath.IsExistsFile()) {
        bLocalPath = true;
    }
    else {
        //If the file does not exist, return empty
        imageFullPath.Clear();
    }
}

bool GlobalManager::IsResInPublicPath(const FilePath& resPath) const
{
    std::string resPathString = resPath.ToString();
    StringUtil::ReplaceAll("\\", "/", resPathString);
    if ((resPathString.find("public/") == 0) || ((resPathString.find("/public/") == 0))) {
        return true;
    }
    return false;
}

FilePath GlobalManager::GetExistsResFullPath(const FilePath& windowResPath, const FilePath& windowXmlPath, const FilePath& resPath)
{
    bool bLocalPath = false;
    bool bResPath = false;
    return GetExistsResFullPath(windowResPath, windowXmlPath, resPath, nullptr, bLocalPath, bResPath);
}

FilePath GlobalManager::GetExistsResFullPath(const FilePath& windowResPath,
                                             const FilePath& windowXmlPath,
                                             const FilePath& resPath,
                                             const Control* pControl,
                                             bool& bLocalPath,
                                             bool& bResPath)
{
    FilePath imageFullPath = FindExistsResFullPath(windowResPath, windowXmlPath, resPath, bLocalPath, bResPath);
    if (imageFullPath.IsEmpty()) {
        //The image resource failed to load; give one chance to fix it through the callback function
        std::vector<ResNotFoundCallbackData> resNotFoundCallbacks = m_resNotFoundCallbacks;
        for (const ResNotFoundCallbackData& callbackData : resNotFoundCallbacks) {
            FilePath newWindowResPath = windowResPath;
            FilePath newWindowXmlPath = windowXmlPath;
            if (callbackData.m_callback(pControl, resPath, newWindowResPath, newWindowXmlPath)) {
                if ((newWindowResPath != windowResPath) || (newWindowXmlPath != windowXmlPath)) {
                    imageFullPath = FindExistsResFullPath(newWindowResPath, newWindowXmlPath, resPath, bLocalPath, bResPath);
                    if (!imageFullPath.IsEmpty()) {
                        //The resource was found successfully, stop the attempts
                        break;
                    }
                }
            }
        }
    }
    if (imageFullPath.IsEmpty() && !resPath.IsEmpty()) {
        //Every image, icon and cursor path goes through here, and an empty result
        //means the caller draws nothing: without this line the only trace is a
        //missing picture
        std::string requestText;
        if (!windowXmlPath.IsEmpty()) {
            requestText = StringUtil::Printf(" (requested by \"%s\")", windowXmlPath.ToString().c_str());
        }
        DUI_LOG_WARN(StringUtil::Printf("resource \"%s\" was not found%s; the image, icon or cursor that names it is not drawn",
                                        resPath.ToString().c_str(),
                                        requestText.c_str()));
    }
    ASSERT(!imageFullPath.IsEmpty() && !resPath.IsEmpty() && "Image File Not Found!");
    return imageFullPath;
}

FilePath GlobalManager::FindExistsResFullPath(const FilePath& windowResPath,
                                              const FilePath& windowXmlPath,
                                              const FilePath& resPath,
                                              bool& bLocalPath,
                                              bool& bResPath)
{
    bLocalPath = true;
    bResPath = true;
    if (resPath.IsEmpty()) {
        return resPath;
    }
    FilePath imageFullPath;
#ifdef DUI_BUILD_FOR_WIN
    const bool bOSWindows = true;
#else
    const bool bOSWindows = false;
#endif

    bool bWindows = bOSWindows;//Avoid compilation warnings
    if (bWindows && resPath.IsAbsolutePath()) {
        //An absolute path on the Windows platform: an external file
        imageFullPath = resPath;
        imageFullPath.NormalizeFilePath();
        if (imageFullPath.IsExistsFile()) {
            bLocalPath = true;
            bResPath = false;
        }
        else {
            //If the file does not exist, return empty
            imageFullPath.Clear();
        }
    }
    else {
        //A relative path: first search the resource directory of the window (high hit rate);
        // for an overlay theme, retry the same search against the default theme root
        const FilePath resRoot = GlobalManager::GetResourcePath();
        const FilePath defaultResRoot = GlobalManager::GetThemeDefaultPath();
        auto searchInRoot = [&](const FilePath& root) -> FilePath {
            const FilePath windowResFullPath = FilePathUtil::JoinFilePath(root, windowResPath);
            if (IsResInPublicPath(resPath)) {
                //Match from the public directory first
                imageFullPath = FilePathUtil::JoinFilePath(root, resPath);
                CheckImagePath(imageFullPath, bLocalPath);
            }
            if (imageFullPath.IsEmpty()) {
                //Search the directory specified by the window
                imageFullPath = FilePathUtil::JoinFilePath(windowResFullPath, resPath);
                CheckImagePath(imageFullPath, bLocalPath);
            }
            if (imageFullPath.IsEmpty()) {
                //Then search the public directory (high hit rate)
                imageFullPath = FilePathUtil::JoinFilePath(root, resPath);
                CheckImagePath(imageFullPath, bLocalPath);
            }
            if (imageFullPath.IsEmpty() && !windowXmlPath.IsEmpty()) {
                //Finally search the directory where the XML file is located
                const FilePath windowXmlFullPath = FilePathUtil::JoinFilePath(windowResFullPath, windowXmlPath);
                imageFullPath = FilePathUtil::JoinFilePath(windowXmlFullPath, resPath);
                CheckImagePath(imageFullPath, bLocalPath);

                if (imageFullPath.IsEmpty()) {
                    const FilePath xmlFullPath = FilePathUtil::JoinFilePath(root, windowXmlPath);
                    imageFullPath = FilePathUtil::JoinFilePath(xmlFullPath, resPath);
                    CheckImagePath(imageFullPath, bLocalPath);
                }
            }
            return imageFullPath;
        };
        imageFullPath = searchInRoot(resRoot);
        if (imageFullPath.IsEmpty() && !defaultResRoot.IsEmpty() && defaultResRoot != resRoot) {
            imageFullPath = searchInRoot(defaultResRoot);
        }
        if (!bWindows && imageFullPath.IsEmpty() && resPath.IsAbsolutePath()) {
            //Note: non-Windows absolute paths have the same form as relative paths, both starting with '/', so this check is placed last
            imageFullPath = resPath;
            imageFullPath.NormalizeFilePath();
            if (imageFullPath.IsExistsFile()) {
                bLocalPath = true;
                bResPath = false;
            }
            else {
                //If the file does not exist, return empty
                imageFullPath.Clear();
            }
        }
    }
    return imageFullPath;
}

void GlobalManager::AddResNotFoundCallback(ResNotFoundCallback callback, size_t callbackId)
{
    if (callback != nullptr) {
        ResNotFoundCallbackData data;
        data.m_callback = callback;
        data.m_callbackId = callbackId;
        m_resNotFoundCallbacks.push_back(data);
    }
}

void GlobalManager::RemoveResNotFoundCallback(size_t callbackId)
{
    auto iter = m_resNotFoundCallbacks.begin();
    while (iter != m_resNotFoundCallbacks.end()) {
        if (iter->m_callbackId == callbackId) {
            iter = m_resNotFoundCallbacks.erase(iter);
        }
        else {
            ++iter;
        }
    }
}

void GlobalManager::RemoveAllImages()
{
    AssertUIThread();
    std::vector<WindowPtr> windowList = Windows().GetAllWindowList();
    for (const WindowPtr& pWindow : windowList) {
        if (pWindow != nullptr) {
            Box* pBox = pWindow->GetRoot();
            if (pBox != nullptr) {
                pBox->ClearImageCache();
            }
        }
    }
    m_imageManager.RemoveAllImages();
}

IRenderFactory* GlobalManager::GetRenderFactory()
{
    return m_renderFactory.get();
}

void GlobalManager::AddClass(const std::string& strClassName, const std::string& strControlAttrList)
{
    AssertUIThread();
    ASSERT(!strClassName.empty() && !strControlAttrList.empty());
    if (!strClassName.empty() && !strControlAttrList.empty()) {
        m_globalClass[strClassName] = strControlAttrList;
    }    
}

std::string GlobalManager::GetClassAttributes(const std::string& strClassName) const
{
    AssertUIThread();
    auto it = m_globalClass.find(strClassName);
    if (it != m_globalClass.end()) {
        return it->second;
    }
    return std::string();
}

void GlobalManager::RemoveAllClasss()
{
    AssertUIThread();
    m_globalClass.clear();
}

ColorManager& GlobalManager::Color()
{
    return m_colorManager;
}

FontManager& GlobalManager::Font()
{
    return m_fontManager;
}

ImageManager& GlobalManager::Image()
{
    return m_imageManager;
}

ImageDecoderFactory& GlobalManager::ImageDecoders()
{
    return m_imageDecoderFactory;
}

IconManager& GlobalManager::Icon()
{
    return m_iconManager;
}

MemoryResourceManager& GlobalManager::MemoryResources()
{
    return m_memoryResourceManager;
}

DpiManager& GlobalManager::Dpi()
{
    return m_dpiManager;
}

TimerManager& GlobalManager::Timer()
{
    return m_timerManager;
}

ThreadManager& GlobalManager::Thread()
{
    return m_threadManager;
}

LangManager& GlobalManager::Lang()
{
    return m_langManager;
}

CursorManager& GlobalManager::Cursor()
{
    return m_cursorManager;
}

WindowManager& GlobalManager::Windows()
{
    return m_windowManager;
}

static Box* TakeOwnedBoxFromBuilder(WindowBuilder& builder, Window* pWindow, CreateControlCallback callback)
{
    // CreateControls returns an owning raw pointer when no parent container is
    // given. Keep it guarded until ToBox succeeds, then release raw ownership to
    // the caller (the public API compatibility contract).
    std::unique_ptr<Control> pControl(builder.CreateControls(pWindow, callback));
    if (pControl == nullptr) {
        return nullptr;
    }
    Box* pBox = builder.ToBox(pControl.get());
    if (pBox == nullptr) {
        return nullptr;
    }
    pControl.release();
    return pBox;
}

Box* GlobalManager::CreateBox(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback)
{
    if (pWindow == nullptr) {
        return nullptr;
    }
    WindowBuilder builder;
    if (!builder.ParseXmlFile(strXmlPath, pWindow->GetResourcePath())) {
        return nullptr;
    }
    Box* pBox = TakeOwnedBoxFromBuilder(builder, pWindow, callback);
    ASSERT(pBox != nullptr);
    return pBox;
}

Box* GlobalManager::CreateBoxWithCache(Window* pWindow, const FilePath& strXmlPath, CreateControlCallback callback)
{
    if (pWindow == nullptr) {
        return nullptr;
    }
    auto it = m_builderMap.find(strXmlPath);
    const bool bNewBuilder = (it == m_builderMap.end());
    std::unique_ptr<WindowBuilder> newBuilder;
    WindowBuilder* pBuilder = nullptr;
    if (bNewBuilder) {
        newBuilder = std::make_unique<WindowBuilder>();
        if (!newBuilder->ParseXmlFile(strXmlPath, pWindow->GetResourcePath())) {
            return nullptr;
        }
        pBuilder = newBuilder.get();
    }
    else {
        pBuilder = it->second.get();
    }
    Box* pBox = TakeOwnedBoxFromBuilder(*pBuilder, pWindow, callback);
    ASSERT(pBox != nullptr);
    if ((pBox != nullptr) && bNewBuilder) {
        m_builderMap.emplace(strXmlPath, std::move(newBuilder));
    }
    return pBox;
}

bool GlobalManager::FillBox(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback)
{
    bool bRet = false;
    ASSERT(pUserDefinedBox != nullptr);
    if (pUserDefinedBox != nullptr) {
        Window* pWindow = pUserDefinedBox->GetWindow();
        if (pWindow == nullptr) {
            return false;
        }
        WindowBuilder winBuilder;
        if (winBuilder.ParseXmlFile(strXmlPath, pWindow->GetResourcePath())) {
            Control* pControl = winBuilder.CreateControls(pWindow, callback, nullptr, pUserDefinedBox);
            Box* box = winBuilder.ToBox(pControl);
            bRet = box != nullptr;
        }
    }
    return bRet;
}

bool GlobalManager::FillBoxWithCache(Box* pUserDefinedBox, const FilePath& strXmlPath, CreateControlCallback callback)
{
    if (pUserDefinedBox == nullptr) {
        return false;
    }
    Window* pWindow = pUserDefinedBox->GetWindow();
    ASSERT(pWindow != nullptr); //The DPI awareness feature requires the window to be associated first
    if (pWindow == nullptr) {
        return false;
    }
    auto fillWithBuilder = [&](WindowBuilder& builder) -> bool {
        // With pUserDefinedBox set, CreateControls returns the caller-owned
        // container pointer (borrowed here), so it must not be deleted on failure.
        Control* pControl = builder.CreateControls(pWindow, callback, nullptr, pUserDefinedBox);
        ASSERT(pControl != nullptr);
        if (pControl == nullptr) {
            return false;
        }
        Box* pBox = builder.ToBox(pControl);
        ASSERT(pUserDefinedBox == pBox);
        return pBox != nullptr;
    };

    auto it = m_builderMap.find(strXmlPath);
    const bool bNewBuilder = (it == m_builderMap.end());
    std::unique_ptr<WindowBuilder> newBuilder;
    WindowBuilder* pBuilder = nullptr;
    if (bNewBuilder) {
        newBuilder = std::make_unique<WindowBuilder>();
        if (!newBuilder->ParseXmlFile(strXmlPath, pWindow->GetResourcePath())) {
            return false;
        }
        pBuilder = newBuilder.get();
    }
    else {
        pBuilder = it->second.get();
    }
    const bool bFilled = fillWithBuilder(*pBuilder);
    if (bFilled && bNewBuilder) {
        m_builderMap.emplace(strXmlPath, std::move(newBuilder));
    }
    return bFilled;
}

Control* GlobalManager::CreateControl(const std::string& strControlName)
{
    return CreateControlOwned(strControlName).release();
}

std::unique_ptr<Control> GlobalManager::CreateControlOwned(const std::string& strControlName)
{
    for (const OwnedCreateControlCallback& callback : m_pfnCreateControlCallbackList) {
        if (callback != nullptr) {
            std::unique_ptr<Control> pControl = callback(strControlName);
            if (pControl != nullptr) {
                return pControl;
            }
        }
    }
    return nullptr;
}

void GlobalManager::AddCreateControlCallback(const CreateControlCallback& pfnCreateControlCallback)
{
    if (pfnCreateControlCallback != nullptr) {
        m_pfnCreateControlCallbackList.push_back(
            [pfnCreateControlCallback](const std::string& strControlName) -> std::unique_ptr<Control> {
                return std::unique_ptr<Control>(pfnCreateControlCallback(strControlName));
            });
    }
}

void GlobalManager::AddOwnedCreateControlCallback(const OwnedCreateControlCallback& pfnCreateControlCallback)
{
    if (pfnCreateControlCallback != nullptr) {
        m_pfnCreateControlCallbackList.push_back(pfnCreateControlCallback);
    }
}

Box* GlobalManager::CreateBoxForXmlPreview(Window* pWindow, const FilePath& xmlFilePath, XmlPreviewAttributes& xmlPreviewAttributes)
{
    const std::vector<unsigned char> xmlFileData;
    return CreateBoxForXmlPreview(pWindow, xmlFileData, xmlPreviewAttributes, xmlFilePath);
}

Box* GlobalManager::CreateBoxForXmlPreview(Window* pWindow,
                                           const std::vector<unsigned char>& xmlFileData,
                                           XmlPreviewAttributes& xmlPreviewAttributes,
                                           const FilePath& xmlFilePath)
{
    if (pWindow == nullptr) {
        return nullptr;
    }
    m_lastXmlPreviewError.clear();
    const std::string xmlPathForError = xmlFilePath.IsEmpty() ? std::string("<XML data from memory>") : xmlFilePath.ToString();
    bool bParseXmlResult = false;
    Box* pBox = nullptr;
    WindowBuilder builder;
    if (!xmlFileData.empty()) {
        if (builder.ParseXmlData(xmlFileData, xmlFilePath)) {
            bParseXmlResult = true;
        }
    }
    else if (!xmlFilePath.IsEmpty()) {
        if (builder.ParseXmlFile(xmlFilePath, pWindow->GetResourcePath())) {
            bParseXmlResult = true;
        }
    }
    else {
        m_lastXmlPreviewError = "XML data is empty and XML file path is empty";
    }
    if (bParseXmlResult) {
        pBox = TakeOwnedBoxFromBuilder(builder, pWindow, CreateControlCallback());
        if (pBox != nullptr) {
            xmlPreviewAttributes.m_windowAttributes.clear();
            builder.ParseWindowAttributes(xmlPreviewAttributes.m_windowAttributes);
            xmlPreviewAttributes.m_windowClassList = builder.GetWindowClassList();
            xmlPreviewAttributes.m_windowThemeColorList = builder.GetWindowThemeColorList();
            xmlPreviewAttributes.m_globalFontIdList = builder.GetGlobalFontIdList();
        }
        else {
            m_lastXmlPreviewError = StringUtil::Printf("Create controls failed: %s", xmlPathForError.c_str());
        }
    }
    else if (m_lastXmlPreviewError.empty()) {
        m_lastXmlPreviewError = builder.GetLastError();
        if (m_lastXmlPreviewError.empty()) {
            m_lastXmlPreviewError = StringUtil::Printf("XML parse failed: %s", xmlPathForError.c_str());
        }
    }
    return pBox;
}

bool GlobalManager::IsInUIThread() const
{
    return (m_dwUiThreadId == std::this_thread::get_id()) ? true : false;
}

void GlobalManager::AssertUIThread() const
{
    // Before Startup (when unit tests use only parsing interfaces), do not check the UI thread; after initialization it must be the UI thread
    ASSERT((m_dwUiThreadId == std::thread::id()) || (m_dwUiThreadId == std::this_thread::get_id()));
}

void GlobalManager::AddAtExitFunction(std::function<void()> atExitFunction)
{
    ASSERT(atExitFunction != nullptr);
    if (atExitFunction != nullptr) {
        m_atExitFunctions.push_back(atExitFunction);
    }
}

void GlobalManager::SetAnimationEnabled(bool bEnable)
{
    m_bAnimationEnabled = bEnable;
}

bool GlobalManager::IsAnimationEnabled() const
{
    return m_bAnimationEnabled;
}

void GlobalManager::ClearThemeCache()
{
    // Image resource cache
    RemoveAllImages();
    // Font cache
    m_fontManager.ClearFontCache();
}

std::string GlobalManager::GetTextById(const std::string& textId)
{
    return Instance().Lang().GetStringViaID(textId);
}

int32_t GlobalManager::GetNextImageDecodeThread()
{
    AssertUIThread();
    const int32_t nThreadCount = m_nImageDecodeThreadCount;
    if (nThreadCount <= 0) {
        return ThreadIdentifier::kThreadNone;
    }
    // Round-robin selection: start from the thread after the last selected one, skipping threads that are not started
    const uint32_t nStartIndex = m_nImageDecodeThreadIndex % (uint32_t)nThreadCount;
    m_nImageDecodeThreadIndex = (nStartIndex + 1) % (uint32_t)nThreadCount;
    ThreadManager& threadManager = Thread();
    for (uint32_t nOffset = 0; nOffset < (uint32_t)nThreadCount; ++nOffset) {
        const int32_t nThreadIdentifier = (int32_t)ThreadIdentifier::kThreadImage1 +
                                          (int32_t)((nStartIndex + nOffset) % (uint32_t)nThreadCount);
        if (threadManager.HasThread(nThreadIdentifier)) {
            return nThreadIdentifier;
        }
    }
    return ThreadIdentifier::kThreadNone;
}


const ImageLoadLimits& GlobalManager::GetImageLoadLimits() const
{
    return m_imageLoadLimits;
}

void GlobalManager::SetGlobalRenderBackendType(RenderBackendType backendType,
                                               int32_t nMsaaSampleCount,
                                               bool bDisableVsync,
                                               bool bEnable)
{
    if (nMsaaSampleCount < 0) {
        nMsaaSampleCount = 0;
    }
    // This configuration only serves as the default for subsequently created windows; it does not change the render backend of existing windows
    m_bGlobalRenderBackendEnabled = bEnable;
    m_globalRenderBackendType = backendType;
    m_globalMsaaSampleCount = nMsaaSampleCount;
    m_bGlobalDisableVsync = bDisableVsync;
}

void GlobalManager::ClearGlobalRenderBackendType()
{
    m_bGlobalRenderBackendEnabled = false;
}

bool GlobalManager::IsGlobalRenderBackendTypeEnabled() const
{
    return m_bGlobalRenderBackendEnabled;
}

RenderBackendType GlobalManager::GetGlobalRenderBackendType() const
{
    return m_globalRenderBackendType;
}

int32_t GlobalManager::GetGlobalMsaaSampleCount() const
{
    return m_globalMsaaSampleCount;
}

bool GlobalManager::IsGlobalDisableVsync() const
{
    return m_bGlobalDisableVsync;
}

void GlobalManager::AddAlias(const std::string& name, const std::string& value)
{
    if (!name.empty() && !value.empty()) {
        m_aliasMap[name] = value;
    }
}

void GlobalManager::RemoveAlias(const std::string& name)
{
    if (!m_aliasMap.empty() && !name.empty()) {
        m_aliasMap.erase(name);
    }
}

bool GlobalManager::HasAliasValue(const std::string& name) const
{
    if (!m_aliasMap.empty()) {
        auto iter = m_aliasMap.find(name);
        if (iter != m_aliasMap.end()) {
            return true;
        }
    }
    return false;
}

std::string GlobalManager::GetAliasValue(const std::string& name) const
{
    if (!m_aliasMap.empty()) {
        auto iter = m_aliasMap.find(name);
        if (iter != m_aliasMap.end()) {
            return iter->second;
        }
    }
    return std::string();
}

void GlobalManager::ClearAlias()
{
    m_aliasMap.clear();
}

void GlobalManager::AddVar(const std::string& name, const std::string& value)
{
    if (!name.empty() && !value.empty()) {
        m_defineMap[name] = value;
    }
}

void GlobalManager::RemoveVar(const std::string& name)
{
    if (!m_defineMap.empty() && !name.empty()) {
        m_defineMap.erase(name);
    }
}

std::string GlobalManager::GetVarValue(const std::string& name) const
{
    if (!m_defineMap.empty()) {
        auto iter = m_defineMap.find(name);
        if (iter != m_defineMap.end()) {
            return iter->second;
        }
    }
    return std::string();
}

void GlobalManager::ClearVars()
{
    m_defineMap.clear();
}

std::string& GlobalManager::ExpandVarStrings(std::string& varValue) const
{
    if (m_defineMap.empty() || varValue.empty()) {
        return varValue;
    }

    bool hasPlaceholder = true;
    size_t currentPos = 0;
    // Limit expansion count: when a variable value references itself (e.g., A=${A}) or has a circular reference, placeholders remain after replacement;
    // without a limit this would loop forever; stop and keep remaining placeholders after exceeding the limit
    const size_t maxExpandCount = 100;
    size_t expandCount = 0;
    while (hasPlaceholder) {
        hasPlaceholder = false;
        size_t start = varValue.find("${", currentPos);
        if (start == std::string::npos) {
            break;
        }

        // There is a placeholder but no closing }, so exit to avoid an infinite loop
        size_t end = varValue.find('}', start + 2);
        if (end == std::string::npos) {
            break;
        }

        std::string varName(varValue, start + 2, end - start - 2);
        auto it = m_defineMap.find(varName);
        if (it != m_defineMap.end()) {
            if (++expandCount > maxExpandCount) {
                // Expansion limit reached; stop expanding to avoid infinite loops from variable self-references/circular references
                break;
            }
            const std::string& replaceValue = it->second;
            varValue.replace(start, end - start + 1, replaceValue);

            // After replacement, continue searching from the current start position to handle newly inserted placeholders
            currentPos = start;
            hasPlaceholder = true;
        }
        else {
            // Variable not found: skip the current placeholder and continue searching from end+1
            currentPos = end + 1;
            hasPlaceholder = true;
        }
    }
    return varValue;
}

std::string GlobalManager::GetExpandVarStrings(const std::string& varValue) const
{
    std::string tempValue = varValue;
    ExpandVarStrings(tempValue);
    return tempValue;
}

const std::string& GlobalManager::GetLastXmlPreviewError() const
{
    return m_lastXmlPreviewError;
}
} // namespace ui

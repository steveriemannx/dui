#include "dui/Core/ThemeManager.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Utils/PerformanceUtil.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Utils/SystemUtil.h"
#include <unordered_set>

#if defined DUI_BUILD_FOR_SDL
    #include "SDL3/SDL.h"
#endif

namespace ui
{
ThemeManager::ThemeManager():
    m_bSwitchingTheme(false),
    m_lightColorPath("color_light"),
    m_darkColorPath("color_dark")
{
    m_defaultThemeInfo.m_bDefaultTheme = true;
    m_defaultThemeInfo.m_bSelectedTheme = false;
    m_colorThemeInfo.m_bDefaultTheme = false;
    m_colorThemeInfo.m_bSelectedTheme = false;
    m_iconThemeInfo.m_bDefaultTheme = false;
    m_iconThemeInfo.m_bSelectedTheme = false;
}

ThemeType ThemeManager::GetThemeTypeValue(std::string themeType) const
{
    themeType = StringUtil::MakeLowerString(themeType);
    if (themeType == ("color")) {
        return ThemeType::kColor;
    }
    else if (themeType == ("icon")) {
        return ThemeType::kIcon;
    }
    else if (themeType == ("combined")) {
        return ThemeType::kCombined;
    }
    else {
        return ThemeType::kUnknown;
    }
}

ThemeStyle ThemeManager::GetThemeStyleValue(std::string themeStyle) const
{
    themeStyle = StringUtil::MakeLowerString(themeStyle);
    if (themeStyle == ("light")) {
        return ThemeStyle::kLight;
    }
    else if (themeStyle == ("base")) {
        return ThemeStyle::kBase;
    }
    else if (themeStyle == ("dark")) {
        return ThemeStyle::kDark;
    }
    else {
        return ThemeStyle::kUnknown;
    }
}

bool ThemeManager::InitTheme(const FilePath& themeRootFullPath,
                             const FilePath& defaultThemePath,
                             const std::string& globalXmlFileName)
{
    ASSERT(!themeRootFullPath.IsEmpty());
    if (themeRootFullPath.IsEmpty()) {
        return false;
    }
    ASSERT(!defaultThemePath.IsEmpty());
    if (defaultThemePath.IsEmpty()) {
        return false;
    }
    ASSERT(!globalXmlFileName.empty());
    if (globalXmlFileName.empty()) {
        return false;
    }

    m_themeRootPath = themeRootFullPath;
    m_defaultThemePath = defaultThemePath;
    m_globalXmlFileName = globalXmlFileName;

    FilePath globalXmlFileNameFullPath = themeRootFullPath;    //Theme root directory: resources/themes
    globalXmlFileNameFullPath /= defaultThemePath;             //Default theme directory: default
    globalXmlFileNameFullPath /= FilePath(globalXmlFileName);  //Configuration file: global.xml
    globalXmlFileNameFullPath.NormalizeFilePath();             //Default example: resources/themes/default/global.xml

    //Parse global resource information (default is the "global.xml" file)
    PerformanceUtil statPerformance(("ParseXml, ThemeManager::InitTheme load global.xml"));
    WindowBuilder globalbuilder;
    Window tempWnd;
    if (globalbuilder.ParseXmlFile(globalXmlFileNameFullPath)) {
        //Initialize default theme data
        std::string themeName;
        std::string themeType;
        std::string themeStyle;
        globalbuilder.ParseThemeInfo(themeName, themeType, themeStyle);

        m_defaultThemeInfo.m_bDefaultTheme = true;
        m_defaultThemeInfo.m_bSelectedTheme = true;
        m_defaultThemeInfo.m_themePath = defaultThemePath;
        m_defaultThemeInfo.m_themeName = themeName;
        m_defaultThemeInfo.m_themeStyle = GetThemeStyleValue(themeStyle);
        m_defaultThemeInfo.m_themeType = GetThemeTypeValue(themeType);

        globalbuilder.CreateControls(&tempWnd);
        return true;
    }
    return false;
}

bool ThemeManager::SwitchColorTheme(const FilePath& themePath)
{
    return SwitchTheme(themePath, ThemeType::kColor);
}

bool ThemeManager::SwitchIconTheme(const FilePath& themePath)
{
    return SwitchTheme(themePath, ThemeType::kIcon);
}

bool ThemeManager::SwitchTheme(const FilePath& themePath, ThemeType destThemeType)
{
    ASSERT(!themePath.IsEmpty());
    if (themePath.IsEmpty()) {
        return false;
    }
    if ((m_defaultThemePath == themePath)) {
        //Default theme
        destThemeType = ThemeType::kCombined;
    }
    else {
        //Color theme or icon theme
        ASSERT((destThemeType == ThemeType::kColor) || (destThemeType == ThemeType::kIcon));
        if ((destThemeType != ThemeType::kColor) && (destThemeType != ThemeType::kIcon)) {
            return false;
        }
    }

    FilePath globalXmlFileName = FilePath(GetGlobalXmlFileName());
    ASSERT(!globalXmlFileName.IsEmpty());
    if (globalXmlFileName.IsEmpty()) {
        return false;
    }

    FilePath themeFullPath = GetThemeRootPath();
    themeFullPath /= themePath;
    themeFullPath /= globalXmlFileName;
    WindowBuilder globalbuilder;
    Window tempWnd;
    if (!globalbuilder.ParseXmlFile(FilePath(themeFullPath))) {
        return false;
    }

    //Initialize theme data
    std::string themeName;
    std::string themeType;
    std::string themeStyle;
    globalbuilder.ParseThemeInfo(themeName, themeType, themeStyle);
    ASSERT(!themeName.empty() && !themeType.empty() && !themeStyle.empty());
    if (themeName.empty() || themeType.empty() || themeStyle.empty()) {
        return false;
    }

    ThemeInfo themeInfo;
    if (destThemeType == ThemeType::kColor) {
        //Color theme
        ThemeType readThemeType = GetThemeTypeValue(themeType);
        ASSERT((readThemeType == ThemeType::kColor) || (readThemeType == ThemeType::kCombined));
        if ((readThemeType != ThemeType::kColor) &&
            (readThemeType != ThemeType::kCombined)) {
            return false;
        }
        m_colorThemeInfo.m_bDefaultTheme = false;
        m_colorThemeInfo.m_bSelectedTheme = true;
        m_colorThemeInfo.m_themePath = themePath;
        m_colorThemeInfo.m_themeName = themeName;
        m_colorThemeInfo.m_themeStyle = GetThemeStyleValue(themeStyle);
        m_colorThemeInfo.m_themeType = readThemeType;

        if (readThemeType == ThemeType::kCombined) {
            //Override icon theme
            m_iconThemeInfo.m_bSelectedTheme = false;
        }
        m_defaultThemeInfo.m_bSelectedTheme = false;
        themeInfo = m_colorThemeInfo;

        //Set whether this is a dark theme
        GlobalManager::Instance().Color().SetColorThemeDarkMode(m_colorThemeInfo.m_themeStyle == ThemeStyle::kDark);
    }
    else if (destThemeType == ThemeType::kIcon) {
        //Icon theme
        ThemeType readThemeType = GetThemeTypeValue(themeType);
        m_iconThemeInfo.m_bDefaultTheme = false;
        m_iconThemeInfo.m_bSelectedTheme = true;
        m_iconThemeInfo.m_themePath = themePath;
        m_iconThemeInfo.m_themeName = themeName;
        m_iconThemeInfo.m_themeStyle = GetThemeStyleValue(themeStyle);
        m_iconThemeInfo.m_themeType = readThemeType;

        if (readThemeType == ThemeType::kCombined) {
            //Override color theme
            m_colorThemeInfo.m_bSelectedTheme = false;
        }
        m_defaultThemeInfo.m_bSelectedTheme = false;
        themeInfo = m_iconThemeInfo;
    }
    else if (m_defaultThemePath == themePath) {
        //Default theme
        ASSERT(m_defaultThemePath == themePath);
        m_defaultThemeInfo.m_bSelectedTheme = true;
        m_colorThemeInfo.m_bSelectedTheme = false;
        m_iconThemeInfo.m_bSelectedTheme = false;
        themeInfo = m_defaultThemeInfo;
    }
    else {
        return false;
    }
    m_bSwitchingTheme = true;
    globalbuilder.CreateControls(&tempWnd);
    m_bSwitchingTheme = false;

    //Update the UI display after the theme changes
    GlobalManager::Instance().ClearThemeCache();

    std::vector<ThemeChangedEventData> themeChangedCallbacks(m_themeChangedCallbacks);
    for (ThemeChangedEventData callbackData : themeChangedCallbacks) {
        callbackData.m_callback(themeInfo);
    }
    return true;
}

bool ThemeManager::IsSwitchingTheme() const
{
    return m_bSwitchingTheme;
}


bool ThemeManager::GetAllThemes(const std::vector<FilePath>& themePathList,
                                std::vector<ThemeInfo>& themeInfoList) const
{
    FilePath themeRootPath = GetThemeRootPath();
    ASSERT(!themeRootPath.IsEmpty());
    if (themeRootPath.IsEmpty()) {
        return false;
    }
    FilePath globalXmlFileName = FilePath(GetGlobalXmlFileName());
    ASSERT(!globalXmlFileName.IsEmpty());
    if (globalXmlFileName.IsEmpty()) {
        return false;
    }
    themeInfoList.clear();
    std::vector<FilePath> destThemePathList;
    if (GlobalManager::Instance().Zip().IsUseZip()) {
        //Use a Zip archive as the resource file
        GetZipThemePathList(themeRootPath, themePathList, destThemePathList);
    }
    else if (themeRootPath.IsAbsolutePath()) {
        //Use local disk files
        GetLocalThemePathList(themeRootPath, themePathList, destThemePathList);
    }
    for (const FilePath& themePath : destThemePathList) {
        if (themePath.IsEmpty()) {
            continue;
        }
        FilePath configXmlFile = themeRootPath;
        configXmlFile /= themePath;
        configXmlFile /= globalXmlFileName;

        std::vector<uint8_t> configXmlData;
        if (GlobalManager::Instance().Zip().IsUseZip()) {
            if (!GlobalManager::Instance().Zip().GetZipData(configXmlFile, configXmlData)) {
                continue;
            }
        }

        ThemeInfo themeInfo;
        if (ParseXmlThemeInfo(configXmlFile, configXmlData, themePath, themeInfo)) {
            themeInfoList.push_back(themeInfo);
        }
    }
    if (!themeInfoList.empty()) {
        //Sort
        std::sort(themeInfoList.begin(), themeInfoList.end(), [](const ThemeInfo& left, const ThemeInfo& right) {
            if (left.m_themeStyle == right.m_themeStyle) {
                if (left.m_themeType == right.m_themeType) {
                    return left.m_themeName < right.m_themeName;
                }
                else {
                    return left.m_themeType < right.m_themeType;
                }
            }
            else {
                return left.m_themeStyle < right.m_themeStyle;
            }
            });
    }

    //Remove the default theme (default theme, currently not selectable for switching)
    auto iter = themeInfoList.begin();
    while (iter != themeInfoList.end()) {
        if (iter->m_themePath != m_defaultThemePath) {
            ++iter;
        }
        else {
            iter = themeInfoList.erase(iter);
        }
    }

    return !themeInfoList.empty();
}

bool ThemeManager::ParseXmlThemeInfo(const FilePath& configXmlFile,
                                     const std::vector<uint8_t>& configXmlData,
                                     const FilePath& themePath,
                                     ThemeInfo& themeInfo) const
{
    WindowBuilder globalbuilder;
    if (configXmlData.empty()) {
        if (!configXmlFile.IsExistsFile()) {
            return false;
        }
        if (!globalbuilder.ParseXmlFile(FilePath(configXmlFile))) {
            return false;
        }
    }
    else {
        if (!globalbuilder.ParseXmlData(configXmlData)) {
            return false;
        }
    }

    //Initialize theme data
    std::string themeName;
    std::string themeType;
    std::string themeStyle;
    globalbuilder.ParseThemeInfo(themeName, themeType, themeStyle);
    if (themeName.empty() || themeType.empty() || themeStyle.empty()) {
        return false;
    }
    themeInfo.m_bDefaultTheme = false;
    themeInfo.m_bSelectedTheme = false;
    themeInfo.m_themePath = themePath;
    themeInfo.m_themeName = themeName;
    themeInfo.m_themeStyle = GetThemeStyleValue(themeStyle);
    themeInfo.m_themeType = GetThemeTypeValue(themeType);

    const ThemeInfo& defaultThemeInfo = GetDefaultThemeInfo();
    if (defaultThemeInfo.m_themePath == themeInfo.m_themePath) {
        themeInfo.m_bDefaultTheme = true;
        themeInfo.m_bSelectedTheme = defaultThemeInfo.m_bSelectedTheme;
    }
    const ThemeInfo& iconThemeInfo = GetCurrentIconThemeInfo();
    if ((iconThemeInfo.m_bSelectedTheme) &&
        (iconThemeInfo.m_themePath == themeInfo.m_themePath)) {
        themeInfo.m_bDefaultTheme = false;
        themeInfo.m_bSelectedTheme = true;
    }
    const ThemeInfo& colorThemeInfo = GetCurrentColorThemeInfo();
    if ((colorThemeInfo.m_bSelectedTheme) &&
        (colorThemeInfo.m_themePath == themeInfo.m_themePath)) {
        themeInfo.m_bDefaultTheme = false;
        themeInfo.m_bSelectedTheme = true;
    }
    return true;
}

bool ThemeManager::GetLocalThemePathList(const FilePath& themeRootPath,
                                         const std::vector<FilePath>& themePathList,
                                         std::vector<FilePath>& localThemePathList) const
{
    localThemePathList.clear();
    if (themeRootPath.IsEmpty() || !themeRootPath.IsAbsolutePath() || !themeRootPath.IsExistsDirectory()) {
        return false;
    }
    std::unordered_set<std::string> themePathSet;
    for (const FilePath& inputPath : themePathList) {
        std::string temp = inputPath.ToString();
        temp = StringUtil::MakeLowerString(temp);
        themePathSet.insert(temp);
    }
    try {
#ifdef DUI_BUILD_FOR_WIN
        std::filesystem::path stdPath(themeRootPath.ToStringW());
#else
        std::filesystem::path stdPath(themeRootPath.NativePathA());
#endif
        for (const auto& entry : std::filesystem::directory_iterator(stdPath)) {
            std::error_code errorCode;
            bool bDirectory = entry.is_directory(errorCode);
            if (bDirectory) {
                //Directory
                FilePath localPath(entry.path().filename().native());
                if (!themePathSet.empty()) {
                    std::string temp = localPath.ToString();
                    temp = StringUtil::MakeLowerString(temp);
                    if (themePathSet.find(temp) == themePathSet.end()) {
                        //Filter out themes not in the list
                        localPath.Clear();
                    }
                }
                if (!localPath.IsEmpty()) {
                    localThemePathList.push_back(localPath);
                }
            }
        }
    }
    catch (const std::filesystem::filesystem_error& /*e*/) {
        ASSERT(0);
    }
    return !localThemePathList.empty();
}

bool ThemeManager::GetZipThemePathList(const FilePath& themeRootPath,
                                       const std::vector<FilePath>& themePathList,
                                       std::vector<FilePath>& localThemePathList) const
{
    if (themeRootPath.IsEmpty()) {
        return false;
    }
    std::unordered_set<std::string> themePathSet;
    for (const FilePath& inputPath : themePathList) {
        std::string temp = inputPath.ToString();
        temp = StringUtil::MakeLowerString(temp);
        themePathSet.insert(temp);
    }
    FilePath innerThemeRootPath = themeRootPath;
    innerThemeRootPath.NormalizeDirectoryPath();
    std::vector<std::string> dirList;
    GlobalManager::Instance().Zip().GetZipFileList(innerThemeRootPath, nullptr, &dirList);
    for (std::string& dirName : dirList) {
        // Remove the separator from the directory
        size_t nPos = dirName.find(("/"));
        if (nPos != std::string::npos) {
            dirName = dirName.substr(0, nPos);
        }
    }
    for (const std::string& dirName : dirList) {
        FilePath localPath(dirName);
        if (!themePathSet.empty()) {
            std::string temp = localPath.ToString();
            temp = StringUtil::MakeLowerString(temp);
            if (themePathSet.find(temp) == themePathSet.end()) {
                //Filter out themes not in the list
                localPath.Clear();
            }
        }
        if (!localPath.IsEmpty()) {
            localThemePathList.push_back(localPath);
        }
    }
    return !localThemePathList.empty();
}

ThemeStyle ThemeManager::GetCurrentThemeStyle() const
{
    if (m_colorThemeInfo.m_bSelectedTheme) {
        return m_colorThemeInfo.m_themeStyle;
    }
    else if ((m_iconThemeInfo.m_bSelectedTheme) &&
             (m_iconThemeInfo.m_themeType == ThemeType::kCombined)) {
        return m_iconThemeInfo.m_themeStyle;
    }
    else if ((m_defaultThemeInfo.m_bSelectedTheme) &&
             (m_defaultThemeInfo.m_themeType == ThemeType::kCombined)) {
        return m_defaultThemeInfo.m_themeStyle;
    }
    return ThemeStyle::kLight;
}

const ThemeInfo& ThemeManager::GetDefaultThemeInfo() const
{
    return m_defaultThemeInfo;
}

const ThemeInfo& ThemeManager::GetCurrentColorThemeInfo() const
{
    return m_colorThemeInfo;
}

const ThemeInfo& ThemeManager::GetCurrentIconThemeInfo() const
{
    return m_iconThemeInfo;
}

bool ThemeManager::GetResFile(const FilePath& resFilePath,
                              const FilePath& windowResPath,
                              FilePath& resFileFullPath,
                              std::vector<uint8_t>& resFileData) const
{
    return GetResFileData(resFilePath, windowResPath, &resFileFullPath, &resFileData);
}

bool ThemeManager::IsResFileExists(const FilePath& resFilePath, const FilePath& windowResPath) const
{
    return GetResFileData(resFilePath, windowResPath, nullptr, nullptr);
}

bool ThemeManager::GetResFileData(const FilePath& resFilePath,
                                  const FilePath& windowResPath,
                                  FilePath* pResFileFullPath,
                                  std::vector<uint8_t>* pResFileData) const
{
    ASSERT(!resFilePath.IsEmpty() && ("resFilePath is empty!"));
    if (resFilePath.IsEmpty()) {
        return false;
    }
    if (pResFileFullPath != nullptr) {
        pResFileFullPath->Clear();
    }
    if (pResFileData != nullptr) {
        pResFileData->clear();
    }
    if (GlobalManager::Instance().MemoryResources().IsOpen()) {
        FilePath sFile;
        if (GlobalManager::Instance().MemoryResources().IsDataExist(resFilePath)) {
            sFile = resFilePath;
        }
        else {
            std::vector<FilePath> resFileSearchPathList;
            GetResFileSearchPath(windowResPath, resFileSearchPathList);
            for (const FilePath& resFileSearchPath : resFileSearchPathList) {
                sFile = resFilePath.IsRelativePath() ?
                        FilePathUtil::JoinFilePath(resFileSearchPath, resFilePath) :
                        resFilePath;
                if (GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
                    break;
                }
                sFile.Clear();
            }
        }
        if (sFile.IsEmpty() || !GlobalManager::Instance().MemoryResources().IsDataExist(sFile)) {
            return false;
        }
        if (pResFileData != nullptr &&
            !GlobalManager::Instance().MemoryResources().GetData(sFile, *pResFileData)) {
            return false;
        }
        if (pResFileFullPath != nullptr) {
            *pResFileFullPath = sFile;
        }
        return true;
    }
    // Cache the ZipManager reference to avoid fetching the singleton frequently
    ZipManager& zipMgr = GlobalManager::Instance().Zip();
    const bool bUseZip = zipMgr.IsUseZip();
    // If ZIP mode is enabled and the passed path is already a complete valid path inside the ZIP
    if (bUseZip && zipMgr.IsZipResExist(resFilePath)) {
        // If data needs to be read and reading fails, treat it as a file fetch failure
        if (pResFileData != nullptr && !zipMgr.GetZipData(resFilePath, *pResFileData)) {
            return false;
        }
        if (pResFileFullPath != nullptr) {
            *pResFileFullPath = resFilePath;
        }
        return true; // Return success directly
    }
    bool bFileExists = false;
    FilePath sFile;
    std::vector<FilePath> resFileSearchPathList;
    GetResFileSearchPath(windowResPath, resFileSearchPathList);
    for (const FilePath& resFileSearchPath : resFileSearchPathList) {
        if (GlobalManager::Instance().Zip().IsUseZip()) {
            sFile = FilePathUtil::JoinFilePath(resFileSearchPath, resFilePath);
            if (GlobalManager::Instance().Zip().IsZipResExist(sFile)) {
                bFileExists = true;
                if (pResFileData != nullptr) {
                    if (!GlobalManager::Instance().Zip().GetZipData(sFile, *pResFileData)) {
                        bFileExists = false;
                    }
                }
            }
        }
        else {
            sFile.Clear();
            if (resFilePath.IsRelativePath()) {
                //Relative path
                sFile = FilePathUtil::JoinFilePath(resFileSearchPath, resFilePath);
            }
            else {
                //Absolute path
                sFile = resFilePath;
            }
            bFileExists = sFile.IsExistsFile();
        }
        if (bFileExists) {
            if (pResFileFullPath != nullptr) {
                *pResFileFullPath = sFile;
            }
            break;
        }
    }
    return bFileExists;
}

void ThemeManager::GetResFileSearchPath(const FilePath& windowResPath, std::vector<FilePath>& resFileSearchPathList) const
{
    // Resource search order:
    // 1. First search in the resource directory corresponding to the window (windowResPath directory)
    // 2. Search in the color theme directory
    // 3. Search in the icon theme directory
    // 4. Search in the default theme directory
    std::vector<FilePath> themeDirList;
    if (GetCurrentColorThemeInfo().m_bSelectedTheme &&
        !GetCurrentColorThemeInfo().m_themePath.IsEmpty()) {
        themeDirList.push_back(GetCurrentColorThemeInfo().m_themePath);
    }
    if (GetCurrentIconThemeInfo().m_bSelectedTheme &&
        !GetCurrentIconThemeInfo().m_themePath.IsEmpty()) {
        themeDirList.push_back(GetCurrentIconThemeInfo().m_themePath);
    }
    if (!GetDefaultThemePath().IsEmpty()) {
        themeDirList.push_back(GetDefaultThemePath());
    }

    FilePath tempPath;
    const FilePath themeRootPath = GetThemeRootPath();
    if (!windowResPath.IsEmpty()) {
        for (const FilePath& themeDir : themeDirList) {
            tempPath = themeRootPath;
            tempPath /= themeDir;
            tempPath /= windowResPath;
            resFileSearchPathList.push_back(tempPath);
        }
    }
    for (const FilePath& themeDir : themeDirList) {
        tempPath = themeRootPath;
        tempPath /= themeDir;
        resFileSearchPathList.push_back(tempPath);
    }

    // Need to check whether the directory exists
    CheckResSearchPathList(resFileSearchPathList);
}

void ThemeManager::GetResFileSearchPathEx(const FilePath& windowResPath,
                                          const FilePath& windowXmlPath,
                                          bool bPublicFirst,
                                          std::vector<FilePath>& resFileSearchPathList) const
{
    std::vector<FilePath> themeDirList;
    if (GetCurrentColorThemeInfo().m_bSelectedTheme &&
        !GetCurrentColorThemeInfo().m_themePath.IsEmpty()) {
        themeDirList.push_back(GetCurrentColorThemeInfo().m_themePath);
    }
    if (GetCurrentIconThemeInfo().m_bSelectedTheme &&
        !GetCurrentIconThemeInfo().m_themePath.IsEmpty()) {
        themeDirList.push_back(GetCurrentIconThemeInfo().m_themePath);
    }
    if (!GetDefaultThemePath().IsEmpty()) {
        themeDirList.push_back(GetDefaultThemePath());
    }
    FilePath tempPath;
    const FilePath themeRootPath = GetThemeRootPath();

    if (bPublicFirst) {
        // Resource search order:
        // 1. Search in the color theme directory
        // 2. Search in the icon theme directory
        // 3. Search in the default theme directory
        // 4. Search in the resource directory corresponding to the window XML (windowXmlPath directory)
        // 5. Search in the resource directory corresponding to the window (windowResPath directory)
        for (const FilePath& themeDir : themeDirList) {
            tempPath = themeRootPath;
            tempPath /= themeDir;
            resFileSearchPathList.push_back(tempPath);
        }
        if (!windowXmlPath.IsEmpty()) {
            if (windowXmlPath.ToString().find(windowResPath.ToString()) == 0) {
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
            }
            else {
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowResPath;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
            }
        }
        if (!windowResPath.IsEmpty()) {
            for (const FilePath& themeDir : themeDirList) {
                tempPath = themeRootPath;
                tempPath /= themeDir;
                tempPath /= windowResPath;
                resFileSearchPathList.push_back(tempPath);
            }
        }
    }
    else {
        // Resource search order:
        // 1. Search in the resource directory corresponding to the window XML (windowXmlPath directory)
        // 2. Search in the resource directory corresponding to the window (windowResPath directory)
        // 3. Search in the color theme directory
        // 4. Search in the icon theme directory
        // 5. Search in the default theme directory
        if (!windowXmlPath.IsEmpty()) {
            if (windowXmlPath.ToString().find(windowResPath.ToString()) == 0) {
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
            }
            else {
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowResPath;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
                for (const FilePath& themeDir : themeDirList) {
                    tempPath = themeRootPath;
                    tempPath /= themeDir;
                    tempPath /= windowXmlPath;
                    resFileSearchPathList.push_back(tempPath);
                }
            }
        }
        if (!windowResPath.IsEmpty()) {
            for (const FilePath& themeDir : themeDirList) {
                tempPath = themeRootPath;
                tempPath /= themeDir;
                tempPath /= windowResPath;
                resFileSearchPathList.push_back(tempPath);
            }
        }
        for (const FilePath& themeDir : themeDirList) {
            tempPath = themeRootPath;
            tempPath /= themeDir;
            resFileSearchPathList.push_back(tempPath);
        }
    }

    // Need to check whether the directory exists
    CheckResSearchPathList(resFileSearchPathList);
}

void ThemeManager::CheckResSearchPathList(std::vector<FilePath>& resFileSearchPathList) const
{
    // Need to check whether the directory exists
    auto iter = resFileSearchPathList.begin();
    while (iter != resFileSearchPathList.end()) {
        bool bExistsDirectory = true;
        if (GlobalManager::Instance().Zip().IsUseZip()) {
            // When using a Zip archive, directories must end with a separator or they will not be found
            FilePath innerDirName = *iter;
            innerDirName.NormalizeDirectoryPath();
            bExistsDirectory = GlobalManager::Instance().Zip().IsZipResExist(innerDirName);
        }
        else if (GlobalManager::Instance().MemoryResources().IsOpen()) {
            std::vector<std::string> fileList;
            bExistsDirectory = GlobalManager::Instance().MemoryResources().GetFileList(*iter, fileList) &&
                               !fileList.empty();
        }
        else {
            // When using the local file system
            bExistsDirectory = iter->IsExistsDirectory();
        }
        if (bExistsDirectory) {
            ++iter;
        }
        else {
            iter = resFileSearchPathList.erase(iter);
        }
    }
}

FilePath ThemeManager::FindExistsResFullPath(const FilePath& windowResPath,
                                             const FilePath& windowXmlPath,
                                             const FilePath& resPath,
                                             bool& bLocalPath,
                                             bool& bResPath) const
{
    bLocalPath = true;
    bResPath = true;
    ASSERT(!resPath.IsEmpty());
    if (resPath.IsEmpty()) {
        return resPath;
    }
    FilePath imageFullPath;
#ifdef DUI_BUILD_FOR_WIN
    const bool bOSWindows = true;
#else
    const bool bOSWindows = false;
#endif

    bool bWindows = bOSWindows;//Avoid compiler warnings
    if (bWindows && resPath.IsAbsolutePath()) {
        //Absolute path on the Windows platform: external file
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
        const bool bResInPublic = IsResInPublicPath(resPath);
        std::vector<FilePath> resFileSearchPathList;
        GetResFileSearchPathEx(windowResPath, windowXmlPath, bResInPublic, resFileSearchPathList);
        for (const FilePath& resFileSearchPath : resFileSearchPathList) {
            imageFullPath = FilePathUtil::JoinFilePath(resFileSearchPath, resPath);
            CheckImagePath(imageFullPath, bLocalPath);
            if (!imageFullPath.IsEmpty()) {
                break;
            }
        }
    }
    if (!bWindows && imageFullPath.IsEmpty() && resPath.IsAbsolutePath()) {
        //Note: absolute and relative paths on non-Windows platforms have the same form (both start with '/'), so check this last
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
    return imageFullPath;
}

void ThemeManager::CheckImagePath(FilePath& imageFullPath, bool& bLocalPath) const
{
    imageFullPath.NormalizeFilePath();
    if (GlobalManager::Instance().Zip().IsZipResExist(imageFullPath)) {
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

bool ThemeManager::IsResInPublicPath(const FilePath& resPath) const
{
    std::string resPathString = resPath.ToString();
    StringUtil::ReplaceAll(("\\"), ("/"), resPathString);
    const std::string publicDir1 = std::string(DUI_PUBLIC_RES_DIR) + ("/");
    const std::string publicDir2 = ("/") + std::string(DUI_PUBLIC_RES_DIR) + ("/");
    if ((resPathString.find(publicDir1) == 0) || ((resPathString.find(publicDir2) == 0))) {
        return true;
    }
    return false;
}

const FilePath& ThemeManager::GetThemeRootPath() const
{
    return m_themeRootPath;
}

const FilePath& ThemeManager::GetDefaultThemePath() const
{
    return m_defaultThemePath;
}

const std::string& ThemeManager::GetGlobalXmlFileName() const
{
    return m_globalXmlFileName;
}

void ThemeManager::AddThemeChangeCallback(ThemeChangedCallback callback, size_t callbackId)
{
    if (callback != nullptr) {
        ThemeChangedEventData callbackData;
        callbackData.m_callback = callback;
        callbackData.m_callbackId = callbackId;
        if (!m_themeChangedCallbacks.empty() && (callbackId != 0)) {
            auto iter = std::find(m_themeChangedCallbacks.begin(), m_themeChangedCallbacks.end(), callbackData);
            if (iter != m_themeChangedCallbacks.end()) {
                //Avoid duplicate additions
                return;
            }
        }
        m_themeChangedCallbacks.push_back(callbackData);
    }
}

void ThemeManager::RemoveThemeChangeCallback(ThemeChangedCallback callback, size_t callbackId)
{
    if (!m_themeChangedCallbacks.empty() && (callbackId != 0)) {
        ThemeChangedEventData callbackData;
        callbackData.m_callback = callback;
        callbackData.m_callbackId = callbackId;
        auto iter = std::find(m_themeChangedCallbacks.begin(), m_themeChangedCallbacks.end(), callbackData);
        if (iter != m_themeChangedCallbacks.end()) {
            m_themeChangedCallbacks.erase(iter);
        }
    }
}

void ThemeManager::Clear()
{
    m_themeChangedCallbacks.clear();
}

void ThemeManager::SetLightColorPath(const std::string& lightColorPath)
{
    m_lightColorPath = lightColorPath;
}

void ThemeManager::SetDarkColorPath(const std::string& darkColorPath)
{
    m_darkColorPath = darkColorPath;
}

FilePath ThemeManager::GetSystemColorThemePath()
{
    bool bDarkMode = false;
#if defined DUI_BUILD_FOR_SDL
    bDarkMode = (SDL_GetSystemTheme() == SDL_SystemTheme::SDL_SYSTEM_THEME_DARK);
#else
    bDarkMode = SystemUtil::IsSystemThemeDarkMode();
#endif
    if (bDarkMode) {
        return FilePath(m_darkColorPath);
    }
    else {
        return FilePath(m_lightColorPath);
    }
}

bool ThemeManager::SyncWithSystemColorTheme()
{
    if (GetThemeRootPath().IsEmpty()) {
        return false;
    }
    const FilePath lightPath(m_lightColorPath);
    const FilePath darkPath(m_darkColorPath);
    const FilePath currentPath = m_colorThemeInfo.m_bSelectedTheme
        ? m_colorThemeInfo.m_themePath
        : m_defaultThemePath;
    if ((currentPath != lightPath) && (currentPath != darkPath)) {
        // An explicitly selected custom theme must not be replaced by the system one.
        return false;
    }
    const FilePath systemPath = GetSystemColorThemePath();
    if (systemPath.IsEmpty()) {
        return false;
    }
    if (currentPath == systemPath) {
        return true;
    }
    return SwitchColorTheme(systemPath);
}

} // namespace ui

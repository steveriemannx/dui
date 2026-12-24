#include "dui/Control/DirectoryTreeImpl.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/DiskUtils_Windows.h"

#include <ShellApi.h>
#include <Shlobj.h>
#include <algorithm>
#include <cstring>

namespace ui
{

namespace
{
    /** 缓存的文件图标（按扩展名共享）
    */
    struct CachedFileIcon
    {
        uint32_t m_nIconID = 0;  //图标ID
        std::string m_typeName;      //文件类型显示名称
    };

    /** 比较两个显示名称（忽略大小写），用于目录内容的排序
    */
    bool CompareDisplayName(const DirectoryTree::PathInfo& lhs, const DirectoryTree::PathInfo& rhs)
    {
        return StringUtil::StringICompare(lhs.m_displayName, rhs.m_displayName) < 0;
    }

    /** 将驱动器的类型转换为设备类型
    */
    DirectoryTree::DeviceType GetDeviceTypeFromDrive(const std::string& drivePath)
    {
        std::wstring drivePathW = StringConvert::TToWString(drivePath);
        switch (::GetDriveTypeW(drivePathW.c_str())) {
        case DRIVE_FIXED:
            return DirectoryTree::DeviceType::HDD;
        case DRIVE_REMOVABLE:
            return DirectoryTree::DeviceType::USB;
        case DRIVE_CDROM:
            return DirectoryTree::DeviceType::CDROM;
        case DRIVE_REMOTE:
            return DirectoryTree::DeviceType::SHARE;
        default:
            break;
        }
        return DirectoryTree::DeviceType::UNKNOWN;
    }

    /** 通过Shell获取指定路径的图标ID（调用方需要保证图标管理器可用）
    * @param [in] shellPath 传给Shell的路径
    * @param [in] bLargeIcon 是否为大图标
    * @param [in] bNeedTypeName 是否需要获取文件类型名称
    * @param [out] typeName 返回文件类型名称（可为nullptr）
    * @return 返回图标ID，0表示获取失败
    */
    uint32_t GetShellIconID(const std::string& shellPath, bool bLargeIcon, bool bNeedTypeName, std::string* typeName)
    {
        DWORD flags = (bLargeIcon ? SHGFI_LARGEICON : SHGFI_SMALLICON);
        //必须显式指定SHGFI_ICON，否则Shell不会返回图标句柄
        flags |= SHGFI_ICON;
        if (bNeedTypeName) {
            flags |= SHGFI_TYPENAME;
        }
        SHFILEINFOW shFileInfo;
        memset(&shFileInfo, 0, sizeof(shFileInfo));
        std::wstring shellPathW = StringConvert::TToWString(shellPath);
        if (SHGetFileInfoW(shellPathW.c_str(), 0, &shFileInfo, sizeof(shFileInfo), flags) == 0) {
            return 0;
        }
        if (typeName != nullptr) {
            *typeName = StringConvert::WStringToT(shFileInfo.szTypeName);
        }
        if (shFileInfo.hIcon == nullptr) {
            return 0;
        }
        uint32_t nIconID = GlobalManager::Instance().Icon().AddIcon(shFileInfo.hIcon);
        ::DestroyIcon(shFileInfo.hIcon);
        return nIconID;
    }
}

struct DirectoryTreeImpl::TImpl
{
    /** Handle of "Shell32.dll"
    */
    HMODULE m_hShell32Dll = nullptr;

    /** Shared folder icon (large icon)
    */
    uint32_t m_nLargeFolderIconID = 0;

    /** Shared folder icon (small icon)
    */
    uint32_t m_nSmallFolderIconID = 0;

    /** 共享的"计算机"图标(小图标)
    */
    uint32_t m_nMyComputerIconID = 0;

    /** 文件图标缓存（Key: 大小前缀 + 小写扩展名）
    */
    std::map<std::string, CachedFileIcon> m_fileIconCache;
};

DirectoryTreeImpl::DirectoryTreeImpl(DirectoryTree* pTree):
    m_pTree(pTree)
{
    m_impl = new TImpl;
}

DirectoryTreeImpl::~DirectoryTreeImpl()
{
    //释放所有共享图标
    if (m_impl->m_nLargeFolderIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nLargeFolderIconID);
        m_impl->m_nLargeFolderIconID = 0;
    }
    if (m_impl->m_nSmallFolderIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nSmallFolderIconID);
        m_impl->m_nSmallFolderIconID = 0;
    }
    if (m_impl->m_nMyComputerIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nMyComputerIconID);
        m_impl->m_nMyComputerIconID = 0;
    }
    if (m_impl->m_hShell32Dll != nullptr) {
        ::FreeLibrary(m_impl->m_hShell32Dll);
        m_impl->m_hShell32Dll = nullptr;
    }
    for (const auto& iter : m_impl->m_fileIconCache) {
        if (iter.second.m_nIconID != 0) {
            GlobalManager::Instance().Icon().RemoveIcon(iter.second.m_nIconID);
        }
    }
    m_impl->m_fileIconCache.clear();

    delete m_impl;
    m_impl = nullptr;
}

bool DirectoryTreeImpl::GetVirtualDirectoryInfo(VirtualDirectoryType type, FilePath& filePath, std::string& displayName, uint32_t& nIconID)
{
    filePath.Clear();
    displayName.clear();
    nIconID = 0;

    if (m_impl->m_hShell32Dll == nullptr) {
        m_impl->m_hShell32Dll = ::LoadLibraryW(L"Shell32.dll");
    }
    if (m_impl->m_hShell32Dll == nullptr) {
        return false;
    }

    KNOWNFOLDERID folderId = FOLDERID_Desktop;
    int csidl = CSIDL_DESKTOP;
    switch (type) {
    case VirtualDirectoryType::kUserHome:
        folderId = FOLDERID_Profile;
        csidl = CSIDL_PROFILE;
        break;
    case VirtualDirectoryType::kDesktop:
        folderId = FOLDERID_Desktop;
        csidl = CSIDL_DESKTOP;
        break;
    case VirtualDirectoryType::kDocuments:
        folderId = FOLDERID_Documents;
        csidl = CSIDL_PERSONAL;
        break;
    case VirtualDirectoryType::kPictures:
        folderId = FOLDERID_Pictures;
        csidl = CSIDL_MYPICTURES;
        break;
    case VirtualDirectoryType::kMusic:
        folderId = FOLDERID_Music;
        csidl = CSIDL_MYMUSIC;
        break;
    case VirtualDirectoryType::kVideos:
        folderId = FOLDERID_Videos;
        csidl = CSIDL_MYVIDEO;
        break;
    case VirtualDirectoryType::kDownloads:
        folderId = FOLDERID_Downloads;
        csidl = -1;
        break;
    default:
        return false;
    }

    //优先使用SHGetKnownFolderPath获取路径（Vista及以上）
    std::string folder;
    typedef HRESULT(WINAPI* PFnSHGetKnownFolderPath)(REFKNOWNFOLDERID, DWORD, HANDLE, PWSTR*);
    PFnSHGetKnownFolderPath pfnSHGetKnownFolderPath = nullptr;
    pfnSHGetKnownFolderPath = (PFnSHGetKnownFolderPath)::GetProcAddress(m_impl->m_hShell32Dll, "SHGetKnownFolderPath");
    if (pfnSHGetKnownFolderPath != nullptr) {
        PWSTR ppszPath = nullptr;
        if (SUCCEEDED(pfnSHGetKnownFolderPath(folderId, KF_FLAG_DEFAULT, nullptr, &ppszPath)) && (ppszPath != nullptr)) {
            folder = StringConvert::WStringToT(ppszPath);
            ::CoTaskMemFree(ppszPath);
        }
    }

    if (pfnSHGetKnownFolderIDList != nullptr) {
        pfnSHGetKnownFolderIDList(fid, 0, nullptr, &lpPidl);
    }

    if (folder[0] == '\0') {
        if (csidl < 0) {
            return false;
        }
        if (!::SHGetSpecialFolderPathW(nullptr, folder, csidl, FALSE)) {
            return false;
        }
    }

    if (lpPidl == nullptr) {
        if (csidl < 0) {
            return false;
        }

        HWND hWnd = nullptr;
        if ((m_pTree != nullptr) && (m_pTree->GetWindow() != nullptr)) {
            m_pTree->GetWindow()->NativeWnd()->GetHWND();
        }

        HRESULT hr = ::SHGetSpecialFolderLocation(hWnd, csidl, &lpPidl);
        if ((hr != S_OK) || (lpPidl == nullptr)) {
            return false;
        }
    }

    bool bRet = false;
    SHFILEINFO shFileInfo = { 0 };
    if (::SHGetFileInfo((LPCTSTR)lpPidl,
                        0,
                        &shFileInfo,
                        sizeof(SHFILEINFO),
                        SHGFI_PIDL | SHGFI_DISPLAYNAME | SHGFI_ICON | SHGFI_SMALLICON)) {
        //szDisplayName is TCHAR[], i.e. UTF-16 while UNICODE is defined
        displayName = StringConvert::WStringToUTF8(std::wstring(shFileInfo.szDisplayName));
        filePath = FilePath(folder);
        nIconID = GlobalManager::Instance().Icon().AddIcon(shFileInfo.hIcon);
        if (shFileInfo.hIcon != nullptr) {
            ::DestroyIcon(shFileInfo.hIcon);
            shFileInfo.hIcon = nullptr;
        }
        bRet = true;
    }
    filePath = FilePath(folder);

    //获取显示名称与图标
    SHFILEINFOW shFileInfo;
    memset(&shFileInfo, 0, sizeof(shFileInfo));
    std::wstring folderW = StringConvert::TToWString(folder);
    if (SHGetFileInfoW(folderW.c_str(), 0, &shFileInfo, sizeof(shFileInfo),
                       SHGFI_DISPLAYNAME | SHGFI_ICON | SHGFI_SMALLICON) == 0) {
        displayName = folder;
        return true;
    }
    displayName = StringConvert::WStringToT(shFileInfo.szDisplayName);
    if (shFileInfo.hIcon != nullptr) {
        nIconID = GlobalManager::Instance().Icon().AddIcon(shFileInfo.hIcon);
        ::DestroyIcon(shFileInfo.hIcon);
    }
    return true;
}

void DirectoryTreeImpl::GetRootPathInfoList(bool bLargeIcon, std::vector<DirectoryTree::PathInfo>& pathInfoList)
{
    pathInfoList.clear();
    std::vector<std::string> driveList;
    DiskUtils::GetLogicalDriveList(driveList);
    for (auto iter = driveList.begin(); iter != driveList.end(); ++iter) {
        std::string driverName = *iter;
        // The drive list is UTF-8; the Win32 calls below want UTF-16. Converted once,
        // here at the boundary, rather than at each call.
        const std::wstring driverNameW = StringConvert::UTF8ToWString(driverName);
        // Filter out the A: and B: drives
        if (StringUtil::IsEqualNoCase(driverName, "A:\\") ||
            StringUtil::IsEqualNoCase(driverName, "B:\\")) {
            continue;
        }

        uint32_t type = ::GetDriveTypeW(driverNameW.c_str());
        if ((type != DRIVE_FIXED) && (type != DRIVE_REMOVABLE)) {
            continue;
        }

        FilePath driverPath(driverName);
        if (!driverPath.IsExistsPath()) {
            continue;
        }

        SHFILEINFO shFileInfo;
        ZeroMemory(&shFileInfo, sizeof(SHFILEINFO));
        UINT uFlags = SHGFI_ICON | SHGFI_DISPLAYNAME;
        if (bLargeIcon) {
            uFlags |= SHGFI_LARGEICON;
        }
        else {
            uFlags |= SHGFI_SMALLICON;
        }
        if (::SHGetFileInfoW(driverNameW.c_str(), 0, &shFileInfo, sizeof(SHFILEINFO), uFlags)) {
            DirectoryTree::PathInfo pathInfo;
            pathInfo.m_filePath = driverPath;
            pathInfo.m_bFolder = true;
            pathInfo.m_displayName = StringConvert::WStringToUTF8(shFileInfo.szDisplayName);
            pathInfo.m_nIconID = GlobalManager::Instance().Icon().AddIcon(shFileInfo.hIcon);
            ::DestroyIcon(shFileInfo.hIcon);
        }
        pathInfo.m_bIconShared = false;
        pathInfoList.push_back(std::move(pathInfo));
    }
}

/** Get the icon and file type information of a path
*/
static bool GetFileInfo_Windows(const std::wstring& filePath, uint32_t* pIconId, bool bLargeIcon, std::string* szTypeName)
{
    uint32_t& nIconID = bLargeIcon ? m_impl->m_nLargeFolderIconID : m_impl->m_nSmallFolderIconID;
    if (nIconID == 0) {
        //用系统目录获取一次文件夹图标，之后所有文件夹共享该图标
        std::string shellPath;
        WCHAR szWindowsDir[MAX_PATH] = { 0 };
        if (::GetWindowsDirectoryW(szWindowsDir, MAX_PATH) > 0) {
            shellPath = StringConvert::WStringToT(szWindowsDir);
        }
        if (shellPath.empty()) {
            shellPath = _T("C:\\");
        }
        nIconID = GetShellIconID(shellPath, bLargeIcon, false, nullptr);
    }
    return nIconID;
}

uint32_t DirectoryTreeImpl::GetFileIconID(const FilePath& filePath, const std::string& fileName, bool bLargeIcon, std::string* pTypeName)
{
    std::string extension = FilePath(fileName).GetFileExtension();
    if (extension.empty()) {
        extension = _T("_noext");
    }
    extension = StringUtil::MakeLowerString(extension);
    std::string cacheKey = (bLargeIcon ? _T("L:") : _T("S:"));
    cacheKey += extension;

    auto iter = m_impl->m_fileIconCache.find(cacheKey);
    if (iter != m_impl->m_fileIconCache.end()) {
        if (pTypeName != nullptr) {
            *pTypeName = iter->second.m_typeName;
        }
        return iter->second.m_nIconID;
    }

    CachedFileIcon cachedIcon;
    cachedIcon.m_nIconID = GetShellIconID(filePath.ToString(), bLargeIcon, pTypeName != nullptr, &cachedIcon.m_typeName);
    m_impl->m_fileIconCache[cacheKey] = cachedIcon;
    if (pTypeName != nullptr) {
        *pTypeName = cachedIcon.m_typeName;
    }
    return cachedIcon.m_nIconID;
}

void DirectoryTreeImpl::GetFolderContents(const FilePath& path,
                                          const std::weak_ptr<WeakFlag>& weakFlag,
                                          bool bLargeIcon,
                                          bool bShowHiddenFiles,
                                          bool bShowSystemFiles,
                                          std::vector<DirectoryTree::PathInfo>& folderList,
                                          std::vector<DirectoryTree::PathInfo>* fileList)
{
    folderList.clear();
    if (fileList != nullptr) {
        fileList->clear();
    }
    FilePath findPath = FilePathUtil::JoinFilePath(path, FilePath("*.*"));
    WIN32_FIND_DATAW findData;
    memset(&findData, 0, sizeof(findData));
    std::wstring findPathW = StringConvert::TToWString(findPath);
    HANDLE hFind = ::FindFirstFileW(findPathW.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    const uint32_t nFolderIconID = GetFolderIconID(bLargeIcon);
    do {
        if (weakFlag.expired()) {
            //Already cancelled, terminate
            break;
        }
        bool bFolder = findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY ? true : false;
        if (!bFolder && (fileList == nullptr)) {
            //If it is not a directory and files are not needed, skip it
            continue;
        }

        if ((m_pTree != nullptr) && !m_pTree->IsShowHidenFiles()) {
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) {
                //Hidden files are not included
                continue;
            }
        }

        if ((m_pTree != nullptr) && !m_pTree->IsShowSystemFiles()) {
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) {
                //System files are not included
                continue;
            }
        }

        const bool bFolder = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (bFolder) {
            //Folder (icon is shared; fetched only once)
            pathInfo.m_bIconShared = true;
            pathInfo.m_nIconID = bLargeIcon ? m_impl->m_nLargeIconID : m_impl->m_nSmallIconID;
            uint32_t* pIconId = nullptr;
            if (pathInfo.m_nIconID == 0) {
                pIconId = &pathInfo.m_nIconID;
            }
            if (GetFileInfo_Windows(folderPath.ToStringW(), pIconId, bLargeIcon, &pathInfo.m_typeName)) {
                if (pIconId != nullptr) {
                    if (bLargeIcon) {
                        m_impl->m_nLargeIconID = *pIconId;
                    }
                    else {
                        m_impl->m_nSmallIconID = *pIconId;
                    }
                }
            }
            else {
                ASSERT(0);
            }
        }
        else {
            //File (icon is not shared; fetched for each file)
            pathInfo.m_bIconShared = true;
            if (!GetFileInfo_Windows(folderPath.ToStringW(), &pathInfo.m_nIconID, bLargeIcon, &pathInfo.m_typeName)) {
                ASSERT(0);
            }
        }
        if (bFolder) {
            //Folder
            folderList.emplace_back(std::move(pathInfo));
        }
        else {
            //Regular file
            ASSERT(fileList != nullptr);
            if (fileList != nullptr) {
                fileList->emplace_back(std::move(pathInfo));
            }            
        }
    } while (::FindNextFileW(hFind, &findData));
    ::FindClose(hFind);

    std::sort(folderList.begin(), folderList.end(), CompareDisplayName);
    if (fileList != nullptr) {
        std::sort(fileList->begin(), fileList->end(), CompareDisplayName);
    }
}

void DirectoryTreeImpl::GetDiskInfoList(const std::weak_ptr<WeakFlag>& weakFlag,
                                        bool bLargeIcon,
                                        std::vector<DirectoryTree::DiskInfo>& diskInfoList)
{
    diskInfoList.clear();
    std::vector<DirectoryTree::PathInfo> pathInfoList;
    GetRootPathInfoList(bLargeIcon, pathInfoList);
    for (DirectoryTree::PathInfo& pathInfo : pathInfoList) {
        if (weakFlag.expired()) {
            break;
        }
        if (pathInfo.m_filePath.IsEmpty()) {
            continue;
        }
        DiskUtils::DiskInfo diskInfo;
        if (!DiskUtils::GetLogicalDriveInfo(pathInfo.m_filePath.ToString(), diskInfo)) {
            //获取失败时释放该磁盘的图标，避免资源泄漏
            if ((pathInfo.m_nIconID != 0) && !pathInfo.m_bIconShared) {
                GlobalManager::Instance().Icon().RemoveIcon(pathInfo.m_nIconID);
            }
            pathInfo.m_nIconID = 0;
            continue;
        }

    if (!(dwAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
        //Not a directory
        return false;
    }
    //释放剩余未转移的图标
    DirectoryTree::ClearPathInfoList(pathInfoList);
}

    if (path.NativePath().size() == 3) {
        std::string s = path.NativePath();
        if (s.size() == 3) {
            if (((s[0] >= 'C') || (s[0] <= 'Z')) && (s[1] == ':') && (s[2]) == '\\') {
                //Root directory, always show it because the subsequent logic is not correct for it
                return true;
            }
        }
    }

    if (!m_pTree->IsShowHidenFiles()) {
        if (dwAttributes & FILE_ATTRIBUTE_HIDDEN) {
            //Hidden files are not included
            return false;
        }
    }

    if (!m_pTree->IsShowSystemFiles()) {
        if (dwAttributes & FILE_ATTRIBUTE_SYSTEM) {
            //System files are not included
            return false;
        }
    }

/** Get the "My Computer" icon
*/
static HICON GetMyComputerIcon_Windows()
{
    HICON hMyComputerIcon = nullptr;
    LPITEMIDLIST pidl;
    if (SUCCEEDED(::SHGetFolderLocation(NULL, CSIDL_DRIVES, NULL, 0, &pidl))) {
        // Successfully obtained the PIDL
        SHFILEINFO sfi = { 0 };
        if (::SHGetFileInfo((LPCTSTR)pidl, 0, &sfi, sizeof(sfi),
            SHGFI_PIDL | SHGFI_ICON | SHGFI_LARGEICON)) {
            // Successfully obtained the icon handle
            hMyComputerIcon = sfi.hIcon;
        }
    }
    ILFree(pidl);
    if (hMyComputerIcon == nullptr) {
        SHFILEINFO sfi = { 0 };
        if (::SHGetFileInfoW(L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}",
            FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
            SHGFI_ICON | SHGFI_USEFILEATTRIBUTES | SHGFI_LARGEICON)) {
            hMyComputerIcon = sfi.hIcon;
        }
    }
    if (!bShowSystemFiles && (attributes & FILE_ATTRIBUTE_SYSTEM)) {
        return false;
    }
    return true;
}

uint32_t DirectoryTreeImpl::GetMyComputerIconID() const
{
    if (m_impl->m_nMyComputerIconID == 0) {
        LPITEMIDLIST pidl = nullptr;
        if (SUCCEEDED(::SHGetFolderLocation(nullptr, CSIDL_DRIVES, nullptr, 0, &pidl)) && (pidl != nullptr)) {
            SHFILEINFOW shFileInfo;
            memset(&shFileInfo, 0, sizeof(shFileInfo));
            HICON hIcon = nullptr;
            if (SHGetFileInfoW((LPCWSTR)pidl, 0, &shFileInfo, sizeof(shFileInfo),
                               SHGFI_PIDL | SHGFI_ICON | SHGFI_SMALLICON) != 0) {
                hIcon = shFileInfo.hIcon;
            }
            ::ILFree(pidl);
            if (hIcon != nullptr) {
                m_impl->m_nMyComputerIconID = GlobalManager::Instance().Icon().AddIcon(hIcon);
                ::DestroyIcon(hIcon);
            }
        }
    }
    return m_impl->m_nMyComputerIconID;
}

} //namespace ui

#endif //DUI_BUILD_FOR_WIN


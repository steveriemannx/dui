#include "dui/Control/DirectoryTreeImpl.h"

#ifdef DUI_BUILD_FOR_WIN

#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringConvert.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/DiskUtils_Windows.h"
#include "dui/Utils/DllManager_Windows.h"
#include "dui/Utils/StringUtil.h"

#include <ShellApi.h>
#include <Shlobj.h>
#include <algorithm>
#include <cstring>

namespace ui
{

namespace
{
    /** Cached file icons (shared by file extension)
    */
    struct CachedFileIcon
    {
        uint32_t m_nIconID = 0;  //Icon ID
        std::string m_typeName;      //File type display name
    };

    /** Compare two display names (case-insensitive), used for sorting directory contents
    */
    bool CompareDisplayName(const DirectoryTree::PathInfo& lhs, const DirectoryTree::PathInfo& rhs)
    {
        return StringUtil::StringICompare(lhs.m_displayName, rhs.m_displayName) < 0;
    }

    /** Convert a drive type to a device type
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

    /** Get the icon ID of the specified path through Shell (caller must ensure the icon manager is available)
    * @param [in] shellPath Path passed to Shell
    * @param [in] bLargeIcon Whether to use a large icon
    * @param [in] bNeedTypeName Whether to retrieve the file type name
    * @param [out] typeName Returns the file type name (may be nullptr)
    * @return Icon ID; 0 means retrieval failed
    */
    uint32_t GetShellIconID(const std::string& shellPath, bool bLargeIcon, bool bNeedTypeName, std::string* typeName)
    {
        DWORD flags = (bLargeIcon ? SHGFI_LARGEICON : SHGFI_SMALLICON);
        //SHGFI_ICON must be specified explicitly; otherwise Shell will not return an icon handle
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
    /** ("Shell32.dll") handle
    */
    HMODULE m_hShell32Dll = nullptr;

    /** Shared folder icon (large icon)
    */
    uint32_t m_nLargeFolderIconID = 0;

    /** Shared folder icon (small icon)
    */
    uint32_t m_nSmallFolderIconID = 0;

    /** Shared "Computer" icon (small icon)
    */
    uint32_t m_nMyComputerIconID = 0;

    /** File icon cache (Key: size prefix + lowercase extension)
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
    //Release all shared icons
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
        m_impl->m_hShell32Dll = DllManager::Instance().LoadDll(("Shell32.dll"));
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

    //Prefer SHGetKnownFolderPath to get the path (Vista and later)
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

    //Fall back to SHGetFolderPath
    if (folder.empty() && (csidl >= 0)) {
        WCHAR szPath[MAX_PATH] = { 0 };
        if (::SHGetFolderPathW(nullptr, csidl, nullptr, SHGFP_TYPE_CURRENT, szPath) == S_OK) {
            folder = StringConvert::WStringToT(szPath);
        }
    }
    if (folder.empty() || !FilePath(folder).IsExistsDirectory()) {
        return false;
    }
    filePath = FilePath(folder);

    //Get display name and icon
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
    for (wchar_t driveChar = L'C'; driveChar <= L'Z'; ++driveChar) {
        std::wstring driverNameW(1, driveChar);
        driverNameW += L":\\";
        UINT uDriveType = ::GetDriveTypeW(driverNameW.c_str());
        if ((uDriveType != DRIVE_FIXED) &&
            (uDriveType != DRIVE_REMOVABLE) &&
            (uDriveType != DRIVE_CDROM) &&
            (uDriveType != DRIVE_REMOTE)) {
            continue;
        }

        SHFILEINFOW shFileInfo;
        memset(&shFileInfo, 0, sizeof(shFileInfo));
        DWORD flags = (bLargeIcon ? SHGFI_LARGEICON : SHGFI_SMALLICON);
        flags |= SHGFI_DISPLAYNAME | SHGFI_ICON;
        if (SHGetFileInfoW(driverNameW.c_str(), 0, &shFileInfo, sizeof(shFileInfo), flags) == 0) {
            continue;
        }

        DirectoryTree::PathInfo pathInfo;
        pathInfo.m_bFolder = true;
        pathInfo.m_filePath = FilePath(StringConvert::WStringToT(driverNameW));
        pathInfo.m_displayName = StringConvert::WStringToT(shFileInfo.szDisplayName);
        if (shFileInfo.hIcon != nullptr) {
            pathInfo.m_nIconID = GlobalManager::Instance().Icon().AddIcon(shFileInfo.hIcon);
            ::DestroyIcon(shFileInfo.hIcon);
        }
        pathInfo.m_bIconShared = false;
        pathInfoList.push_back(std::move(pathInfo));
    }
}

uint32_t DirectoryTreeImpl::GetFolderIconID(bool bLargeIcon)
{
    uint32_t& nIconID = bLargeIcon ? m_impl->m_nLargeFolderIconID : m_impl->m_nSmallFolderIconID;
    if (nIconID == 0) {
        //Get the folder icon once from the system directory, then share it across all folders
        std::string shellPath;
        WCHAR szWindowsDir[MAX_PATH] = { 0 };
        if (::GetWindowsDirectoryW(szWindowsDir, MAX_PATH) > 0) {
            shellPath = StringConvert::WStringToT(szWindowsDir);
        }
        if (shellPath.empty()) {
            shellPath = ("C:\\");
        }
        nIconID = GetShellIconID(shellPath, bLargeIcon, false, nullptr);
    }
    return nIconID;
}

uint32_t DirectoryTreeImpl::GetFileIconID(const FilePath& filePath, const std::string& fileName, bool bLargeIcon, std::string* pTypeName)
{
    std::string extension = FilePath(fileName).GetFileExtension();
    if (extension.empty()) {
        extension = ("_noext");
    }
    extension = StringUtil::MakeLowerString(extension);
    std::string cacheKey = (bLargeIcon ? ("L:") : ("S:"));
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

    FilePath dirPath = path;
    dirPath.NormalizeDirectoryPath();
    std::string findPath = dirPath.ToString();
    if (!findPath.empty() && (findPath.back() != ('\\'))) {
        findPath += ("\\");
    }
    findPath += ("*");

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
            break;
        }
        std::string fileName = StringConvert::WStringToT(findData.cFileName);
        if ((fileName == (".")) || (fileName == (".."))) {
            continue;
        }
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_HIDDEN) {
            if (!bShowHiddenFiles) {
                continue;
            }
        }
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_SYSTEM) {
            if (!bShowSystemFiles) {
                continue;
            }
        }

        const bool bFolder = (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        if (bFolder) {
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                //Skip directory symbolic links/junctions to avoid recursion
                continue;
            }
            DirectoryTree::PathInfo pathInfo;
            pathInfo.m_bFolder = true;
            pathInfo.m_displayName = fileName;
            pathInfo.m_filePath = dirPath;
            pathInfo.m_filePath.JoinFilePath(FilePath(fileName));
            pathInfo.m_nIconID = nFolderIconID;
            pathInfo.m_bIconShared = true;
            pathInfo.m_lastWriteTime.FromFileTime(findData.ftLastWriteTime);
            folderList.push_back(std::move(pathInfo));
        }
        else if (fileList != nullptr) {
            DirectoryTree::PathInfo pathInfo;
            pathInfo.m_bFolder = false;
            pathInfo.m_displayName = fileName;
            pathInfo.m_filePath = dirPath;
            pathInfo.m_filePath.JoinFilePath(FilePath(fileName));

            std::string typeName;
            pathInfo.m_nIconID = GetFileIconID(pathInfo.m_filePath, fileName, bLargeIcon, &typeName);
            pathInfo.m_typeName = typeName;
            pathInfo.m_fileSize = ((uint64_t)findData.nFileSizeHigh << 32) | (uint64_t)findData.nFileSizeLow;
            pathInfo.m_bIconShared = true;
            pathInfo.m_lastWriteTime.FromFileTime(findData.ftLastWriteTime);
            fileList->push_back(std::move(pathInfo));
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
            //Release the disk icon on failure to avoid resource leaks
            if ((pathInfo.m_nIconID != 0) && !pathInfo.m_bIconShared) {
                GlobalManager::Instance().Icon().RemoveIcon(pathInfo.m_nIconID);
            }
            pathInfo.m_nIconID = 0;
            continue;
        }

        DirectoryTree::DiskInfo info;
        info.m_displayName = pathInfo.m_displayName;
        info.m_nIconID = pathInfo.m_nIconID;
        info.m_bIconShared = pathInfo.m_bIconShared;
        info.m_filePath = pathInfo.m_filePath;
        info.m_volumeName = diskInfo.m_volumeName;
        info.m_volumeType = diskInfo.m_volumeType;
        info.m_deviceType = GetDeviceTypeFromDrive(pathInfo.m_filePath.ToString());
        info.m_fileSystem = diskInfo.m_fileSystem;
        info.m_mountOn = pathInfo.m_filePath.ToString();
        info.m_totalBytes = diskInfo.m_totalBytes;
        info.m_freeBytes = diskInfo.m_freeBytes;
        diskInfoList.push_back(std::move(info));

        //Icon ownership has been transferred to diskInfoList
        pathInfo.m_nIconID = 0;
    }
    //Release remaining icons that were not transferred
    DirectoryTree::ClearPathInfoList(pathInfoList);
}

bool DirectoryTreeImpl::NeedShowDirPath(const FilePath& path, bool bShowHiddenFiles, bool bShowSystemFiles) const
{
    if (path.IsEmpty()) {
        return true;
    }

    //Drive root directories are always displayed
    std::string nativePath = path.ToString();
    if ((nativePath.size() == 3) && (nativePath[1] == (':')) && (nativePath[2] == ('\\'))) {
        wchar_t ch = nativePath[0];
        if (ch >= L'a' && ch <= L'z') {
            ch = (wchar_t)(ch - L'a' + L'A');
        }
        if ((ch >= L'C') && (ch <= L'Z')) {
            return true;
        }
    }

    if (!path.IsExistsDirectory()) {
        return false;
    }

    //Note: use ToStringW() to get the UTF-16 encoded path directly; do not write TToWString(path.NativePathA()):
    //In non-Unicode builds, NativePathA() returns a locally ANSI-encoded string, which is then converted as UTF-8 and fails, causing path checks with Chinese and other characters to be wrong
    std::wstring pathW = path.ToStringW();
    DWORD attributes = ::GetFileAttributesW(pathW.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
        return false;
    }
    if (!bShowHiddenFiles && (attributes & FILE_ATTRIBUTE_HIDDEN)) {
        return false;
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


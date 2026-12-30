#include "dui/Control/DirectoryTreeImpl.h"

#if defined (DUI_BUILD_FOR_LINUX_LIKE) || defined (DUI_BUILD_FOR_MACOS)

#include "dui/Core/GlobalManager.h"
#include "dui/Utils/FilePath.h"
#include "dui/Utils/FileTime.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Utils/StringUtil.h"

#include <filesystem>
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <strings.h>
#include <sys/stat.h>
#include <sys/statvfs.h>

#if defined (DUI_BUILD_FOR_MACOS) || defined (DUI_BUILD_FOR_FREEBSD)
#include <sys/mount.h>
#else
#include <sys/statvfs.h>
#endif

namespace ui
{

namespace
{
    /** Mount point information (unified data structure across platforms)
    */
    struct MountRecord
    {
        std::string m_device;      // Device name, e.g. "/dev/sda2"
        std::string m_mountPoint;  // Mount point, e.g. "/"
        std::string m_fileSystem;  // File system type, e.g. "ext4"
        uint64_t m_totalBytes = 0; // Total capacity (bytes)
        uint64_t m_freeBytes = 0;  // Free capacity (bytes)
    };

    /** Compares two display names (case-insensitive), used for sorting directory contents
    */
    bool CompareDisplayName(const DirectoryTree::PathInfo& lhs, const DirectoryTree::PathInfo& rhs)
    {
        return ::strcasecmp(lhs.m_displayName.c_str(), rhs.m_displayName.c_str()) < 0;
    }

#if defined (DUI_BUILD_FOR_LINUX)
    /** Restores octal escape characters in the mount table (e.g. "\\040" represents a space)
    */
    std::string UnescapeMountPath(const std::string& value)
    {
        std::string result;
        result.reserve(value.size());
        for (size_t i = 0; i < value.size(); ++i) {
            if ((value[i] == '\\') && ((i + 3) < value.size()) &&
                (value[i + 1] >= '0') && (value[i + 1] <= '7') &&
                (value[i + 2] >= '0') && (value[i + 2] <= '7') &&
                (value[i + 3] >= '0') && (value[i + 3] <= '7')) {
                int ch = (value[i + 1] - '0') * 64 + (value[i + 2] - '0') * 8 + (value[i + 3] - '0');
                result.push_back((char)ch);
                i += 3;
            }
            else {
                result.push_back(value[i]);
            }
        }
        return result;
    }
#endif //DUI_BUILD_FOR_LINUX

    /** Determines whether a mount is a virtual file system that should be skipped
    */
    bool ShouldSkipMount(const MountRecord& mountRecord)
    {
        const std::string& fsType = mountRecord.m_fileSystem;
        if ((fsType == "proc") || (fsType == "sysfs") || (fsType == "tmpfs") ||
            (fsType == "devtmpfs") || (fsType == "devpts") || (fsType == "cgroup") ||
            (fsType == "cgroup2") || (fsType == "debugfs") || (fsType == "tracefs") ||
            (fsType == "securityfs") || (fsType == "pstore") || (fsType == "mqueue") ||
            (fsType == "hugetlbfs") || (fsType == "fusectl") || (fsType == "configfs") ||
            (fsType == "bpf") || (fsType == "rpc_pipefs") || (fsType == "nfsd") ||
            (fsType == "devfs") || (fsType == "autofs") || (fsType == "fdescfs")) {
            return true;
        }
#if defined (DUI_BUILD_FOR_MACOS)
        // Internal macOS APFS volumes are not exposed as user-visible disks
        if ((mountRecord.m_mountPoint.find("/System/Volumes/") == 0) ||
            (mountRecord.m_mountPoint.find("/private/var/vm") == 0)) {
            return true;
        }
#endif
        return false;
    }

    /** Determines whether it is a network file system
    */
    bool IsNetworkFileSystem(const std::string& fsType)
    {
        return (fsType == "nfs") || (fsType == "nfs4") || (fsType == "cifs") ||
               (fsType == "smbfs") || (fsType == "afpfs") || (fsType == "webdav") ||
               (fsType == "9p") || (fsType == "sshfs") || (fsType == "davfs");
    }

#if defined (DUI_BUILD_FOR_LINUX)
    /** Gets the base name of a device name (removing the partition number)
    * e.g.: sda1 -> sda, nvme0n1p1 -> nvme0n1, mmcblk0p1 -> mmcblk0
    */
    std::string GetBaseDevice(const std::string& devicePath)
    {
        const std::string devPrefix = "/dev/";
        if (devicePath.compare(0, devPrefix.size(), devPrefix) != 0) {
            return std::string();
        }
        std::string devName = devicePath.substr(devPrefix.size());
        if (devName.empty()) {
            return std::string();
        }

        // nvme/mmcblk-type partitions use a "p<number>" suffix
        size_t pos = devName.find_last_of('p');
        if ((pos != std::string::npos) && (pos > 0) && ((pos + 1) < devName.size())) {
            bool bAllDigits = true;
            for (size_t i = pos + 1; i < devName.size(); ++i) {
                if (!std::isdigit((unsigned char)devName[i])) {
                    bAllDigits = false;
                    break;
                }
            }
            if (bAllDigits) {
                return devName.substr(0, pos);
            }
        }

        // Whole-disk device names for nvme/mmcblk themselves end with a digit, so the digit must not be stripped
        if ((devName.compare(0, 4, "nvme") == 0) || (devName.compare(0, 6, "mmcblk") == 0)) {
            return devName;
        }

        // Normal disks use a trailing digit suffix for partitions, e.g. sda1 -> sda
        size_t end = devName.size();
        while ((end > 0) && std::isdigit((unsigned char)devName[end - 1])) {
            --end;
        }
        if (end > 0 && end < devName.size()) {
            return devName.substr(0, end);
        }
        return devName;
    }

    /** Reads the first content in a file (used to read sysfs attributes)
    */
    std::string ReadFirstLine(const std::string& filePath)
    {
        std::ifstream file(filePath.c_str());
        if (!file.is_open()) {
            return std::string();
        }
        std::string line;
        std::getline(file, line);
        return line;
    }
#endif //DUI_BUILD_FOR_LINUX

    /** Determines the device type
    */
    DirectoryTree::DeviceType DetectDeviceType(const std::string& device, const std::string& fsType)
    {
        if (IsNetworkFileSystem(fsType)) {
            return (fsType == "nfs") || (fsType == "nfs4") ? DirectoryTree::DeviceType::NFS
                                                           : DirectoryTree::DeviceType::SHARE;
        }
        if ((fsType == "iso9660") || (fsType == "udf") || (fsType == "cd9660")) {
            return DirectoryTree::DeviceType::CDROM;
        }
        if ((fsType == "tmpfs") || (fsType == "ramfs")) {
            return DirectoryTree::DeviceType::RAMDISK;
        }
        if (device.compare(0, 9, "/dev/loop") == 0) {
            return DirectoryTree::DeviceType::LOOP;
        }
        if ((device.compare(0, 11, "/dev/mapper") == 0) || (device.compare(0, 8, "/dev/dm-") == 0)) {
            return DirectoryTree::DeviceType::VIRT_DISK;
        }
        if (device.compare(0, 5, "/dev/") != 0) {
            // Non-block device (e.g. "server:/share")
            return DirectoryTree::DeviceType::SHARE;
        }

#if defined (DUI_BUILD_FOR_LINUX)
        std::string baseDevice = GetBaseDevice(device);
        if (baseDevice.empty()) {
            return DirectoryTree::DeviceType::UNKNOWN;
        }
        if (baseDevice.compare(0, 4, "nvme") == 0) {
            return DirectoryTree::DeviceType::NVME;
        }
        if (baseDevice.compare(0, 6, "mmcblk") == 0) {
            return DirectoryTree::DeviceType::SD_CARD;
        }
        std::string sysBlockPath = "/sys/block/" + baseDevice;
        struct stat statBuffer;
        if (::stat(sysBlockPath.c_str(), &statBuffer) != 0) {
            return DirectoryTree::DeviceType::UNKNOWN;
        }
        std::string removable = ReadFirstLine(sysBlockPath + "/removable");
        if (!removable.empty() && (removable[0] == '1')) {
            return DirectoryTree::DeviceType::USB;
        }
        std::string rotational = ReadFirstLine(sysBlockPath + "/queue/rotational");
        if (!rotational.empty()) {
            if (rotational[0] == '0') {
                return DirectoryTree::DeviceType::SSD;
            }
            return DirectoryTree::DeviceType::HDD;
        }
        return DirectoryTree::DeviceType::HDD;
#else
        if (device.compare(0, 10, "/dev/disk") == 0) {
            return DirectoryTree::DeviceType::UNKNOWN;
        }
        return DirectoryTree::DeviceType::UNKNOWN;
#endif
    }

    /** Gets the drive icon file
    */
    std::string GetDriveIconImage(DirectoryTree::DeviceType deviceType)
    {
        if (deviceType == DirectoryTree::DeviceType::CDROM) {
            return ("public/filesystem/drive-cdrom.svg");
        }
        if ((deviceType == DirectoryTree::DeviceType::USB) || (deviceType == DirectoryTree::DeviceType::SD_CARD)) {
            return ("public/filesystem/drive-harddisk-usb.svg");
        }
        return ("public/filesystem/drive-harddisk.svg");
    }

#if defined (DUI_BUILD_FOR_MACOS) || defined (DUI_BUILD_FOR_FREEBSD)
    /** Gets the mount point list (macOS/FreeBSD use getmntinfo)
    */
    void GetMountRecords(std::vector<MountRecord>& mountRecords)
    {
        struct statfs* mounts = nullptr;
        int count = ::getmntinfo(&mounts, MNT_NOWAIT);
        if ((count <= 0) || (mounts == nullptr)) {
            return;
        }
        for (int i = 0; i < count; ++i) {
            MountRecord record;
            record.m_device = mounts[i].f_mntfromname;
            record.m_mountPoint = mounts[i].f_mntonname;
            record.m_fileSystem = mounts[i].f_fstypename;
            record.m_totalBytes = (uint64_t)mounts[i].f_blocks * (uint64_t)mounts[i].f_bsize;
            record.m_freeBytes = (uint64_t)mounts[i].f_bavail * (uint64_t)mounts[i].f_bsize;
            if (ShouldSkipMount(record)) {
                continue;
            }
            if ((record.m_mountPoint != "/") &&
                (record.m_mountPoint.find("/Volumes/") != 0) &&
                !IsNetworkFileSystem(record.m_fileSystem) &&
                (record.m_fileSystem != "cd9660") && (record.m_fileSystem != "udf")) {
                continue;
            }
            mountRecords.push_back(record);
        }
    }
#else
    /** Gets the mount point list (Linux uses /proc/mounts)
    */
    void GetMountRecords(std::vector<MountRecord>& mountRecords)
    {
        std::ifstream file("/proc/mounts");
        if (!file.is_open()) {
            return;
        }
        std::string line;
        while (std::getline(file, line)) {
            char device[512] = { 0 };
            char mountPoint[512] = { 0 };
            char fsType[512] = { 0 };
            if (::sscanf(line.c_str(), "%511s %511s %511s", device, mountPoint, fsType) != 3) {
                continue;
            }
            MountRecord record;
            record.m_device = device;
            record.m_mountPoint = UnescapeMountPath(mountPoint);
            record.m_fileSystem = fsType;
            if (ShouldSkipMount(record)) {
                continue;
            }
            struct statvfs vfsBuffer;
            if (::statvfs(record.m_mountPoint.c_str(), &vfsBuffer) == 0) {
                record.m_totalBytes = (uint64_t)vfsBuffer.f_blocks * (uint64_t)vfsBuffer.f_frsize;
                record.m_freeBytes = (uint64_t)vfsBuffer.f_bavail * (uint64_t)vfsBuffer.f_frsize;
            }
            mountRecords.push_back(record);
        }
    }
#endif

    /** Gets the current user's home directory
    */
    std::string GetHomePath()
    {
        const char* home = ::getenv("HOME");
        if ((home == nullptr) || (home[0] == '\0')) {
            return "/";
        }
        return home;
    }
}

struct DirectoryTreeImpl::TImpl
{
    /** Shared folder icon
    */
    uint32_t m_nFolderIconID = 0;

    /** Shared file icon
    */
    uint32_t m_nFileIconID = 0;

    /** Shared "computer" icon
    */
    uint32_t m_nMyComputerIconID = 0;

    /** Shared disk icons (cached by device type)
    */
    std::map<std::string, uint32_t> m_driveIconMap;
};

DirectoryTreeImpl::DirectoryTreeImpl(DirectoryTree* pTree):
    m_pTree(pTree)
{
    m_impl = new TImpl;
}

DirectoryTreeImpl::~DirectoryTreeImpl()
{
    if (m_impl->m_nFolderIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nFolderIconID);
        m_impl->m_nFolderIconID = 0;
    }
    if (m_impl->m_nFileIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nFileIconID);
        m_impl->m_nFileIconID = 0;
    }
    if (m_impl->m_nMyComputerIconID != 0) {
        GlobalManager::Instance().Icon().RemoveIcon(m_impl->m_nMyComputerIconID);
        m_impl->m_nMyComputerIconID = 0;
    }
    for (const auto& iter : m_impl->m_driveIconMap) {
        if (iter.second != 0) {
            GlobalManager::Instance().Icon().RemoveIcon(iter.second);
        }
    }
    m_impl->m_driveIconMap.clear();

    delete m_impl;
    m_impl = nullptr;
}

bool DirectoryTreeImpl::GetVirtualDirectoryInfo(VirtualDirectoryType type, FilePath& filePath, std::string& displayName, uint32_t& nIconID)
{
    filePath.Clear();
    displayName.clear();
    nIconID = 0;

    std::string subDir;
    std::string iconFile;
    switch (type) {
    case VirtualDirectoryType::kUserHome:
        subDir.clear();
        iconFile = ("public/filesystem/folder-home.svg");
        break;
    case VirtualDirectoryType::kDesktop:
        subDir = "Desktop";
        iconFile = ("public/filesystem/folder-desktop.svg");
        break;
    case VirtualDirectoryType::kDocuments:
        subDir = "Documents";
        iconFile = ("public/filesystem/folder-documents.svg");
        break;
    case VirtualDirectoryType::kPictures:
        subDir = "Pictures";
        iconFile = ("public/filesystem/folder-pictures.svg");
        break;
    case VirtualDirectoryType::kMusic:
        subDir = "Music";
        iconFile = ("public/filesystem/folder-music.svg");
        break;
    case VirtualDirectoryType::kVideos:
        subDir = "Videos";
        iconFile = ("public/filesystem/folder-videos.svg");
        break;
    case VirtualDirectoryType::kDownloads:
        subDir = "Downloads";
        iconFile = ("public/filesystem/folder-download.svg");
        break;
    default:
        return false;
    }

    std::string path = GetHomePath();
    if (!subDir.empty()) {
        if (path.size() > 1) {
            path += "/";
        }
        path += subDir;
    }
    FilePath dirPath(path);
    if (!dirPath.IsExistsDirectory()) {
        return false;
    }
    filePath = dirPath;
    nIconID = GlobalManager::Instance().Icon().AddIcon(iconFile);
    // When displayName is empty, the caller uses the passed language ID
    return true;
}

uint32_t DirectoryTreeImpl::GetFolderIconID(bool /*bLargeIcon*/)
{
    if (m_impl->m_nFolderIconID == 0) {
        m_impl->m_nFolderIconID = GlobalManager::Instance().Icon().AddIcon(("public/filesystem/folder.svg"));
    }
    return m_impl->m_nFolderIconID;
}

uint32_t DirectoryTreeImpl::GetFileIconID(const FilePath& /*filePath*/, const std::string& /*fileName*/,
                                          bool /*bLargeIcon*/, std::string* pTypeName)
{
    if (pTypeName != nullptr) {
        pTypeName->clear();
    }
    if (m_impl->m_nFileIconID == 0) {
        m_impl->m_nFileIconID = GlobalManager::Instance().Icon().AddIcon(("public/filesystem/file.svg"));
    }
    return m_impl->m_nFileIconID;
}

uint32_t DirectoryTreeImpl::GetDriveIconID(DirectoryTree::DeviceType deviceType)
{
    std::string iconFile = GetDriveIconImage(deviceType);
    auto iter = m_impl->m_driveIconMap.find(iconFile);
    if (iter != m_impl->m_driveIconMap.end()) {
        return iter->second;
    }
    uint32_t nIconID = GlobalManager::Instance().Icon().AddIcon(iconFile);
    m_impl->m_driveIconMap[iconFile] = nIconID;
    return nIconID;
}

void DirectoryTreeImpl::GetRootPathInfoList(bool bLargeIcon, std::vector<DirectoryTree::PathInfo>& pathInfoList)
{
    pathInfoList.clear();

    // Root directory
    DirectoryTree::PathInfo rootInfo;
    rootInfo.m_bFolder = true;
    rootInfo.m_displayName = ("/");
    rootInfo.m_filePath = FilePath(("/"));
    rootInfo.m_nIconID = GetDriveIconID(DirectoryTree::DeviceType::UNKNOWN);
    rootInfo.m_bIconShared = true;
    pathInfoList.push_back(std::move(rootInfo));

    std::vector<MountRecord> mountRecords;
    GetMountRecords(mountRecords);
    for (const MountRecord& record : mountRecords) {
        if (record.m_mountPoint == "/") {
            continue;
        }
        DirectoryTree::PathInfo pathInfo;
        pathInfo.m_bFolder = true;
        pathInfo.m_displayName = record.m_mountPoint;
        pathInfo.m_filePath = FilePath(record.m_mountPoint);
        pathInfo.m_nIconID = GetDriveIconID(DetectDeviceType(record.m_device, record.m_fileSystem));
        pathInfo.m_bIconShared = true;
        pathInfoList.push_back(std::move(pathInfo));
    }
    UNUSED_VARIABLE(bLargeIcon);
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
    std::error_code errorCode;
    std::filesystem::directory_iterator iter(dirPath.ToString(), errorCode);
    if (errorCode) {
        return;
    }
    std::filesystem::directory_iterator endIter;

    const uint32_t nFolderIconID = GetFolderIconID(bLargeIcon);
    for (; iter != endIter; iter.increment(errorCode)) {
        if (errorCode) {
            errorCode.clear();
            continue;
        }
        if (weakFlag.expired()) {
            break;
        }

        const std::filesystem::directory_entry& entry = *iter;
        std::error_code entryError;
        if (entry.is_symlink(entryError)) {
            entryError.clear();
            continue;
        }
        std::string fileName = entry.path().filename().string();
        if (fileName.empty() || (fileName == (".")) || (fileName == (".."))) {
            continue;
        }
        if ((fileName[0] == ('.')) && !bShowHiddenFiles) {
            continue;
        }

        bool bFolder = entry.is_directory(entryError);
        if (entryError) {
            entryError.clear();
            continue;
        }
        if (!bFolder) {
            if (fileList == nullptr) {
                continue;
            }
            if (!entry.is_regular_file(entryError)) {
                entryError.clear();
                continue;
            }
        }

        struct stat statBuffer;
        if (::stat(entry.path().native().c_str(), &statBuffer) != 0) {
            continue;
        }

        DirectoryTree::PathInfo pathInfo;
        pathInfo.m_bFolder = bFolder;
        pathInfo.m_displayName = fileName;
        pathInfo.m_filePath = dirPath;
        pathInfo.m_filePath.JoinFilePath(FilePath(fileName));
        pathInfo.m_lastWriteTime.FromSecondsSinceEpoch((uint64_t)statBuffer.st_mtime);
        if (bFolder) {
            pathInfo.m_nIconID = nFolderIconID;
            pathInfo.m_bIconShared = true;
            folderList.push_back(std::move(pathInfo));
        }
        else {
            std::string typeName;
            pathInfo.m_nIconID = GetFileIconID(pathInfo.m_filePath, fileName, bLargeIcon, &typeName);
            pathInfo.m_typeName = typeName;
            pathInfo.m_fileSize = (uint64_t)statBuffer.st_size;
            pathInfo.m_bIconShared = true;
            fileList->push_back(std::move(pathInfo));
        }
    }

    std::sort(folderList.begin(), folderList.end(), CompareDisplayName);
    if (fileList != nullptr) {
        std::sort(fileList->begin(), fileList->end(), CompareDisplayName);
    }
    UNUSED_VARIABLE(bShowSystemFiles);
}

void DirectoryTreeImpl::GetDiskInfoList(const std::weak_ptr<WeakFlag>& weakFlag,
                                        bool bLargeIcon,
                                        std::vector<DirectoryTree::DiskInfo>& diskInfoList)
{
    diskInfoList.clear();
    std::vector<MountRecord> mountRecords;
    GetMountRecords(mountRecords);
    for (const MountRecord& record : mountRecords) {
        if (weakFlag.expired()) {
            break;
        }
        if (record.m_mountPoint == "/") {
            continue;
        }
        DirectoryTree::DiskInfo diskInfo;
        diskInfo.m_displayName = record.m_mountPoint;
        diskInfo.m_filePath = FilePath(record.m_mountPoint);
        diskInfo.m_volumeName = record.m_device;
        diskInfo.m_deviceType = DetectDeviceType(record.m_device, record.m_fileSystem);
        diskInfo.m_fileSystem = record.m_fileSystem;
        diskInfo.m_mountOn = record.m_mountPoint;
        diskInfo.m_totalBytes = record.m_totalBytes;
        diskInfo.m_freeBytes = record.m_freeBytes;
        diskInfo.m_nIconID = GetDriveIconID(diskInfo.m_deviceType);
        diskInfo.m_bIconShared = true;
        diskInfoList.push_back(std::move(diskInfo));
    }
    UNUSED_VARIABLE(bLargeIcon);
}

bool DirectoryTreeImpl::NeedShowDirPath(const FilePath& path, bool bShowHiddenFiles, bool bShowSystemFiles) const
{
    if (path.IsEmpty()) {
        return true;
    }
    if (!path.IsExistsDirectory()) {
        return false;
    }
    std::string fileName = path.GetFileName();
    if (!bShowHiddenFiles && !fileName.empty() && (fileName[0] == ('.'))) {
        return false;
    }
#if defined (DUI_BUILD_FOR_MACOS)
    struct stat statBuffer;
    if (::stat(path.ToString().c_str(), &statBuffer) == 0) {
        if (!bShowHiddenFiles && (statBuffer.st_flags & UF_HIDDEN)) {
            return false;
        }
    }
#endif
    UNUSED_VARIABLE(bShowSystemFiles);
    return true;
}

uint32_t DirectoryTreeImpl::GetMyComputerIconID() const
{
    if (m_impl->m_nMyComputerIconID == 0) {
        m_impl->m_nMyComputerIconID = GlobalManager::Instance().Icon().AddIcon(("public/filesystem/computer.svg"));
    }
    return m_impl->m_nMyComputerIconID;
}

} //namespace ui

#endif //DUI_BUILD_FOR_LINUX_LIKE || DUI_BUILD_FOR_MACOS


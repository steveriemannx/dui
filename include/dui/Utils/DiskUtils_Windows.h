#ifndef EXAMPLES_DISK_UTILS_WINDOWS_H_
#define EXAMPLES_DISK_UTILS_WINDOWS_H_

#include "dui/dui_config.h"

#ifdef DUI_BUILD_FOR_WIN
#include <string>
#include <vector>

namespace ui
{

/** Disk partition information helper class (string encoding type: UTF-16 or UTF-8)
*   Provides local drive enumeration, partition information queries, and free space calculation; available only on Windows.
*/
class DUI_API DiskUtils
{
public:

    /** Detailed information of a disk partition
    */
    struct DiskInfo
    { 
        /** Partition volume label (may be an empty string)
        */
        std::string m_volumeName;
        
        /** Partition type name, such as "Local Disk", "Removable Disk", etc.
        */
        std::string m_volumeType;
        
        /** File system type, such as NTFS; empty string when there is no file system
        */
        std::string m_fileSystem;
        
        /** Cluster size (in bytes); 0 if the query fails
        */
        uint32_t m_clusterBytes = 0;
        
        /** Total size (in bytes)
        */
        uint64_t m_totalBytes = 0;
        
        /** Available space (in bytes)
        */
        uint64_t m_freeBytes = 0;
        
        /** Whether file system information was obtained successfully (when false, cluster size and capacity fields are all 0)
        */
        bool m_hasFileSystem = false;
    };
    
public:
    
    /** Get the list of local drives
    * @param [out] driveList Returns the list of local drives, with drive names such as "C:\\"; results are appended to the list without clearing existing content
    * @return Returns true on success, otherwise false
    */
    static bool GetLogicalDriveList(std::vector<std::string>& driveList);
    
    /** Get partition information
    * @param [in] driveString Drive name, such as "C:\\"
    * @param [out] diskInfo Returns the corresponding disk information; not modified when the query fails
    * @return Returns true on success, otherwise false
    */
    static bool GetLogicalDriveInfo(const std::string& driveString, DiskInfo& diskInfo);

    /** Get the drive letter of the disk containing a path
    * @param [in] path Current path
    * @return Drive letter name such as "C:\\"; returns an empty string if the path does not start with a drive letter (too short or the second character is not ':')
    */
    static std::string GetDriveFromDirectoryPath(const std::string& path);

    /** Get the drive letter of the local disk with the most free space (fixed disks only)
    * @return Returns the drive letter such as "C:\\"; returns an empty string when no local disk is available
    */
    static std::string GetMaxFreeSpaceLocalDisk();

    /** Get the free disk space of the specified directory
    * @param [in] fullDirectory Full path of the file or directory
    * @return Free disk space size (in bytes); returns 0 on failure
    */
    static uint64_t GetFreeDiskSpace(const std::string& fullDirectory);
};

}//namespace ui

#endif //DUI_BUILD_FOR_WIN

#endif //EXAMPLES_DISK_UTILS_WINDOWS_H_

#ifndef UI_CONTROL_DIRECTORYTREE_IMPL_H_
#define UI_CONTROL_DIRECTORYTREE_IMPL_H_

#include "dui/Control/DirectoryTree.h"
#include <memory>

namespace ui
{
class DirectoryTree;

/** Implementation interface for enumerating the file system directory tree structure
*/
class DirectoryTreeImpl
{
public:
    explicit DirectoryTreeImpl(DirectoryTree* pTree);
    DirectoryTreeImpl(const DirectoryTreeImpl& r) = delete;
    DirectoryTreeImpl& operator=(const DirectoryTreeImpl& r) = delete;
    ~DirectoryTreeImpl();

public:
    /** Gets the real path / display name / icon of a virtual directory (icon size: 16*16)
    * @param [in] type Type of the virtual directory
    * @param [out] filePath Real path of the virtual directory
    * @param [out] displayName Display name of the virtual directory
    * @param [out] nIconID Associated icon of the virtual directory (the return value of GlobalManager::Instance().Icon().AddIcon; the implementation class must add the icon to the manager)
    * @return Returns true on success, false on failure
    */
    bool GetVirtualDirectoryInfo(VirtualDirectoryType type, FilePath& filePath, std::string& displayName, uint32_t& nIconID);

    /** Gets the list of path nodes under all root directories (on Windows, returns all drive node data)
    * @param [in] bLargeIcon Whether to get large icons
    * @param [out] pathInfoList Returns all drive node data (icon size: 16*16)
    */
    void GetRootPathInfoList(bool bLargeIcon, std::vector<DirectoryTree::PathInfo>& pathInfoList);

    /** Gets the list of subdirectories and files under the specified path (this function is called on a worker thread; accessing control member variables is forbidden)
    * @param [in] path Directory
    * @param [in] weakFlag Cancellation flag; if the associated control is no longer valid, the operation is cancelled
    * @param [in] bLargeIcon Whether to use large icons (32*32 for large icons, 16*16 for small icons)
    * @param [in] bShowHiddenFiles Whether to show hidden files (snapshot value passed from the UI thread)
    * @param [in] bShowSystemFiles Whether to show system files (snapshot value passed from the UI thread)
    * @param [out] folderList Returns all subdirectories under path
    * @param [out] fileList Returns all files under path (may be nullptr, meaning no file list is needed)
    */
    void GetFolderContents(const FilePath& path,
                           const std::weak_ptr<WeakFlag>& weakFlag,
                           bool bLargeIcon,
                           bool bShowHiddenFiles,
                           bool bShowSystemFiles,
                           std::vector<DirectoryTree::PathInfo>& folderList,
                           std::vector<DirectoryTree::PathInfo>* fileList);

    /** Gets the disk list in "Computer" (on Windows, the drive list; on other platforms, the list of mounted nodes)
    * @param [in] weakFlag Cancellation flag; if the associated control is no longer valid, the operation is cancelled
    * @param [in] bLargeIcon Whether to use large icons (32*32 for large icons, 16*16 for small icons)
    * @param [out] diskInfoList Returns the disk list
    */
    void GetDiskInfoList(const std::weak_ptr<WeakFlag>& weakFlag,
                         bool bLargeIcon,
                         std::vector<DirectoryTree::DiskInfo>& diskInfoList);

    /** Whether this directory should be displayed (determined from the property settings; this function is called on a worker thread)
    * @param [in] path Directory path
    * @param [in] bShowHiddenFiles Whether to show hidden files (snapshot value passed from the UI thread)
    * @param [in] bShowSystemFiles Whether to show system files (snapshot value passed from the UI thread)
    */
    bool NeedShowDirPath(const FilePath& path, bool bShowHiddenFiles, bool bShowSystemFiles) const;

    /** Gets the Computer icon ID
    */
    uint32_t GetMyComputerIconID() const;

    /** Gets the shared folder icon ID
    * @param [in] bLargeIcon Whether to use a large icon
    */
    uint32_t GetFolderIconID(bool bLargeIcon);

private:

    /** Gets the shared file icon ID (cached by extension)
    * @param [in] filePath Full path of the file
    * @param [in] fileName File name (used to extract the extension)
    * @param [in] bLargeIcon Whether to use a large icon
    * @param [out] pTypeName Returns the file type display name; may be nullptr
    */
    uint32_t GetFileIconID(const FilePath& filePath, const std::string& fileName, bool bLargeIcon, std::string* pTypeName);

#ifndef DUI_BUILD_FOR_WIN
    /** Gets the shared drive icon ID (cached by device type)
    * @param [in] deviceType Device type
    */
    uint32_t GetDriveIconID(DirectoryTree::DeviceType deviceType);
#endif

private:
    /** Directory tree UI interface
    */
    DirectoryTree* m_pTree;

private:
    /** Private implementation data
    */
    struct TImpl;
    std::unique_ptr<TImpl> m_impl;
};

}

#endif // UI_CONTROL_DIRECTORYTREE_IMPL_H_

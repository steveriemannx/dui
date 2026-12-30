#ifndef UI_CONTROL_DIRECTORYTREE_H_
#define UI_CONTROL_DIRECTORYTREE_H_

#include "dui/Control/TreeView.h"
#include "dui/Utils/FileTime.h"
#include <vector>
#include <map>
#include <unordered_map>
#include <memory>
#include <atomic>

namespace ui
{
/** Virtual directory types
*/
enum class DUI_API VirtualDirectoryType
{
    kUserHome,  // Home folder
    kDesktop,   // Desktop
    kDocuments, // Documents
    kPictures,  // Pictures
    kMusic,     // Music
    kVideos,    // Videos
    kDownloads, // Downloads
};

class DirectoryTreeImpl;

/** File system directory tree structure
*/
class DUI_API DirectoryTree: public TreeView
{
public:
    typedef TreeView BaseClass;

    /** Attribute information for a file or path
    */
    struct PathInfo
    {
        FilePath m_filePath;        // File path
        std::string m_displayName;      // Display name
        std::string m_typeName;         // File type
        uint64_t m_fileSize = 0;    // File size
        FileTime m_lastWriteTime;   // Modification time
        uint32_t m_nIconID = 0;     // Associated icon ID (return value of GlobalManager::Instance().Icon().AddIcon; the implementation class must add the icon to the manager)
        bool m_bIconShared = false; // Whether the icon referenced by this icon ID is shared (shared icons must not be released)
        bool m_bFolder = true;      // Whether it is a directory
    };

    /** Callback prototype: used to display data associated with folder contents
    */
    typedef std::function<void (ui::TreeNode* pTreeNode, const ui::FilePath& path,
                                const std::shared_ptr<std::vector<ui::DirectoryTree::PathInfo>>& folderList,
                                const std::shared_ptr<std::vector<ui::DirectoryTree::PathInfo>>& fileList)> ShowFolderContentsEvent;

    /** Device type enum (common to all platforms)
    */
    enum class DeviceType
    {
        UNKNOWN,    // Unknown device
        HDD,        // Hard disk drive (Windows local disk, e.g. /dev/sdX)
        SSD,        // SATA solid-state drive
        NVME,       // NVMe solid-state drive (e.g. /dev/nvmeXn1)
        USB,        // USB storage device
        SD_CARD,    // SD card
        CDROM,      // CDROM DVDROM
        LOOP,       // LOOP virtual device
        VIRT_DISK,  // Virtual device
        RAMDISK,    // RAM disk (e.g. /dev/ramX)
        NFS,        // NFS
        SHARE       // Shared folder
    };

    /** Disk attribute information (unified structure on all platforms; fields filled as needed per platform)
    */
    struct DiskInfo
    {
        std::string m_displayName;      // Display name
        uint32_t m_nIconID = 0;     // Associated icon ID (return value of GlobalManager::Instance().Icon().AddIcon; the implementation class must add the icon to the manager)
        bool m_bIconShared = false; // Whether the icon referenced by this icon ID is shared (shared icons must not be released)
        FilePath m_filePath;        // Corresponding path

        std::string m_volumeName;       // Volume label (Windows) or device name (other platforms, e.g. "/dev/sda2")
        std::string m_volumeType;       // Display text for the partition type (Windows, e.g. "Local Disk"); empty on other platforms
        DeviceType m_deviceType = DeviceType::UNKNOWN; // Device type; see the enum values
        std::string m_fileSystem;       // File system type, e.g. "NTFS", "ext3", "apfs"
        std::string m_mountOn;          // Mount point (other platforms, e.g. "/"); on Windows, the drive root path

        uint64_t m_totalBytes = 0;  // Total space (bytes)
        uint64_t m_freeBytes = 0;   // Free space (bytes)
    };

    /** Callback prototype: used to display data for the computer view
    */
    typedef std::function<void (ui::TreeNode* pTreeNode,
                                const std::vector<ui::DirectoryTree::DiskInfo>& diskInfoList)> ShowMyComputerContentsEvent;

public:
    explicit DirectoryTree(Window* pWindow);
    DirectoryTree(const DirectoryTree& r) = delete;
    DirectoryTree& operator=(const DirectoryTree& r) = delete;
    virtual ~DirectoryTree() override;

    /// Override of base class method for customized behavior; see the base declaration
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Clear the path list and release icon resources as needed
    * @param [in,out] pathList Input file list; cleared on output
    */
    static void ClearPathInfoList(std::vector<PathInfo>& pathList);

    /** Clear the disk information list and release icon resources as needed
    * @param [in,out] pathList Input file list; cleared on output
    */
    static void ClearDiskInfoList(std::vector<DirectoryTree::DiskInfo>& diskList);

public:
    /** Set the thread identifier of the worker thread (directory enumeration runs on a worker thread to avoid unresponsive UI)
    * @param [in] nThreadIdentifier Thread identifier of the worker thread
    */
    void SetThreadIdentifier(int32_t nThreadIdentifier);

    /** Show a virtual directory (synchronous)
    * @param [in] type Virtual directory type
    * @param [in] displayName Display name of the virtual directory
    * @param [in] bDisplayNameIsID Whether displayName is a language ID, to support multiple languages
    */
    TreeNode* ShowVirtualDirectoryNode(VirtualDirectoryType type, const std::string& displayName, bool bDisplayNameIsID = false);

    /** Show all disk nodes and return the first new node interface (synchronous)
    * @param [in] computerName Display name of the computer node
    * @param [in] fileSystemName Display name of the file system
    * @param [in] bDisplayNameIsID Whether displayName is a language ID, to support multiple languages
    */
    TreeNode* ShowAllDiskNodes(const std::string& computerName, const std::string& fileSystemName, bool bDisplayNameIsID = false);

    /** Insert a horizontal separator before the specified node (synchronous)
    * @param [in] pNode Node interface
    * @param [in] lineClassName Class name of the horizontal separator (optional)
    */
    bool InsertLineBeforeNode(TreeNode* pNode, const std::string& lineClassName = (""));

    /** Add a node to the tree and return the newly added node interface (synchronous)
    * @param [in] pParentTreeNode Parent node interface; if nullptr, add the new node under the root node
    * @param [in] displayName Display name of the virtual directory
    * @param [in] bDisplayNameIsID Whether displayName is a language ID, to support multiple languages
    * @param [in] path Corresponding path
    * @param [in] isFolder true for a folder, otherwise a regular file
    * @param [in] nIconID Icon ID (managed in GlobalManager::Instance().Icon()); 0 means no associated icon
    * @param [in] bIconShared Whether the icon referenced by this icon ID is shared (shared icons must not be released)
    * @param [in] bVirtualNode true for a virtual node, otherwise a regular path node
    */
    TreeNode* InsertTreeNode(TreeNode* pParentTreeNode,
                             const std::string& displayName,
                             bool bDisplayNameIsID,
                             const ui::FilePath& path,
                             bool isFolder,
                             bool bVirtualNode,
                             uint32_t nIconID,
                             bool bIconShared);

    /** Get the tree node corresponding to a path (synchronous)
    * @param [in] filePath Path to find
    */
    TreeNode* FindPathTreeNode(FilePath filePath) const;

    /** Get the path corresponding to a tree node (synchronous)
    * @param [in] pTreeNode Tree node
    */
    FilePath FindTreeNodePath(TreeNode* pTreeNode);

    /** Determine whether a tree node is the "Computer" node, which requires special handling
    * @param [in] pTreeNode Current node
    */
    bool IsMyComputerNode(TreeNode* pTreeNode) const;

public:
    /** Set the callback used to display associated data
    * @param [in] callback Callback function
    */
    void AttachShowFolderContents(ShowFolderContentsEvent callback);

    /** Set the callback used to display the "Computer" node information view
    */
    void AttachShowMyComputerContents(ShowMyComputerContentsEvent callback);

public:
    /** Select a tree node (cascade-expand parents if not expanded)
    * @param [in] pTreeNode Tree node
    */
    virtual bool SelectTreeNode(TreeNode* pTreeNode) override;

    /** Expand a tree node and select its subdirectory (asynchronous)
    * @param [in] pTreeNode Tree node
    * @param [in] subPath Subdirectory or multi-level subdirectory; this path is a subdirectory of the path corresponding to pTreeNode
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool SelectSubPath(TreeNode* pTreeNode, FilePath subPath, StdClosure finishCallback);

    /** Select a path (expand directories level by level and select the final directory, ensuring visibility) (asynchronous)
    * @param [in] filePath Path to select
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool SelectPath(FilePath filePath, StdClosure finishCallback);

    /** Refresh to keep the tree structure in sync with the file system (asynchronous)
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool RefreshTree(StdClosure finishCallback);

    /** Refresh a tree node to keep the tree structure in sync with the file system (asynchronous)
    * @param [in] pTreeNode Tree node
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool RefreshTreeNode(TreeNode* pTreeNode, StdClosure finishCallback);

    /** Refresh tree nodes to keep the tree structure in sync with the file system (asynchronous)
    * @param [in] treeNodes List of tree nodes
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool RefreshTreeNodes(const std::vector<TreeNode*>& treeNodes, StdClosure finishCallback);

    /** Refresh the contents of the directory corresponding to the specified node (asynchronous)
    * @param [in] pTreeNode Tree node
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    bool RefreshFolderContents(TreeNode* pTreeNode, StdClosure finishCallback);

    /** Set the default refresh-complete event callback
    * @param [in] finishCallback Callback invoked when refresh finishes
    */
    void SetRefreshFinishCallback(StdClosure finishCallback);

public:
    /** Set small icon size; applies only to newly added nodes
    */
    void SetSmallIconSize(int32_t nIconSize);

    /** Get small icon size (width equals height)
    */
    int32_t GetSmallIconSize() const;

    /** Set large icon size; applies only to newly added nodes
    */
    void SetLargeIconSize(int32_t nIconSize);

    /** Get large icon size (width equals height)
    */
    int32_t GetLargeIconSize() const;

    /** Set whether to show hidden files
    */
    void SetShowHidenFiles(bool bShowHidenFiles);

    /** Get whether hidden files are shown
    */
    bool IsShowHidenFiles() const;

    /** Set whether to show system files
    */
    void SetShowSystemFiles(bool bShowSystemFiles);

    /** Get whether system files are shown
    */
    bool IsShowSystemFiles() const;

private:
    /** Tree node expand event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    bool OnTreeNodeExpand(const EventArgs& args);

    /** Tree node click event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    bool OnTreeNodeClick(const EventArgs& args);

    /** Tree node destroy event
     * @param[in] args Event arguments
     * @return Always returns true
     */
    bool OnTreeNodeDestroy(const EventArgs& args);

    /** Show subdirectories of the specified directory (asynchronous)
    * @param [in] pTreeNode Current node
    * @param [in] path Path
    * @return Returns false if argument validation fails, true if the async task is submitted successfully
    */
    bool ShowSubFolders(TreeNode* pTreeNode, const FilePath& path, StdClosure finishCallback);

    /** Show contents of the specified directory (asynchronous)
    * @param [in] pTreeNode Current node
    * @param [in] path Path
    */
    void ShowFolderContents(TreeNode* pTreeNode, const FilePath& path, StdClosure finishCallback);

    /** Show contents of the "Computer" node
    */
    void ShowMyComputerContents(TreeNode* pTreeNode, StdClosure finishCallback);

    /** Determine whether two tree nodes have a parent-child relationship
    * @param [in] pTreeNode Parent node
    * @param [in] pChildTreeNode Child node
    */
    bool IsChildTreeNode(TreeNode* pTreeNode, TreeNode* pChildTreeNode) const;

    /** Determine whether a path equals the directory corresponding to the specified node
    * @param [in] pTreeNode Current node
    * @param [in] path Path
    */
    bool IsPathSame(TreeNode* pTreeNode, FilePath path) const;

private:
    /** Show subdirectories of the specified directory
    * @param [in] pTreeNode Current node
    * @param [in] path Path
    * @param [in] folderList Returns all subdirectories in the path directory
    */
    typedef std::shared_ptr<std::vector<DirectoryTree::PathInfo>> PathInfoListPtr;
    bool OnShowSubFolders(TreeNode* pTreeNode, const FilePath& path, const PathInfoListPtr& folderList);

    /** Show subdirectories of the specified directory (multiple levels)
    * @param [in] pTreeNode Current node
    * @param [in] filePathList List of paths
    * @param [in] folderList Returns all subdirectories for each directory
    */
    bool OnShowSubFoldersEx(TreeNode* pTreeNode,
                            const std::vector<FilePath>& filePathList,
                            const std::vector<PathInfoListPtr>& folderListArray);

    /** Specified directory contents retrieved
    * @param [in] pTreeNode Current node
    * @param [in] path Path
    * @param [in] folderList All subdirectories in the path directory
    * @param [in] fileList All files in the path directory
    */
    bool OnShowFolderContents(ui::TreeNode* pTreeNode, const ui::FilePath& path,
                              const PathInfoListPtr& folderList,
                              const PathInfoListPtr& fileList);

    /** Show contents of the "Computer" node
    * @param [in] pTreeNode Current node
    * @param [in] diskInfoList Information list of all disks
    */
    bool OnShowMyComputerContents(ui::TreeNode* pTreeNode,
                                  const std::vector<ui::DirectoryTree::DiskInfo>& diskInfoList);

    /** Expand subdirectories under a tree node and select the final directory
    * @param [in] pTreeNode Current node
    * @param [in] filePathList Directories to expand (not yet added to the tree)
    * @param [in] finishCallback Completion callback function
    */
    bool OnSelectSubPath(TreeNode* pTreeNode, std::vector<FilePath> filePathList, StdClosure finishCallback);

    /** Compare whether two paths are equal (using platform case rules)
    */
    bool IsSamePath(const std::string& p1, const std::string& p2) const;

    /** Generate a normalized key for path indexing (directory path + platform case rules)
    */
    std::string NormalizePathKey(const FilePath& path) const;

    /** Invoke the refresh-complete callback (unified end notification for async operations)
    */
    void NotifyFinish(const StdClosure& finishCallback) const;

    /** Find the deepest existing node in the tree along the path chain
    * @param [in] chain Path chain from top level to target (including the target itself)
    * @param [in] pBaseNode Base node; search only within its subtree, or the entire tree when nullptr
    * @param [out] pBaseOut Returns the found base node
    * @param [out] remaining Returns the paths after the base node that still need expanding
    * @return Returns true if found, otherwise false
    */
    bool FindBaseNodeInChain(const std::vector<FilePath>& chain,
                             TreeNode* pBaseNode,
                             TreeNode*& pBaseOut,
                             std::vector<FilePath>& remaining) const;

private:

    /** Directory list data structure
    */
    struct FolderStatus
    {
        FilePath m_filePath;                // Normalized directory path
        TreeNode* m_pTreeNode = nullptr;    // Associated tree node pointer
        uint32_t m_nIconID = 0;             // Associated icon ID
        bool m_bContentLoaded = false;      // Whether the subdirectories of the current directory have been loaded
        bool m_bFolder = true;              // Whether it is a folder
        bool m_bIconShared = false;         // Whether the icon referenced by this icon ID is shared (shared icons must not be released)
    };

    /** Release the icon and destroy directory list data
    */
    void DeleteFolderStatus(std::unique_ptr<FolderStatus> pFolderStatus);

    /** Get directory structure data by key
    */
    FolderStatus* GetFolderData(TreeNode* pTreeNode) const;

    /** Find directory structure data by path
    */
    FolderStatus* GetFolderData(FilePath filePath) const;

private:
    /** Refresh the data structure of a tree node
    */
    struct RefreshNodeData
    {
        TreeNode* m_pTreeNode = nullptr;            // Tree node
        std::weak_ptr<WeakFlag> m_weakFlag;         // Tree node lifetime
        bool m_bContentLoaded = false;              // Whether the subdirectories of the current directory have been loaded
        bool m_bMyComputer = false;                 // Whether the current node is the "Computer" node
        bool m_bShowHiddenFiles = false;            // Whether to show hidden files (UI thread snapshot)
        bool m_bShowSystemFiles = false;            // Whether to show system files (UI thread snapshot)
        FilePath m_dirPath;                         // Directory corresponding to the tree node
        size_t m_nParentIndex = 0;                  // Index of the parent node in the container
        std::vector<FilePath> m_childPaths;         // Child node and subdirectory data, used to detect added/removed directories

        // Whether the current path was deleted
        bool m_bDeleted = false;

        // List of newly added paths in the current directory
        std::vector<DirectoryTree::PathInfo> m_newFolderList;
    };

    /** Recursively collect tree node data from the UI into a list
    */
    void GetTreeNodeData(size_t nParentIndex, TreeNode* pTreeNode, std::vector<std::shared_ptr<RefreshNodeData>>& refreshData) const;

    /** Read the latest file system state using the directory tree (mark deleted directories, add new directories)
    */
    void RefreshPathInfo(std::vector<std::shared_ptr<RefreshNodeData>>& refreshData);

    /** Update the tree structure based on the latest state
    */
    void UpdateTreeNodeData(const std::vector<std::shared_ptr<RefreshNodeData>>& refreshData);

private:
    /** Internal directory enumeration implementation (platform-specific)
    */
    std::unique_ptr<DirectoryTreeImpl> m_impl;

    /** Thread identifier of the worker thread
    */
    int32_t m_nThreadIdentifier;

    /** Small icon size
    */
    int32_t m_nSmallIconSize;

    /** Large icon size
    */
    int32_t m_nLargeIconSize;

    /** Whether to show hidden files
    */
    bool m_bShowHidenFiles;

    /** Whether to show system files
    */
    bool m_bShowSystemFiles;

    /** Directory tree key
    */
    size_t m_folderKey;

    /** Directory tree (displayed in the left tree); owns each FolderStatus
    */
    std::map<size_t, std::unique_ptr<FolderStatus>> m_folderMap;

    /** Non-owning index from directory path to entries owned by m_folderMap (key generated by NormalizePathKey)
    */
    std::unordered_map<std::string, FolderStatus*> m_folderIndex;

    /** Most recently clicked tree node whose content was loaded (to avoid re-enumerating the same node)
    */
    TreeNode* m_pLastLoadedTreeNode = nullptr;

    /** Whether a refresh operation is in progress
    */
    bool m_bRefreshing = false;

    /** Refresh requests received while a refresh is in progress (used to coalesce consecutive refresh requests)
    */
    bool m_bNeedRefresh = false;

    /** Callback used to display associated folder data
    */
    std::vector<ShowFolderContentsEvent> m_callbackList;

    /** Callback used to display associated "Computer" data
    */
    std::vector<ShowMyComputerContentsEvent> m_myComputerCallbackList;

    /** Default callback invoked after refresh completes
    */
    StdClosure m_defaultRefreshFinishCallback;
};

}

#endif // UI_CONTROL_DIRECTORYTREE_H_

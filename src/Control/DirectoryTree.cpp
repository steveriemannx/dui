#include "dui/Control/DirectoryTree.h"
#include "dui/Control/DirectoryTreeImpl.h"
#include "dui/Utils/FilePathUtil.h"
#include "dui/Core/GlobalManager.h"
#include <memory>
#include <set>

/** Identifier string for the computer virtual node
*/
#define TREE_NODE_MYCOMPUTER ("MyComputer")

namespace ui
{
DirectoryTree::DirectoryTree(Window* pWindow):
    TreeView(pWindow),
    m_nThreadIdentifier(ui::kThreadWorker),
#ifdef DUI_BUILD_FOR_WIN
    m_nSmallIconSize(16),
#else
    m_nSmallIconSize(20),
#endif
    m_nLargeIconSize(32),
    m_folderKey(0),
    m_bShowHidenFiles(false),
    m_bShowSystemFiles(false),
    m_defaultRefreshFinishCallback(nullptr)
{
    m_impl = std::make_unique<DirectoryTreeImpl>(this);
}

DirectoryTree::~DirectoryTree()
{
    //Remove all tree nodes to avoid generating Destroy events
    RemoveAllNodes();

    m_impl.reset();

    for (auto iter : m_folderMap) {
        DeleteFolderStatus(iter.second);
    }
    m_folderMap.clear();
    m_folderIndex.clear();
    m_pLastLoadedTreeNode = nullptr;
}

void DirectoryTree::DeleteFolderStatus(FolderStatus* pFolderStatus)
{
    if (pFolderStatus != nullptr) {
        // Take ownership immediately so the delete happens on every return path.
        std::unique_ptr<FolderStatus> spFolderStatus(pFolderStatus);
        if (!pFolderStatus->m_bIconShared) {
            GlobalManager::Instance().Icon().RemoveIcon(pFolderStatus->m_nIconID);
        }
    }
}

std::string DirectoryTree::GetType() const { return DUI_CTR_DIRECTORY_TREE; }

void DirectoryTree::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    //List of supported attributes: those implemented by the base class are forwarded directly
    if (strName == ("small_icon_size")) {
        SetSmallIconSize(StringUtil::StringToInt32(strValue));
    }
    else if (strName == ("large_icon_size")) {
        SetLargeIconSize(StringUtil::StringToInt32(strValue));
    }
    else if (strName == ("show_hiden_files")) {
        SetShowHidenFiles(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == ("show_system_files")) {
        SetShowSystemFiles(StringUtil::IsValueTrue(strValue));
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void DirectoryTree::ClearPathInfoList(std::vector<PathInfo>& pathList)
{
    for (const PathInfo& fileInfo : pathList) {
        if (!fileInfo.m_bIconShared) {
            ui::GlobalManager::Instance().Icon().RemoveIcon(fileInfo.m_nIconID);
        }
    }
    pathList.clear();
}

void DirectoryTree::ClearDiskInfoList(std::vector<DirectoryTree::DiskInfo>& diskList)
{
    for (const DirectoryTree::DiskInfo& diskInfo : diskList) {
        if (!diskInfo.m_bIconShared) {
            GlobalManager::Instance().Icon().RemoveIcon(diskInfo.m_nIconID);
        }
    }
    diskList.clear();
}

void DirectoryTree::SetSmallIconSize(int32_t nIconSize)
{
    if (nIconSize < 1) {
#ifdef DUI_BUILD_FOR_WIN
        nIconSize = 16;
#else
        nIconSize = 20;
#endif
    }
    m_nSmallIconSize = nIconSize;
}

int32_t DirectoryTree::GetSmallIconSize() const
{
    return m_nSmallIconSize;
}

void DirectoryTree::SetLargeIconSize(int32_t nIconSize)
{
    if (nIconSize < 1) {
        nIconSize = 32;
    }
    m_nLargeIconSize = nIconSize;
}

int32_t DirectoryTree::GetLargeIconSize() const
{
    return m_nLargeIconSize;
}

void DirectoryTree::SetShowHidenFiles(bool bShowHidenFiles)
{
    if(m_bShowHidenFiles != bShowHidenFiles) {
        m_bShowHidenFiles = bShowHidenFiles;
        if (IsInited()) {
            if (m_bRefreshing) {
                //A refresh task is already running; merge this refresh request
                m_bNeedRefresh = true;
            }
            else {
                RefreshTree(nullptr);
            }
        }
    }
}

bool DirectoryTree::IsShowHidenFiles() const
{
    return m_bShowHidenFiles;
}

void DirectoryTree::SetShowSystemFiles(bool bShowSystemFiles)
{
    if (m_bShowSystemFiles != bShowSystemFiles) {
        m_bShowSystemFiles = bShowSystemFiles;
        if (IsInited()) {
            if (m_bRefreshing) {
                //A refresh task is already running; merge this refresh request
                m_bNeedRefresh = true;
            }
            else {
                RefreshTree(nullptr);
            }
        }
    }
}

bool DirectoryTree::IsShowSystemFiles() const
{
    return m_bShowSystemFiles;
}

void DirectoryTree::SetThreadIdentifier(int32_t nThreadIdentifier)
{
    m_nThreadIdentifier = nThreadIdentifier;
}

void DirectoryTree::AttachShowFolderContents(ShowFolderContentsEvent callback)
{
    if (callback != nullptr) {
        m_callbackList.push_back(callback);
    }
}

void DirectoryTree::AttachShowMyComputerContents(ShowMyComputerContentsEvent callback)
{
    if (callback != nullptr) {
        m_myComputerCallbackList.push_back(callback);
    }
}

TreeNode* DirectoryTree::ShowVirtualDirectoryNode(VirtualDirectoryType type, const std::string& displayName, bool bDisplayNameIsID)
{
    FilePath filePath;
    std::string folderName;
    uint32_t nIconID = 0;
    if (!m_impl->GetVirtualDirectoryInfo(type, filePath, folderName, nIconID)) {
        return nullptr;
    }
    if (folderName.empty()) {
        folderName = displayName;
    }
    else {
        bDisplayNameIsID = false;
    }
    return InsertTreeNode(nullptr, folderName, bDisplayNameIsID, filePath, true, false, nIconID, false);
}

TreeNode* DirectoryTree::ShowAllDiskNodes(const std::string& computerName, const std::string& fileSystemName, bool bDisplayNameIsID)
{
    //Basic structure:
    //  -Computer
    //     -Drive C:
    //     -Drive D:
    //     ...
    uint32_t nMyComputerIcon = m_impl->GetMyComputerIconID();
    TreeNode* pMyComputerNode = InsertTreeNode(nullptr, computerName, bDisplayNameIsID, FilePath(), false, true, nMyComputerIcon, true);
    TreeNode* pFirstNode = pMyComputerNode; //Return the computer node
    std::vector<DirectoryTree::PathInfo> pathInfoList;
    m_impl->GetRootPathInfoList(false, pathInfoList);
    UNUSED_VARIABLE(fileSystemName);
#ifndef DUI_BUILD_FOR_WIN
    bool bFirstNode = true;
#endif
    for (const DirectoryTree::PathInfo& pathInfo : pathInfoList) {
        if (pathInfo.m_filePath.IsEmpty()) {
            continue;
        }
        bool bCurrentDisplayNameIsID = false;
        std::string displayName = pathInfo.m_displayName;
#ifndef DUI_BUILD_FOR_WIN
        if (bFirstNode && (displayName == ("/")) && !fileSystemName.empty()) {
            //Replace with the file system name
            bFirstNode = false;
            displayName = fileSystemName;
            bCurrentDisplayNameIsID = bDisplayNameIsID;
        }
#endif
        TreeNode* pNewNode = InsertTreeNode(pMyComputerNode, displayName, bCurrentDisplayNameIsID,
                                            pathInfo.m_filePath, pathInfo.m_bFolder, false,
                                            pathInfo.m_nIconID, pathInfo.m_bIconShared);
        if (pFirstNode == nullptr) {
            pFirstNode = pNewNode;
        }
    }
    return pFirstNode;
}

bool DirectoryTree::InsertLineBeforeNode(TreeNode* pNode, const std::string& lineClassName)
{
    bool bRet = false;
    if (pNode != nullptr) {
        // Guard the new control until InsertControlBeforeNode adopts it.
        std::unique_ptr<Control> spLineControl = std::make_unique<Control>(GetWindow());
        Control* pLineControl = spLineControl.get();
        if (!lineClassName.empty()) {
            pLineControl->SetClass(lineClassName);
        }
        else {
            pLineControl->SetClass(("split_line_horizontal_level1"));
            pLineControl->SetMargin(UiMargin(12, 8, 12, 8), true);
        }
        bRet = InsertControlBeforeNode(pNode, pLineControl);
        if (bRet) {
            spLineControl.release();
        }
    }
    return bRet;
}

TreeNode* DirectoryTree::InsertTreeNode(TreeNode* pParentTreeNode,
                                        const std::string& displayName,
                                        bool bDisplayNameIsID,
                                        const FilePath& path,
                                        bool isFolder,
                                        bool bVirtualNode,
                                        uint32_t nIconID,
                                        bool bIconShared)
{
    FilePath filePath(path);
    if (isFolder) {
        filePath.NormalizeDirectoryPath();
    }
    else {
        filePath.NormalizeFilePath();
    }

    if (pParentTreeNode == nullptr) {
        pParentTreeNode = GetRootNode();
    }

    //Merge into an existing node with the same path to avoid duplicate insertion
    if ((pParentTreeNode != nullptr) && !filePath.IsEmpty()) {
        std::vector<TreeNode*> childNodes;
        pParentTreeNode->GetChildNodes(childNodes);
        const std::string pathKey = NormalizePathKey(filePath);
        for (TreeNode* pChildNode : childNodes) {
            FolderStatus* pChildFolder = GetFolderData(pChildNode);
            if ((pChildFolder != nullptr) && !pChildFolder->m_filePath.IsEmpty() &&
                (NormalizePathKey(pChildFolder->m_filePath) == pathKey)) {
                if ((nIconID != 0) && !bIconShared) {
                    GlobalManager::Instance().Icon().RemoveIcon(nIconID);
                }
                return pChildNode;
            }
        }
    }

    TreeNode* node = new TreeNode(GetWindow());
    node->SetClass(("tree_node"));//Defined in "global.xml"
    if (bDisplayNameIsID) {
        node->SetTextId(displayName);
    }
    else {
        node->SetText(displayName);
    }

    // Guard the folder data until it is registered in m_folderMap (which still stores raw pointers).
    std::unique_ptr<FolderStatus> spFolder = std::make_unique<FolderStatus>();
    FolderStatus* pFolder = spFolder.get();
    pFolder->m_filePath = filePath;
    pFolder->m_nIconID = nIconID;
    pFolder->m_bIconShared = bIconShared;
    pFolder->m_pTreeNode = node;

    size_t folderKey = ++m_folderKey;
    m_folderMap[folderKey] = pFolder;
    spFolder.release();
    if (!filePath.IsEmpty()) {
        m_folderIndex[NormalizePathKey(filePath)] = pFolder;
    }
    node->SetUserDataID(folderKey);
    if (bVirtualNode) {
        //Identification flag
        node->SetDataID(TREE_NODE_MYCOMPUTER);
    }

    node->SetBkIconID(nIconID, GetSmallIconSize(), true);//Set the associated icon of the tree node (icon size matches the original CheckBox image size)

    if (isFolder) {
        pFolder->m_bContentLoaded = false;
        node->SetExpand(false, false);
    }
    else {
        pFolder->m_bContentLoaded = true;
        node->SetExpand(true, false);
    }

    if (pParentTreeNode != nullptr) {
        pParentTreeNode->AddChildNode(node);
    }

    node->AttachExpand(UiBind(&DirectoryTree::OnTreeNodeExpand, this, std::placeholders::_1));
    node->AttachClick(UiBind(&DirectoryTree::OnTreeNodeClick, this, std::placeholders::_1));
    node->AttachDestroy(UiBind(&DirectoryTree::OnTreeNodeDestroy, this, std::placeholders::_1));
    return node;
}

bool DirectoryTree::IsMyComputerNode(TreeNode* pTreeNode) const
{
    if (pTreeNode != nullptr) {
        if (pTreeNode->GetDataID() == TREE_NODE_MYCOMPUTER) {
            FolderStatus* pFolder = GetFolderData(pTreeNode);
            if (pFolder != nullptr) {
                if (pFolder->m_filePath.IsEmpty()) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool DirectoryTree::OnTreeNodeExpand(const EventArgs& args)
{
    TreeNode* pTreeNode = dynamic_cast<TreeNode*>(args.GetSender());
    ASSERT(pTreeNode != nullptr);
    if (IsMyComputerNode(pTreeNode)) {
        //"Computer" node: do nothing
        return true;
    }
    FolderStatus* pFolder = GetFolderData(pTreeNode);
    if (pFolder != nullptr) {
        //Load the subdirectory list
        if (!pFolder->m_bContentLoaded) {
            pFolder->m_bContentLoaded = true;
            if (!ShowSubFolders(pTreeNode, pFolder->m_filePath, nullptr)) {
                pFolder->m_bContentLoaded = false;
            }
        }
    }
    return true;
}

bool DirectoryTree::OnTreeNodeClick(const EventArgs& args)
{
    TreeNode* pTreeNode = dynamic_cast<TreeNode*>(args.GetSender());
    ASSERT(pTreeNode != nullptr);
    if (IsMyComputerNode(pTreeNode)) {
        //"Computer" node
        if (m_pLastLoadedTreeNode == pTreeNode) {
            //Repeated click on the same node: avoid repeated enumeration
            return true;
        }
        m_pLastLoadedTreeNode = pTreeNode;
        ShowMyComputerContents(pTreeNode, nullptr);
    }
    else {
        //Ordinary folder node
        FolderStatus* pFolder = GetFolderData(pTreeNode);
        if (pFolder != nullptr) {
            if (m_pLastLoadedTreeNode == pTreeNode) {
                //Repeated click on the same node: avoid repeated enumeration
                return true;
            }
            m_pLastLoadedTreeNode = pTreeNode;
            //Load the subdirectory list into the right-hand area
            ShowFolderContents(pTreeNode, pFolder->m_filePath, nullptr);
        }
    }
    return true;
}

bool DirectoryTree::RefreshFolderContents(TreeNode* pTreeNode, StdClosure finishCallback)
{
    if (!IsValidTreeNode(pTreeNode)) {
        return false;
    }
    bool bRet = false;
    if (IsMyComputerNode(pTreeNode)) {
        //"Computer" node
        ShowMyComputerContents(pTreeNode, finishCallback);
        bRet = true;
    }
    else {
        //Ordinary folder node
        FolderStatus* pFolder = GetFolderData(pTreeNode);
        if (pFolder != nullptr) {
            //Load the subdirectory list into the right-hand area
            ShowFolderContents(pTreeNode, pFolder->m_filePath, finishCallback);
            bRet = true;
        }
        else {
            NotifyFinish(finishCallback);
        }
    }
    return bRet;
}

bool DirectoryTree::OnTreeNodeDestroy(const EventArgs& args)
{
    if (m_folderMap.empty()) {
        return true;
    }
    TreeNode* pTreeNode = dynamic_cast<TreeNode*>(args.GetSender());
    if (pTreeNode != nullptr) {
        size_t folderKey = pTreeNode->GetUserDataID();
        auto iter = m_folderMap.find(folderKey);
        if (iter != m_folderMap.end()) {
            FolderStatus* pFolder = iter->second;
            if ((pFolder != nullptr) && !pFolder->m_filePath.IsEmpty()) {
                auto indexIter = m_folderIndex.find(NormalizePathKey(pFolder->m_filePath));
                if ((indexIter != m_folderIndex.end()) && (indexIter->second == pFolder)) {
                    m_folderIndex.erase(indexIter);
                }
            }
            DeleteFolderStatus(pFolder);
            m_folderMap.erase(iter);
        }
        if (m_pLastLoadedTreeNode == pTreeNode) {
            m_pLastLoadedTreeNode = nullptr;
        }
    }
    return true;
}

bool DirectoryTree::ShowSubFolders(TreeNode* pTreeNode, const FilePath& path, StdClosure finishCallback)
{
    //Check whether they are identical
    if (!IsPathSame(pTreeNode, path)) {
        ASSERT(0);
        NotifyFinish(finishCallback);
        return false;
    }

    int32_t nThreadIdentifier = ui::kThreadUI;
    if (GlobalManager::Instance().Thread().HasThread(m_nThreadIdentifier)) {
        nThreadIdentifier = m_nThreadIdentifier;
    }
    std::weak_ptr<WeakFlag> treeNodeFlag = pTreeNode->GetWeakFlag();
    //On the worker thread, use only snapshot values from the UI thread to avoid cross-thread access to control state
    const bool bShowHiddenFiles = m_bShowHidenFiles;
    const bool bShowSystemFiles = m_bShowSystemFiles;
    GlobalManager::Instance().Thread().PostTask(nThreadIdentifier, ToWeakCallback([this, treeNodeFlag, pTreeNode, path, bShowHiddenFiles, bShowSystemFiles, finishCallback]() {
            //Read subdirectory data on the worker thread
            PathInfoListPtr folderList = std::make_shared<std::vector<DirectoryTree::PathInfo>>();
            if (!treeNodeFlag.expired()) {
                m_impl->GetFolderContents(path, treeNodeFlag, false, bShowHiddenFiles, bShowSystemFiles, *folderList, nullptr);
            }
            if (!treeNodeFlag.expired()) {
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, path, treeNodeFlag, pTreeNode, folderList, finishCallback]() {
                        //This code runs on the UI thread
                        bool bAdded = false;
                        if (!treeNodeFlag.expired()) {
                            bAdded = OnShowSubFolders(pTreeNode, path, folderList);
                        }
                        if (!bAdded) {
                            if (folderList != nullptr) {
                                ClearPathInfoList(*folderList);
                            }
                            //Load failed: roll back the loading flag to allow retrying on the next expansion
                            //A destroyed node must not be accessed, to avoid using a dangling pointer
                            if (!treeNodeFlag.expired()) {
                                FolderStatus* pFolder = GetFolderData(pTreeNode);
                                if (pFolder != nullptr) {
                                    pFolder->m_bContentLoaded = false;
                                }
                            }
                        }
                        if (finishCallback) {
                            finishCallback();
                        }
                    }));
            }
            else {
                ClearPathInfoList(*folderList);
                //The task has been canceled, but the caller must still be notified that it has ended
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, finishCallback]() {
                        NotifyFinish(finishCallback);
                    }));
            }
        }));
    return true;
}

bool DirectoryTree::OnShowSubFolders(TreeNode* pTreeNode, const FilePath& /*path*/, const PathInfoListPtr& folderList)
{
    GlobalManager::Instance().AssertUIThread();
    if (pTreeNode == nullptr) {
        return false;
    }
    size_t itemIndex = GetItemIndex(pTreeNode);
    if (!Box::IsValidItemIndex(itemIndex)) {
        return false;
    }
    if (folderList != nullptr) {
        for (DirectoryTree::PathInfo& pathInfo : *folderList) {
            if (!pathInfo.m_filePath.IsEmpty()) {
                InsertTreeNode(pTreeNode, pathInfo.m_displayName, false,
                               pathInfo.m_filePath, pathInfo.m_bFolder, false,
                               pathInfo.m_nIconID, pathInfo.m_bIconShared);
                //Icon ownership has been transferred to the tree node (or released by deduplication logic); avoid double release
                pathInfo.m_nIconID = 0;
            }
        }
    }
    FolderStatus* pFolder = GetFolderData(pTreeNode);
    if (pFolder != nullptr) {
        //Mark as expanded to avoid expanding again
        pFolder->m_bContentLoaded = true;
    }
    if (!pTreeNode->IsExpand()) {
        pTreeNode->SetExpand(true, true);
    }
    return true;
}

bool DirectoryTree::OnShowSubFoldersEx(TreeNode* pTreeNode, const std::vector<FilePath>& filePathList, const std::vector<PathInfoListPtr>& folderListArray)
{
    GlobalManager::Instance().AssertUIThread();
    if (pTreeNode == nullptr) {
        return false;
    }
    size_t itemIndex = GetItemIndex(pTreeNode);
    if (!Box::IsValidItemIndex(itemIndex)) {
        return false;
    }
    ASSERT(filePathList.size() == folderListArray.size());
    if (filePathList.size() != folderListArray.size()) {
        return false;
    }

    std::vector<TreeNode*> treeNodes;
    treeNodes.push_back(pTreeNode);

    TreeNode* pParentTreeNode = pTreeNode;
    for (size_t index = 0; index < folderListArray.size(); ++index) {
        const PathInfoListPtr& folderList = folderListArray[index];
        bool bLastNode = index == (folderListArray.size() - 1);
        FilePath path = !bLastNode ? filePathList[index + 1] : FilePath();
        TreeNode* pNextParentTreeNode = nullptr;
        for (DirectoryTree::PathInfo& pathInfo : *folderList) {
            if (pathInfo.m_filePath.IsEmpty()) {
                continue;
            }
            TreeNode* pNewTreeNode = InsertTreeNode(pParentTreeNode, pathInfo.m_displayName, false,
                                                    pathInfo.m_filePath, pathInfo.m_bFolder, false,
                                                    pathInfo.m_nIconID, pathInfo.m_bIconShared);
            //Icon ownership has been transferred to the tree node (or released by deduplication logic); avoid double release
            pathInfo.m_nIconID = 0;
            if ((pNextParentTreeNode == nullptr) && (pNewTreeNode != nullptr) && !path.IsEmpty()) {
                FilePath checkPath = pathInfo.m_filePath;
                checkPath.NormalizeDirectoryPath();
                if (IsSamePath(path.ToString(), checkPath.ToString())) {
                    pNextParentTreeNode = pNewTreeNode;
                }
            }
        }
        if (!bLastNode) {
            if (pNextParentTreeNode == nullptr) {
                //The enumeration result did not find the next-level directory along the path chain (e.g. directory filtered out, no access permission, or enumeration failed),
                //so create the node directly from the path to keep the path chain complete and avoid interrupting navigation
                std::string pathText = path.ToString();
                size_t nEnd = pathText.size();
                while ((nEnd > 0) && ((pathText[nEnd - 1] == ('\\')) || (pathText[nEnd - 1] == ('/')))) {
                    --nEnd;
                }
                std::string displayName = FilePath(pathText.substr(0, nEnd)).GetFileName();
                if (displayName.empty()) {
                    displayName = pathText;
                }
                uint32_t nIconID = m_impl->GetFolderIconID(false);
                pNextParentTreeNode = InsertTreeNode(pParentTreeNode, displayName, false, path,
                                                     true, false, nIconID, true);
            }
            if (pNextParentTreeNode == nullptr) {
                break;
            }
            pParentTreeNode = pNextParentTreeNode;
            treeNodes.push_back(pParentTreeNode);
        }
    }

    for (size_t index = 0; index < treeNodes.size(); ++index) {
        pParentTreeNode = treeNodes[index];
        if (!pParentTreeNode->IsExpand()) {
            pParentTreeNode->SetExpand(true, false);//Do not trigger expand events to avoid repeated loading
        }
    }

    for (TreeNode* pNode : treeNodes) {
        FolderStatus* pFolder = GetFolderData(pNode);
        if (pFolder != nullptr) {
            //Mark as expanded to avoid expanding again
            pFolder->m_bContentLoaded = true;
        }
    }

    //Select and ensure visible
    if (!treeNodes.empty()) {
        SelectTreeNode(treeNodes.back());
    }
    return true;
}

void DirectoryTree::ShowFolderContents(TreeNode* pTreeNode, const FilePath& path, StdClosure finishCallback)
{
    int32_t nThreadIdentifier = ui::kThreadUI;
    if (GlobalManager::Instance().Thread().HasThread(m_nThreadIdentifier)) {
        nThreadIdentifier = m_nThreadIdentifier;
    }
    std::weak_ptr<WeakFlag> treeNodeFlag = pTreeNode->GetWeakFlag();
    //On the worker thread, use only snapshot values from the UI thread to avoid cross-thread access to control state
    const bool bShowHiddenFiles = m_bShowHidenFiles;
    const bool bShowSystemFiles = m_bShowSystemFiles;
    GlobalManager::Instance().Thread().PostTask(nThreadIdentifier, ToWeakCallback([this, treeNodeFlag, pTreeNode, path, bShowHiddenFiles, bShowSystemFiles, finishCallback]() {
            //Read subdirectory data on the worker thread
            PathInfoListPtr folderList = std::make_shared<std::vector<DirectoryTree::PathInfo>>();
            PathInfoListPtr fileList = std::make_shared<std::vector<DirectoryTree::PathInfo>>();
            if (!treeNodeFlag.expired()) {
                m_impl->GetFolderContents(path, treeNodeFlag, true, bShowHiddenFiles, bShowSystemFiles, *folderList, fileList.get());
            }
            if (!treeNodeFlag.expired()) {
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, path, treeNodeFlag, pTreeNode, folderList, fileList, finishCallback]() {
                        //This code runs on the UI thread
                        bool bAdded = false;
                        if (!treeNodeFlag.expired()) {
                            bAdded = OnShowFolderContents(pTreeNode, path, folderList, fileList);
                        }
                        if (!bAdded) {
                            ClearPathInfoList(*folderList);
                            ClearPathInfoList(*fileList);
                        }
                        if (finishCallback) {
                            finishCallback();
                        }
                    }));
            }
            else {
                ClearPathInfoList(*folderList);
                ClearPathInfoList(*fileList);
                //The task has been canceled, but the caller must still be notified that it has ended
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, finishCallback]() {
                        NotifyFinish(finishCallback);
                    }));
            }
        }));
}

bool DirectoryTree::OnShowFolderContents(TreeNode* pTreeNode, const FilePath& path,
                                         const PathInfoListPtr& folderList,
                                         const PathInfoListPtr& fileList)
{
    bool bHasCallback = false;
    GlobalManager::Instance().AssertUIThread();
    for (ShowFolderContentsEvent callback : m_callbackList) {
        if (callback) {
            callback(pTreeNode, path, folderList, fileList);
            bHasCallback = true;
        }
    }
    return bHasCallback;
}

void DirectoryTree::ShowMyComputerContents(TreeNode* pTreeNode, StdClosure finishCallback)
{
    if (!IsMyComputerNode(pTreeNode)) {
        NotifyFinish(finishCallback);
        return;
    }
    int32_t nThreadIdentifier = ui::kThreadUI;
    if (GlobalManager::Instance().Thread().HasThread(m_nThreadIdentifier)) {
        nThreadIdentifier = m_nThreadIdentifier;
    }
    std::weak_ptr<WeakFlag> treeNodeFlag = pTreeNode->GetWeakFlag();
    GlobalManager::Instance().Thread().PostTask(nThreadIdentifier, ToWeakCallback([this, treeNodeFlag, pTreeNode, finishCallback]() {
        //Read subdirectory data on the worker thread
        std::shared_ptr<std::vector<ui::DirectoryTree::DiskInfo>> spDiskInfoList = std::make_shared<std::vector<ui::DirectoryTree::DiskInfo>>();
        if (!treeNodeFlag.expired()) {
            m_impl->GetDiskInfoList(treeNodeFlag, false, *spDiskInfoList);
        }
        if (!treeNodeFlag.expired()) {
            GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, treeNodeFlag, pTreeNode, spDiskInfoList, finishCallback]() {
                    //This code runs on the UI thread
                    bool bAdded = false;
                    if (!treeNodeFlag.expired()) {
                        bAdded = OnShowMyComputerContents(pTreeNode, *spDiskInfoList);
                    }
                    if (!bAdded) {
                        ClearDiskInfoList(*spDiskInfoList);
                    }
                    if (finishCallback) {
                        finishCallback();
                    }
                }));
        }
        else {
            ClearDiskInfoList(*spDiskInfoList);
            //The task has been canceled, but the caller must still be notified that it has ended
            GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, finishCallback]() {
                    NotifyFinish(finishCallback);
                }));
        }
        }));
}

bool DirectoryTree::OnShowMyComputerContents(TreeNode* pTreeNode,
                                             const std::vector<ui::DirectoryTree::DiskInfo>& diskInfoList)
{
    GlobalManager::Instance().AssertUIThread();
    if (m_myComputerCallbackList.empty()) {
        //No callback function set; ignore
        return false;
    }

    for (ShowMyComputerContentsEvent callback : m_myComputerCallbackList) {
        if (callback) {
            callback(pTreeNode, diskInfoList);
        }
    }
    return true;
}

bool DirectoryTree::SelectSubPath(TreeNode* pTreeNode, FilePath subPath, StdClosure finishCallback)
{
    if (!IsValidTreeNode(pTreeNode)) {
        NotifyFinish(finishCallback);
        return false;
    }
    subPath.NormalizeDirectoryPath();
    if (subPath.IsEmpty() || !subPath.IsExistsDirectory()) {
        NotifyFinish(finishCallback);
        return false;
    }
    //Check whether it is within the directory
    FolderStatus* pFolderStatus = GetFolderData(pTreeNode);
    ASSERT(pFolderStatus != nullptr);
    if (pFolderStatus == nullptr) {
        NotifyFinish(finishCallback);
        return false;
    }
    if (!pFolderStatus->m_filePath.IsEmpty()) {
        if (!subPath.IsSubDirectory(pFolderStatus->m_filePath)) {
            //The path and the tree node are not in a parent-child directory relationship
            NotifyFinish(finishCallback);
            return false;
        }
    }

    if (GetFolderData(subPath) != nullptr) {
        //This directory already exists in a node of the tree
        NotifyFinish(finishCallback);
        TreeNode* pSubTreeNode = FindPathTreeNode(subPath);
        if (pSubTreeNode != nullptr) {
            SelectTreeNode(pSubTreeNode);
        }
        return true;
    }

    //If it does not exist, expand level by level: build a path chain from the top level to the target itself
    std::vector<FilePath> chain;
    subPath.GetParentPathList(chain);
    subPath.FormatPathAsDirectory();
    chain.push_back(subPath);
    for (FilePath& item : chain) {
        item.FormatPathAsDirectory();
    }
    //GetParentPathList returns the directory itself as a parent path for "directory paths with a trailing separator";
    //deduplicate by path here to avoid the same directory appearing twice in the path chain (which would create duplicate nodes)
    for (size_t index = 1; index < chain.size();) {
        if (NormalizePathKey(chain[index]) == NormalizePathKey(chain[index - 1])) {
            chain.erase(chain.begin() + index);
        }
        else {
            ++index;
        }
    }

    TreeNode* pBaseNode = nullptr;
    std::vector<FilePath> remaining;
    if (!FindBaseNodeInChain(chain, pTreeNode, pBaseNode, remaining)) {
        NotifyFinish(finishCallback);
        return false;
    }
    return OnSelectSubPath(pBaseNode, remaining, finishCallback);
}

bool DirectoryTree::SelectPath(FilePath filePath, StdClosure finishCallback)
{
    if (filePath.IsEmpty()) {
        NotifyFinish(finishCallback);
        return false;
    }
    filePath.NormalizeDirectoryPath();
    if (!filePath.IsExistsDirectory()) {
        NotifyFinish(finishCallback);
        return false;
    }

    FolderStatus* pFolderStatus = GetFolderData(filePath);
    if (pFolderStatus != nullptr) {
        //This directory already exists in a node of the tree
        TreeNode* pSubTreeNode = pFolderStatus->m_pTreeNode;
        if (pSubTreeNode != nullptr) {
            SelectTreeNode(pSubTreeNode);
        }
        NotifyFinish(finishCallback);
        return true;
    }

    //If it does not exist, expand level by level: build a path chain from the top level to the target itself
    std::vector<FilePath> chain;
    filePath.GetParentPathList(chain);
    filePath.FormatPathAsDirectory();
    chain.push_back(filePath);
    for (FilePath& item : chain) {
        item.FormatPathAsDirectory();
    }
    //GetParentPathList returns the directory itself as a parent path for "directory paths with a trailing separator";
    //deduplicate by path here to avoid the same directory appearing twice in the path chain (which would create duplicate nodes)
    for (size_t index = 1; index < chain.size();) {
        if (NormalizePathKey(chain[index]) == NormalizePathKey(chain[index - 1])) {
            chain.erase(chain.begin() + index);
        }
        else {
            ++index;
        }
    }

    TreeNode* pBaseNode = nullptr;
    std::vector<FilePath> remaining;
    if (!FindBaseNodeInChain(chain, nullptr, pBaseNode, remaining)) {
        NotifyFinish(finishCallback);
        return false;
    }
    return OnSelectSubPath(pBaseNode, remaining, finishCallback);
}

bool DirectoryTree::OnSelectSubPath(TreeNode* pTreeNode, std::vector<FilePath> filePathList, StdClosure finishCallback)
{
    FolderStatus* pFolder = GetFolderData(pTreeNode);
    ASSERT(pFolder != nullptr);
    if (pFolder == nullptr) {
        NotifyFinish(finishCallback);
        return false;
    }
    FilePath destFilePath(pFolder->m_filePath);
    destFilePath.NormalizeDirectoryPath();
    const bool bVirtualNode = pFolder->m_filePath.IsEmpty();
    const std::string destKey = NormalizePathKey(destFilePath);

    //Remove redundant directories (filter out paths that are not subdirectories of the tree node)
    //Note: the first anchor must be the base node's own path; OnShowSubFoldersEx mounts using "the previous entry in the path chain as the parent node",
    //so even if the base node's contents have already been loaded, this anchor must not be removed (otherwise subdirectories would be mounted under the wrong parent node)
    std::vector<FilePath>::iterator iter = filePathList.begin();
    while (iter != filePathList.end()) {
        const FilePath& checkPath = *iter;
        if (NormalizePathKey(checkPath) == destKey) {
            ++iter;
        }
        else if (!bVirtualNode && !checkPath.IsSubDirectory(destFilePath)) {
            //If it is not a subdirectory, remove it
            iter = filePathList.erase(iter);
        }
        else {
            ++iter;
        }
    }
    if (filePathList.empty()) {
        //No directories need expansion; select the base node directly
        SelectTreeNode(pTreeNode);
        NotifyFinish(finishCallback);
        return true;
    }

    int32_t nThreadIdentifier = ui::kThreadUI;
    if (GlobalManager::Instance().Thread().HasThread(m_nThreadIdentifier)) {
        nThreadIdentifier = m_nThreadIdentifier;
    }
    std::weak_ptr<WeakFlag> treeNodeFlag = pTreeNode->GetWeakFlag();
    //On the worker thread, use only snapshot values from the UI thread to avoid cross-thread access to control state
    const bool bShowHiddenFiles = m_bShowHidenFiles;
    const bool bShowSystemFiles = m_bShowSystemFiles;
    GlobalManager::Instance().Thread().PostTask(nThreadIdentifier, ToWeakCallback([this, treeNodeFlag, pTreeNode, filePathList, bShowHiddenFiles, bShowSystemFiles, finishCallback]() {
            //Read subdirectory data on the worker thread:
            //during explicit navigation, directories along the target path (possibly hidden or system directories) must be expandable,
            //so do not filter attributes during enumeration; filter according to display settings afterwards, but keep directory entries on the navigation path chain
            std::set<std::string> chainKeys;
            for (const FilePath& filePath : filePathList) {
                chainKeys.insert(NormalizePathKey(filePath));
            }
            std::vector<PathInfoListPtr> folderListArray;
            if (!treeNodeFlag.expired()) {
                for (const FilePath& filePath : filePathList) {
                    PathInfoListPtr folderList = std::make_shared<std::vector<DirectoryTree::PathInfo>>();
                    m_impl->GetFolderContents(filePath, treeNodeFlag, false, true, true, *folderList, nullptr);
                    std::vector<DirectoryTree::PathInfo> filteredList;
                    for (DirectoryTree::PathInfo& pathInfo : *folderList) {
                        const bool bKeep = m_impl->NeedShowDirPath(pathInfo.m_filePath, bShowHiddenFiles, bShowSystemFiles) ||
                                           (chainKeys.find(NormalizePathKey(pathInfo.m_filePath)) != chainKeys.end());
                        if (bKeep) {
                            //Kept directory entry; hand over icon ownership
                            filteredList.push_back(pathInfo);
                            pathInfo.m_nIconID = 0;
                        }
                        else if (!pathInfo.m_bIconShared) {
                            GlobalManager::Instance().Icon().RemoveIcon(pathInfo.m_nIconID);
                            pathInfo.m_nIconID = 0;
                        }
                    }
                    folderList->swap(filteredList);
                    folderListArray.push_back(folderList);
                    if (treeNodeFlag.expired()) {
                        break;
                    }
                }
            }
            if (!treeNodeFlag.expired()) {
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, filePathList, treeNodeFlag, pTreeNode, folderListArray, finishCallback]() {
                        //This code runs on the UI thread
                        bool bAdded = false;
                        if (!treeNodeFlag.expired()) {
                            bAdded = OnShowSubFoldersEx(pTreeNode, filePathList, folderListArray);
                        }
                        if (!bAdded) {
                            for (const PathInfoListPtr& spPathInfoList : folderListArray) {
                                if (spPathInfoList != nullptr) {
                                    ClearPathInfoList(*spPathInfoList);
                                }
                            }
                        }
                        if (finishCallback) {
                            finishCallback();
                        }
                    }));
            }
            else {
                for (const PathInfoListPtr& spPathInfoList : folderListArray) {
                    if (spPathInfoList != nullptr) {
                        ClearPathInfoList(*spPathInfoList);
                    }
                }
                //The task has been canceled, but the caller must still be notified that it has ended
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, finishCallback]() {
                        NotifyFinish(finishCallback);
                    }));
            }
        }));
    return true;
}

TreeNode* DirectoryTree::FindPathTreeNode(FilePath filePath) const
{
    TreeNode* pTreeNode = nullptr;
    FolderStatus* pFolder = GetFolderData(filePath);
    if (pFolder != nullptr) {
        pTreeNode = pFolder->m_pTreeNode;
    }
    return pTreeNode;
}

FilePath DirectoryTree::FindTreeNodePath(TreeNode* pTreeNode)
{
    FilePath filePath;
    FolderStatus* pFolder = GetFolderData(pTreeNode);
    if (pFolder != nullptr) {
        filePath = pFolder->m_filePath;
    }
    return filePath;
}

bool DirectoryTree::IsChildTreeNode(TreeNode* pTreeNode, TreeNode* pChildTreeNode) const
{
    if ((pTreeNode == nullptr) || (pChildTreeNode == nullptr)) {
        return false;
    }
    if (!IsValidTreeNode(pTreeNode) || !IsValidTreeNode(pChildTreeNode)) {
        return false;
    }
    bool bRet = false;
    TreeNode* p = pChildTreeNode->GetParentNode();
    while (p != nullptr) {
        if (p == pTreeNode) {
            bRet = true;
            break;
        }
        p = p->GetParentNode();
    }
    return bRet;
}

bool DirectoryTree::IsSamePath(const std::string& p1, const std::string& p2) const
{
#if !defined (DUI_BUILD_FOR_LINUX_LIKE)
    //Windows/MacOS file names are case-insensitive; Linux/FreeBSD are case-sensitive
    return StringUtil::IsEqualNoCase(p1, p2);
#else
    return p1 == p2;
#endif
}

bool DirectoryTree::IsPathSame(TreeNode* pTreeNode, FilePath path) const
{
    if ((pTreeNode == nullptr) || path.IsEmpty()) {
        return false;
    }
    FolderStatus* pFolder = GetFolderData(pTreeNode);
    if ((pFolder == nullptr) || pFolder->m_filePath.IsEmpty()) {
        return false;
    }
    return NormalizePathKey(pFolder->m_filePath) == NormalizePathKey(path);
}

std::string DirectoryTree::NormalizePathKey(const FilePath& path) const
{
    std::string pathKey;
    if (path.IsEmpty()) {
        return pathKey;
    }
    FilePath normalPath(path);
    normalPath.NormalizeDirectoryPath();
    pathKey = normalPath.ToString();
#if !defined (DUI_BUILD_FOR_LINUX_LIKE)
    //Windows/MacOS file names are case-insensitive; Linux/FreeBSD are case-sensitive
    pathKey = StringUtil::MakeLowerString(pathKey);
#endif
    return pathKey;
}

void DirectoryTree::NotifyFinish(const StdClosure& finishCallback) const
{
    if (finishCallback) {
        finishCallback();
    }
}

bool DirectoryTree::FindBaseNodeInChain(const std::vector<FilePath>& chain,
                                        TreeNode* pBaseNode,
                                        TreeNode*& pBaseOut,
                                        std::vector<FilePath>& remaining) const
{
    pBaseOut = nullptr;
    remaining.clear();
    if (chain.empty()) {
        return false;
    }

    //Determine the search start position: when a base node is specified, search only after it
    size_t startIndex = 0;
    const bool bVirtualBaseNode = IsMyComputerNode(pBaseNode);
    if (pBaseNode != nullptr) {
        FolderStatus* pBaseFolder = GetFolderData(pBaseNode);
        if (pBaseFolder == nullptr) {
            return false;
        }
        if (bVirtualBaseNode) {
            //Virtual nodes such as "Computer" have no path; search within the entire path chain
            pBaseOut = pBaseNode;
        }
        else {
            const std::string baseKey = NormalizePathKey(pBaseFolder->m_filePath);
            bool bFoundBase = false;
            for (size_t index = 0; index < chain.size(); ++index) {
                if (NormalizePathKey(chain[index]) == baseKey) {
                    startIndex = index + 1;
                    bFoundBase = true;
                    break;
                }
            }
            if (!bFoundBase) {
                return false;
            }
            pBaseOut = pBaseNode;
        }
    }

    //Search top-down for the deepest existing tree node
    size_t foundIndex = (size_t)-1;
    for (size_t index = startIndex; index < chain.size(); ++index) {
        FolderStatus* pFolder = GetFolderData(chain[index]);
        if ((pFolder != nullptr) && (pFolder->m_pTreeNode != nullptr)) {
            foundIndex = index;
            pBaseOut = pFolder->m_pTreeNode;
        }
    }

    if (bVirtualBaseNode && (foundIndex == (size_t)-1)) {
        //No existing node was found under the virtual node; cannot continue expanding
        pBaseOut = nullptr;
        return false;
    }

    if (pBaseOut == nullptr) {
        return false;
    }

    //The remaining path contains the base node itself (so its subdirectories can be enumerated when not loaded) and the path after it
    size_t firstIndex = (foundIndex == (size_t)-1) ? startIndex : foundIndex;
    if ((foundIndex == (size_t)-1) && !bVirtualBaseNode && (startIndex > 0)) {
        firstIndex = startIndex - 1;
    }
    for (size_t index = firstIndex; index < chain.size(); ++index) {
        remaining.push_back(chain[index]);
    }
    return true;
}

DirectoryTree::FolderStatus* DirectoryTree::GetFolderData(TreeNode* pTreeNode) const
{
    FolderStatus* pFolder = nullptr;
    if (pTreeNode != nullptr) {
        size_t folderKey = pTreeNode->GetUserDataID();
        auto iter = m_folderMap.find(folderKey);
        if (iter != m_folderMap.end()) {
            pFolder = iter->second;
            ASSERT(pFolder != nullptr);
            ASSERT(pFolder->m_pTreeNode == pTreeNode);
        }
    }
    return pFolder;
}

DirectoryTree::FolderStatus* DirectoryTree::GetFolderData(FilePath filePath) const
{
    FolderStatus* pFolder = nullptr;
    if (filePath.IsEmpty()) {
        return pFolder;
    }
    const std::string pathKey = NormalizePathKey(filePath);
    auto iter = m_folderIndex.find(pathKey);
    if (iter != m_folderIndex.end()) {
        pFolder = iter->second;
    }
    return pFolder;
}

bool DirectoryTree::RefreshTree(StdClosure finishCallback)
{
    std::vector<TreeNode*> childNodes;
    TreeNode* pTreeNode = GetRootNode();
    if (pTreeNode != nullptr) {
        pTreeNode->GetChildNodes(childNodes);
    }
    return RefreshTreeNodes(childNodes, finishCallback);
}

bool DirectoryTree::RefreshTreeNode(TreeNode* pTreeNode, StdClosure finishCallback)
{
    std::vector<TreeNode*> childNodes;
    childNodes.push_back(pTreeNode);
    return RefreshTreeNodes(childNodes, finishCallback);
}

bool DirectoryTree::RefreshTreeNodes(const std::vector<TreeNode*>& treeNodes, StdClosure finishCallback)
{
    if (finishCallback == nullptr) {
        finishCallback = m_defaultRefreshFinishCallback;
    }
    std::vector<std::shared_ptr<RefreshNodeData>> refreshData;
    for (TreeNode* pTreeNode : treeNodes) {
        GetTreeNodeData((size_t)-1, pTreeNode, refreshData);
    }

    if (refreshData.empty()) {
        NotifyFinish(finishCallback);
        return false;
    }

    m_bRefreshing = true;
    int32_t nThreadIdentifier = ui::kThreadUI;
    if (GlobalManager::Instance().Thread().HasThread(m_nThreadIdentifier)) {
        nThreadIdentifier = m_nThreadIdentifier;
    }
    std::weak_ptr<WeakFlag> weakFlag = GetWeakFlag();
    GlobalManager::Instance().Thread().PostTask(nThreadIdentifier, ToWeakCallback([this, weakFlag, refreshData, finishCallback]() {
            //Read the latest state of subdirectory data on the worker thread
            std::vector<std::shared_ptr<RefreshNodeData>> updatedRefreshData(refreshData);
            RefreshPathInfo(updatedRefreshData);

            //Update the UI on the UI thread
            if (!weakFlag.expired()) {
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, updatedRefreshData, finishCallback]() {
                        UpdateTreeNodeData(updatedRefreshData);
                        m_bRefreshing = false;
                        const bool bNeedRefresh = m_bNeedRefresh;
                        m_bNeedRefresh = false;
                        if (bNeedRefresh) {
                            //New request received during refresh; execute it one more time
                            RefreshTree(nullptr);
                        }
                        NotifyFinish(finishCallback);
                    }));
            }
            else {
                for (const std::shared_ptr<RefreshNodeData>& spRefreshNodeData : updatedRefreshData) {
                    if (spRefreshNodeData != nullptr) {
                        ClearPathInfoList(spRefreshNodeData->m_newFolderList);
                    }
                }
                //The task has been canceled, but the caller must still be notified that it has ended
                GlobalManager::Instance().Thread().PostTask(ui::kThreadUI, ToWeakCallback([this, finishCallback]() {
                        NotifyFinish(finishCallback);
                    }));
            }
        }));
    return true;
}

void DirectoryTree::RefreshPathInfo(std::vector<std::shared_ptr<RefreshNodeData>>& refreshData)
{
    //This function runs on the worker thread and uses only snapshot data passed from the UI thread; accessing any UI object is forbidden
    const size_t nNodeCount = refreshData.size();
    for (size_t nNodeIndex = 0; nNodeIndex < nNodeCount; ++nNodeIndex) {
        std::shared_ptr<RefreshNodeData>& pNodeData = refreshData[nNodeIndex];
        if ((pNodeData == nullptr) || pNodeData->m_weakFlag.expired() || (pNodeData->m_pTreeNode == nullptr)) {
            //The node has already been deleted; no synchronization needed
            continue;
        }
        if (pNodeData->m_nParentIndex < nNodeCount) {
            if (refreshData[pNodeData->m_nParentIndex]->m_bDeleted) {
                //The parent node has already been deleted; mark as deleted and skip further processing
                pNodeData->m_bDeleted = true;
            }
        }

        if (pNodeData->m_bDeleted) {
            continue;
        }

        if (pNodeData->m_bMyComputer) {
            //"Computer" node: check whether the disk list changed (both additions and removals must be handled)
            std::vector<DirectoryTree::PathInfo> pathInfoList;
            m_impl->GetRootPathInfoList(false, pathInfoList);

            std::set<std::string> oldKeys;
            for (const FilePath& childPath : pNodeData->m_childPaths) {
                oldKeys.insert(NormalizePathKey(childPath));
            }

            //Mark removed disk nodes
            for (size_t index = 0; index < nNodeCount; ++index) {
                std::shared_ptr<RefreshNodeData>& pChildData = refreshData[index];
                if ((pChildData == nullptr) || pChildData->m_bDeleted) {
                    continue;
                }
                if (pChildData->m_nParentIndex != nNodeIndex) {
                    continue;
                }
                if (pChildData->m_dirPath.IsEmpty()) {
                    continue;
                }
                if (oldKeys.find(NormalizePathKey(pChildData->m_dirPath)) == oldKeys.end()) {
                    continue;
                }
                const std::string childKey = NormalizePathKey(pChildData->m_dirPath);
                bool bExists = false;
                for (const DirectoryTree::PathInfo& pathInfo : pathInfoList) {
                    if (NormalizePathKey(pathInfo.m_filePath) == childKey) {
                        bExists = true;
                        break;
                    }
                }
                if (!bExists) {
                    //The disk has been removed; delete this node from the tree
                    pChildData->m_bDeleted = true;
                }
            }

            //Compute newly added disk nodes and release unused icons
            for (DirectoryTree::PathInfo& pathInfo : pathInfoList) {
                if (oldKeys.find(NormalizePathKey(pathInfo.m_filePath)) == oldKeys.end()) {
                    pNodeData->m_newFolderList.push_back(pathInfo);
                    pathInfo.m_nIconID = 0;
                }
            }
            ClearPathInfoList(pathInfoList);
            continue;
        }

        if (pNodeData->m_dirPath.IsEmpty()) {
            //Virtual node: no synchronization needed
            continue;
        }

        if (!m_impl->NeedShowDirPath(pNodeData->m_dirPath, pNodeData->m_bShowHiddenFiles, pNodeData->m_bShowSystemFiles)) {
            //Mark as deleted
            pNodeData->m_bDeleted = true;
            continue;
        }

        if (!pNodeData->m_bContentLoaded) {
            //This node is not expanded; no need to synchronize subdirectory information
            continue;
        }

        //Read the latest subdirectory information (synchronize only newly added directory entries)
        std::vector<DirectoryTree::PathInfo> folderList;
        m_impl->GetFolderContents(pNodeData->m_dirPath, pNodeData->m_weakFlag, false,
                                  pNodeData->m_bShowHiddenFiles, pNodeData->m_bShowSystemFiles,
                                  folderList, nullptr);
        std::set<std::string> dirSet;
        for (const FilePath& dirPath : pNodeData->m_childPaths) {
            dirSet.insert(NormalizePathKey(dirPath));
        }
        for (DirectoryTree::PathInfo& pathInfo : folderList) {
            if (dirSet.find(NormalizePathKey(pathInfo.m_filePath)) == dirSet.end()) {
                //Newly added directory entry
                pNodeData->m_newFolderList.push_back(pathInfo);
                pathInfo.m_nIconID = 0;
            }
        }
        ClearPathInfoList(folderList);
    }
}

void DirectoryTree::UpdateTreeNodeData(const std::vector<std::shared_ptr<RefreshNodeData>>& refreshData)
{
    GlobalManager::Instance().AssertUIThread();
    for (const std::shared_ptr<RefreshNodeData>& pNodeData : refreshData) {
        if (pNodeData == nullptr) {
            continue;
        }
        if (pNodeData->m_weakFlag.expired() || (pNodeData->m_pTreeNode == nullptr)) {
            //The tree node is already invalid
            ClearPathInfoList(pNodeData->m_newFolderList);
            continue;
        }
        if (pNodeData->m_bDeleted) {
            //The node has been deleted; remove it from the tree
            RemoveTreeNode(pNodeData->m_pTreeNode);
        }
    }

    for (const std::shared_ptr<RefreshNodeData>& pNodeData : refreshData) {
        if (pNodeData == nullptr) {
            continue;
        }
        if (pNodeData->m_bDeleted || pNodeData->m_weakFlag.expired() || (pNodeData->m_pTreeNode == nullptr)) {
            //The tree node is already invalid (or has been deleted)
            ClearPathInfoList(pNodeData->m_newFolderList);
            continue;
        }
        if (!pNodeData->m_newFolderList.empty()) {
            //New directories were created under this node; add them to the tree node
            for (DirectoryTree::PathInfo& pathInfo : pNodeData->m_newFolderList) {
                if (!pathInfo.m_filePath.IsEmpty()) {
                    InsertTreeNode(pNodeData->m_pTreeNode, pathInfo.m_displayName, false,
                                   pathInfo.m_filePath, pathInfo.m_bFolder, false,
                                   pathInfo.m_nIconID, pathInfo.m_bIconShared);
                    //Icon ownership has been transferred to the tree node (or released by deduplication logic); avoid double release
                    pathInfo.m_nIconID = 0;
                }
            }
        }
    }
}

void DirectoryTree::GetTreeNodeData(size_t nParentIndex, TreeNode* pTreeNode, std::vector<std::shared_ptr<RefreshNodeData>>& refreshData) const
{
    GlobalManager::Instance().AssertUIThread();
    DirectoryTree::FolderStatus* pFolder = GetFolderData(pTreeNode);
    if (pFolder == nullptr) {
        return;
    }
    //Path corresponding to the current node
    FilePath dirPath(pFolder->m_filePath);

    std::shared_ptr<RefreshNodeData> nodeData = std::make_shared<RefreshNodeData>();
    refreshData.push_back(nodeData);

    nodeData->m_pTreeNode = pTreeNode;
    nodeData->m_weakFlag = pTreeNode->GetWeakFlag();
    nodeData->m_bContentLoaded = pFolder->m_bContentLoaded;
    nodeData->m_bMyComputer = IsMyComputerNode(pTreeNode);
    //Record snapshot values from the UI thread for use by the worker thread
    nodeData->m_bShowHiddenFiles = m_bShowHidenFiles;
    nodeData->m_bShowSystemFiles = m_bShowSystemFiles;
    nodeData->m_dirPath.Swap(dirPath);
    nodeData->m_nParentIndex = nParentIndex;

    std::vector<TreeNode*> childNodes;
    pTreeNode->GetChildNodes(childNodes);
    for (TreeNode* pChildTreeNode : childNodes) {
        FolderStatus* pSubFolder = GetFolderData(pChildTreeNode);
        if (pSubFolder == nullptr) {
            continue;
        }
        //Path corresponding to the current child node
        FilePath subDirPath(pSubFolder->m_filePath);
        nodeData->m_childPaths.emplace_back(std::move(subDirPath));
    }

    //Recurse into child nodes (non-recursive structure after expansion)
    size_t nCurrentParentIndex = refreshData.size() - 1;
    for (TreeNode* pChildTreeNode : childNodes) {
        GetTreeNodeData(nCurrentParentIndex, pChildTreeNode, refreshData);
    }
}

bool DirectoryTree::SelectTreeNode(TreeNode* pTreeNode)
{
    if (pTreeNode == nullptr) {
        return false;
    }
    //Actively selecting a node (navigation, forward/back, etc.) needs to refresh the directory contents; clear the repeated-click deduplication flag
    //to ensure the subsequent Activate event triggers directory loading
    m_pLastLoadedTreeNode = nullptr;
    bool bRet = BaseClass::SelectTreeNode(pTreeNode);
    if (bRet) {
        //Dispatch the event after selecting the node so the business layer can immediately update the address bar and other UI before directory contents finish loading
        std::weak_ptr<WeakFlag> nodeFlag = pTreeNode->GetWeakFlag();
        SendEvent(kEventSelect, (WPARAM)pTreeNode);
        //When actively selected, activate the node
        if (!nodeFlag.expired()) {
            pTreeNode->Activate(nullptr);
        }
    }
    return bRet;
}

void DirectoryTree::SetRefreshFinishCallback(StdClosure finishCallback)
{
    m_defaultRefreshFinishCallback = finishCallback;
}

}//namespace ui

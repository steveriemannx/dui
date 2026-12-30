#include "dui/Control/TreeGrid.h"
#include "dui/Core/Window.h"
#include "dui/Core/Control.h"
#include "dui/Core/ScrollBar.h"
#include "dui/Box/HBox.h"
#include "dui/Box/ListBox.h"
#include "dui/Control/Label.h"
#include "dui/Control/CheckBox.h"
#include "dui/Utils/StringUtil.h"
#include "dui/Core/GlobalManager.h"
#include <functional>

namespace ui
{

// Width of the expand/collapse toggle (raw pixels, DPI-scaled)
static constexpr int32_t kTreeGridExpandWidth = 16;
// Width of the row-leading checkbox (raw pixels, DPI-scaled)
static constexpr int32_t kTreeGridCheckWidth = 16;
// Default width reserved on the right side of the header when no scroll bar is found (raw pixels, DPI-scaled)
static constexpr int32_t kTreeGridReserveWidth = 16;
// Gap between the expand/collapse toggle and the row-leading checkbox (raw pixels, DPI-scaled)
static constexpr int32_t kTreeGridExpandCheckGap = 4;
// Gap between the row-leading checkbox and the text (raw pixels, DPI-scaled)
static constexpr int32_t kTreeGridCheckTextGap = 4;

/** List body implementation class: intercepts Left / Right keys (collapse / expand node) before keyboard events reach row controls
*/
class TreeGridBodyBox : public VListBox
{
public:
    explicit TreeGridBodyBox(Window* pWindow) :
        VListBox(pWindow)
    {
    }

    /** Keyboard event callback (returning true means the event was consumed); non-owning, lifetime tied to the body control */
    std::function<bool(const EventArgs&)> m_onKeyDown;

    /** Determines whether an item is selected (exposes a protected ListBox interface) */
    bool IsRowSelected(size_t iIndex) const { return IsItemSelected(iIndex); }

protected:
    virtual bool OnListBoxItemKeyEvent(const EventArgs& msg) override
    {
        if ((msg.eventType == kEventKeyDown) && m_onKeyDown) {
            if (m_onKeyDown(msg)) {
                return true;
            }
        }
        return false;
    }
};

const size_t TreeGridNode::npos;

//////////////////////////////////////////////////////////////////////////
// TreeGridRow

TreeGridRow::TreeGridRow(Window* pWindow) :
    ListBoxItemH(pWindow)
{
}

TreeGridRow::~TreeGridRow()
{
}

//////////////////////////////////////////////////////////////////////////
// TreeGridNode

TreeGridNode::TreeGridNode(TreeGrid* pTreeGrid) :
    m_pTreeGrid(pTreeGrid) // Non-owning back-pointer; the TreeGrid owns its node tree
{
}

TreeGridNode::~TreeGridNode()
{
    // Child nodes are exclusively owned by this node; clear their parent
    // back-pointers before the unique_ptr children are destroyed.
    for (std::unique_ptr<TreeGridNode>& pChild : m_childNodes) {
        if (pChild != nullptr) {
            pChild->m_pParentNode = nullptr;
        }
    }
    m_childNodes.clear();
}

TreeGridNode* TreeGridNode::AddChildNode(TreeGridNode* pNode)
{
    if ((m_pTreeGrid == nullptr) || (pNode == nullptr)) {
        return nullptr;
    }
    if (m_pTreeGrid->InsertNode(this, pNode)) {
        return pNode;
    }
    return nullptr;
}

bool TreeGridNode::RemoveChildNode(TreeGridNode* pNode)
{
    if ((m_pTreeGrid == nullptr) || (pNode == nullptr) || (pNode->GetParentNode() != this)) {
        return false;
    }
    return m_pTreeGrid->RemoveNode(pNode);
}

void TreeGridNode::RemoveAllChildNodes()
{
    if (m_pTreeGrid == nullptr) {
        return;
    }
    m_pTreeGrid->RemoveAllNodesOf(this);
}

TreeGridNode* TreeGridNode::GetChildNode(size_t iIndex) const
{
    if (iIndex < m_childNodes.size()) {
        return m_childNodes[iIndex].get();
    }
    return nullptr;
}

size_t TreeGridNode::GetChildNodeIndex(TreeGridNode* pNode) const
{
    for (size_t i = 0; i < m_childNodes.size(); ++i) {
        if (m_childNodes[i].get() == pNode) {
            return i;
        }
    }
    return TreeGridNode::npos;
}

size_t TreeGridNode::GetDescendantNodeCount() const
{
    size_t nCount = 0;
    for (const std::unique_ptr<TreeGridNode>& pChild : m_childNodes) {
        if (pChild != nullptr) {
            nCount += 1 + pChild->GetDescendantNodeCount();
        }
    }
    return nCount;
}

bool TreeGridNode::IsChildOf(TreeGridNode* pNode) const
{
    TreeGridNode* pParent = m_pParentNode;
    while (pParent != nullptr) {
        if (pParent == pNode) {
            return true;
        }
        pParent = pParent->m_pParentNode;
    }
    return false;
}

bool TreeGridNode::SetExpand(bool bExpand)
{
    if (m_pTreeGrid == nullptr) {
        return false;
    }
    return m_pTreeGrid->SetNodeExpand(this, bExpand, true);
}

bool TreeGridNode::SetChecked(bool bChecked)
{
    if (m_pTreeGrid == nullptr) {
        return false;
    }
    return m_pTreeGrid->SetNodeChecked(this, bChecked, true);
}

TreeGridCheck TreeGridNode::GetCheckState() const
{
    if (m_pTreeGrid == nullptr) {
        return TreeGridCheck::UnCheck;
    }
    return m_pTreeGrid->GetNodeCheckState(const_cast<TreeGridNode*>(this));
}

bool TreeGridNode::SetSelected(bool bSelected)
{
    if (m_pTreeGrid == nullptr) {
        return false;
    }
    return m_pTreeGrid->SelectNode(this, bSelected, true);
}

bool TreeGridNode::SetCellText(size_t nColumnId, const std::string& text)
{
    if (m_pTreeGrid == nullptr) {
        m_cellTexts[nColumnId] = text;
        return true;
    }
    return m_pTreeGrid->SetCellText(this, nColumnId, text);
}

std::string TreeGridNode::GetCellText(size_t nColumnId) const
{
    auto iter = m_cellTexts.find(nColumnId);
    if (iter != m_cellTexts.end()) {
        return iter->second;
    }
    return std::string();
}

//////////////////////////////////////////////////////////////////////////
// TreeGrid

TreeGrid::TreeGrid(Window* pWindow) :
    BaseClass(pWindow),
    m_pHeader(nullptr),
    m_pListBox(nullptr),
    m_pRootNode(nullptr),
    m_columns(),
    m_rowNodes()
{
    m_pRootNode = std::make_unique<TreeGridNode>(this);
}

TreeGrid::~TreeGrid()
{
    if (!IsInited()) {
        // When not initialized, internal child controls have not been created yet, so nothing to do here
        m_pHeader = nullptr;
        m_pListBox = nullptr;
    }
    m_pRootNode.reset();
}

std::string TreeGrid::GetType() const
{
    return DUI_CTR_TREE_GRID;
}

void TreeGrid::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    // Header (fixed, does not scroll); m_pHeader is a non-owning observer of the control owned by this VBox
    auto pHeaderOwned = std::make_unique<HBox>(GetWindow());
    HBox* pHeader = pHeaderOwned.get();
    pHeader->SetFixedHeight(UiFixedInt(m_nHeaderHeight), true, true);
    pHeader->SetVisible(m_bShowHeader);
    if (!AddOwnedItem(std::move(pHeaderOwned))) {
        return;
    }
    m_pHeader = pHeader;

    // List body (has its own vertical scroll bar)
    auto pBodyOwned = std::make_unique<TreeGridBodyBox>(GetWindow());
    pBodyOwned->m_onKeyDown = [this](const EventArgs& msg) { return OnBodyKeyDown(msg); };
    pBodyOwned->SetFixedHeight(UiFixedInt::MakeStretch(), true, false);
    pBodyOwned->EnableScrollBar(true, false);
    TreeGridBodyBox* pBody = pBodyOwned.get();
    if (!AddOwnedItem(std::move(pBodyOwned))) {
        return;
    }
    // m_pListBox is a non-owning observer of the list body owned by this VBox
    m_pListBox = pBody;

    // Forward the list body's selection / keyboard events to TreeGrid itself
    const EventCallbackID callbackID = (EventCallbackID)(Control*)this;
    m_pListBox->AttachSelect([this](const EventArgs& msg) { OnBodyItemSelected(msg); return true; }, callbackID);
    m_pListBox->AttachUnSelect([this](const EventArgs& msg) { OnBodyItemUnSelected(msg); return true; }, callbackID);
    m_pListBox->AttachSelChanged([this](const EventArgs& msg) { OnBodySelChanged(msg); return true; }, callbackID);

    RebuildHeader();
    RebuildRows();
}

void TreeGrid::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "column_title") {
        // Column title list (`|`-separated)
        std::vector<std::string> items;
        for (const std::string& item : StringUtil::Split(strValue, "|")) {
            items.push_back(item);
        }
        EnsureColumnCount(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            m_columns[i].strTitle = items[i];
        }
        RefreshHeaderAndRows();
    }
    else if (strName == "column_width") {
        // Column width list (`|`-separated, in pixels)
        std::vector<std::string> items;
        for (const std::string& item : StringUtil::Split(strValue, "|")) {
            items.push_back(item);
        }
        EnsureColumnCount(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            int32_t nWidth = StringUtil::StringToInt32(items[i]);
            if ((nWidth > 0) || items[i].empty()) {
                m_columns[i].nWidth = nWidth > 0 ? nWidth : m_nDefaultColumnWidth;
            }
        }
        RefreshHeaderAndRows();
    }
    else if (strName == "column_id") {
        // Column ID list (`|`-separated; defaults to the column index)
        std::vector<std::string> items;
        for (const std::string& item : StringUtil::Split(strValue, "|")) {
            items.push_back(item);
        }
        EnsureColumnCount(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            if (!items[i].empty()) {
                m_columns[i].nColumnId = (size_t)StringUtil::StringToInt32(items[i]);
            }
        }
        RefreshHeaderAndRows();
    }
    else if (strName == "column_align") {
        // Column alignment list (`|`-separated: left / center / right)
        std::vector<std::string> items;
        for (const std::string& item : StringUtil::Split(strValue, "|")) {
            items.push_back(item);
        }
        EnsureColumnCount(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            if (!items[i].empty()) {
                m_columns[i].strAlign = items[i];
            }
        }
        RefreshHeaderAndRows();
    }
    else if (strName == "default_column_width") {
        m_nDefaultColumnWidth = StringUtil::StringToInt32(strValue);
    }
    else if (strName == "tree_column") {
        m_nTreeColumn = (size_t)StringUtil::StringToInt32(strValue);
    }
    else if (strName == "indent") {
        int32_t nIndent = StringUtil::StringToInt32(strValue);
        if (nIndent >= 0) {
            m_nIndent = nIndent;
        }
        UpdateAllRowIndent();
    }
    else if (strName == "header_height") {
        int32_t nHeight = StringUtil::StringToInt32(strValue);
        if (nHeight >= 0) {
            m_nHeaderHeight = nHeight;
        }
        if (m_pHeader != nullptr) {
            m_pHeader->SetFixedHeight(UiFixedInt(m_nHeaderHeight), true, true);
        }
    }
    else if (strName == "row_height") {
        int32_t nHeight = StringUtil::StringToInt32(strValue);
        if (nHeight >= 0) {
            m_nRowHeight = nHeight;
        }
        UpdateAllRowHeight();
    }
    else if (strName == "show_header") {
        m_bShowHeader = StringUtil::IsValueTrue(strValue);
        if (m_pHeader != nullptr) {
            m_pHeader->SetVisible(m_bShowHeader);
        }
    }
    else if (strName == "multi_select") {
        SetMultiSelect(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "check_mode") {
        SetCheckMode(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "check_cascade") {
        m_bCheckCascade = StringUtil::IsValueTrue(strValue);
    }
    else if (strName == "expand_image_class") {
        m_expandClass = strValue;
        RefreshAllRows();
    }
    else if (strName == "check_image_class") {
        m_checkClass = strValue;
        RefreshAllRows();
    }
    else if (strName == "header_cell_class") {
        m_headerCellClass = strValue;
        RebuildHeader();
    }
    else if (strName == "cell_class") {
        m_cellClass = strValue;
        RefreshAllRows();
    }
    else if (strName == "row_class") {
        m_rowClass = strValue;
        RefreshAllRows();
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void TreeGrid::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    // Recompute the scroll bar reserved width on the right side of the header
    UpdateHeaderPadding();
}

void TreeGrid::EnsureColumnCount(size_t nCount)
{
    while (m_columns.size() < nCount) {
        TreeGridColumn column;
        column.nColumnId = m_columns.size();
        column.nWidth = m_nDefaultColumnWidth;
        column.strAlign = "left";
        m_columns.push_back(column);
    }
}

void TreeGrid::RefreshHeaderAndRows()
{
    if (!IsInited()) {
        return;
    }
    RebuildHeader();
    // The column count may have changed; rebuild all rows to keep cell counts consistent
    RebuildRows();
}

void TreeGrid::RefreshAllRows()
{
    if (!IsInited()) {
        return;
    }
    for (TreeGridNode* pNode : m_rowNodes) {
        UpdateRow(pNode);
    }
}

//////////////////////////////////////////////////////////////////////////
// Column management

void TreeGrid::AddColumn(const TreeGridColumn& column)
{
    m_columns.push_back(column);
    RefreshHeaderAndRows();
}

bool TreeGrid::GetColumn(size_t nColumnIndex, TreeGridColumn& column) const
{
    if (nColumnIndex < m_columns.size()) {
        column = m_columns[nColumnIndex];
        return true;
    }
    return false;
}

bool TreeGrid::SetColumnWidthById(size_t nColumnId, int32_t nWidth)
{
    if (nWidth <= 0) {
        return false;
    }
    size_t nIndex = GetColumnIndexById(nColumnId);
    if (nIndex == TreeGridNode::npos) {
        return false;
    }
    m_columns[nIndex].nWidth = nWidth;
    UpdateCellWidths();
    return true;
}

int32_t TreeGrid::GetColumnWidthById(size_t nColumnId) const
{
    size_t nIndex = GetColumnIndexById(nColumnId);
    if (nIndex == TreeGridNode::npos) {
        return 0;
    }
    return m_columns[nIndex].nWidth;
}

bool TreeGrid::SetColumnTitleById(size_t nColumnId, const std::string& title)
{
    size_t nIndex = GetColumnIndexById(nColumnId);
    if (nIndex == TreeGridNode::npos) {
        return false;
    }
    m_columns[nIndex].strTitle = title;
    RebuildHeader();
    return true;
}

void TreeGrid::ClearColumns()
{
    m_columns.clear();
    RefreshHeaderAndRows();
}

size_t TreeGrid::GetColumnIndexById(size_t nColumnId) const
{
    for (size_t i = 0; i < m_columns.size(); ++i) {
        if (m_columns[i].nColumnId == nColumnId) {
            return i;
        }
    }
    return TreeGridNode::npos;
}

//////////////////////////////////////////////////////////////////////////
// Header

void TreeGrid::RebuildHeader()
{
    if (m_pHeader == nullptr) {
        return;
    }
    m_pHeader->RemoveAllItems();
    for (size_t i = 0; i < m_columns.size(); ++i) {
        const TreeGridColumn& column = m_columns[i];
        auto pLabelOwned = std::make_unique<Label>(GetWindow());
        Label* pLabel = pLabelOwned.get();
        pLabel->SetClass(m_headerCellClass);
        pLabel->SetFixedWidth(UiFixedInt(column.nWidth), true, true);
        pLabel->SetSingleLine(true);
        // Column title: resolve as a language ID first; if not found, use it as literal text
        std::string strTitle = column.strTitle;
        if (!strTitle.empty()) {
            LangManager& lang = GlobalManager::Instance().Lang();
            if (lang.HasStringByID(strTitle)) {
                strTitle = lang.GetStringByID(strTitle);
            }
        }
        pLabel->SetText(strTitle);
        pLabel->SetAttribute("text_align", "vcenter," + AlignText(column.strAlign));
        m_pHeader->AddOwnedItem(std::move(pLabelOwned));
    }
    UpdateHeaderPadding();
}

void TreeGrid::UpdateHeaderPadding()
{
    if (m_pHeader == nullptr) {
        return;
    }
    // Reserve scroll bar width on the right side of the header to avoid the last column overlapping the scroll bar
    m_pHeader->SetPadding(UiPadding(0, 0, GetScrollBarReserveWidth(), 0), false);
}

int32_t TreeGrid::GetScrollBarReserveWidth() const
{
    int32_t nWidth = 0;
    if (m_pListBox != nullptr) {
        ScrollBar* pVScrollBar = m_pListBox->GetVScrollBar();
        if (pVScrollBar != nullptr) {
            UiRect rc = pVScrollBar->GetPos();
            nWidth = rc.right - rc.left;
        }
    }
    if (nWidth <= 0) {
        nWidth = Dpi().GetScaleInt(kTreeGridReserveWidth);
    }
    return nWidth;
}

//////////////////////////////////////////////////////////////////////////
// Node management

bool TreeGrid::CanInsertNode(const TreeGridNode* pParent, const TreeGridNode* pNode) const
{
    if ((pParent == nullptr) || (pNode == nullptr) || (m_pRootNode == nullptr)) {
        return false;
    }
    if ((pNode == m_pRootNode.get()) || (pParent == pNode)) {
        return false;
    }
    if ((pNode->m_pTreeGrid != this) || (pParent->m_pTreeGrid != this)) {
        return false;
    }
    // The target parent must belong to this grid (the virtual root or an
    // attached descendant), not a detached node graph.
    bool bParentAttached = (pParent == m_pRootNode.get());
    for (const TreeGridNode* pAncestor = pParent; !bParentAttached && (pAncestor != nullptr); pAncestor = pAncestor->m_pParentNode) {
        if (pAncestor == m_pRootNode.get()) {
            bParentAttached = true;
        }
    }
    if (!bParentAttached) {
        return false;
    }
    // Inserting an ancestor under one of its descendants would create a cycle.
    if (pParent->IsChildOf(const_cast<TreeGridNode*>(pNode))) {
        return false;
    }
    // Duplicate membership under the same parent is rejected.
    for (const std::unique_ptr<TreeGridNode>& pSibling : pParent->m_childNodes) {
        if (pSibling.get() == pNode) {
            return false;
        }
    }
    if (pNode->m_pParentNode != nullptr) {
        if (pNode->m_pParentNode == pParent) {
            return false;
        }
        if (pNode->m_pParentNode->m_pTreeGrid != this) {
            return false;
        }
        bool bFound = false;
        for (const std::unique_ptr<TreeGridNode>& pSibling : pNode->m_pParentNode->m_childNodes) {
            if (pSibling.get() == pNode) {
                bFound = true;
                break;
            }
        }
        if (!bFound) {
            return false;
        }
    }
    return true;
}

bool TreeGrid::IsNodeAttached(const TreeGridNode* pNode) const
{
    if ((pNode == nullptr) || (m_pRootNode == nullptr)) {
        return false;
    }
    if (pNode == m_pRootNode.get()) {
        return true;
    }
    std::vector<const TreeGridNode*> pending;
    pending.push_back(m_pRootNode.get());
    while (!pending.empty()) {
        const TreeGridNode* pCurrent = pending.back();
        pending.pop_back();
        if (pCurrent == nullptr) {
            continue;
        }
        for (const std::unique_ptr<TreeGridNode>& pChildOwned : pCurrent->m_childNodes) {
            const TreeGridNode* pChild = pChildOwned.get();
            if (pChild == nullptr) {
                continue;
            }
            if (pChild == pNode) {
                return true;
            }
            pending.push_back(pChild);
        }
    }
    return false;
}

bool TreeGrid::IsDirectChild(const TreeGridNode* pParent, const TreeGridNode* pChild) const
{
    if ((pParent == nullptr) || (pChild == nullptr)) {
        return false;
    }
    for (const std::unique_ptr<TreeGridNode>& pChildOwned : pParent->m_childNodes) {
        if (pChildOwned.get() == pChild) {
            return true;
        }
    }
    return false;
}

bool TreeGrid::AttachNode(TreeGridNode* pParent, std::unique_ptr<TreeGridNode>& pNode)
{
    if ((pParent == nullptr) || (pNode == nullptr) || !CanInsertNode(pParent, pNode.get())) {
        return false;
    }
    // Reserve before linking so allocation failure leaves ownership and the
    // logical tree untouched.
    try {
        pParent->m_childNodes.reserve(pParent->m_childNodes.size() + 1);
    }
    catch (...) {
        return false;
    }
    TreeGridNode* pRawNode = pNode.get();
    pNode->m_pParentNode = pParent;
    pParent->m_childNodes.push_back(std::move(pNode));
    auto updateDepth = [](auto&& self, TreeGridNode* pCurrent, size_t nDepth) -> void {
        pCurrent->m_nDepth = nDepth;
        for (const std::unique_ptr<TreeGridNode>& pChild : pCurrent->m_childNodes) {
            if (pChild != nullptr) {
                self(self, pChild.get(), nDepth + 1);
            }
        }
    };
    updateDepth(updateDepth, pRawNode, pParent->m_nDepth + 1);
    ++m_nStructureVersion;
    OnNodeStructureChanged();
    return true;
}

bool TreeGrid::InsertNode(TreeGridNode* pParent, TreeGridNode* pNode)
{
    if (!CanInsertNode(pParent, pNode)) {
        return false;
    }
    try {
        pParent->m_childNodes.reserve(pParent->m_childNodes.size() + 1);
    }
    catch (...) {
        return false;
    }
    TreeGridNode* pOldParent = pNode->m_pParentNode;
    size_t nOldIndex = TreeGridNode::npos;
    std::unique_ptr<TreeGridNode> ownedNode;
    if (pOldParent != nullptr) {
        std::vector<std::unique_ptr<TreeGridNode>>& siblings = pOldParent->m_childNodes;
        auto iter = std::find_if(siblings.begin(), siblings.end(),
            [pNode](const std::unique_ptr<TreeGridNode>& pSibling) { return pSibling.get() == pNode; });
        if (iter == siblings.end()) {
            return false;
        }
        nOldIndex = static_cast<size_t>(iter - siblings.begin());
        ownedNode = std::move(*iter);
        siblings.erase(iter);
        ownedNode->m_pParentNode = nullptr;
    }
    else {
        // Validate first: a rejected external node is never destroyed or modified.
        ownedNode.reset(pNode);
    }
    if (!AttachNode(pParent, ownedNode)) {
        if (pOldParent != nullptr) {
            ownedNode->m_pParentNode = pOldParent;
            std::vector<std::unique_ptr<TreeGridNode>>& siblings = pOldParent->m_childNodes;
            const size_t nRestoreIndex = std::min(nOldIndex, siblings.size());
            siblings.insert(siblings.begin() + nRestoreIndex, std::move(ownedNode));
        }
        else {
            ownedNode.release();
        }
        return false;
    }
    return true;
}

bool TreeGrid::InsertNode(TreeGridNode* pParent, std::unique_ptr<TreeGridNode>& pNode)
{
    // A caller-supplied owner must be detached; an already-attached node is
    // owned by its parent and can only be moved through the raw reparenting path.
    if (!pNode || (pNode->m_pParentNode != nullptr) || !CanInsertNode(pParent, pNode.get())) {
        return false;
    }
    try {
        pParent->m_childNodes.reserve(pParent->m_childNodes.size() + 1);
    }
    catch (...) {
        return false;
    }
    return AttachNode(pParent, pNode);
}

TreeGridNode* TreeGrid::AddNode(TreeGridNode* pParent)
{
    auto pNodeOwned = std::make_unique<TreeGridNode>(this);
    TreeGridNode* pNode = pNodeOwned.get();
    TreeGridNode* pInsertParent = (pParent != nullptr) ? pParent : m_pRootNode.get();
    if (!InsertNode(pInsertParent, pNodeOwned)) {
        return nullptr;
    }
    return pNode;
}

void TreeGrid::MarkSubtreeRowState(TreeGridNode* pNode)
{
    if (pNode == nullptr) {
        return;
    }
    pNode->m_pRow = nullptr;
    pNode->m_nRowIndex = 0;
    for (const std::unique_ptr<TreeGridNode>& pChild : pNode->m_childNodes) {
        if (pChild != nullptr) {
            MarkSubtreeRowState(pChild.get());
        }
    }
}

void TreeGrid::PruneDetachedRowNodes()
{
    m_rowNodes.erase(std::remove_if(m_rowNodes.begin(), m_rowNodes.end(),
        [](TreeGridNode* pRowNode) {
            return (pRowNode == nullptr) || (pRowNode->m_pRow == nullptr);
        }), m_rowNodes.end());
    for (size_t i = 0; i < m_rowNodes.size(); ++i) {
        if (m_rowNodes[i] != nullptr) {
            m_rowNodes[i]->m_nRowIndex = i;
        }
    }
}

void TreeGrid::ClearSubtreeRowState(TreeGridNode* pNode)
{
    if (pNode == nullptr) {
        return;
    }
    MarkSubtreeRowState(pNode);
    PruneDetachedRowNodes();
}

bool TreeGrid::RemoveNode(TreeGridNode* pNode)
{
    if ((pNode == nullptr) || (pNode == m_pRootNode.get()) || (pNode->m_pParentNode == nullptr) ||
        (pNode->m_pTreeGrid != this)) {
        return false;
    }
    TreeGridNode* pParent = pNode->m_pParentNode;
    if ((pParent->m_pTreeGrid != this) ||
        ((pParent != m_pRootNode.get()) && !IsNodeAttached(pParent))) {
        return false;
    }
    std::vector<std::unique_ptr<TreeGridNode>>& siblings = pParent->m_childNodes;
    auto iter = std::find_if(siblings.begin(), siblings.end(),
        [pNode](const std::unique_ptr<TreeGridNode>& pSibling) { return pSibling.get() == pNode; });
    if (iter == siblings.end()) {
        return false;
    }
    std::unique_ptr<TreeGridNode> ownedNode = std::move(*iter);
    siblings.erase(iter);
    pNode->m_pParentNode = nullptr;
    ++m_nStructureVersion;
    // Remove the node and its descendants from the row index cache and clear
    // their row observers before destruction.
    ClearSubtreeRowState(pNode);
    ownedNode.reset();
    if (m_bCheckMode && m_bCheckCascade) {
        UpdateParentCheckState(pParent, false);
    }
    OnNodeStructureChanged();
    return true;
}

void TreeGrid::RemoveAllNodes()
{
    RemoveAllNodesOf(m_pRootNode.get());
}

void TreeGrid::RemoveAllNodesOf(TreeGridNode* pParent)
{
    if ((pParent == nullptr) || (pParent->m_pTreeGrid != this)) {
        return;
    }
    if ((pParent != m_pRootNode.get()) && !IsNodeAttached(pParent)) {
        return;
    }
    std::vector<std::unique_ptr<TreeGridNode>> children = std::move(pParent->m_childNodes);
    pParent->m_childNodes.clear();
    const bool bHadChildren = !children.empty();
    for (std::unique_ptr<TreeGridNode>& pChild : children) {
        if (pChild == nullptr) {
            continue;
        }
        pChild->m_pParentNode = nullptr;
        MarkSubtreeRowState(pChild.get());
    }
    if (bHadChildren) {
        ++m_nStructureVersion;
        PruneDetachedRowNodes();
    }
    children.clear();
    if (bHadChildren && m_bCheckMode && m_bCheckCascade) {
        UpdateParentCheckState(pParent, false);
    }
    OnNodeStructureChanged();
}

void TreeGrid::OnNodeStructureChanged()
{
    if (!IsInited()) {
        return;
    }
    RebuildRows();
}

//////////////////////////////////////////////////////////////////////////
// Data setting

bool TreeGrid::SetCellText(TreeGridNode* pNode, size_t nColumnId, const std::string& text)
{
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this)) {
        return false;
    }
    pNode->m_cellTexts[nColumnId] = text;
    // Refresh only the target cell
    UpdateCellText(pNode, nColumnId, text);
    return true;
}

std::string TreeGrid::GetCellText(TreeGridNode* pNode, size_t nColumnId) const
{
    if (pNode == nullptr) {
        return std::string();
    }
    return pNode->GetCellText(nColumnId);
}

void TreeGrid::UpdateCellText(TreeGridNode* pNode, size_t nColumnId, const std::string& text)
{
    size_t nColumnIndex = GetColumnIndexById(nColumnId);
    if (nColumnIndex == TreeGridNode::npos) {
        return;
    }
    TreeGridRow* pRow = GetRow(pNode);
    if ((pRow == nullptr) || (nColumnIndex >= pRow->m_cellLabels.size())) {
        return;
    }
    Label* pLabel = pRow->m_cellLabels[nColumnIndex];
    if (pLabel != nullptr) {
        pLabel->SetText(text);
    }
}

bool TreeGrid::SetNodeRowHeight(TreeGridNode* pNode, int32_t nHeight)
{
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this)) {
        return false;
    }
    pNode->m_nRowHeight = nHeight;
    UpdateRow(pNode);
    return true;
}

//////////////////////////////////////////////////////////////////////////
// Row construction and refresh

void TreeGrid::RebuildRows()
{
    if (m_pListBox == nullptr) {
        return;
    }
    const size_t nExpectedRows = (m_pRootNode != nullptr) ? m_pRootNode->GetDescendantNodeCount() : 0;
    // Reserve before invalidating the current rows so allocation failure keeps
    // the previous row cache consistent.
    m_rowNodes.reserve(nExpectedRows);
    for (TreeGridNode* pNode : m_rowNodes) {
        if (pNode != nullptr) {
            pNode->m_pRow = nullptr;
            pNode->m_nRowIndex = 0;
        }
    }
    m_rowNodes.clear();
    m_pListBox->RemoveAllItems();

    try {
        if (m_pRootNode != nullptr) {
            auto walk = [this](auto&& self, TreeGridNode* pParent) -> void {
                for (const std::unique_ptr<TreeGridNode>& pChildOwned : pParent->m_childNodes) {
                    TreeGridNode* pChild = pChildOwned.get();
                    if (pChild == nullptr) {
                        continue;
                    }
                    std::unique_ptr<TreeGridRow> pRowOwned = CreateRow(pChild);
                    TreeGridRow* pRow = pRowOwned.get();
                    if (pRow != nullptr && m_pListBox->AddOwnedItem(std::move(pRowOwned))) {
                        // m_pRow and m_rowNodes are non-owning observers: rows are owned by the list body, nodes by the root tree
                        pChild->m_pRow = pRow;
                        pChild->m_nRowIndex = m_rowNodes.size();
                        m_rowNodes.push_back(pChild);
                        UpdateRow(pChild);
                    }
                    self(self, pChild);
                }
            };
            walk(walk, m_pRootNode.get());
        }

        // Restore selection state
        for (size_t i = 0; i < m_rowNodes.size(); ++i) {
            TreeGridNode* pNode = m_rowNodes[i];
            if ((pNode != nullptr) && pNode->m_bSelected) {
                m_pListBox->SelectItem(i, false, false);
            }
        }
    }
    catch (...) {
        for (TreeGridNode* pNode : m_rowNodes) {
            if (pNode != nullptr) {
                pNode->m_pRow = nullptr;
                pNode->m_nRowIndex = 0;
            }
        }
        m_rowNodes.clear();
        m_pListBox->RemoveAllItems();
        throw;
    }
}

std::unique_ptr<TreeGridRow> TreeGrid::CreateRow(TreeGridNode* pNode)
{
    auto pRowOwned = std::make_unique<TreeGridRow>(GetWindow());
    TreeGridRow* pRow = pRowOwned.get();
    // The row's node pointer is a non-owning observer; the TreeGrid's node tree owns the node
    pRow->SetNode(pNode);
    pRow->SetClass(m_rowClass);
    pRow->SetFixedHeight(UiFixedInt(GetNodeRowHeight(pNode)), true, true);
    pRow->m_cellControls.resize(m_columns.size(), nullptr);
    pRow->m_cellLabels.resize(m_columns.size(), nullptr);

    for (size_t i = 0; i < m_columns.size(); ++i) {
        const TreeGridColumn& column = m_columns[i];
        if (i == m_nTreeColumn) {
            // Tree column: the cell contains [indent placeholder][expand toggle][checkbox][text] in order
            auto pCellOwned = std::make_unique<HBox>(GetWindow());
            HBox* pCell = pCellOwned.get();
            pCell->SetFixedWidth(UiFixedInt(column.nWidth), true, true);
            // Vertically center the row content within the row height
            pCell->SetVerAlignType(VerAlignType::kAlignCenter);
            // The cell container does not intercept mouse input; clicks pass through to the row control to trigger row selection;
            // The expand toggle / row-leading checkbox remain mouse-responsive, so they can still be clicked normally
            pCell->SetMouseEnabled(false);

            auto pIndentOwned = std::make_unique<Control>(GetWindow());
            Control* pIndent = pIndentOwned.get();
            pIndent->SetFixedWidth(UiFixedInt(GetTreeIndentWidth(pNode)), true, true);
            // The indent placeholder control does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pIndent->SetMouseEnabled(false);
            if (!pCell->AddOwnedItem(std::move(pIndentOwned))) {
                continue;
            }

            auto pExpandOwned = std::make_unique<CheckBox>(GetWindow());
            CheckBox* pExpand = pExpandOwned.get();
            pExpand->SetClass(m_expandClass);
            // The in-row expand toggle is an auxiliary control of the list; it does not participate in TAB focus navigation and does not take focus
            pExpand->SetNoFocus();
            pExpand->SetSupportCheckMode(true);
            pExpand->SetVerAlignType(VerAlignType::kAlignCenter);
            pExpand->SetFixedWidth(UiFixedInt(kTreeGridExpandWidth), true, true);
            pExpand->SetVisible(false);
            pExpand->AttachCheck([this, pNode](const EventArgs&) { OnExpandToggle(pNode, true); return true; });
            pExpand->AttachUnCheck([this, pNode](const EventArgs&) { OnExpandToggle(pNode, false); return true; });
            if (!pCell->AddOwnedItem(std::move(pExpandOwned))) {
                continue;
            }

            auto pCheckOwned = std::make_unique<CheckBox>(GetWindow());
            CheckBox* pCheck = pCheckOwned.get();
            pCheck->SetClass(m_checkClass);
            // The in-row checkbox is an auxiliary control of the list; it does not participate in TAB focus navigation and does not take focus
            pCheck->SetNoFocus();
            pCheck->SetSupportCheckMode(true);
            pCheck->SetVerAlignType(VerAlignType::kAlignCenter);
            // Leave a gap for the expand toggle on the left and for the text on the right
            pCheck->SetMargin(UiMargin(kTreeGridExpandCheckGap, 0, kTreeGridCheckTextGap, 0), true);
            pCheck->SetFixedWidth(UiFixedInt(kTreeGridCheckWidth), true, true);
            pCheck->SetVisible(false);
            pCheck->AttachCheck([this, pNode](const EventArgs&) { OnCheckToggle(pNode, true); return true; });
            pCheck->AttachUnCheck([this, pNode](const EventArgs&) { OnCheckToggle(pNode, false); return true; });
            if (!pCell->AddOwnedItem(std::move(pCheckOwned))) {
                continue;
            }

            auto pLabelOwned = std::make_unique<Label>(GetWindow());
            Label* pLabel = pLabelOwned.get();
            pLabel->SetClass(m_cellClass);
            pLabel->SetSingleLine(true);
            pLabel->SetAutoToolTip(true);
            pLabel->SetVerAlignType(VerAlignType::kAlignCenter);
            // The text does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pLabel->SetMouseEnabled(false);
            if (!pCell->AddOwnedItem(std::move(pLabelOwned))) {
                continue;
            }

            if (pRow->AddOwnedItem(std::move(pCellOwned))) {
                // Row cell fields are non-owning observers of controls owned by the row/cell containers
                pRow->m_pTreeCell = pCell;
                pRow->m_pIndent = pIndent;
                pRow->m_pExpand = pExpand;
                pRow->m_pCheck = pCheck;
                pRow->m_cellControls[i] = pCell;
                pRow->m_cellLabels[i] = pLabel;
            }
        }
        else {
            // Normal column: a text label with a fixed width and the specified alignment
            auto pLabelOwned = std::make_unique<Label>(GetWindow());
            Label* pLabel = pLabelOwned.get();
            pLabel->SetClass(m_cellClass);
            pLabel->SetFixedWidth(UiFixedInt(column.nWidth), true, true);
            pLabel->SetSingleLine(true);
            pLabel->SetAutoToolTip(true);
            pLabel->SetVerAlignType(VerAlignType::kAlignCenter);
            pLabel->SetAttribute("text_align", "vcenter," + AlignText(column.strAlign));
            // The text does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pLabel->SetMouseEnabled(false);
            if (pRow->AddOwnedItem(std::move(pLabelOwned))) {
                // Cell fields are non-owning observers of controls owned by the row container
                pRow->m_cellControls[i] = pLabel;
                pRow->m_cellLabels[i] = pLabel;
            }
        }
    }

    // Clicking the row (outside child controls) -> dispatch TreeGrid's own kEventClick
    pRow->AttachClick([this, pNode](const EventArgs&) { OnRowClicked(pNode); return false; });
    return pRowOwned;
}

void TreeGrid::UpdateRow(TreeGridNode* pNode)
{
    TreeGridRow* pRow = GetRow(pNode);
    if (pRow == nullptr) {
        return;
    }
    // Row height
    pRow->SetFixedHeight(UiFixedInt(GetNodeRowHeight(pNode)), true, true);

    // Column texts
    for (size_t i = 0; i < m_columns.size(); ++i) {
        if (i < pRow->m_cellLabels.size()) {
            Label* pLabel = pRow->m_cellLabels[i];
            if (pLabel != nullptr) {
                pLabel->SetText(pNode->GetCellText(m_columns[i].nColumnId));
            }
        }
    }

    // Expand toggle (shown only when there are child nodes)
    if (pRow->m_pExpand != nullptr) {
        const bool bHasChildren = pNode->GetChildNodeCount() > 0;
        pRow->m_pExpand->SetVisible(bHasChildren);
        if (bHasChildren) {
            pRow->m_pExpand->SetChecked(pNode->m_bExpand, false);
        }
    }
    // Row-leading checkbox (shown only in check mode)
    if (pRow->m_pCheck != nullptr) {
        pRow->m_pCheck->SetVisible(m_bCheckMode);
        if (m_bCheckMode) {
            UpdateCheckBoxDisplay(pNode);
        }
    }

    UpdateRowIndent(pNode);
    // Visibility (VLayout automatically skips invisible children)
    pRow->SetVisible(IsNodeRowVisible(pNode));
}

int32_t TreeGrid::GetTreeIndentWidth(TreeGridNode* pNode) const
{
    if (pNode == nullptr) {
        return 0;
    }
    // Base indent: increases with the node depth
    int32_t nWidth = m_nIndent * (int32_t)pNode->m_nDepth;
    if (pNode->GetChildNodeCount() == 0) {
        // Leaf nodes have no expand toggle (hidden toggles take no width), so add the toggle's width as a placeholder,
        // ensuring that checkbox/text in parent rows and leaf rows at the same level are left-aligned.
        // Note: raw pixel values must be used here (SetFixedWidth performs DPI scaling once internally);
        // do not use GetFixedWidth(), because it returns an already-scaled value and would cause double scaling.
        nWidth += kTreeGridExpandWidth;
    }
    return nWidth;
}

void TreeGrid::UpdateRowIndent(TreeGridNode* pNode)
{
    TreeGridRow* pRow = GetRow(pNode);
    if ((pRow == nullptr) || (pRow->m_pIndent == nullptr)) {
        return;
    }
    pRow->m_pIndent->SetFixedWidth(UiFixedInt(GetTreeIndentWidth(pNode)), true, true);
}

void TreeGrid::UpdateAllRowIndent()
{
    for (TreeGridNode* pNode : m_rowNodes) {
        UpdateRowIndent(pNode);
    }
}

void TreeGrid::UpdateAllRowHeight()
{
    for (TreeGridNode* pNode : m_rowNodes) {
        TreeGridRow* pRow = GetRow(pNode);
        if (pRow != nullptr) {
            pRow->SetFixedHeight(UiFixedInt(GetNodeRowHeight(pNode)), true, true);
        }
    }
}

void TreeGrid::UpdateCellWidths()
{
    // Header
    if (m_pHeader != nullptr) {
        for (size_t i = 0; i < m_columns.size(); ++i) {
            Control* pControl = m_pHeader->GetItemAt(i);
            if (pControl != nullptr) {
                pControl->SetFixedWidth(UiFixedInt(m_columns[i].nWidth), true, true);
            }
        }
    }
    // Rows
    for (TreeGridNode* pNode : m_rowNodes) {
        TreeGridRow* pRow = GetRow(pNode);
        if (pRow == nullptr) {
            continue;
        }
        for (size_t i = 0; i < m_columns.size(); ++i) {
            if (i < pRow->m_cellControls.size()) {
                Control* pCell = pRow->m_cellControls[i];
                if (pCell != nullptr) {
                    pCell->SetFixedWidth(UiFixedInt(m_columns[i].nWidth), true, true);
                }
            }
        }
    }
}

void TreeGrid::UpdateDescendantVisible(TreeGridNode* pNode)
{
    if (pNode == nullptr) {
        return;
    }
    for (const std::unique_ptr<TreeGridNode>& pChildOwned : pNode->m_childNodes) {
        TreeGridNode* pChild = pChildOwned.get();
        if (pChild == nullptr) {
            continue;
        }
        TreeGridRow* pRow = GetRow(pChild);
        if (pRow != nullptr) {
            pRow->SetVisible(IsNodeRowVisible(pChild));
        }
        UpdateDescendantVisible(pChild);
    }
}

bool TreeGrid::IsNodeRowVisible(TreeGridNode* pNode) const
{
    if (pNode == nullptr) {
        return false;
    }
    TreeGridNode* pParent = pNode->m_pParentNode;
    while ((pParent != nullptr) && (pParent != m_pRootNode.get())) {
        if (!pParent->m_bExpand) {
            return false;
        }
        pParent = pParent->m_pParentNode;
    }
    return true;
}

int32_t TreeGrid::GetNodeRowHeight(TreeGridNode* pNode) const
{
    if ((pNode != nullptr) && (pNode->m_nRowHeight > 0)) {
        return pNode->m_nRowHeight;
    }
    return m_nRowHeight;
}

TreeGridRow* TreeGrid::GetRow(TreeGridNode* pNode) const
{
    if ((pNode == nullptr) || (pNode->m_pRow == nullptr)) {
        return nullptr;
    }
    return static_cast<TreeGridRow*>(pNode->m_pRow);
}

size_t TreeGrid::GetRowIndex(TreeGridNode* pNode) const
{
    if (pNode == nullptr) {
        return TreeGridNode::npos;
    }
    if ((pNode->m_pRow != nullptr) && (pNode->m_nRowIndex < m_rowNodes.size()) &&
        (m_rowNodes[pNode->m_nRowIndex] == pNode)) {
        return pNode->m_nRowIndex;
    }
    for (size_t i = 0; i < m_rowNodes.size(); ++i) {
        if (m_rowNodes[i] == pNode) {
            return i;
        }
    }
    return TreeGridNode::npos;
}

std::string TreeGrid::AlignText(const std::string& strAlign) const
{
    if ((strAlign == "center") || (strAlign == "hcenter")) {
        return "hcenter";
    }
    if (strAlign == "right") {
        return "right";
    }
    return "left";
}

//////////////////////////////////////////////////////////////////////////
// Expand / collapse

bool TreeGrid::SetNodeExpand(TreeGridNode* pNode, bool bExpand, bool bTriggerEvent)
{
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this)) {
        return false;
    }
    if (pNode->GetChildNodeCount() == 0) {
        // No child nodes; do not expand / collapse
        return false;
    }
    if (pNode->m_bExpand == bExpand) {
        return false;
    }
    pNode->m_bExpand = bExpand;
    // Refresh the toggle image
    TreeGridRow* pRow = GetRow(pNode);
    if ((pRow != nullptr) && (pRow->m_pExpand != nullptr)) {
        pRow->m_pExpand->SetChecked(pNode->m_bExpand, false);
    }
    // Refresh descendant row visibility as needed
    UpdateDescendantVisible(pNode);

    if (bTriggerEvent) {
        if (bExpand) {
            SendEvent(kEventExpand, (WPARAM)pNode, 0, pNode);
        }
        else {
            SendEvent(kEventCollapse, (WPARAM)pNode, 0, pNode);
        }
    }
    return true;
}

bool TreeGrid::IsNodeExpand(TreeGridNode* pNode) const
{
    return (pNode != nullptr) && pNode->m_bExpand;
}

bool TreeGrid::ExpandNode(TreeGridNode* pNode)
{
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this) || (pNode == m_pRootNode.get()) ||
        !IsNodeAttached(pNode)) {
        return false;
    }
    // Collect ancestors first so expand callbacks cannot invalidate the chain.
    std::vector<TreeGridNode*> ancestors;
    for (TreeGridNode* pParent = pNode->m_pParentNode;
         (pParent != nullptr) && (pParent != m_pRootNode.get());
         pParent = pParent->m_pParentNode) {
        ancestors.push_back(pParent);
    }
    bool bNeedLivenessCheck = false;
    for (auto iter = ancestors.rbegin(); iter != ancestors.rend(); ++iter) {
        TreeGridNode* pParent = *iter;
        if (bNeedLivenessCheck && !IsNodeAttached(pParent)) {
            return false;
        }
        bNeedLivenessCheck = false;
        if (!pParent->m_bExpand) {
            const size_t nVersion = m_nStructureVersion;
            SetNodeExpand(pParent, true, true);
            bNeedLivenessCheck = (m_nStructureVersion != nVersion);
        }
        if (bNeedLivenessCheck && !IsNodeAttached(pNode)) {
            return false;
        }
    }
    if (bNeedLivenessCheck && !IsNodeAttached(pNode)) {
        return false;
    }
    SetNodeExpand(pNode, true, true);
    return true;
}

bool TreeGrid::EnsureNodeVisible(TreeGridNode* pNode)
{
    if ((pNode == nullptr) || (m_pListBox == nullptr) || (pNode->m_pTreeGrid != this) ||
        !IsNodeAttached(pNode)) {
        return false;
    }
    size_t nIndex = GetRowIndex(pNode);
    if (nIndex == TreeGridNode::npos) {
        return false;
    }
    // Expand ancestors first to ensure this row is visible
    TreeGridNode* pParent = pNode->m_pParentNode;
    while ((pParent != nullptr) && (pParent != m_pRootNode.get())) {
        if (!pParent->m_bExpand) {
            SetNodeExpand(pParent, true, false);
        }
        pParent = pParent->m_pParentNode;
    }
    m_pListBox->EnsureVisible(nIndex);
    return true;
}

void TreeGrid::OnExpandToggle(TreeGridNode* pNode, bool bExpand)
{
    SetNodeExpand(pNode, bExpand, true);
}

//////////////////////////////////////////////////////////////////////////
// Selection

void TreeGrid::SetMultiSelect(bool bMultiSelect)
{
    m_bMultiSelect = bMultiSelect;
    if (m_pListBox != nullptr) {
        m_pListBox->SetMultiSelect(bMultiSelect);
    }
}

bool TreeGrid::IsMultiSelect() const
{
    return m_bMultiSelect;
}

size_t TreeGrid::GetSelectNodeCount() const
{
    return GetSelectNodes().size();
}

TreeGridNode* TreeGrid::GetSelectNodeAt(size_t nIndex) const
{
    std::vector<TreeGridNode*> nodes = GetSelectNodes();
    if (nIndex < nodes.size()) {
        return nodes[nIndex];
    }
    return nullptr;
}

std::vector<TreeGridNode*> TreeGrid::GetSelectNodes() const
{
    std::vector<TreeGridNode*> nodes;
    for (TreeGridNode* pNode : m_rowNodes) {
        if ((pNode != nullptr) && pNode->m_bSelected) {
            nodes.push_back(pNode);
        }
    }
    return nodes;
}

bool TreeGrid::IsNodeSelected(TreeGridNode* pNode) const
{
    return (pNode != nullptr) && pNode->m_bSelected;
}

bool TreeGrid::SelectNode(TreeGridNode* pNode, bool bSelect, bool bTriggerEvent)
{
    if ((pNode == nullptr) || (m_pListBox == nullptr)) {
        return false;
    }
    size_t nIndex = GetRowIndex(pNode);
    if (nIndex == TreeGridNode::npos) {
        return false;
    }
    if (bSelect) {
        m_pListBox->SelectItem(nIndex, false, bTriggerEvent);
        if (!m_bMultiSelect) {
            m_pListBox->EnsureSingleSelection();
        }
    }
    else {
        m_pListBox->UnSelectItem(nIndex, bTriggerEvent);
    }
    SyncSelectedFromBody();
    return true;
}

void TreeGrid::SelectAllNodes(bool bSelect)
{
    if (m_pListBox == nullptr) {
        return;
    }
    if (bSelect) {
        m_pListBox->SetSelectAll();
    }
    else {
        m_pListBox->SetSelectNone();
    }
    SyncSelectedFromBody();
}

void TreeGrid::ClearSelectNodes()
{
    SelectAllNodes(false);
}

void TreeGrid::SyncSelectedFromBody()
{
    if (m_pListBox == nullptr) {
        return;
    }
    TreeGridBodyBox* pBody = static_cast<TreeGridBodyBox*>(m_pListBox);
    for (size_t i = 0; i < m_rowNodes.size(); ++i) {
        TreeGridNode* pNode = m_rowNodes[i];
        if (pNode != nullptr) {
            pNode->m_bSelected = pBody->IsRowSelected(i);
        }
    }
}

void TreeGrid::OnBodyItemSelected(const EventArgs& msg)
{
    size_t nIndex = (size_t)msg.wParam;
    if (nIndex < m_rowNodes.size()) {
        TreeGridNode* pNode = m_rowNodes[nIndex];
        if (pNode != nullptr) {
            pNode->m_bSelected = true;
            SendEvent(kEventSelect, (WPARAM)pNode, (LPARAM)nIndex, pNode);
        }
    }
}

void TreeGrid::OnBodyItemUnSelected(const EventArgs& msg)
{
    size_t nIndex = (size_t)msg.wParam;
    if (nIndex < m_rowNodes.size()) {
        TreeGridNode* pNode = m_rowNodes[nIndex];
        if (pNode != nullptr) {
            pNode->m_bSelected = false;
            SendEvent(kEventUnSelect, (WPARAM)pNode, (LPARAM)nIndex, pNode);
        }
    }
}

void TreeGrid::OnBodySelChanged(const EventArgs&)
{
    SyncSelectedFromBody();
    SendEvent(kEventSelChanged);
}

bool TreeGrid::OnBodyKeyDown(const EventArgs& msg)
{
    if (!IsEnabled()) {
        return false;
    }
    if ((msg.vkCode != kVK_LEFT) && (msg.vkCode != kVK_RIGHT)) {
        return false;
    }
    // Use the currently selected node (preferred), otherwise the current focused row
    TreeGridNode* pNode = GetSelectNodeAt(0);
    if (pNode == nullptr) {
        size_t nCurSel = m_pListBox->GetCurSel();
        if (nCurSel < m_rowNodes.size()) {
            pNode = m_rowNodes[nCurSel];
        }
    }
    if (pNode == nullptr) {
        return false;
    }
    if (msg.vkCode == kVK_RIGHT) {
        // Right: expand the current node (when it has child nodes)
        return SetNodeExpand(pNode, true, true);
    }
    // Left: collapse the current node; if already collapsed, collapse its parent node
    if (pNode->m_bExpand) {
        return SetNodeExpand(pNode, false, true);
    }
    TreeGridNode* pParent = pNode->m_pParentNode;
    if ((pParent != nullptr) && (pParent != m_pRootNode.get()) && pParent->m_bExpand) {
        return SetNodeExpand(pParent, false, true);
    }
    return false;
}

void TreeGrid::OnRowClicked(TreeGridNode* pNode)
{
    if (pNode != nullptr) {
        SendEvent(kEventClick, (WPARAM)pNode, 0, pNode);
    }
}

//////////////////////////////////////////////////////////////////////////
// Checkbox (cascade)

void TreeGrid::SetCheckMode(bool bCheckMode)
{
    if (m_bCheckMode == bCheckMode) {
        return;
    }
    m_bCheckMode = bCheckMode;
    // Refresh checkbox visibility for all rows
    for (TreeGridNode* pNode : m_rowNodes) {
        TreeGridRow* pRow = GetRow(pNode);
        if ((pRow != nullptr) && (pRow->m_pCheck != nullptr)) {
            pRow->m_pCheck->SetVisible(m_bCheckMode);
            if (m_bCheckMode) {
                UpdateCheckBoxDisplay(pNode);
            }
        }
    }
}

bool TreeGrid::IsNodeChecked(TreeGridNode* pNode) const
{
    return (pNode != nullptr) && pNode->m_bChecked;
}

TreeGridCheck TreeGrid::GetNodeCheckState(TreeGridNode* pNode) const
{
    if (pNode == nullptr) {
        return TreeGridCheck::UnCheck;
    }
    if (pNode->m_bChecked) {
        return TreeGridCheck::CheckedAll;
    }
    if (pNode->m_bPartChecked) {
        return TreeGridCheck::CheckedPartly;
    }
    return TreeGridCheck::UnCheck;
}

bool TreeGrid::SetNodeChecked(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent)
{
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this) || (pNode == m_pRootNode.get())) {
        return false;
    }
    if (!m_bCheckMode) {
        return false;
    }
    const bool bTrackLiveness = IsNodeAttached(pNode);
    const size_t nInitialVersion = m_nStructureVersion;
    const bool bChanged = (pNode->m_bChecked != bChecked) || pNode->m_bPartChecked;
    pNode->m_bChecked = bChecked;
    pNode->m_bPartChecked = false;
    UpdateCheckBoxDisplay(pNode);
    if (bTriggerEvent && bChanged) {
        FireCheckEvent(pNode);
        if (bTrackLiveness && (m_nStructureVersion != nInitialVersion) && !IsNodeAttached(pNode)) {
            return true;
        }
    }

    if (m_bCheckCascade) {
        SetChildrenCheckState(pNode, bChecked, bTriggerEvent);
        if (bTrackLiveness && (m_nStructureVersion != nInitialVersion) && !IsNodeAttached(pNode)) {
            return true;
        }
        UpdateParentCheckState(pNode->m_pParentNode, bTriggerEvent);
    }
    return true;
}

void TreeGrid::SetChildrenCheckState(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent)
{
    if (pNode == nullptr) {
        return;
    }
    const bool bTrackLiveness = IsNodeAttached(pNode);
    // Snapshot the direct children so reentrant callbacks cannot invalidate the
    // iteration; every snapshot entry is revalidated after structural changes.
    std::vector<TreeGridNode*> children;
    children.reserve(pNode->m_childNodes.size());
    for (const std::unique_ptr<TreeGridNode>& pChildOwned : pNode->m_childNodes) {
        if (pChildOwned != nullptr) {
            children.push_back(pChildOwned.get());
        }
    }
    size_t nKnownVersion = m_nStructureVersion;
    bool bValidateEachChild = false;
    for (TreeGridNode* pChild : children) {
        if (pChild == nullptr) {
            continue;
        }
        if (m_nStructureVersion != nKnownVersion) {
            nKnownVersion = m_nStructureVersion;
            bValidateEachChild = true;
        }
        if (bValidateEachChild) {
            if (bTrackLiveness && !IsNodeAttached(pNode)) {
                return;
            }
            if (!IsDirectChild(pNode, pChild)) {
                continue;
            }
        }
        const bool bChanged = (pChild->m_bChecked != bChecked) || pChild->m_bPartChecked;
        pChild->m_bChecked = bChecked;
        pChild->m_bPartChecked = false;
        UpdateCheckBoxDisplay(pChild);
        if (bTriggerEvent && bChanged) {
            const size_t nVersion = m_nStructureVersion;
            FireCheckEvent(pChild);
            if (m_nStructureVersion != nVersion) {
                nKnownVersion = m_nStructureVersion;
                bValidateEachChild = true;
                if (bTrackLiveness && !IsNodeAttached(pNode)) {
                    return;
                }
                if (!IsDirectChild(pNode, pChild)) {
                    continue;
                }
            }
        }
        const size_t nVersion = m_nStructureVersion;
        SetChildrenCheckState(pChild, bChecked, bTriggerEvent);
        if (m_nStructureVersion != nVersion) {
            nKnownVersion = m_nStructureVersion;
            bValidateEachChild = true;
            if (bTrackLiveness && !IsNodeAttached(pNode)) {
                return;
            }
        }
    }
}

void TreeGrid::UpdateParentCheckState(TreeGridNode* pNode, bool bTriggerEvent)
{
    while ((pNode != nullptr) && (pNode != m_pRootNode.get())) {
        size_t nChildCount = pNode->m_childNodes.size();
        size_t nAll = 0;
        size_t nPart = 0;
        for (const std::unique_ptr<TreeGridNode>& pChildOwned : pNode->m_childNodes) {
            TreeGridNode* pChild = pChildOwned.get();
            if (pChild == nullptr) {
                continue;
            }
            if (pChild->m_bPartChecked) {
                ++nPart;
            }
            else if (pChild->m_bChecked) {
                ++nAll;
            }
        }
        const bool bAllChecked = (nChildCount > 0) && (nAll == nChildCount);
        const bool bPartChecked = !bAllChecked && ((nAll > 0) || (nPart > 0));
        const bool bChanged = (pNode->m_bChecked != bAllChecked) || (pNode->m_bPartChecked != bPartChecked);
        pNode->m_bChecked = bAllChecked;
        pNode->m_bPartChecked = bPartChecked;
        UpdateCheckBoxDisplay(pNode);
        TreeGridNode* pNext = pNode->m_pParentNode;
        if (bTriggerEvent && bChanged) {
            const size_t nVersion = m_nStructureVersion;
            FireCheckEvent(pNode);
            if (m_nStructureVersion != nVersion) {
                if (!IsNodeAttached(pNode)) {
                    return;
                }
                pNext = pNode->m_pParentNode;
            }
        }
        pNode = pNext;
    }
}

void TreeGrid::UpdateCheckBoxDisplay(TreeGridNode* pNode)
{
    TreeGridRow* pRow = GetRow(pNode);
    if ((pRow == nullptr) || (pRow->m_pCheck == nullptr) || !m_bCheckMode) {
        return;
    }
    CheckBox* pCheckBox = pRow->m_pCheck;
    switch (GetNodeCheckState(pNode)) {
    case TreeGridCheck::CheckedAll:
        pCheckBox->SetChecked(true, false);
        pCheckBox->SetPartChecked(false);
        break;
    case TreeGridCheck::CheckedPartly:
        pCheckBox->SetChecked(false, false);
        pCheckBox->SetPartChecked(true);
        break;
    default:
        pCheckBox->SetChecked(false, false);
        pCheckBox->SetPartChecked(false);
        break;
    }
}

void TreeGrid::OnCheckToggle(TreeGridNode* pNode, bool bChecked)
{
    SetNodeChecked(pNode, bChecked, true);
}

void TreeGrid::FireCheckEvent(TreeGridNode* pNode)
{
    TreeGridCheckValue checkValue;
    checkValue.pNode = pNode;
    checkValue.bChecked = (pNode != nullptr) && pNode->m_bChecked;
    SendEvent(kEventTreeGridCheckChanged, (WPARAM)pNode, 0, &checkValue);
}

void TreeGrid::SetAllNodesChecked(bool bChecked)
{
    if (!m_bCheckMode || (m_pRootNode == nullptr)) {
        return;
    }
    for (const std::unique_ptr<TreeGridNode>& pChildOwned : m_pRootNode->m_childNodes) {
        TreeGridNode* pChild = pChildOwned.get();
        if (pChild == nullptr) {
            continue;
        }
        pChild->m_bChecked = bChecked;
        pChild->m_bPartChecked = false;
        UpdateCheckBoxDisplay(pChild);
        SetChildrenCheckState(pChild, bChecked, false);
    }
}

std::vector<TreeGridNode*> TreeGrid::GetCheckedNodes() const
{
    std::vector<TreeGridNode*> nodes;
    std::function<void(TreeGridNode*)> walk = [&nodes, &walk](TreeGridNode* pParent) {
        for (const std::unique_ptr<TreeGridNode>& pChildOwned : pParent->m_childNodes) {
            TreeGridNode* pChild = pChildOwned.get();
            if (pChild == nullptr) {
                continue;
            }
            if (pChild->m_bChecked && !pChild->m_bPartChecked) {
                nodes.push_back(pChild);
            }
            walk(pChild);
        }
    };
    if (m_pRootNode != nullptr) {
        walk(m_pRootNode.get());
    }
    return nodes;
}

} // namespace ui

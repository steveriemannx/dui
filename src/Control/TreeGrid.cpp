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

    /** Keyboard event callback (returning true means the event was consumed) */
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
    m_pTreeGrid(pTreeGrid)
{
}

TreeGridNode::~TreeGridNode()
{
    // Recursively delete all child nodes
    for (TreeGridNode* pChild : m_childNodes) {
        delete pChild;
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
    if ((m_pTreeGrid == nullptr) || (pNode == nullptr)) {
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
        return m_childNodes[iIndex];
    }
    return nullptr;
}

size_t TreeGridNode::GetChildNodeIndex(TreeGridNode* pNode) const
{
    for (size_t i = 0; i < m_childNodes.size(); ++i) {
        if (m_childNodes[i] == pNode) {
            return i;
        }
    }
    return TreeGridNode::npos;
}

size_t TreeGridNode::GetDescendantNodeCount() const
{
    size_t nCount = 0;
    for (TreeGridNode* pChild : m_childNodes) {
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

    // Header (fixed, does not scroll)
    m_pHeader = new HBox(GetWindow());
    m_pHeader->SetFixedHeight(UiFixedInt(m_nHeaderHeight), true, true);
    m_pHeader->SetVisible(m_bShowHeader);
    AddItem(m_pHeader.get());

    // List body (has its own vertical scroll bar)
    TreeGridBodyBox* pBody = new TreeGridBodyBox(GetWindow());
    pBody->m_onKeyDown = [this](const EventArgs& msg) { return OnBodyKeyDown(msg); };
    m_pListBox = pBody;
    m_pListBox->SetFixedHeight(UiFixedInt::MakeStretch(), true, false);
    m_pListBox->EnableScrollBar(true, false);
    AddItem(m_pListBox);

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
        Label* pLabel = new Label(GetWindow());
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
        m_pHeader->AddItem(pLabel);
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

bool TreeGrid::InsertNode(TreeGridNode* pParent, TreeGridNode* pNode)
{
    if ((pParent == nullptr) || (pNode == nullptr)) {
        return false;
    }
    // If the node is already attached to another parent, detach it from the original parent first
    if (pNode->m_pParentNode != nullptr) {
        std::vector<TreeGridNode*>& siblings = pNode->m_pParentNode->m_childNodes;
        for (auto iter = siblings.begin(); iter != siblings.end(); ++iter) {
            if (*iter == pNode) {
                siblings.erase(iter);
                break;
            }
        }
    }
    pNode->m_pParentNode = pParent;
    pParent->m_childNodes.push_back(pNode);
    // Recursively update depth
    std::function<void(TreeGridNode*, size_t)> updateDepth = [&updateDepth](TreeGridNode* node, size_t depth) {
        node->m_nDepth = depth;
        for (TreeGridNode* pChild : node->m_childNodes) {
            updateDepth(pChild, depth + 1);
        }
    };
    updateDepth(pNode, pParent->m_nDepth + 1);
    OnNodeStructureChanged();
    return true;
}

TreeGridNode* TreeGrid::AddNode(TreeGridNode* pParent)
{
    TreeGridNode* pNode = new TreeGridNode(this);
    TreeGridNode* pInsertParent = (pParent != nullptr) ? pParent : m_pRootNode.get();
    if (!InsertNode(pInsertParent, pNode)) {
        delete pNode;
        return nullptr;
    }
    return pNode;
}

bool TreeGrid::RemoveNode(TreeGridNode* pNode)
{
    if ((pNode == nullptr) || (pNode == m_pRootNode.get()) || (pNode->m_pParentNode == nullptr)) {
        return false;
    }
    std::vector<TreeGridNode*>& siblings = pNode->m_pParentNode->m_childNodes;
    for (auto iter = siblings.begin(); iter != siblings.end(); ++iter) {
        if (*iter == pNode) {
            siblings.erase(iter);
            break;
        }
    }
    pNode->m_pParentNode = nullptr;
    // Remove the node and its descendants from the row index cache before deletion to prevent RebuildRows from accessing freed memory
    for (auto iter = m_rowNodes.begin(); iter != m_rowNodes.end(); ) {
        TreeGridNode* pRowNode = *iter;
        TreeGridNode* pParent = pRowNode;
        bool bInSubTree = false;
        while (pParent != nullptr) {
            if (pParent == pNode) {
                bInSubTree = true;
                break;
            }
            pParent = pParent->m_pParentNode;
        }
        if (bInSubTree) {
            iter = m_rowNodes.erase(iter);
        }
        else {
            ++iter;
        }
    }
    delete pNode;
    OnNodeStructureChanged();
    return true;
}

void TreeGrid::RemoveAllNodes()
{
    RemoveAllNodesOf(m_pRootNode.get());
}

void TreeGrid::RemoveAllNodesOf(TreeGridNode* pParent)
{
    if (pParent == nullptr) {
        return;
    }
    // Remove these nodes and their descendants from the row index cache before deletion to prevent RebuildRows from accessing freed memory
    for (auto iter = m_rowNodes.begin(); iter != m_rowNodes.end(); ) {
        TreeGridNode* pRowNode = *iter;
        TreeGridNode* pNode = pRowNode;
        bool bInSubTree = false;
        while (pNode != nullptr) {
            if (pNode == pParent) {
                bInSubTree = true;
                break;
            }
            pNode = pNode->m_pParentNode;
        }
        if (bInSubTree) {
            iter = m_rowNodes.erase(iter);
        }
        else {
            ++iter;
        }
    }
    for (TreeGridNode* pChild : pParent->m_childNodes) {
        pChild->m_pParentNode = nullptr;
        delete pChild;
    }
    pParent->m_childNodes.clear();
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
    for (TreeGridNode* pNode : m_rowNodes) {
        if (pNode != nullptr) {
            pNode->m_pRow = nullptr;
            pNode->m_nRowIndex = 0;
        }
    }
    m_rowNodes.clear();
    m_pListBox->RemoveAllItems();

    if (m_pRootNode != nullptr) {
        std::function<void(TreeGridNode*)> walk = [&walk, this](TreeGridNode* pParent) {
            for (TreeGridNode* pChild : pParent->m_childNodes) {
                if (pChild == nullptr) {
                    continue;
                }
                TreeGridRow* pRow = CreateRow(pChild);
                if (pRow != nullptr) {
                    pChild->m_pRow = pRow;
                    pChild->m_nRowIndex = m_rowNodes.size();
                    m_rowNodes.push_back(pChild);
                    m_pListBox->AddItem(pRow);
                    UpdateRow(pChild);
                }
                walk(pChild);
            }
        };
        walk(m_pRootNode.get());
    }

    // Restore selection state
    for (size_t i = 0; i < m_rowNodes.size(); ++i) {
        TreeGridNode* pNode = m_rowNodes[i];
        if ((pNode != nullptr) && pNode->m_bSelected) {
            m_pListBox->SelectItem(i, false, false);
        }
    }
}

TreeGridRow* TreeGrid::CreateRow(TreeGridNode* pNode)
{
    TreeGridRow* pRow = new TreeGridRow(GetWindow());
    pRow->SetNode(pNode);
    pRow->SetClass(m_rowClass);
    pRow->SetFixedHeight(UiFixedInt(GetNodeRowHeight(pNode)), true, true);
    pRow->m_cellControls.resize(m_columns.size(), nullptr);
    pRow->m_cellLabels.resize(m_columns.size(), nullptr);

    for (size_t i = 0; i < m_columns.size(); ++i) {
        const TreeGridColumn& column = m_columns[i];
        if (i == m_nTreeColumn) {
            // Tree column: the cell contains [indent placeholder][expand toggle][checkbox][text] in order
            HBox* pCell = new HBox(GetWindow());
            pCell->SetFixedWidth(UiFixedInt(column.nWidth), true, true);
            // Vertically center the row content within the row height
            pCell->SetVerAlignType(VerAlignType::kAlignCenter);
            // The cell container does not intercept mouse input; clicks pass through to the row control to trigger row selection;
            // The expand toggle / row-leading checkbox remain mouse-responsive, so they can still be clicked normally
            pCell->SetMouseEnabled(false);

            Control* pIndent = new Control(GetWindow());
            pIndent->SetFixedWidth(UiFixedInt(GetTreeIndentWidth(pNode)), true, true);
            // The indent placeholder control does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pIndent->SetMouseEnabled(false);
            pCell->AddItem(pIndent);

            CheckBox* pExpand = new CheckBox(GetWindow());
            pExpand->SetClass(m_expandClass);
            // The in-row expand toggle is an auxiliary control of the list; it does not participate in TAB focus navigation and does not take focus
            pExpand->SetNoFocus();
            pExpand->SetSupportCheckMode(true);
            pExpand->SetVerAlignType(VerAlignType::kAlignCenter);
            pExpand->SetFixedWidth(UiFixedInt(kTreeGridExpandWidth), true, true);
            pExpand->SetVisible(false);
            pExpand->AttachCheck([this, pNode](const EventArgs&) { OnExpandToggle(pNode, true); return true; });
            pExpand->AttachUnCheck([this, pNode](const EventArgs&) { OnExpandToggle(pNode, false); return true; });
            pCell->AddItem(pExpand);

            CheckBox* pCheck = new CheckBox(GetWindow());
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
            pCell->AddItem(pCheck);

            Label* pLabel = new Label(GetWindow());
            pLabel->SetClass(m_cellClass);
            pLabel->SetSingleLine(true);
            pLabel->SetAutoToolTip(true);
            pLabel->SetVerAlignType(VerAlignType::kAlignCenter);
            // The text does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pLabel->SetMouseEnabled(false);
            pCell->AddItem(pLabel);

            pRow->m_pTreeCell = pCell;
            pRow->m_pIndent = pIndent;
            pRow->m_pExpand = pExpand;
            pRow->m_pCheck = pCheck;
            pRow->m_cellControls[i] = pCell;
            pRow->m_cellLabels[i] = pLabel;
            pRow->AddItem(pCell);
        }
        else {
            // Normal column: a text label with a fixed width and the specified alignment
            Label* pLabel = new Label(GetWindow());
            pLabel->SetClass(m_cellClass);
            pLabel->SetFixedWidth(UiFixedInt(column.nWidth), true, true);
            pLabel->SetSingleLine(true);
            pLabel->SetAutoToolTip(true);
            pLabel->SetVerAlignType(VerAlignType::kAlignCenter);
            pLabel->SetAttribute("text_align", "vcenter," + AlignText(column.strAlign));
            // The text does not intercept mouse input; clicks pass through to the row control to trigger row selection
            pLabel->SetMouseEnabled(false);
            pRow->m_cellControls[i] = pLabel;
            pRow->m_cellLabels[i] = pLabel;
            pRow->AddItem(pLabel);
        }
    }

    // Clicking the row (outside child controls) -> dispatch TreeGrid's own kEventClick
    pRow->AttachClick([this, pNode](const EventArgs&) { OnRowClicked(pNode); return false; });
    return pRow;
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
    for (TreeGridNode* pChild : pNode->m_childNodes) {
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
    if ((pNode == nullptr) || (pNode->m_pTreeGrid != this) || (pNode == m_pRootNode.get())) {
        return false;
    }
    // Expand ancestors cascading upward
    TreeGridNode* pParent = pNode->m_pParentNode;
    while ((pParent != nullptr) && (pParent != m_pRootNode.get())) {
        SetNodeExpand(pParent, true, true);
        pParent = pParent->m_pParentNode;
    }
    SetNodeExpand(pNode, true, true);
    return true;
}

bool TreeGrid::EnsureNodeVisible(TreeGridNode* pNode)
{
    if ((pNode == nullptr) || (m_pListBox == nullptr)) {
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
    const bool bChanged = (pNode->m_bChecked != bChecked) || pNode->m_bPartChecked;
    pNode->m_bChecked = bChecked;
    pNode->m_bPartChecked = false;
    UpdateCheckBoxDisplay(pNode);
    if (bTriggerEvent && bChanged) {
        FireCheckEvent(pNode);
    }

    if (m_bCheckCascade) {
        SetChildrenCheckState(pNode, bChecked, bTriggerEvent);
        UpdateParentCheckState(pNode->m_pParentNode, bTriggerEvent);
    }
    return true;
}

void TreeGrid::SetChildrenCheckState(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent)
{
    if (pNode == nullptr) {
        return;
    }
    for (TreeGridNode* pChild : pNode->m_childNodes) {
        if (pChild == nullptr) {
            continue;
        }
        const bool bChanged = (pChild->m_bChecked != bChecked) || pChild->m_bPartChecked;
        pChild->m_bChecked = bChecked;
        pChild->m_bPartChecked = false;
        UpdateCheckBoxDisplay(pChild);
        if (bTriggerEvent && bChanged) {
            FireCheckEvent(pChild);
        }
        SetChildrenCheckState(pChild, bChecked, bTriggerEvent);
    }
}

void TreeGrid::UpdateParentCheckState(TreeGridNode* pNode, bool bTriggerEvent)
{
    while ((pNode != nullptr) && (pNode != m_pRootNode.get())) {
        size_t nChildCount = pNode->m_childNodes.size();
        size_t nAll = 0;
        size_t nPart = 0;
        for (TreeGridNode* pChild : pNode->m_childNodes) {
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
        if (bTriggerEvent && bChanged) {
            FireCheckEvent(pNode);
        }
        pNode = pNode->m_pParentNode;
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
    for (TreeGridNode* pChild : m_pRootNode->m_childNodes) {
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
        for (TreeGridNode* pChild : pParent->m_childNodes) {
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

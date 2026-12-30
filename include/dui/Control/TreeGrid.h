#ifndef DUI_TREE_GRID_H_
#define DUI_TREE_GRID_H_

#include <vector>
#include <memory>
#include <map>
#include "dui/Core/Box.h"
#include "dui/Box/VBox.h"
#include "dui/Box/ListBoxItem.h"
#include "dui/Control/Label.h"
#include "dui/Control/CheckBox.h"

namespace ui {

class TreeGrid;
class TreeGridNode;
class VListBox;

/** Tree grid column definition
*/
struct DUI_API TreeGridColumn
{
    /** Column ID (defaults to the column index, starting from 0)
    */
    size_t nColumnId = 0;

    /** Column title (can be localized: text provided in id form)
    */
    std::string strTitle;

    /** Column width (raw pixel value, not DPI-scaled; internally scaled by current DPI before use)
    */
    int32_t nWidth = 120;

    /** Column alignment: left (default) / center / right
    */
    std::string strAlign = "left";
};

/** Tree grid node check state (three-state)
*/
enum class TreeGridCheck
{
    /** Unchecked */
    UnCheck,
    /** Fully checked */
    CheckedAll,
    /** Partially checked (has both checked and unchecked descendants) */
    CheckedPartly
};

/** Event data for check state changes (pEventData of kEventTreeGridCheckChanged)
*/
struct DUI_API TreeGridCheckValue
{
    /** Node whose state changed */
    TreeGridNode* pNode = nullptr;
    /** Whether this node is currently in the "fully checked" state */
    bool bChecked = false;
};

/** Tree grid data row control (internal use): an HBox containing N equal-width cells; the tree column cell is m_pTreeCell
*/
class DUI_API TreeGridRow : public ListBoxItemH
{
public:
    explicit TreeGridRow(Window* pWindow);
    virtual ~TreeGridRow() override;

    TreeGridNode* GetNode() const { return m_pNode; }
    void SetNode(TreeGridNode* pNode) { m_pNode = pNode; }

public:
    /** Associated data node */
    TreeGridNode* m_pNode = nullptr;
    /** Tree column cell container (HBox control; non-null only when a tree column exists) */
    Control* m_pTreeCell = nullptr;
    /** Indent placeholder control (only inside the tree column cell) */
    Control* m_pIndent = nullptr;
    /** Expand/collapse toggle (only inside the tree column cell) */
    CheckBox* m_pExpand = nullptr;
    /** Row checkbox (only inside the tree column cell) */
    CheckBox* m_pCheck = nullptr;
    /** Cell control for each column (count matches column count; tree column points to m_pTreeCell) */
    std::vector<Control*> m_cellControls;
    /** Text control for each column (count matches column count; for quick text updates) */
    std::vector<Label*> m_cellLabels;
};

/** Tree grid data node
*  Note: TreeGridNode is a "data node" (does not inherit Control); row UI is maintained internally by TreeGrid per node.
*/
class DUI_API TreeGridNode
{
public:
    explicit TreeGridNode(TreeGrid* pTreeGrid);
    ~TreeGridNode();

    /** Gets the owning tree grid control
    * @return Returns the owning TreeGrid pointer
    */
    TreeGrid* GetTreeGrid() const { return m_pTreeGrid; }

    /** Gets the parent node
    * @return Returns the parent node pointer (the virtual root's parent is nullptr)
    */
    TreeGridNode* GetParentNode() const { return m_pParentNode; }

    /** Node depth (children of the virtual root have depth 1)
    */
    size_t GetDepth() const { return m_nDepth; }

public:
    /** Appends a child node (forwards to TreeGrid::AddNode)
    */
    TreeGridNode* AddChildNode(TreeGridNode* pNode);

    /** Removes a child node (forwards to TreeGrid::RemoveNode)
    */
    bool RemoveChildNode(TreeGridNode* pNode);

    /** Removes all child nodes
    */
    void RemoveAllChildNodes();
    /** Number of child nodes
    */
    size_t GetChildNodeCount() const { return m_childNodes.size(); }

    /** Gets the child node at the specified index
    */
    TreeGridNode* GetChildNode(size_t iIndex) const;

    /** Gets the index of the specified child node; returns static constant npos if not found
    */
    size_t GetChildNodeIndex(TreeGridNode* pNode) const;

    /** Total number of descendant nodes recursively (excluding itself)
    */
    size_t GetDescendantNodeCount() const;

    /** Whether this node is a descendant of the specified node
    */
    bool IsChildOf(TreeGridNode* pNode) const;

public:
    /** Whether the node is expanded
    * @return true if expanded
    */
    bool IsExpand() const { return m_bExpand; }

    /** Sets the node's expanded state (and fires expand/collapse events)
    * @param [in] bExpand true to expand, false to collapse
    * @return true on success (returns false if there are no children or the state did not change)
    */
    bool SetExpand(bool bExpand);

    /** Whether fully checked
    * @return true if fully checked
    */
    bool IsChecked() const { return m_bChecked; }

    /** Sets the node's checked state (and fires check change events)
    * @param [in] bChecked true to check, false to uncheck
    * @return true on success
    */
    bool SetChecked(bool bChecked);

    /** Node check state (three-state)
    */
    TreeGridCheck GetCheckState() const;

    /** Whether the node is selected
    * @return true if selected
    */
    bool IsSelected() const { return m_bSelected; }

    /** Sets the node's selected state (and fires selection events)
    * @param [in] bSelected true to select, false to deselect
    * @return true on success
    */
    bool SetSelected(bool bSelected);

public:
    /** Sets the cell text for the specified column
    * @param [in] nColumnId Column ID
    * @param [in] text Cell text
    * @return true on success
    */
    bool SetCellText(size_t nColumnId, const std::string& text);

    /** Gets the cell text for the specified column
    * @param [in] nColumnId Column ID
    * @return Returns the cell text, or an empty string if not found
    */
    std::string GetCellText(size_t nColumnId) const;

    /** Sets user-defined data
    * @param [in] pData User data pointer (lifetime managed externally)
    */
    void SetUserData(void* pData) { m_pUserData = pData; }

    /** Gets user-defined data
    * @return Returns the user data pointer
    */
    void* GetUserData() const { return m_pUserData; }

public:
    /** Invalid index */
    static const size_t npos = size_t(-1);

private:
    /** Internal: called by TreeGrid to update the depth
    */
    void SetDepth(size_t nDepth) { m_nDepth = nDepth; }
    void SetParentNode(TreeGridNode* pParent) { m_pParentNode = pParent; }

    /** Internal: child node list (each child is exclusively owned by its parent)
    */
    const std::vector<std::unique_ptr<TreeGridNode>>& GetChildNodes() const { return m_childNodes; }
    std::vector<std::unique_ptr<TreeGridNode>>& GetChildNodes() { return m_childNodes; }

    friend class TreeGrid;

private:
    TreeGrid* m_pTreeGrid = nullptr;
    TreeGridNode* m_pParentNode = nullptr;
    std::vector<std::unique_ptr<TreeGridNode>> m_childNodes;
    size_t m_nDepth = 0;
    bool m_bExpand = false;      // Whether expanded
    bool m_bChecked = false;     // Whether "fully checked"
    bool m_bPartChecked = false; // Whether "partially checked"
    bool m_bSelected = false;    // Whether selected
    int32_t m_nRowHeight = 0;    // Per-row height (raw pixels; 0 means use global row_height)
    std::map<size_t, std::string> m_cellTexts;
    void* m_pUserData = nullptr;

    /** Internal: corresponding row control (maintained by TreeGrid, may be null) */
    Control* m_pRow = nullptr;
    /** Internal: index of the row control in the list body */
    size_t m_nRowIndex = 0;
};

/** Tree grid control (TreeGrid), key features:
*  1. Presents "expandable/collapsible hierarchical rows + multi-column table" in one control
*  2. Supports dynamically adding/removing columns and nodes, and setting cell text and row height
*  3. Supports node selection (single/multi) and checkboxes (parent-child cascade, three-state display)
*/
class DUI_API TreeGrid : public VBox
{
public:
    typedef VBox BaseClass;

    explicit TreeGrid(Window* pWindow);
    virtual ~TreeGrid() override;

    /** Gets the control type
    */
    virtual std::string GetType() const override;

    /** Sets control attributes
    */
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** DPI scale change
    */
    virtual void ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale) override;

protected:
    /** Initialization (internally creates the header and list body)
    */
    virtual void OnInit() override;

public:
    /* ---- Column management ---- */
    /** Appends a column (rebuilds the header and refreshes cells of all existing rows)
    * @param [in] column Column definition
    */
    void AddColumn(const TreeGridColumn& column);

    /** Gets the column count
    * @return Returns the number of columns
    */
    size_t GetColumnCount() const { return m_columns.size(); }

    /** Gets the column definition at the specified index
    * @param [in] nColumnIndex Column index
    * @param [out] column Returns the column definition
    * @return true on success, false if the index is invalid
    */
    bool GetColumn(size_t nColumnIndex, TreeGridColumn& column) const;

    /** Sets the column width by column ID
    * @param [in] nColumnId Column ID
    * @param [in] nWidth Column width (raw pixels), must be greater than 0
    * @return true on success
    */
    bool SetColumnWidthById(size_t nColumnId, int32_t nWidth);

    /** Gets the column width by column ID
    * @param [in] nColumnId Column ID
    * @return Returns the column width (raw pixels), or 0 if the column does not exist
    */
    int32_t GetColumnWidthById(size_t nColumnId) const;

    /** Sets the column title by column ID
    * @param [in] nColumnId Column ID
    * @param [in] title Column title
    * @return true on success
    */
    bool SetColumnTitleById(size_t nColumnId, const std::string& title);

    /** Clears all column definitions
    */
    void ClearColumns();

public:
    /* ---- Node management ---- */
    /** Gets the virtual root node
    * @return Returns the virtual root node pointer
    */
    TreeGridNode* GetRootNode() const { return m_pRootNode.get(); }

    /** Appends a node under the specified parent node
    * @param [in] pParent Parent node (uses the virtual root when nullptr)
    * @return Returns the newly created node pointer, or nullptr on failure
    */
    TreeGridNode* AddNode(TreeGridNode* pParent);

    /** Removes a node (including its descendants)
    * @param [in] pNode Node to remove
    * @return true on success
    */
    bool RemoveNode(TreeGridNode* pNode);

    /** Removes all nodes (keeps the virtual root)
    */
    void RemoveAllNodes();

public:
    /* ---- Data setting ---- */
    /** Sets the text of a specified node's column
    * @param [in] pNode Node
    * @param [in] nColumnId Column ID
    * @param [in] text Cell text
    * @return true on success
    */
    bool SetCellText(TreeGridNode* pNode, size_t nColumnId, const std::string& text);

    /** Gets the text of a specified node's column
    * @param [in] pNode Node
    * @param [in] nColumnId Column ID
    * @return Returns the cell text
    */
    std::string GetCellText(TreeGridNode* pNode, size_t nColumnId) const;

    /** Sets the row height of the specified node
    * @param [in] pNode Node
    * @param [in] nHeight Row height (raw pixels)
    * @return true on success
    */
    bool SetNodeRowHeight(TreeGridNode* pNode, int32_t nHeight);

public:
    /* ---- Expand / Collapse ---- */
    /** Sets the node's expanded state
    * @param [in] pNode Node
    * @param [in] bExpand true to expand, false to collapse
    * @param [in] bTriggerEvent Whether to fire kEventExpand/kEventCollapse events
    * @return true on success (returns false if there are no children or the state did not change)
    */
    bool SetNodeExpand(TreeGridNode* pNode, bool bExpand, bool bTriggerEvent = false);

    /** Checks whether the node is expanded
    * @param [in] pNode Node
    * @return true if expanded
    */
    bool IsNodeExpand(TreeGridNode* pNode) const;

    /** Expands the node (cascade-expands any collapsed ancestors)
    * @param [in] pNode Node
    * @return true on success
    */
    bool ExpandNode(TreeGridNode* pNode);

    /** Ensures the node is visible (cascade-expands ancestors if needed and scrolls it into view)
    * @param [in] pNode Node
    * @return true on success
    */
    bool EnsureNodeVisible(TreeGridNode* pNode);

public:
    /* ---- Selection ---- */
    /** Sets whether multi-selection is allowed
    * @param [in] bMultiSelect true to allow multi-selection
    */
    void SetMultiSelect(bool bMultiSelect);

    /** Whether multi-selection is allowed
    * @return true if multi-selection is allowed
    */
    bool IsMultiSelect() const;

    /** Gets the number of selected nodes
    * @return Returns the number of selected nodes
    */
    size_t GetSelectNodeCount() const;

    /** Gets the selected node at the specified index
    * @param [in] nIndex Index of the selected node
    * @return Returns the selected node pointer, or nullptr if the index is invalid
    */
    TreeGridNode* GetSelectNodeAt(size_t nIndex) const;

    /** Gets all selected nodes
    * @return Returns the list of selected nodes
    */
    std::vector<TreeGridNode*> GetSelectNodes() const;

    /** Checks whether the node is selected
    * @param [in] pNode Node
    * @return true if selected
    */
    bool IsNodeSelected(TreeGridNode* pNode) const;

    /** Selects or deselects a node
    * @param [in] pNode Node
    * @param [in] bSelect true to select, false to deselect
    * @param [in] bTriggerEvent Whether to fire selection-related events
    * @return true on success
    */
    bool SelectNode(TreeGridNode* pNode, bool bSelect = true, bool bTriggerEvent = true);

    /** Selects or deselects all nodes
    * @param [in] bSelect true to select, false to deselect
    */
    void SelectAllNodes(bool bSelect = true);

    /** Clears the selected state of all nodes
    */
    void ClearSelectNodes();

public:
    /* ---- Checkboxes (cascade) ---- */
    /** Whether checkbox mode is enabled
    * @return true if enabled
    */
    bool IsCheckMode() const { return m_bCheckMode; }

    /** Sets whether checkbox mode is enabled
    * @param [in] bCheckMode true to enable
    */
    void SetCheckMode(bool bCheckMode);

    /** Whether checkboxes cascade between parent and child
    * @return true if cascading is enabled
    */
    bool IsCheckCascade() const { return m_bCheckCascade; }

    /** Sets whether checkboxes cascade between parent and child
    * @param [in] bCascade true to enable cascade
    */
    void SetCheckCascade(bool bCascade) { m_bCheckCascade = bCascade; }

    /** Checks whether the node is checked
    * @param [in] pNode Node
    * @return true if fully checked
    */
    bool IsNodeChecked(TreeGridNode* pNode) const;

    /** Sets the node's checked state
    * @param [in] pNode Node
    * @param [in] bChecked true to check, false to uncheck
    * @param [in] bTriggerEvent Whether to fire kEventTreeGridCheckChanged
    * @return true on success
    */
    bool SetNodeChecked(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent = true);

    /** Gets the node's check state (three-state)
    * @param [in] pNode Node
    * @return Returns the check state
    */
    TreeGridCheck GetNodeCheckState(TreeGridNode* pNode) const;

    /** Sets the checked state of all nodes
    * @param [in] bChecked true to check, false to uncheck
    */
    void SetAllNodesChecked(bool bChecked);

    /** Gets all checked nodes
    * @return Returns the list of checked nodes
    */
    std::vector<TreeGridNode*> GetCheckedNodes() const;

public:
    /* ---- Events ---- */
    /** Listens for node expand events (kEventExpand, pEventData is the node)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachNodeExpanded(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventExpand, callback, callbackID); }

    /** Listens for node collapse events (kEventCollapse, pEventData is the node)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachNodeCollapsed(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventCollapse, callback, callbackID); }

    /** Listens for node click events (kEventClick, pEventData is the node)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachNodeClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID); }

    /** Listens for node select events (kEventSelect, pEventData is the node)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachNodeSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelect, callback, callbackID); }

    /** Listens for node unselect events (kEventUnSelect, pEventData is the node)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachNodeUnSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventUnSelect, callback, callbackID); }

    /** Listens for selection state change events (kEventSelChanged)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachSelectChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelChanged, callback, callbackID); }

    /** Listens for check state change events (kEventTreeGridCheckChanged, pEventData is TreeGridCheckValue)
    * @param [in] callback Event callback function
    * @param [in] callbackID ID associated with the callback (used to remove it)
    */
    void AttachCheckChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventTreeGridCheckChanged, callback, callbackID); }

private:
    /** Internal: validates and inserts an existing node under the specified parent
    * (used by TreeGridNode::AddChildNode). Rejected external nodes stay with the caller.
    */
    bool InsertNode(TreeGridNode* pParent, TreeGridNode* pNode);

    /** Internal: validates insertion of a node owned by the caller and adopts it on success.
    * The owner reference stays with the caller when insertion is rejected.
    */
    bool InsertNode(TreeGridNode* pParent, std::unique_ptr<TreeGridNode>& pNode);

    /** Internal: validates parent/node relationship before any ownership transfer.
    */
    bool CanInsertNode(const TreeGridNode* pParent, const TreeGridNode* pNode) const;

    /** Internal: adopts a validated node under pParent and updates depths/rows.
    * The owner reference stays with the caller when validation fails.
    */
    bool AttachNode(TreeGridNode* pParent, std::unique_ptr<TreeGridNode>& pNode);

    /** Internal: whether pNode is currently reachable from the virtual root.
    */
    bool IsNodeAttached(const TreeGridNode* pNode) const;

    /** Internal: whether pChild is a direct child of pParent.
    */
    bool IsDirectChild(const TreeGridNode* pParent, const TreeGridNode* pChild) const;

    /** Internal: marks row observers of a subtree as detached without pruning.
    */
    void MarkSubtreeRowState(TreeGridNode* pNode);

    /** Internal: drops detached row observers and refreshes remaining row indices.
    */
    void PruneDetachedRowNodes();

    /** Internal: removes row observer state for a subtree before destruction.
    */
    void ClearSubtreeRowState(TreeGridNode* pNode);

    /** Internal: ensures at least nCount columns (adds default columns if fewer)
    */
    void EnsureColumnCount(size_t nCount);

    /** Internal: after column definition changes, rebuilds the header and refreshes all rows
    */
    void RefreshHeaderAndRows();

    /** Internal: refreshes the display of all rows according to current column definitions
    */
    void RefreshAllRows();

    /** Internal: removes all child nodes of a parent node
    */
    void RemoveAllNodesOf(TreeGridNode* pParent);

    /** Internal: rebuilds the header
    */
    void RebuildHeader();

    /** Internal: rebuilds all data rows (called on structure changes)
    */
    void RebuildRows();

    /** Internal: refreshes rows after node structure changes (adding/removing nodes)
    */
    void OnNodeStructureChanged();

    /** Internal: creates a row control for a node
    */
    std::unique_ptr<TreeGridRow> CreateRow(TreeGridNode* pNode);

    /** Internal: refreshes a node's row (text / indent / expand toggle / checkbox / visibility)
    */
    void UpdateRow(TreeGridNode* pNode);

    /** Internal: recursively refreshes descendant row visibility based on ancestor expanded states
    */
    void UpdateDescendantVisible(TreeGridNode* pNode);

    /** Internal: refreshes cell widths (called after column width / DPI changes)
    */
    void UpdateCellWidths();

    /** Internal: refreshes a cell's text
    */
    void UpdateCellText(TreeGridNode* pNode, size_t nColumnId, const std::string& text);

    /** Internal: computes a node's indent placeholder width
     *  Leaf nodes have no expand toggle (hidden so they occupy no width); here we compensate the toggle's placeholder width (raw pixels),
     *  so that at the same depth, rows with child nodes and leaf rows align their checkbox/text to the left.
     */
    int32_t GetTreeIndentWidth(TreeGridNode* pNode) const;

    /** Internal: refreshes indent placeholder width
    */
    void UpdateRowIndent(TreeGridNode* pNode);

    /** Internal: refreshes indent placeholder width for all rows
    */
    void UpdateAllRowIndent();

    /** Internal: refreshes row height for all rows
    */
    void UpdateAllRowHeight();

    /** Internal: refreshes the scrollbar reserved width on the right side of the header
    */
    void UpdateHeaderPadding();

    /** Internal: normalises the column alignment string to a value usable by text_align
    */
    std::string AlignText(const std::string& strAlign) const;

    /** Internal: refreshes row checkbox visibility
    */
    void UpdateCheckBoxDisplay(TreeGridNode* pNode);

    /** Internal: walks upward to correct ancestor check states
    */
    void UpdateParentCheckState(TreeGridNode* pNode, bool bTriggerEvent);

    /** Internal: recursively sets descendant check states
    */
    void SetChildrenCheckState(TreeGridNode* pNode, bool bChecked, bool bTriggerEvent);

    /** Internal: syncs selection state from the list body to nodes
    */
    void SyncSelectedFromBody();

    /** Internal: gets the node's index in the list body
    */
    size_t GetRowIndex(TreeGridNode* pNode) const;

    /** Internal: finds column index by column ID
    */
    size_t GetColumnIndexById(size_t nColumnId) const;

    /** Internal: gets the row control corresponding to a node
    */
    TreeGridRow* GetRow(TreeGridNode* pNode) const;

    /** Internal: reserves scrollbar width on the right side of the header
    */
    int32_t GetScrollBarReserveWidth() const;

    /** Internal: list body selection event (forwarded as TreeGrid's own kEventSelect, pEventData is the node) */
    void OnBodyItemSelected(const EventArgs& msg);

    /** Internal: list body unselection event */
    void OnBodyItemUnSelected(const EventArgs& msg);

    /** Internal: list body selection state change event */
    void OnBodySelChanged(const EventArgs& msg);

    /** Internal: list body key event (Left / Right collapses / expands current node) */
    bool OnBodyKeyDown(const EventArgs& msg);

    /** Internal: row control clicked (forwarded as TreeGrid's own kEventClick, pEventData is the node) */
    void OnRowClicked(TreeGridNode* pNode);

    /** Internal: expand toggle toggled */
    void OnExpandToggle(TreeGridNode* pNode, bool bExpand);

    /** Internal: row checkbox toggled */
    void OnCheckToggle(TreeGridNode* pNode, bool bChecked);

    /** Internal: determines whether a node's row should be visible (all its ancestors are expanded)
    */
    bool IsNodeRowVisible(TreeGridNode* pNode) const;

    /** Internal: gets the node's row height (per-row height takes precedence, otherwise global value)
    */
    int32_t GetNodeRowHeight(TreeGridNode* pNode) const;

    /** Internal: dispatches checkbox state change events
    */
    void FireCheckEvent(TreeGridNode* pNode);

private:
    friend class TreeGridNode;

    /** Header control (HBox) */
    ControlPtrT<Box> m_pHeader;
    /** List body control (VListBox) */
    VListBox* m_pListBox = nullptr;
    /** Virtual root node (invisible) */
    std::unique_ptr<TreeGridNode> m_pRootNode;

    /** Column definitions */
    std::vector<TreeGridColumn> m_columns;
    /** Nodes corresponding to data rows (indices match list body item indices) */
    std::vector<TreeGridNode*> m_rowNodes;
    /** Monotonic counter bumped when nodes are attached or removed */
    size_t m_nStructureVersion = 0;

    /** Default column width (raw pixels) */
    int32_t m_nDefaultColumnWidth = 120;
    /** Index of the tree column (carries indentation and expand toggle) */
    size_t m_nTreeColumn = 0;
    /** Indent per level (raw pixels) */
    int32_t m_nIndent = 20;
    /** Header height (raw pixels) */
    int32_t m_nHeaderHeight = 30;
    /** Data row height (raw pixels) */
    int32_t m_nRowHeight = 28;
    /** Whether to show the header */
    bool m_bShowHeader = true;
    /** Whether multi-selection is enabled */
    bool m_bMultiSelect = false;
    /** Whether to show row checkboxes */
    bool m_bCheckMode = false;
    /** Whether checkboxes cascade between parent and child */
    bool m_bCheckCascade = true;

    /** Skin class referenced by the expand toggle (optional; empty by default) */
    std::string m_expandClass;
    /** Skin class referenced by the row checkbox (optional; empty by default) */
    std::string m_checkClass;
    /** Skin class referenced by the header title cell (optional; empty by default) */
    std::string m_headerCellClass;
    /** Skin class referenced by data cells (optional; empty by default) */
    std::string m_cellClass;
    /** Skin class referenced by data rows (optional; empty by default) */
    std::string m_rowClass;
};

} // namespace ui

#endif // DUI_TREE_GRID_H_

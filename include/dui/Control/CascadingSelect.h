#ifndef UI_CONTROL_CASCADINGSELECT_H_
#define UI_CONTROL_CASCADINGSELECT_H_

#include "dui/Core/Control.h"
#include <functional>
#include <vector>

namespace ui {

class Flyout;

/** CascadingSelect selection change data (used for the kEventValueChanged event; pEventData points to this structure)
 */
struct CascadingSelectValue
{
    /** Selected index at each level (length equals the data depth); -1 means that level is unselected
     */
    std::vector<int32_t> indexes;

    /** Display text joined by value_separator; empty when nothing is selected
     */
    std::string text;

    /** Full path text joined by path_separator; empty when nothing is selected
     */
    std::string path;
};

/** CascadingSelect cascading selector (inherits Control, fully custom-drawn, inline multi-column form)
 *
 *  Implements the semantics where "changing a parent item automatically filters child items, and deep old selections are automatically reset":
 *  The control draws multiple columns within its own rectangle according to the data depth; column i's contents are determined by the selections of the first i levels;
 *  Clicking a column immediately truncates deep selections (automatic reset) and child column contents switch immediately (automatic filtering).
 *  Its semantics differ from Combo (can only simulate two levels, no reset semantics) and TreeView (tree expansion, not columnar), so it is implemented independently.
 *
 *  Two forms:
 *  - Inline form (default): draws multiple columns directly within its own rectangle;
 *  - Dropdown list form (dropdown="true"): draws a selection box itself; clicking it pops up a Flyout overlay,
 *    which contains the same multi-column cascading logic; supports a clear button, custom display text, expand-on-hover and disabled paths.
 *
 *  Data model (XML is a list of paths; identical prefixes are automatically merged into the same node):
 *  - items: literal paths, multiple paths separated by `|`, levels within a path separated by path_separator
 *           Example: "East China/Shanghai/Pudong|East China/Shanghai/Xuhui|South China/Shenzhen/Nanshan"
 *  - items_id: same as above, but each segment is a language ID (text refreshes automatically on language change while keeping the selection)
 *
 *  XML attributes:
 *  - items / items_id: path data (see above)
 *  - path_separator: path level separator, default "/"
 *  - value_separator: separator used by GetSelectionText, default " / "
 *  - column_width: fixed column width (pixels, DPI-scaled); 0 = divide control width evenly, default 0
 *  - row_height: row height (pixels, DPI-scaled), default 28
 *  - text_padding: left and right padding of text within a row (pixels, DPI-scaled), default 10
 *  - disabled_paths: list of disabled paths, separated by `|`; when a path equals a node's text path or ID path,
 *                    or is a prefix of it, that node and its entire subtree are disabled
 *  - item_color / selected_color / disabled_color: text colors
 *  - hover_bg_color / selected_bg_color: background color of hovered (unselected) / selected rows
 *  - divider_color: column divider color; chevron_color: color of the arrow on the right side of parent items
 *  - scrollbar_color: color of the scrollbar at the right edge when a column overflows
 *  - font: font ID, default system_regular_14
 *
 *  Additional attributes for the dropdown list form:
 *  - dropdown: true = dropdown list form, default false
 *  - placeholder / placeholder_id: hint text shown when nothing is selected
 *  - allow_clear: whether to show the clear button (shown when hovered and a selection exists), default true
 *  - expand_on_hover: automatically expand child columns when the mouse hovers over a parent item, default false
 *  - popup_width: popup width (pixels); 0 = automatically calculated as column count x column width; if an explicit value is too small it automatically widens to fit all columns, default 0
 *  - popup_max_rows: maximum number of visible rows in the popup, default 8
 *  - popup_class: style Class of the cascading list inside the popup, default "cascader_popup"
 *  - text_color / placeholder_color / disabled_text_color: selection box text colors
 *  - bg_color / border_color / hover_border_color: selection box background and border colors
 *  - clear_color / clear_hover_color: clear button colors
 *  - border_round / border_size: selection box corner radius and border width (pixels)
 *
 *  Notes: When column content exceeds the visible row count, the mouse wheel scrolls over the corresponding column (3 rows per step);
 *         Disabled takes precedence over selected/hovered; columns whose prefix is not fully selected are left blank (no content drawn).
 *         Keyboard navigation is not supported by this control for now.
 */
class DUI_API CascadingSelect : public Control
{
    typedef Control BaseClass;

public:
    explicit CascadingSelect(Window* pWindow);
    CascadingSelect(const CascadingSelect& r) = delete;
    CascadingSelect& operator=(const CascadingSelect& r) = delete;
    ~CascadingSelect() override;

    /** Get the control type (DUI_CTR_CASCADING_SELECT)
     */
    std::string GetType() const override;

    /** Set XML attributes
     */
    void SetAttribute(const std::string& strName, const std::string& strValue) override;

    /** Draw columns, rows, dividers and scrollbars
     */
    void PaintStateImages(IRender* pRender) override;

    /** Language change: rebuild the display text for items_id (preserving selection and scroll state)
     */
    using Control::OnLanguageChanged;
    void OnLanguageChanged(bool bRedraw) override;

    /** Left mouse button down: select an item in a column and truncate deep selections
     */
    bool ButtonDown(const EventArgs& msg) override;

    /** Mouse move: update hovered row and cursor
     */
    bool MouseMove(const EventArgs& msg) override;

    /** Mouse leave: clear the hovered row
     */
    bool MouseLeave(const EventArgs& msg) override;

    /** Mouse wheel: scroll the column under the mouse
     */
    bool MouseWheel(const EventArgs& msg) override;

public:
    /** Set path data (literal paths, replaces all; clears the current selection)
     */
    void SetItems(const std::vector<std::string>& paths);

    /** Set path data (each segment is a language ID, replaces all; clears the current selection)
     */
    void SetItemIds(const std::vector<std::string>& pathIds);

    /** Append a path (identical prefixes merge automatically; preserves still-valid selections where possible)
     * @param [in] path Full path string; in items_id mode each segment is a language ID, in items mode it is literal text
     */
    void AddPath(const std::string& path);

    /** Clear all path data (also clears selection and scroll state)
     */
    void ClearItems();

    /** Get the data depth (number of columns)
     */
    size_t GetDepth() const;

    /** Get the number of currently visible items in column level (returns 0 if the column is inactive)
     */
    size_t GetItemCount(size_t level) const;

    /** Get the display text of item index in column level
     * @return Returns true if the index is valid
     */
    bool GetItemText(size_t level, size_t index, std::string& text) const;

    /** Get the current selection (length equals the depth; -1 at each level means unselected)
     */
    const std::vector<int32_t>& GetSelection() const { return m_selection; }

    /** Set the selection (deep levels are truncated automatically; disabled/out-of-range parts are ignored)
     * @param [in] indexes Index for each level; only the first few levels may be given
     * @param [in] bTriggerEvent Whether to dispatch an event when the selection actually changes
     * @return Whether the selection changed
     */
    bool SetSelection(const std::vector<size_t>& indexes, bool bTriggerEvent = true);

    /** Set the selection from text in GetSelectionText format (exact match of display text at each level)
     * @param [in] strText e.g. "East China / Shanghai / Pudong"
     * @param [in] bTriggerEvent Whether to dispatch an event when the selection actually changes
     * @return Whether the text matched successfully and changed the selection
     */
    bool SetSelectionByText(const std::string& strText, bool bTriggerEvent = true);

    /** Clear the selection
     * @param [in] bTriggerEvent Whether to dispatch an event when the selection actually changes
     */
    void ClearSelection(bool bTriggerEvent = true);

    /** Get the selected text joined by value_separator; empty when nothing is selected
     */
    std::string GetSelectionText() const;

    /** Get the selected path text joined by path_separator; empty when nothing is selected
     */
    std::string GetSelectionPath() const;

    /** Set the disabled path list (replaces all; see the class description for path matching rules)
     */
    void SetDisabledPaths(const std::vector<std::string>& paths);

    /** Get the disabled path list
     */
    const std::vector<std::string>& GetDisabledPaths() const { return m_disabledPaths; }

    /** Determine whether item index in column level is disabled (including disabled due to an ancestor being disabled)
     */
    bool IsItemDisabled(size_t level, size_t index) const;

    /** Set the path level separator (default "/")
     */
    void SetPathSeparator(const std::string& strSeparator);

    /** Get the path level separator
     */
    const std::string& GetPathSeparator() const { return m_strPathSeparator; }

    /** Set the selection text separator (default " / ")
     */
    void SetValueSeparator(const std::string& strSeparator);

    /** Get the selection text separator
     */
    const std::string& GetValueSeparator() const { return m_strValueSeparator; }

    /** Set the fixed column width (pixels, DPI-scaled; 0 = divide control width evenly)
     */
    void SetColumnWidth(int32_t nWidth);

    /** Get the fixed column width (unscaled original value; 0 = even split)
     */
    int32_t GetColumnWidth() const { return m_nColumnWidth; }

    /** Set the row height (pixels, DPI-scaled)
     */
    void SetRowHeight(int32_t nHeight);

    /** Get the row height (unscaled original value)
     */
    int32_t GetRowHeight() const { return m_nRowHeight; }

    /** Set the left and right padding of text within a row (pixels, DPI-scaled)
     */
    void SetTextPadding(int32_t nPadding);

    /** Get the left and right padding of text within a row (unscaled original value)
     */
    int32_t GetTextPadding() const { return m_nTextPadding; }

    /** Set the normal text color
     */
    void SetItemColor(const std::string& strColor);
    /** Get the normal text color */
    const std::string& GetItemColor() const { return m_strItemColor; }

    /** Set the selected text color
     */
    void SetSelectedColor(const std::string& strColor);
    /** Get the selected text color */
    const std::string& GetSelectedColor() const { return m_strSelectedColor; }

    /** Set the disabled text color
     */
    void SetDisabledColor(const std::string& strColor);
    /** Get the disabled text color */
    const std::string& GetDisabledColor() const { return m_strDisabledColor; }

    /** Set the hovered row background color (left empty to not draw)
     */
    void SetHoverBgColor(const std::string& strColor);
    /** Get the hovered row background color */
    const std::string& GetHoverBgColor() const { return m_strHoverBgColor; }

    /** Set the selected row background color (left empty to not draw)
     */
    void SetSelectedBgColor(const std::string& strColor);
    /** Get the selected row background color */
    const std::string& GetSelectedBgColor() const { return m_strSelectedBgColor; }

    /** Set the column divider color
     */
    void SetDividerColor(const std::string& strColor);
    /** Get the column divider color */
    const std::string& GetDividerColor() const { return m_strDividerColor; }

    /** Set the parent item arrow color
     */
    void SetChevronColor(const std::string& strColor);
    /** Get the parent item arrow color */
    const std::string& GetChevronColor() const { return m_strChevronColor; }

    /** Set the scrollbar color
     */
    void SetScrollbarColor(const std::string& strColor);
    /** Get the scrollbar color */
    const std::string& GetScrollbarColor() const { return m_strScrollbarColor; }

    /** Set the font ID
     */
    void SetFont(const std::string& strFontId);
    /** Get the font ID */
    const std::string& GetFont() const { return m_strFont; }

    /** Listen for selection change events
     * @param [in] callback Callback invoked after the selection changes
     * @param [in] callbackID ID corresponding to this callback (used to remove the callback)
     * Parameter description:
     *   wParam: 4 (cascading selection mode flag)
     *   lParam: 0
     *   pEventData: points to CascadingSelectValue (contains indexes / text / path);
     *               valid only while this callback is being dispatched; do not store this pointer
     */
    void AttachSelectionChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventValueChanged, callback, callbackID); }

public:
    /** Custom display text callback: returning an empty string falls back to the default value_separator text
     */
    typedef std::function<std::string(const CascadingSelectValue& value)> DisplayTextEvent;

    /** Whether in dropdown list form
     */
    bool IsDropdown() const { return m_bDropdown; }

    /** Set the dropdown list form (true = selection box + popup; false = inline multi-column)
     */
    void SetDropdown(bool bDropdown);

    /** Whether expand-on-hover is enabled (automatically expand child columns when hovering a parent item)
     */
    bool IsExpandOnHover() const { return m_bExpandOnHover; }

    /** Set expand-on-hover
     */
    void SetExpandOnHover(bool bExpand);

    /** Whether the clear button is allowed (shown when hovered and a selection exists)
     */
    bool IsAllowClear() const { return m_bAllowClear; }

    /** Set whether the clear button is allowed
     */
    void SetAllowClear(bool bAllow);

    /** Set the hint text when nothing is selected (literal text)
     */
    void SetPlaceholder(const std::string& strText);

    /** Get the hint text when nothing is selected (language ID takes precedence) */
    std::string GetPlaceholder() const;

    /** Set the hint text when nothing is selected (language ID) */
    void SetPlaceholderId(const std::string& strTextId);

    /** Set the popup width (pixels; 0 = automatically calculated as column count x column width)
     */
    void SetPopupWidth(int32_t nWidth);
    /** Get the popup width (0 = automatic) */
    int32_t GetPopupWidth() const { return m_nPopupWidth; }

    /** Set the maximum number of visible rows in the popup
     */
    void SetPopupMaxRows(int32_t nRows);
    /** Get the maximum number of visible rows in the popup */
    int32_t GetPopupMaxRows() const { return m_nPopupMaxRows; }

    /** Set the style Class of the cascading list inside the popup
     */
    void SetPopupClass(const std::string& strClass);
    /** Get the style Class of the cascading list inside the popup */
    const std::string& GetPopupClass() const { return m_strPopupClass; }

    /** Get the currently displayed text of the selection box (custom display callback takes precedence, otherwise the default selection text)
     */
    std::string GetDisplayText() const;

    /** Listen for custom display text (returning an empty string falls back to the default text)
     */
    void AttachDisplayText(const DisplayTextEvent& callback);

    /** Set the selection box text color */
    void SetTextColor(const std::string& strColor);
    /** Get the selection box text color */
    const std::string& GetTextColor() const { return m_strTextColor; }

    /** Set the selection box hint text color */
    void SetPlaceholderColor(const std::string& strColor);
    /** Get the selection box hint text color */
    const std::string& GetPlaceholderColor() const { return m_strPlaceholderColor; }

    /** Set the selection box disabled text color */
    void SetDisabledTextColor(const std::string& strColor);
    /** Get the selection box disabled text color */
    const std::string& GetDisabledTextColor() const { return m_strDisabledTextColor; }

    /** Set the selection box background color (left empty to not draw) */
    void SetBgColor(const std::string& strColor);
    /** Get the selection box background color */
    const std::string& GetBgColor() const { return m_strBgColor; }

    /** Set the selection box border color */
    void SetBorderColor(const std::string& strColor);
    /** Get the selection box border color */
    const std::string& GetBorderColor() const { return m_strBorderColor; }
    /** Introduce the base class GetBorderColor(ControlStateType) overload so it is not hidden by this class's no-argument version
        (eliminates the GCC -Woverloaded-virtual warning) */
    using BaseClass::GetBorderColor;

    /** Set the selection box border color for the hovered/expanded state */
    void SetHoverBorderColor(const std::string& strColor);
    /** Get the selection box border color for the hovered/expanded state */
    const std::string& GetHoverBorderColor() const { return m_strHoverBorderColor; }

    /** Set the clear button color */
    void SetClearColor(const std::string& strColor);
    /** Get the clear button color */
    const std::string& GetClearColor() const { return m_strClearColor; }

    /** Set the clear button hover color */
    void SetClearHoverColor(const std::string& strColor);
    /** Get the clear button hover color */
    const std::string& GetClearHoverColor() const { return m_strClearHoverColor; }

    /** Set the selection box corner radius (pixels) */
    void SetBorderRound(int32_t nRound);
    /** Get the selection box corner radius */
    int32_t GetBorderRound() const { return m_nBorderRound; }

    /** Set the selection box border width (pixels) */
    void SetBorderSize(int32_t nSize);
    /** Get the selection box border width */
    int32_t GetBorderSize() const { return m_nBorderSize; }

private:
    /** Tree node
     */
    struct Node
    {
        std::string text;                  //Display text
        std::string textId;                //Language ID (items_id mode; empty for literal paths)
        std::vector<Node> children;    //Child nodes
    };

    /** Column layout (shared by drawing and hit testing)
     */
    struct ColumnLayout
    {
        UiRect rcColumn;                    //Column rectangle (control padding already removed)
        bool bActive = false;               //Whether the column is active (prefix fully selected and node non-empty)
        std::vector<int32_t> nodeIndexes;   //Node index corresponding to each row (one-to-one with itemRects)
        std::vector<UiRect> itemRects;      //Hit/draw rectangle for each row
    };

private:
    /** Rebuild the tree from a path list (identical prefixes merge; preserves first-appearance order of nodes)
     * @param [in] paths Path list (each item is the full string before splitting by path_separator)
     * @param [in] bUseIds true = treat each segment as a language ID and resolve its display text
     */
    void BuildTree(const std::vector<std::string>& paths, bool bUseIds);

    /** Insert a path into the existing tree (identical prefixes merge)
     * @param [in] path Full path string
     * @param [in] bUseIds true = treat each segment as a language ID and resolve its display text
     */
    void InsertPath(const std::string& path, bool bUseIds);

    /** Rebuild the tree from the saved language ID string (called on language change; preserves the selection)
     */
    void RebuildFromIds();

    /** Get the sibling node list for column level under the specified selection prefix; returns nullptr if the prefix is not fully selected
     */
    const std::vector<Node>* GetSiblings(const std::vector<int32_t>& selection, size_t level) const;

    /** Get the currently visible sibling node list for column level (based on the current selection)
     */
    const std::vector<Node>* GetSiblings(size_t level) const;

    /** Get the specified node (based on the current selection)
     */
    const Node* GetNode(size_t level, size_t index) const;

    /** Build the node path text (using the given selection prefix; ancestors takes selection[0..level-1])
     * @param [in] selection Selection prefix
     * @param [out] textPath Display text path
     * @param [out] idPath ID path (empty if any ancestor has no ID)
     */
    void MakeNodePath(const std::vector<int32_t>& selection, size_t level, size_t index,
                      std::string& textPath, std::string& idPath) const;

    /** Determine whether a disabled path matches the node or one of its ancestors (prefix match, using the given selection prefix)
     */
    bool IsNodeDisabled(const std::vector<int32_t>& selection, size_t level, size_t index) const;

    /** Clamp the selection to the valid range (invalid/disabled items and their deep selections are cleared)
     */
    void ClampSelection();

    /** Apply a new selection and dispatch events (unified entry point after selection changes)
     * @param [in] newSelection New selection (internally padded to the data depth)
     * @param [in] bTriggerEvent Whether to dispatch an event
     * @return Whether the selection changed
     */
    bool CommitSelection(std::vector<int32_t> newSelection, bool bTriggerEvent);

    /** Dispatch the selection change event (temporary data on the stack)
     * @param [in] oldSelection Selection before the change
     */
    void EmitSelectionChanged(const std::vector<int32_t>& oldSelection);

    /** Convert the selection to text (text uses value_separator, path uses path_separator)
     */
    void MakeSelectionText(const std::vector<int32_t>& selection, std::string& text, std::string& path) const;

    /** Build the column layout (used for drawing and hit testing)
     */
    void BuildLayout(const UiRect& rc);

    /** Hit test: return the column and node index under the mouse
     * @return Returns true if hit
     */
    bool HitTest(const UiPoint& ptMouse, size_t& level, size_t& nodeIndex) const;

    /** Get the content area (control rectangle with padding removed)
     */
    UiRect GetContentRect() const;

    /** Calculate the number of visible rows in column level
     */
    int32_t GetVisibleRowCount(const UiRect& rcContent) const;

    /** Clamp the scroll offset of the specified column to the valid range
     */
    void ClampColumnScroll(size_t level);

    /** Reset the scroll offsets of all columns
     */
    void ResetAllScroll();

    /** Draw a single line of text (automatic ellipsis)
     */
    void DrawItemText(IRender* pRender, const std::string& strText, const UiRect& rc, UiColor textColor);

    /** Draw the arrow on the right side of a parent item
     */
    void DrawChevron(IRender* pRender, const UiRect& rc, UiColor color);

    /** Draw the column scrollbar
     */
    void DrawScrollbar(IRender* pRender, const UiRect& rcColumn, int32_t nItemCount, int32_t nVisibleRows, int32_t nOffset);

    /** Update the mouse cursor according to the hovered row
     */
    void UpdateCursor();

    /** Dropdown form: draw the selection box (background, border, text, arrow, clear button)
     */
    void PaintDropdown(IRender* pRender);

    /** Open the popup (does not open when there is no data or the control is disabled)
     */
    void OpenPopup();

    /** Whether this control's popup is currently open
     */
    bool IsPopupOpen() const;

    /** Close this control's popup
     */
    void ClosePopup();

    /** Build the popup window XML
     * @param [in] nWidth Popup width (unscaled pixels)
     * @param [in] nHeight Popup height (unscaled pixels)
     */
    std::string BuildPopupXml(int32_t nWidth, int32_t nHeight) const;

    /** Selection change in the list inside the popup: commit and close the popup only when a full path is selected
     */
    void OnPopupSelection(const CascadingSelectValue& value);

    /** Estimate the maximum number of popup rows (maximum sibling node count among all columns)
     */
    int32_t EstimateMaxRows() const;

    /** Get the column width used by the popup (fixed column width or default 140)
     */
    int32_t GetPopupColumnWidth() const;

    /** Build the current selection value (without emitting events)
     */
    void BuildValue(CascadingSelectValue& value) const;

    /** Split the path list by `|`
     */
    static std::vector<std::string> SplitPathList(const std::string& strList);

    /** Rectangle of the arrow on the right side of the selection box
     */
    UiRect GetChevronRect() const;

    /** Rectangle of the selection box clear button (empty rectangle when clearing is not allowed or nothing is selected)
     */
    UiRect GetClearRect() const;

    /** Draw the selection box down arrow
     */
    void DrawDownChevron(IRender* pRender, const UiRect& rc, UiColor color);

    /** Draw the selection box clear button
     */
    void DrawClearIcon(IRender* pRender, const UiRect& rc, UiColor color);

private:
    /** Root node list
     */
    std::vector<Node> m_roots;

    /** Original ID string for items_id mode (display text is rebuilt on language change)
     */
    std::string m_strIdPaths;

    /** Original literal path string for items mode (separated by `|`; copied to the popup in dropdown form)
     */
    std::string m_strItemPaths;

    /** Whether the data is in items_id mode
     */
    bool m_bItemIdMode = false;

    /** Selected index at each level (length equals depth; -1 = unselected)
     */
    std::vector<int32_t> m_selection;

    /** First-row offset for each column (wheel scrolling)
     */
    std::vector<int32_t> m_columnScroll;

    /** Disabled path list (original strings; matches display text paths or ID paths)
     */
    std::vector<std::string> m_disabledPaths;

    /** Column layout cache
     */
    std::vector<ColumnLayout> m_columns;

    /** Hovered column / row (-1 = none)
     */
    int32_t m_nHoverLevel = -1;
    int32_t m_nHoverIndex = -1;

    /** Event mute flag (used during internal batch updates)
     */
    bool m_bMuteEvent = false;

    /** Path level separator
     */
    std::string m_strPathSeparator;

    /** Selection text separator
     */
    std::string m_strValueSeparator;

    /** Fixed column width (0 = even split)
     */
    int32_t m_nColumnWidth = 0;

    /** Row height
     */
    int32_t m_nRowHeight = 28;

    /** Left and right padding of text within a row
     */
    int32_t m_nTextPadding = 10;

    /** Font ID
     */
    std::string m_strFont;

    /** Colors for each state/part (semantic color names)
     */
    std::string m_strItemColor;
    std::string m_strSelectedColor;
    std::string m_strDisabledColor;
    std::string m_strHoverBgColor;
    std::string m_strSelectedBgColor;
    std::string m_strDividerColor;
    std::string m_strChevronColor;
    std::string m_strScrollbarColor;

    /** Dropdown list form */
    bool m_bDropdown = false;

    /** Expand on hover */
    bool m_bExpandOnHover = false;

    /** Whether the clear button is allowed */
    bool m_bAllowClear = true;

    /** Whether the selection box is hovered */
    bool m_bHovered = false;

    /** Whether the mouse is hovering over the clear button */
    bool m_bClearHovered = false;

    /** Hint text (literal / language ID) */
    std::string m_strPlaceholder;
    std::string m_strPlaceholderId;

    /** Popup width (0 = auto) and maximum visible row count */
    int32_t m_nPopupWidth = 0;
    int32_t m_nPopupMaxRows = 8;

    /** Style Class of the cascading list inside the popup */
    std::string m_strPopupClass;

    /** Selection box colors and border */
    std::string m_strTextColor;
    std::string m_strPlaceholderColor;
    std::string m_strDisabledTextColor;
    std::string m_strBgColor;
    std::string m_strBorderColor;
    std::string m_strHoverBorderColor;
    std::string m_strClearColor;
    std::string m_strClearHoverColor;
    int32_t m_nBorderRound = 4;
    int32_t m_nBorderSize = 1;

    /** Custom display text callback */
    DisplayTextEvent m_displayTextCallback;
};

} // namespace ui

#endif // UI_CONTROL_CASCADINGSELECT_H_

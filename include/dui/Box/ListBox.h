#ifndef UI_BOX_LISTBOX_H_
#define UI_BOX_LISTBOX_H_

#include "dui/Box/ListBoxItem.h"
#include "dui/Box/ScrollBox.h"
#include "dui/Control/Option.h"

namespace ui 
{

/** User-defined comparison function for sorting
@param [in] pControl1 First control interface
@param [in] pControl2 Second control interface
@param [in] pCompareContext User-defined context data
@return < 0 Control 1 is less than control 2
        = 0 Control 1 equals control 2
        > 0 Control 1 is greater than control 2
*/
typedef int (CALLBACK *PFNCompareFunc)(Control* pControl1, Control* pControl2, void* pCompareContext);

/** Helper class for mouse and keyboard operations
*/
class ListBoxHelper;

/** List container used to display a group of data
*   By changing the layout, it forms four subclasses: HListBox/VListBox/HTileListBox/VTileListBox
*/
class DUI_API ListBox : public ScrollBox, public IListBoxOwner
{
    typedef ScrollBox BaseClass;
public:
    ListBox(Window* pWindow, Layout* pLayout);
    virtual ~ListBox() override;

    ListBox(const ListBox& r) = delete;
    ListBox& operator=(const ListBox& r) = delete;

    /// Overrides base class methods to provide customized behavior; see the base class declarations
    virtual std::string GetType() const override;
    virtual void SetAttribute(const std::string& strName, const std::string& strValue) override;
    virtual void HandleEvent(const EventArgs& msg) override;
    virtual void SendEventMsg(const EventArgs& msg) override;

    // Implementation of the IListBoxOwner interface
    virtual void StopScroll() override;
    virtual bool CanPaintSelectedColors(bool bHasStateImages) const override;
    virtual void EnsureSingleSelection() override;

public:
    /** Whether multiple selection is supported
    */
    virtual bool IsMultiSelect() const override;

    /** Sets whether multiple selection is supported; called by the UI layer to stay consistent with UI controls
    * @param [in] bMultiSelect true indicates multiple selection is supported, false indicates it is not
    */
    virtual void SetMultiSelect(bool bMultiSelect);

    /** Gets the currently selected index (valid only in single-selection mode)
    @return Returns the selected index, or Box::InvalidIndex if there is no valid index
    */
    virtual size_t GetCurSel() const override;

    /** Sets the currently selected index (valid only in single-selection mode)
    * @param [in] iIndex ID of the child item
    */
    virtual void SetCurSel(size_t iIndex) override;

    /** Gets whether the selected item changes when the mouse wheel scrolls (valid only in single-selection mode)
    * @return Returns true if the selection follows scrolling, otherwise false
    */
    bool IsScrollSelect() const;

    /** Sets whether the selected item changes when the mouse wheel scrolls (valid only in single-selection mode)
     * @param[in] bScrollSelect true to change the selected item with scrolling, false to not follow
     */
    void SetScrollSelect(bool bScrollSelect);

    /** After removing a child item, whether to automatically select the next item if the removed item was selected (valid only in single-selection mode)
     */
    bool IsSelectNextWhenActiveRemoved() const;

    /** After removing a child item, automatically selects the next item if the removed item was selected (valid only in single-selection mode)
     * @param [in] bSelectNextItem true to automatically select the next item, false to not select automatically
     */
    void SetSelectNextWhenActiveRemoved(bool bSelectNextItem);

public:
    /** Finds the index of the next selectable control
     * @param[in] iIndex Index at which to start searching
     * @param[in] bForward true to search forward, false to search backward
     * @return Index of the next selectable control; Box::InvalidIndex if there is none
     */
    virtual size_t FindSelectable(size_t iIndex, bool bForward = true) const;

    /** Gets currently selected child items (both single and multiple selection); excludes items where !IsVisible() or !IsEnabled()
    * @param [out] selectedIndexs Returns the selected child item IDs, in the range [0, GetItemCount())
    */
    virtual void GetSelectedItems(std::vector<size_t>& selectedIndexs) const;

    /** Selects a child item
    * @param [in] iIndex ID of the child item
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is triggered
    * @param [in] vkFlag Key flag; see enum VKFlag for valid values
    * @return Returns true if the internal selection state changed, false if it did not
    */
    virtual bool SelectItem(size_t iIndex, bool bTakeFocus, 
                            bool bTriggerEvent, uint64_t vkFlag = 0) override;

    /** Unselects a child item
    * @param [in] iIndex ID of the child item
    * @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventUnSelect event is triggered
    * @return Returns true if the internal selection state changed, false if it did not
    */
    virtual bool UnSelectItem(size_t iIndex, bool bTriggerEvent) override;

    /** Selects the previous item and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemPrevious(bool bTakeFocus, bool bTriggerEvent);

    /** Selects the next item and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemNext(bool bTakeFocus, bool bTriggerEvent);

    /** Scrolls up one page, selects an item, and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemPageUp(bool bTakeFocus, bool bTriggerEvent);

    /** Scrolls down one page, selects an item, and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemPageDown(bool bTakeFocus, bool bTriggerEvent);

    /** Scrolls to the first page, selects the first item, and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemHome(bool bTakeFocus, bool bTriggerEvent);

    /** Scrolls to the last page, selects the last item, and ensures the selected item is visible
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @param [in] bTriggerEvent Whether to trigger a selection event
    * @return Index of the selected child item, in the valid range [0, GetItemCount())
    */
    virtual size_t SelectItemEnd(bool bTakeFocus, bool bTriggerEvent);

public:    
    /** Ensures that a rectangular area is visible
    * @param [in] rcItem Rectangle of the area to make visible
    * @param [in] vVisibleType Additional vertical visibility flag
    * @param [in] hVisibleType Additional horizontal visibility flag
    */
    virtual void EnsureVisible(const UiRect& rcItem,
                               ListBoxVerVisible vVisibleType,
                               ListBoxHorVisible hVisibleType) override;

    /** Ensures that a child item is visible
    * @param [in] iIndex Child item index, in the range [0, GetItemCount())
    * @param [in] vVisibleType Additional vertical visibility flag
    * @param [in] hVisibleType Additional horizontal visibility flag
    * @return For virtual list implementations, returns the new control index corresponding to this item, in the range [0, GetItemCount())
    */
    virtual size_t EnsureVisible(size_t iIndex,
                                 ListBoxVerVisible vVisibleType = ListBoxVerVisible::kVisible,
                                 ListBoxHorVisible hVisibleType = ListBoxHorVisible::kVisible);

    /** Scrolls to the specified child item position
     * @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
     */
    virtual bool ScrollItemToTop(size_t iIndex);

    /** Scrolls to the specified child item position
     * @param [in] itemName Child item name (i.e. Control::GetName())
     */
    virtual bool ScrollItemToTop(const std::string& itemName);

    /** Gets the first child item in the current rectangular area (Control::GetPos())
     */
    virtual Control* GetTopItem() const;

public:
    /** Sets the position index of a child item
     * @param [in] pControl Child item pointer
     * @param [in] iIndex Index, in the range [0, GetItemCount())
     */
    virtual bool SetItemIndex(Control* pControl, size_t iIndex) override;

    /** Appends a child item to the end
     * @param [in] pControl Child item pointer
     */
    virtual bool AddItem(Control* pControl) override;

    /** Inserts a child item after the specified position
     * @param [in] pControl Child item pointer
     * @param[in] iIndex Position index at which to insert, in the range [0, GetItemCount())
     */
    virtual bool AddItemAt(Control* pControl, size_t  iIndex) override;

    /** Appends/inserts an owned control with list-item bookkeeping. */
    virtual bool AddOwnedItem(std::unique_ptr<Control> pControl) override;
    virtual bool AddOwnedItemAt(std::unique_ptr<Control> pControl, size_t iIndex) override;

    /** Appends/inserts a borrowed control with list-item bookkeeping. */
    virtual bool AddBorrowedItem(Control* pControl) override;
    virtual bool AddBorrowedItemAt(Control* pControl, size_t iIndex) override;

    /** Adopts an already allocated control with list-item bookkeeping.
     * Rejection leaves pControl owned by the caller without deleting it.
     */
    bool AdoptItemAt(Control* pControl, size_t iIndex);

    /** Removes a child item by its pointer
     * @param [in] pControl Child item pointer
     */
    virtual bool RemoveItem(Control* pControl) override;

    /** Removes a child item by index
     * @param [in] iIndex Child item index, in the range [0, GetItemCount())
     */
    virtual bool RemoveItemAt(size_t iIndex) override;

    /** Removes all child items
     */
    virtual void RemoveAllItems() override;

public:
    /** Sets whether mouse frame selection is supported
    */
    void SetEnableFrameSelection(bool bEnable);

    /** Gets whether mouse frame selection is supported
    */
    bool IsEnableFrameSelection() const;

    /** Sets the mouse frame selection fill color
    */
    void SetFrameSelectionColor(const std::string& frameSelectionColor);

    /** Gets the mouse frame selection fill color
    */
    std::string GetFrameSelectionColor() const;

    /** Sets the alpha value of the mouse frame selection fill color
    */
    void SetFrameSelectionAlpha(uint8_t frameSelectionAlpha);

    /** Gets the alpha value of the mouse frame selection fill color
    */
    uint8_t GetFrameSelectionAlpha() const;

    /** Sets the mouse frame selection border color
    */
    void SetFrameSelectionBorderColor(const std::string& frameSelectionBorderColor);

    /** Gets the mouse frame selection border color
    */
    std::string GetFrameSelectionBorderColor() const;

    /** Sets the mouse frame selection border size
    * @param [in] nBorderSize Border size (not DPI-scaled)
    */
    void SetFrameSelectionBorderSize(int32_t nBorderSize);

    /** Gets the mouse frame selection border size (not DPI-scaled)
    */
    int32_t GetFrameSelectionBorderSize() const;

    /** Sets the top coordinate of normal list items (non-Header, non-pinned) (currently used by ListCtrl)
    */
    void SetNormalItemTop(int32_t nNormalItemTop);

    /** Gets the top coordinate of normal list items (non-Header, non-pinned) (currently used by ListCtrl)
    */
    int32_t GetNormalItemTop() const;

    /** Sets whether clicking blank space clears the selection (valid only when mouse frame selection is enabled)
    */
    void SetSelectNoneWhenClickBlank(bool bSelectNoneWhenClickBlank);

    /** Gets whether clicking blank space clears the selection
    */
    bool IsSelectNoneWhenClickBlank() const;

    /** Sets the selection mode: whether to use ListCtrl style (valid only in multiple-selection mode, i.e. Windows Explorer-like file operations)
        Ctrl: selects only the clicked item; clicking again deselects it
        Shift: selects all items between the two clicks
    */
    void SetSelectLikeListCtrl(bool bSelectLikeListCtrl);

    /** Gets whether the selection mode uses ListCtrl style
    */
    bool IsSelectLikeListCtrl() const;

public:
    /** Selects all items and updates the UI as needed
    * @return Returns true if data changed, otherwise false
    */
    virtual bool SetSelectAll();

    /** Clears all selections and updates the UI as needed
    * @return Returns true if data changed, otherwise false
    */
    virtual bool SetSelectNone();

    /** Called when the selection state changes (triggered by select all / select none)
    */
    virtual void OnSelectStatusChanged();

public:
    /** Sorts child items
     * @param [in] pfnCompare Custom comparison function
     * @param [in] pCompareContext User-defined data passed to the comparison function
     */
    virtual bool SortItems(PFNCompareFunc pfnCompare, void* pCompareContext);

    /** Listens for the select-item event
    * @param [in] callback Callback invoked when an item is selected
    * @param [in] callbackID ID of the callback (used to remove the callback)
    * Parameters:
    *   wParam: Index of the newly selected child item
    *   lParam: Index of the previously selected child item; may be Box::InvalidIndex
    */
    void AttachSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelect, callback, callbackID); }

    /** Listens for the unselect-item event
    * @param [in] callback Callback invoked when an item is unselected
    * @param [in] callbackID ID of the callback (used to remove the callback)
    * Parameters:
    *   wParam: Index of the unselected child item
    *   lParam: Box::InvalidIndex
    */
    void AttachUnSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventUnSelect, callback, callbackID); }

    /** Listens for selection-changed events
     * @param [in] callback Callback invoked when an item is selected
     * @param [in] callbackID ID of the callback (used to remove the callback)
     */
    void AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelChanged, callback, callbackID); }

    /** Listens for mouse-enter events on ListBoxItem controls
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the associated child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachItemMouseEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventItemMouseEnter, callback, callbackID); }

    /** Listens for mouse-leave events on ListBoxItem controls
     * @param [in] callback Callback for event handling; see the EventCallback declaration
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the associated child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachItemMouseLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventItemMouseLeave, callback, callbackID); }

    /** Listens for double-click events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the double-clicked child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachDoubleClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseDoubleClick, callback, callbackID); }

    /** Binds a mouse-click handler
    * @param [in] callback Callback to bind
    * @param [in] callbackID ID of the callback (used to remove the callback)
    *  Parameters:
    *    wParam: Index of the clicked child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
    */
    void AttachClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID); }

    /** Binds a right-click handler
    * @param [in] callback Callback to bind
    * @param [in] callbackID ID of the callback (used to remove the callback)
    *  Parameters:
    *    wParam: Index of the clicked child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
    */
    void AttachRClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventRClick, callback, callbackID); }

    /** Listens for Enter-key events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the associated child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachReturn(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventReturn, callback, callbackID); }

    /** Listens for key-down events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the associated child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachKeyDown(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventKeyDown, callback, callbackID); }

    /** Listens for key-up events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID of the callback (used to remove the callback)
     *  Parameters:
     *    wParam: Index of the associated child item, valid range [0, GetItemCount()); Box::InvalidIndex if not associated with any child item
     */
    void AttachKeyUp(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventKeyUp, callback, callbackID); }

protected:
    /** When switching from multiple selection to single selection, ensures only one item in the list is selected
    * @return Returns true if anything changed, otherwise false
    */
    virtual bool OnSwitchToSingleSelect();

    /** Synchronizes the selection state of the currently selected item
    * @return Returns true if anything changed, otherwise false
    */
    bool UpdateCurSelItemSelectStatus();

    /** Search mode
    */
    enum class SelectableMode
    {
        kForward,    // Search forward from the current element nCurSel for the nCount-th item
        kBackward,    // Search backward from the current element nCurSel for the nCount-th item
        kSelect,    // Locate the currently selected item (in virtual mode, the selected item may be outside the visible area)
        kHome,        // Locate the first item
        kEnd        // Locate the last item
    };

    /** About to search for the specified element (gives virtual lists an opportunity to load data)
    * @param [in] nCurSel Index of the currently selected displayed control
    * @param [in] mode  Search mode
    * @param [in] nCount Which item to find when searching controls
    * @param [out] nDestItemIndex Returns the destination control index after loading, valid range [0, GetItemCount())
    * @return Returns true if data was loaded, false if nothing happened
    */
    virtual bool OnFindSelectable(size_t nCurSel, SelectableMode mode, 
                                  size_t nCount, size_t& nDestItemIndex);

    /** Queries how many items precede this item (supports virtual list data)
     * @param [in] nCurSel Index of the currently selected displayed control
     */
    virtual size_t GetItemCountBefore(size_t nCurSel);

    /** Queries how many items follow this item (supports virtual list data)
     * @param [in] nCurSel Index of the currently selected displayed control
     */
    virtual size_t GetItemCountAfter(size_t nCurSel);

    /** Child item selection-state changed event, used for state synchronization
     * @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
     * @param [in] pListBoxItem Associated list item interface
     */
    virtual void OnItemSelectedChanged(size_t iIndex, IListBoxItem* pListBoxItem) override;

    /** Child item check-state changed event, used for state synchronization
     * @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
     * @param [in] pListBoxItem Associated list item interface
     */
    virtual void OnItemCheckedChanged(size_t iIndex, IListBoxItem* pListBoxItem) override;

    /** Handles KeyDown messages (implements shortcut-key handling for ListBox standard mode)
    * @return Returns true if handled successfully, false if not handled
    */
    virtual bool OnListBoxKeyDown(const EventArgs& msg);

    /** Handles KeyDown messages (implements ListCtrl-like shortcut logic: Shift + arrow keys)
    * @return Returns true if handled successfully, false if not handled
    */
    virtual bool OnListCtrlKeyDown(const EventArgs& msg);

    /** Handles MouseWheel messages
    @return Returns true if handled successfully, false if not handled
    */
    bool OnListBoxMouseWheel(const EventArgs& msg);

protected:
    /**
     * @brief Default child-item comparison method
     * @param[in] pvlocale Stores the List pointer
     * @param[in] item1 Child item 1
     * @param[in] item2 Child item 2
     * @return Returns the comparison result
     */
    static int ItemComareFuncWindows(void* pvlocale, const void* item1, const void* item2);
    static int ItemComareFuncLinux(const void* item1, const void* item2, void* pvlocale);
    static int ItemComareFuncMacOS(void* context, const void* item1, const void* item2);

    /** Default child-item comparison method (used by sorting callbacks)
    * @param [in] item1 Child item 1
    * @param [in] item2 Child item 2
    * @return Returns the comparison result: < 0 means item1 is less than item2, 0 means equal, > 0 means greater
    */
    int ItemComareFunc(const void* item1, const void* item2);

    /** Selects a child item (single selection)
    *  @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
    *  @param [in] bTakeFocus Whether the child control becomes the focused control
    *  @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is triggered
    *  @return Returns true if the internal selection state changed, false if it did not
    */
    bool SelectItemSingle(size_t iIndex, bool bTakeFocus, bool bTriggerEvent);

    /** Selects a child item (multiple selection)
    *  @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
    *  @param [in] bTakeFocus Whether the child control becomes the focused control
    *  @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is triggered
    *  @return Returns true if the internal selection state changed, false if it did not
    */
    bool SelectItemMulti(size_t iIndex, bool bTakeFocus, bool bTriggerEvent);

    /** Selects a child item, makes the child control focused, and triggers a kEventSelect event
    *   Wrapper equivalent to: SelectItem(iIndex, true, true);
    *  @param [in] iIndex ID of the child item, in the range [0, GetItemCount())
    *  @return Returns true if the internal selection state changed, false if it did not
    */
    bool SelectItem(size_t iIndex);

    /** Selects a child item by paging
    */
    size_t SelectItemPage(bool bTakeFocus, bool bTriggerEvent, bool bForward, int32_t nDeltaValue);

    /** Selects a child item by jumping nCount items
    */
    size_t SelectItemCountN(bool bTakeFocus, bool bTriggerEvent, bool bForward, size_t nCount);

    /** Gets the current layout direction
    * @return Returns true for horizontal layout, otherwise false for vertical layout
    */
    bool IsHorizontalLayout() const;

    /** Determines whether the current layout uses a horizontal scroll bar
    */
    bool IsHorizontalScrollBar() const;

    /** Ensures the selected item is visible
    * @param [in] itemIndex ID of the child item, in the range [0, GetItemCount())
    * @param [in] bTakeFocus Whether the child control becomes the focused control
    * @return Returns the new control index (in virtual mode the control index may change), in the range [0, GetItemCount())
    */
    size_t SelectEnsureVisible(size_t itemIndex, bool bTakeFocus);

    /** Determines whether a child item is selectable
    * @param [in] itemIndex ID of the child item, in the range [0, GetItemCount())
    */
    bool IsSelectableItem(size_t itemIndex) const;

    /** Determines whether a list item is selected (UI control)
    * @param [in] nIndex Child item index of the UI control
    * @return Returns true if selected, false if not selected
    */
    bool IsItemSelected(size_t nIndex) const;

    /** Calculates how many child items are displayed on this page
    * @param [in] bIsHorizontal Whether the current layout is horizontal
    * @param [out] nColumns Returns the number of columns
    * @param [out] nRows Returns the number of rows
    * @return Returns the number of records visible in the viewport
    */
    virtual size_t GetDisplayItemCount(bool bIsHorizontal, size_t& nColumns, size_t& nRows) const;

    /** Horizontal tile layout: calculates the number of displayable rows
    * @return Return value: >= 1
    */
    int32_t CalcHTileRows(HTileLayout* pHTileLayout) const;

    /** Horizontal tile layout: calculates the number of displayable columns
    * @return Return value: >= 1
    */
    int32_t CalcHTileColumns(HTileLayout* pHTileLayout) const;

    /** Vertical tile layout: calculates the number of columns
    * @return Return value: >= 1
    */
    int32_t CalcVTileColumns(VTileLayout* pVTileLayout) const;

    /** Vertical tile layout: calculates the number of displayable rows
    * @return Return value: >= 1
    */
    int32_t CalcVTileRows(VTileLayout* pVTileLayout) const;

    /** Sets the index of the last selected item when Shift was not pressed, for UI controls (used for Shift-selection logic)
    */
    virtual void SetLastNoShiftItem(size_t nLastNoShiftItem);

    /** Gets the index of the last selected item when Shift was not pressed (used for Shift-selection logic)
    */
    size_t GetLastNoShiftItem() const;

protected:
    // Mouse messages (return true: message handled; return false: message not handled and should be forwarded to the parent control)
    virtual bool ButtonDown(const EventArgs& msg) override;
    virtual bool ButtonUp(const EventArgs& msg) override;
    virtual bool RButtonDown(const EventArgs& msg) override;
    virtual bool RButtonUp(const EventArgs& msg) override;
    virtual bool MouseMove(const EventArgs& msg) override;
    virtual bool OnWindowKillFocus(const EventArgs& msg) override;// The window that owns the control lost focus

    /** Paints child controls
    */
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;

    /** Paints the mouse frame selection border and fill color
    */
    virtual void PaintFrameSelection(IRender* pRender);

    /** A child item of the list receives a mouse event
    * @return true to intercept the message so the child item no longer processes it; false to let the child item continue processing it
    */
    virtual bool OnListBoxItemMouseEvent(const EventArgs& msg) override;

    /** A child item of the list receives a window-kill-focus event
    */
    virtual void OnListBoxItemWindowKillFocus() override;

    /** Gets the scroll delta of the scroll view (mouse frame selection)
    */
    virtual void GetScrollDeltaValue(int32_t& nHScrollValue, int32_t& nVScrollValue) const;

    /** Performs a mouse frame-selection operation (coordinates are relative to the top-left corner of the ListBox)
    * @param [in] left Left X coordinate of the frame selection
    * @param [in] right Right X coordinate of the frame selection
    * @param [in] top Top Y coordinate of the frame selection
    * @param [in] bottom Bottom Y coordinate of the frame selection
    * @return Returns true if the selection changed, otherwise false
    */
    virtual bool OnFrameSelection(int64_t left, int64_t right, int64_t top, int64_t bottom);

    /** Selects a child item (ListCtrl style)
    *  @param [in] iIndex ID of the child item
    *  @param [in] bTakeFocus Whether the child control becomes the focused control
    *  @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is triggered
    *  @param [in] vkFlag Key flag; see enum VKFlag for valid values
    *  @return Returns true if the internal selection state changed, false if it did not
    */
    virtual bool ListCtrlSelectItem(size_t iIndex, bool bTakeFocus,
                                    bool bTriggerEvent, uint64_t vkFlag);

    /** Left mouse button clicked in blank area of the view (mouse frame selection)
    * @return Returns true if the selection changed (in which case kEventSelChanged is triggered), otherwise false
    */
    virtual bool OnLButtonClickedBlank();

    /** Right mouse button clicked in blank area of the view (mouse frame selection)
    * @return Returns true if the selection changed (in which case kEventSelChanged is triggered), otherwise false
    */
    virtual bool OnRButtonClickedBlank();

    /** A new child item is added to the container; events can be attached here
     * @param [in] pControl Newly added child item interface
     */
    virtual void OnListBoxItemAdded(Control* pControl);

    /** A child item is removed from the container; previously attached events can be removed here
     * @param [in] pControl Child item interface
     */
    virtual void OnListBoxItemRemoved(Control* pControl);


private:
    /** Horizontal layout: calculates the number of rows
    */
    int32_t CalcRows() const;

    /** Vertical layout: calculates the number of columns
    */
    int32_t CalcColumns() const;

    /** Sends an event
    * @param [in] msg Event content
    * @param [in] bFromItem true if from a child control, false if from this control
    * @param [in] bFireEventOnly true to only dispatch the event without handling it
    */
    void ListBoxSendEvent(const EventArgs& msg, bool bFromItem, bool bFireEventOnly = false);

    /** Sends an event (mouse enter and leave events)
    * @param [in] msg Event content
    */
    void ListBoxFireMouseEnterLeaveEvent(const EventArgs& msg);

private:
    // Helper type that can access all data
    friend class ListBoxHelper;

    /** Keeps selection and item-index bookkeeping consistent after a borrowed
     * item is destroyed while still attached. Called by Box on the UI thread.
     */
    friend class Box;
    void OnBorrowedItemDestroyed(size_t iIndex);

    // ID of the currently selected child item; in multiple-selection mode, points to the last selected item
    size_t m_iCurSel;

    // UI control index of the last selected item when Shift was not pressed (used for Shift-selection logic)
    size_t m_nLastNoShiftItem;

    // User-defined comparison function for sorting
    PFNCompareFunc m_pCompareFunc;

    // User-defined context data for the comparison function
    void* m_pCompareContext;

    // Helper class for mouse and keyboard operations
    std::unique_ptr<ListBoxHelper> m_pHelper;

    // Whether to show the selection background color in multiple-selection mode: 0 - default rule; 1 - show background color; 2 - do not show background color
    uint8_t m_uPaintSelectedColors;

    // Whether scrolling changes the selected item
    bool m_bScrollSelect;

    // Automatically select the next item after removing a child item
    bool m_bSelectNextWhenActiveRemoved;

    // Whether multiple selection is allowed (default is single selection)
    bool m_bMultiSelect;

    // Selection mode: ListCtrl style (valid only in multiple-selection mode)
    // Ctrl: selects only the clicked item; clicking again deselects it
    // Shift: selects all items between the two clicks
    bool m_bSelectLikeListCtrl;

    // Whether clicking blank space clears the selection (valid only when mouse frame selection is enabled)
    bool m_bSelectNoneWhenClickBlank;
};

/////////////////////////////////////////////////////////////////////////////////////
//

/** ListBox with horizontal layout
*/
class DUI_API HListBox : public ListBox
{
public:
    explicit HListBox(Window* pWindow) :
        ListBox(pWindow, new HLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_HLISTBOX; }
};

/** ListBox with vertical layout
*/
class DUI_API VListBox : public ListBox
{
public:
    explicit VListBox(Window* pWindow) :
        ListBox(pWindow, new VLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_VLISTBOX; }
};

/** ListBox with tile layout (horizontal layout)
*/
class DUI_API HTileListBox : public ListBox
{
public:
    explicit HTileListBox(Window* pWindow) :
        ListBox(pWindow, new HTileLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_HTILE_LISTBOX; }
};

/** ListBox with tile layout (vertical layout)
*/
class DUI_API VTileListBox : public ListBox
{
public:
    explicit VTileListBox(Window* pWindow) :
        ListBox(pWindow, new VTileLayout)
    {
    }

    virtual std::string GetType() const override { return DUI_CTR_VTILE_LISTBOX; }
};

} // namespace ui

#endif // UI_BOX_LISTBOX_H_

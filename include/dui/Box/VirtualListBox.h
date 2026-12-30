#ifndef UI_BOX_VIRTUAL_LISTBOX_H_
#define UI_BOX_VIRTUAL_LISTBOX_H_

#include "dui/Box/ListBox.h"
#include "dui/Layout/VirtualHLayout.h"
#include "dui/Layout/VirtualVLayout.h"
#include "dui/Layout/VirtualHTileLayout.h"
#include "dui/Layout/VirtualVTileLayout.h"
#include "dui/Core/Callback.h"

namespace ui {

/** Notification callback invoked when data content changes; parameters are the changed range [nStartIndex, nEndIndex]
*/
typedef std::function<void(size_t nStartIndex, size_t nEndIndex)> DataChangedNotify;
/** Notification callback invoked when the item count changes
*/
typedef std::function<void()> CountChangedNotify;

class VirtualListBox;
/** Virtual list data provider interface: provides item creation, population, and selection-state management for VirtualListBox
*/
class DUI_API VirtualListBoxElement : public SupportWeakCallback
{
public:
    VirtualListBoxElement();
    virtual ~VirtualListBoxElement();

    /** Create a data item
    * @param [in] pVirtualListBox Interface of the associated virtual list
    * @return Returns the pointer to the created data item
    */
    virtual ui::Control* CreateElement(ui::VirtualListBox* pVirtualListBox) = 0;

    /** Populate the specified data item
    * @param [in] pControl Data item control pointer
    * @param [in] nElementIndex Data element index, valid range [0, GetElementCount())
    */
    virtual bool FillElement(ui::Control* pControl, size_t nElementIndex) = 0;

    /** Get the total number of data items
    * @return Returns the total number of data items
    */
    virtual size_t GetElementCount() const = 0;

    /** Set selection state
    * @param [in] nElementIndex Data element index, valid range [0, GetElementCount())
    * @param [in] bSelected true for selected, false for unselected
    */
    virtual void SetElementSelected(size_t nElementIndex, bool bSelected) = 0;

    /** Get selection state
    * @param [in] nElementIndex Data element index, valid range [0, GetElementCount())
    * @return true for selected, false for unselected
    */
    virtual bool IsElementSelected(size_t nElementIndex) const = 0;

    /** Get the list of selected elements
    * @param [in] selectedIndexs Returns the currently selected element list, valid range [0, GetElementCount())
    */
    virtual void GetSelectedElements(std::vector<size_t>& selectedIndexs) const = 0;

    /** Whether multi-selection is supported
    */
    virtual bool IsMultiSelect() const = 0;

    /** Set whether multi-selection is supported; called by the UI layer to stay consistent with the UI control
    * @param [in] bMultiSelect true for multi-selection supported, false otherwise
    */
    virtual void SetMultiSelect(bool bMultiSelect) = 0;

public:
    /** Register event notification callbacks
    * @param [in] pVirtualListBox Associated VirtualListBox object
    * @param [in] dcNotify Data-content change notification callback
    * @param [in] ccNotify Item-count change notification callback
    */
    void RegNotifys(VirtualListBox* pVirtualListBox,
                    const DataChangedNotify& dcNotify,
                    const CountChangedNotify& ccNotify);

    /** Unregister event notification callbacks
    * @param [in] pVirtualListBox Associated VirtualListBox object
    */
    void UnRegNotifys(VirtualListBox* pVirtualListBox);

protected:

    /** Send notification: data content changed
    * @param [in] nStartElementIndex Start index of the data
    * @param [in] nEndElementIndex End index of the data
    */
    void EmitDataChanged(size_t nStartElementIndex, size_t nEndElementIndex);

    /** Send notification: item count changed
    */
    void EmitCountChanged();

private:
    /** VirtualListBox object associated with the callback.
    * Non-owning observer; cleared by UnRegNotifys() and by the destructors of either side.
    */
    VirtualListBox* m_pVirtualListBox;

    /** Callback invoked when data content changes
    */
    DataChangedNotify m_pfnDataChangedNotify;

    /** Callback invoked when the item count changes
    */
    CountChangedNotify m_pfnCountChangedNotify;
};

/** ListBox implemented as a virtual list, supporting large data sets and scrollbars
*/
class DUI_API VirtualListBox : public ListBox
{
    typedef ListBox BaseClass;
    friend class VirtualHLayout;
    friend class VirtualVLayout;    
    friend class VirtualHTileLayout;
    friend class VirtualVTileLayout;
public:
    VirtualListBox(Window* pWindow, Layout* pLayout);
    virtual ~VirtualListBox() override;

    /** Set the data provider object
    * @param[in] pProvider Developers need to override the VirtualListBoxElement interface to act as the data provider object
    */
    virtual void SetDataProvider(VirtualListBoxElement* pProvider);

    /** Get the data provider object
    */
    VirtualListBoxElement* GetDataProvider() const;

    /** Whether a data provider object interface exists
    */
    bool HasDataProvider() const;

    /** Whether multi-selection is supported
    */
    virtual bool IsMultiSelect() const override;

    /** Set whether multi-selection is supported; called by the UI layer to stay consistent with the UI control
    * @param [in] bMultiSelect true for multi-selection supported, false otherwise
    */
    virtual void SetMultiSelect(bool bMultiSelect) override;

public:
    /** Get the total number of data elements
    * @return Returns the total number of data elements
    */
    size_t GetElementCount() const;

    /** Get the currently selected data element index (valid only in single-selection mode)
    @return Returns the selected data element index, range [0, GetElementCount())
    */
    size_t GetCurSelElement() const;

    /** Set selection state and update the UI display as needed
    * @param [in] nElementIndex Data element index, valid range [0, GetElementCount())
    * @param [in] bSelected true for selected, false for unselected
    */
    void SetElementSelected(size_t nElementIndex, bool bSelected);

    /** Set multiple selected elements and update the UI display as needed
    * @param [in] selectedIndexs Elements to select, valid range [0, GetElementCount())
    * @param [in] bClearOthers If true, clear selection of other elements and keep only the elements set here as selected
    * @return Returns true if data changed, otherwise false
    */
    bool SetSelectedElements(const std::vector<size_t>& selectedIndexs, bool bClearOthers);

    /** Set multiple selected elements without updating the UI display
    * @param [in] selectedIndexs Elements to select, valid range [0, GetElementCount())
    * @param [in] bClearOthers If true, clear selection of other elements and keep only the elements set here as selected
    * @param [out] refreshIndexs Returns element indices that need display refresh
    */
    void SetSelectedElements(const std::vector<size_t>& selectedIndexs, 
                             bool bClearOthers,
                             std::vector<size_t>& refreshIndexs);

    /** Get selection state
    * @param [in] nElementIndex Data element index, valid range [0, GetElementCount())
    * @return true for selected, false for unselected
    */
    bool IsElementSelected(size_t nElementIndex) const;

    /** Get the list of selected elements
    * @param [in] selectedIndexs Returns the currently selected element list, valid range [0, GetElementCount())
    */
    void GetSelectedElements(std::vector<size_t>& selectedIndexs) const;

    /** Select all and update the UI display as needed
    * @return Returns true if data changed, otherwise false
    */
    virtual bool SetSelectAll() override;

    /** Clear all selections and update the UI display as needed
    * @return Returns true if data changed, otherwise false
    */
    virtual bool SetSelectNone() override;

    /** Clear all selections without updating the UI display; the caller may refresh the display
    * @param [out] refreshIndexs Returns element indices that need display refresh
    */
    void SetSelectNone(std::vector<size_t>& refreshIndexs);

    /** Clear all selections (except specified elements) without updating the UI display; the caller may refresh the display
    * @param [in] excludeIndexs Element indices to exclude; their selection state remains unchanged
    * @param [out] refreshIndexs Returns element indices that need display refresh
    */
    void SetSelectNoneExclude(const std::vector<size_t>& excludeIndexs, 
                              std::vector<size_t>& refreshIndexs);

    /** Get data element indices of all currently visible controls
    * @param [out] collection Index list, valid range [0, GetElementCount())
    */
    void GetDisplayElements(std::vector<size_t>& collection) const;

    /** Get the index of the display control corresponding to an element
    * @param [in] nElementIndex Element index, valid range [0, GetElementCount())
    * @return Returns the index of the UI control for this element, valid range [0, GetItemCount())
    */
    size_t GetDisplayItemIndex(size_t nElementIndex) const;

    /** Get the element index associated with a display control
    * @param [in] nItemIndex UI control index, valid range [0, GetItemCount())
    * @return Data element index associated with this UI control, valid range [0, GetElementCount())
    */
    size_t GetDisplayItemElementIndex(size_t nItemIndex) const;

    /** Scroll the control into view
    * @param [in] nElementIndex Element index, valid range [0, GetElementCount())
    * @param [in] bToTop Whether to place at the top
    */
    void EnsureVisible(size_t nElementIndex, bool bToTop);

    /** Whether UI refresh is allowed
    * @param [in] bEnable If true, allow refreshing the UI via the Refresh functions; if false, disallow refreshing the UI via the Refresh functions,
                          and the UI also will not refresh automatically when data changes
    * @return Returns the previous IsEnableRefresh() state
    */
    bool SetEnableRefresh(bool bEnable);

    /** Determine whether UI refresh is allowed
    */
    bool IsEnableRefresh() const;

    /** Refresh data in the specified range to keep data and UI display in sync; range: [nStartElementIndex, nEndElementIndex]
    * @param [in] nStartElementIndex Start index of the data
    * @param [in] nEndElementIndex End index of the data
    */
    void RefreshElements(size_t nStartElementIndex, size_t nEndElementIndex);

    /** Refresh specified data to keep data and UI display in sync
    * @param [in] elementIndexs Element indices in the list, valid range [0, GetElementCount())
    */
    void RefreshElements(const std::vector<size_t>& elementIndexs);

    /** Refresh the UI to keep data and display in sync
    * @param [in] bSync true for synchronous refresh, repainting the current view immediately; false for asynchronous refresh, marking dirty regions for the system to repaint asynchronously
    */
    virtual void Refresh(bool bSync = false);

    /** Ensure a rectangle area is visible
    * @param [in] rcItem Rectangle of the area to make visible
    * @param [in] vVisibleType Additional flags for vertical visibility
    * @param [in] hVisibleType Additional flags for horizontal visibility
    */
    virtual void EnsureVisible(const UiRect& rcItem,
                               ListBoxVerVisible vVisibleType,
                               ListBoxHorVisible hVisibleType) override;

    /** Ensure an item is visible
    * @param [in] iIndex Item index, range [0, GetItemCount())
    * @param [in] vVisibleType Additional flags for vertical visibility
    * @param [in] hVisibleType Additional flags for horizontal visibility
    * @return For a virtual list, returns the new control index for this element, range [0, GetItemCount())
    */
    virtual size_t EnsureVisible(size_t iIndex,
                                 ListBoxVerVisible vVisibleType = ListBoxVerVisible::kVisible,
                                 ListBoxHorVisible hVisibleType = ListBoxHorVisible::kVisible) override;

    /** Select an item
    *  @param [in] iIndex Item ID
    *  @param [in] bTakeFocus Whether the item control becomes the focused control
    *  @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is fired
    *  @param [in] vkFlag Key flags; see enum VKFlag for values
    */
    virtual bool SelectItem(size_t iIndex, bool bTakeFocus,
                            bool bTriggerEvent, uint64_t vkFlag) override;

public:
    /** Listen for item selection events
    * @param [in] callback Callback to bind
    * @param [in] callbackID ID for this callback (used to remove the callback)
    * Parameter notes:
    *   wParam: Newly selected item index, valid range [0, GetItemCount())
    *   lParam: Previously selected item index, valid range [0, GetItemCount()); may be Box::InvalidIndex
    *   Use GetDisplayItemElementIndex to obtain the associated data element index
    */
    void AttachSelect(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelect, callback, callbackID); }

    /** Listen for selection change events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     */
    void AttachSelChanged(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventSelChanged, callback, callbackID); }

    /** Listen for mouse enter events on a ListBoxItem control
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachItemMouseEnter(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventItemMouseEnter, callback, callbackID); }

    /** Listen for mouse leave events on a ListBoxItem control
     * @param [in] callback Event handling callback; see the EventCallback declaration
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachItemMouseLeave(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventItemMouseLeave, callback, callbackID); }

    /** Listen for double-click events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Double-clicked item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachDoubleClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventMouseDoubleClick, callback, callbackID); }

    /** Bind mouse click handler
    * @param [in] callback Callback to bind
    * @param [in] callbackID ID for this callback (used to remove the callback)
    *  Parameter notes:
    *    wParam: Clicked item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
    *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
    */
    void AttachClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventClick, callback, callbackID); }

    /** Bind right-click handler
    * @param [in] callback Callback to bind
    * @param [in] callbackID ID for this callback (used to remove the callback)
    *  Parameter notes:
    *    wParam: Clicked item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
    *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
    */
    void AttachRClick(const EventCallback& callback, EventCallbackID callbackID = 0) { AttachEvent(kEventRClick, callback, callbackID); }

    /** Listen for Enter key events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachReturn(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventReturn, callback, callbackID); }

    /** Listen for key down events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachKeyDown(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventKeyDown, callback, callbackID); }

    /** Listen for key up events
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     *  Parameter notes:
     *    wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *    lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     */
    void AttachKeyUp(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventKeyUp, callback, callbackID); }

    /** Listen for data item UI element fill events (virtual list; fills element data)
     * @param [in] callback Callback to bind
     * @param [in] callbackID ID for this callback (used to remove the callback)
     * Parameter notes:
     *   wParam: Associated item index, valid range [0, GetItemCount()); Box::InvalidIndex means no item is associated
     *   lParam: Data element index corresponding to the associated item index, valid range [0, GetElementCount()); Box::InvalidIndex means no associated data element
     *   pEventData: Interface pointer of the associated item control, type Control*; the control is a subclass of IListBoxItem/ListBoxItem/ListBoxItemH/ListBoxItemV
     */
    void AttachElementFilled(const EventCallback& callback, EventCallbackID callbackID = 0) { this->AttachEvent(kEventElementFilled, callback, callbackID); }

public:
    /// Override of base class interface for customized behavior
    virtual void SetScrollPos(UiSize64 szPos) override;
    virtual void SetPos(UiRect rc) override;
    virtual void PaintChild(IRender* pRender, const UiRect& rcPaint) override;
    virtual void SendEventMsg(const EventArgs& msg) override;

protected:
    // Override remove function to prevent external calls
    virtual bool RemoveItem(Control* pControl) override;
    virtual bool RemoveItemAt(size_t iIndex) override;
    virtual void RemoveAllItems() override;

    /** About to locate the specified element (gives the virtual list a chance to load data)
    * @param [in] nCurSel Index of the currently selected display control
    * @param [in] mode  Lookup mode
    * @param [in] nCount Which data position of the control to locate
    * @param [out] nDestItemIndex Returns the target control index after loading, valid range [0, GetItemCount())
    * @return Returns true if data was loaded, false if no action was taken
    */
    virtual bool OnFindSelectable(size_t nCurSel, SelectableMode mode, 
                                  size_t nCount, size_t& nDestItemIndex) override;

    /** Query how many data entries precede this one (supports virtual list data)
    * @param [in] nCurSel Index of the currently selected display control
    */
    virtual size_t GetItemCountBefore(size_t nCurSel) override;

    /** Query how many data entries follow this one (supports virtual list data)
    * @param [in] nCurSel Index of the currently selected display control
    */
    virtual size_t GetItemCountAfter(size_t nCurSel) override;

    /** Determine whether a data element is selectable
    * @param [in] nElementIndex Element index, valid range [0, GetElementCount())
    */
    virtual bool IsSelectableElement(size_t nElementIndex) const;

    /** Get the next selectable data element
    * @param [in] nElementIndex Element index, valid range [0, GetElementCount())
    * @param [in] bForward true to search forward, false to search backward
    */
    virtual size_t FindSelectableElement(size_t nElementIndex, bool bForward) const;

    /** Sort items
     * @param [in] pfnCompare Custom comparison function
     * @param [in] pCompareContext User-defined data passed to the comparison function
     */
    virtual bool SortItems(PFNCompareFunc pfnCompare, void* pCompareContext) override;

    /** Item selection state change event, used for state synchronization
    * @param [in] iIndex Item ID, range [0, GetItemCount())
    * @param [in] pListBoxItem Associated list item interface
    */
    virtual void OnItemSelectedChanged(size_t iIndex, IListBoxItem* pListBoxItem) override;

    /** Mouse rubber-band selection was performed
    * @param [in] left Left X coordinate of the selection rectangle
    * @param [in] right Right X coordinate of the selection rectangle
    * @param [in] top Top Y coordinate of the selection rectangle
    * @param [in] bottom Bottom Y coordinate of the selection rectangle
    * @return Returns true if the selection changed, otherwise false
    */
    virtual bool OnFrameSelection(int64_t left, int64_t right, int64_t top, int64_t bottom) override;

    /** Select an item (ListCtrl style)
    *  @param [in] iIndex Item ID
    *  @param [in] bTakeFocus Whether the item control becomes the focused control
    *  @param [in] bTriggerEvent Whether to trigger a selection event; if true, a kEventSelect event is fired
    *  @param [in] vkFlag Key flags; see enum VKFlag for values
    *  @return Returns true if internal selection state changed, false if internal state is unchanged
    */
    virtual bool ListCtrlSelectItem(size_t iIndex, bool bTakeFocus,
                                    bool bTriggerEvent, uint64_t vkFlag) override;

    /** Handle KeyDown messages (implements ListCtrl-like shortcut logic)
    * @return Returns true if handled successfully, false if the message was not handled
    */
    virtual bool OnListCtrlKeyDown(const EventArgs& msg) override;

protected:

    /** Set the virtual list layout interface
    */
    void SetVirtualLayout(VirtualLayout* pVirtualLayout);

    /** Get the virtual list layout interface
    */
    VirtualLayout* GetVirtualLayout() const;

public:
    /** Index mapping between UI controls (Item) and data elements (Element), used for UI refresh
    */
    struct RefreshData
    {
        size_t nItemIndex = Box::InvalidIndex;      // UI control index
        Control* pControl = nullptr;                // UI control interface
        size_t nElementIndex = Box::InvalidIndex;   // Data element index
    };
    typedef std::vector<RefreshData> RefreshDataList;

    /** UI refresh performed; the number of UI controls may change
    */
    virtual void OnRefreshElements(const RefreshDataList& /*refreshDataList*/) {}

    /** UI control fill performed; fires the UI control fill event
    */
    virtual void OnFilledElements(const RefreshDataList& refreshDataList);

protected:
    /** Data content changed; display data must be reloaded in the event handler; subclasses may override to intercept automatic UI refresh
    */
    virtual void OnModelDataChanged(size_t nStartElementIndex, size_t nEndElementIndex);

    /** Item count changed; display data must be reloaded in the event handler; subclasses may override to intercept automatic UI refresh
    */
    virtual void OnModelCountChanged();

protected:
    /** Create an item
    * @return Returns the pointer to the created item
    */
    Control* CreateElement();

    /** Populate the specified data item: the caller is responsible for firing kEventElementFilled
    * @param[in] pControl Data item control pointer
    * @param[in] nElementIndex Data element index, valid range [0, GetElementCount())
    */
    void FillElementData(Control* pControl, size_t nElementIndex);

    /** Relayout items
    * @param[in] bForce Whether to force relayout
    */
    void ReArrangeChild(bool bForce);

    /** Refresh data elements in the visible area matching the condition (common scan logic for OnModelDataChanged and RefreshElements)
    * @param [in] isElementNeedRefresh Callback that determines whether a data element needs refresh
    * @param [in] nTargetCount Number of elements to refresh; 0 means unlimited (scan stops early once enough elements are found)
    */
    void RefreshVisibleElements(const std::function<bool(size_t)>& isElementNeedRefresh, size_t nTargetCount);

    /** Whether syncing from UI state to stored state is allowed
    */
    bool IsEnableUpdateProvider() const;

    /** Calculate the rectangle of an element
    */
    void CalcTileElementRectV(size_t nElemenetIndex, const UiSize& szItem,
                             int32_t nColumns, int32_t childMarginX, int32_t childMarginY,
                             int64_t& iLeft, int64_t& iTop, int64_t& iRight, int64_t& iBottom) const;

    /** Calculate the rectangle of an element
    */
    void CalcTileElementRectH(size_t nElemenetIndex, const UiSize& szItem,
                             int32_t nRows, int32_t childMarginX, int32_t childMarginY,
                             int64_t& iLeft, int64_t& iTop, int64_t& iRight, int64_t& iBottom) const;

    /** Set the index of the last selected item when Shift was not pressed, as a UI control index (used for Shift selection logic)
    */
    virtual void SetLastNoShiftItem(size_t nLastNoShiftItem) override;

    /** Set the data index of the last selected item when Shift was not pressed (used for Shift selection logic)
    */
    void SetLastNoShiftIndex(size_t nLastNoShiftIndex);

    /** Set the data index of the last selected item when Shift was not pressed (used for Shift selection logic)
    */
    size_t GetLastNoShiftIndex() const;

    /** A new item was added to the container; events can be attached here
    * @param [in] pControl Interface of the newly added item
    */
    virtual void OnListBoxItemAdded(Control* pControl) override;

    /** An item was removed from the container; attached events can be removed here
    * @param [in] pControl Item interface
    */
    virtual void OnListBoxItemRemoved(Control* pControl) override;

private:
    /** Horizontal layout: calculate row count
    */
    int32_t CalcRows() const;

    /** Vertical layout: calculate column count
    */
    int32_t CalcColumns() const;

    /** Function to send events
    * @param [in] msg Event data
    * @param [in] bFromItem true if from a child control, false if from this control itself
    * @param [in] bFireEventOnly If true, only dispatch the event without processing it
    */
    void VSendEvent(const EventArgs& msg, bool bFromItem, bool bFireEventOnly = false);

    /** Function to send events (mouse enter and leave events)
    * @param [in] msg Event data
    */
    void VFireMouseEnterLeaveEvent(const EventArgs& msg);

private:
    /** Data provider object interface supplying display data.
    * Non-owning pointer to an externally owned provider; unregistered when replaced or when either side is destroyed.
    */
    VirtualListBoxElement* m_pDataProvider;

    /** Virtual list layout interface.
    * Non-owning observer of the layout owned by Box; lifetime matches GetLayout().
    */
    VirtualLayout* m_pVirtualLayout;

    /** Data index of the last selected item when Shift was not pressed (not a UI control index; used for Shift selection logic)
    */
    size_t m_nLastNoShiftIndex;

    /** Whether syncing from UI state to stored state is allowed
    */
    bool m_bEnableUpdateProvider;

    /** Whether UI refresh is allowed
    */
    bool m_bEnableRefresh;
};

inline VirtualListBox::~VirtualListBox()
{
    if (m_pDataProvider != nullptr) {
        m_pDataProvider->UnRegNotifys(this);
        m_pDataProvider = nullptr;
    }
}

inline VirtualListBoxElement::~VirtualListBoxElement()
{
    VirtualListBox* pVirtualListBox = m_pVirtualListBox;
    m_pVirtualListBox = nullptr;
    m_pfnDataChangedNotify = nullptr;
    m_pfnCountChangedNotify = nullptr;
    if ((pVirtualListBox != nullptr) && (pVirtualListBox->GetDataProvider() == this)) {
        pVirtualListBox->SetDataProvider(nullptr);
    }
}

/** Virtual-list ListBox with horizontal layout
*/
class DUI_API VirtualHListBox : public VirtualListBox
{
public:
    explicit VirtualHListBox(Window* pWindow) :
        VirtualListBox(pWindow, new VirtualHLayout)
    {
        VirtualLayout* pVirtualLayout = dynamic_cast<VirtualHLayout*>(GetLayout());
        SetVirtualLayout(pVirtualLayout);
    }

    virtual std::string GetType() const override { return DUI_CTR_VIRTUAL_HLISTBOX; }
};

/** Virtual-list ListBox with vertical layout
*/
class DUI_API VirtualVListBox : public VirtualListBox
{
public:
    explicit VirtualVListBox(Window* pWindow) :
        VirtualListBox(pWindow, new VirtualVLayout)
    {
        VirtualLayout* pVirtualLayout = dynamic_cast<VirtualVLayout*>(GetLayout());
        SetVirtualLayout(pVirtualLayout);
    }

    virtual std::string GetType() const override { return DUI_CTR_VIRTUAL_VLISTBOX; }
};

/** Virtual-list ListBox with tile layout (horizontal layout)
*/
class DUI_API VirtualHTileListBox : public VirtualListBox
{
public:
    explicit VirtualHTileListBox(Window* pWindow) :
        VirtualListBox(pWindow, new VirtualHTileLayout)
    {
        VirtualLayout* pVirtualLayout = dynamic_cast<VirtualHTileLayout*>(GetLayout());
        SetVirtualLayout(pVirtualLayout);
    }

    virtual std::string GetType() const override { return DUI_CTR_VIRTUAL_HTILE_LISTBOX; }
};

/** Virtual-list ListBox with tile layout (vertical layout)
*/
class DUI_API VirtualVTileListBox : public VirtualListBox
{
public:
    explicit VirtualVTileListBox(Window* pWindow) :
        VirtualListBox(pWindow, new VirtualVTileLayout)
    {
        VirtualLayout* pVirtualLayout = dynamic_cast<VirtualVTileLayout*>(GetLayout());
        SetVirtualLayout(pVirtualLayout);
    }

    virtual std::string GetType() const override { return DUI_CTR_VIRTUAL_VTILE_LISTBOX; }
};

}

#endif //UI_BOX_VIRTUAL_LISTBOX_H_

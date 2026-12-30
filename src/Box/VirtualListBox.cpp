#include "dui/Box/VirtualListBox.h"
#include "dui/Core/ScrollBar.h"
#include <algorithm>
#include <set>

namespace ui {

VirtualListBoxElement::VirtualListBoxElement():
    m_pVirtualListBox(nullptr),
    m_pfnCountChangedNotify(),
    m_pfnDataChangedNotify()
{
}

void VirtualListBoxElement::RegNotifys(VirtualListBox* pVirtualListBox,
                                       const DataChangedNotify& dcNotify,
                                       const CountChangedNotify& ccNotify)
{
    m_pVirtualListBox = pVirtualListBox;
    m_pfnDataChangedNotify = dcNotify;
    m_pfnCountChangedNotify = ccNotify;
}

void VirtualListBoxElement::UnRegNotifys(VirtualListBox* pVirtualListBox)
{
    if (m_pVirtualListBox == pVirtualListBox) {
        m_pVirtualListBox = nullptr;
        m_pfnDataChangedNotify = nullptr;
        m_pfnCountChangedNotify = nullptr;
    }
}

void VirtualListBoxElement::EmitDataChanged(size_t nStartIndex, size_t nEndIndex)
{
    if (m_pfnDataChangedNotify) {
        m_pfnDataChangedNotify(nStartIndex, nEndIndex);
    }
}

void VirtualListBoxElement::EmitCountChanged()
{
    if (m_pfnCountChangedNotify) {
        m_pfnCountChangedNotify();
    }
}

/////////////////////////////////////////////////////////////////////////////
//
VirtualListBox::VirtualListBox(Window* pWindow, Layout* pLayout)
    : ListBox(pWindow, pLayout)
    , m_pDataProvider(nullptr)
    , m_pVirtualLayout(nullptr)
    , m_nLastNoShiftIndex(0)
    , m_bEnableUpdateProvider(true)
    , m_bEnableRefresh(true)
{
    ASSERT(pLayout != nullptr);
}

void VirtualListBox::SetVirtualLayout(VirtualLayout* pVirtualLayout)
{
    ASSERT(pVirtualLayout != nullptr);
    m_pVirtualLayout = pVirtualLayout;
}

VirtualLayout* VirtualListBox::GetVirtualLayout() const
{
    return m_pVirtualLayout;
}

void VirtualListBox::SetDataProvider(VirtualListBoxElement* pProvider)
{
    if ((m_pDataProvider != pProvider) && (m_pDataProvider != nullptr)) {
        // Unregister the previous association
        m_pDataProvider->UnRegNotifys(this);
    }
    m_pDataProvider = pProvider;
    if (pProvider != nullptr) {
        // Synchronize single-selection or multi-selection mode
        pProvider->SetMultiSelect(IsMultiSelect());

        // Register callbacks for model data change notifications
        pProvider->RegNotifys(this,
                              UiBind(&VirtualListBox::OnModelDataChanged, this, std::placeholders::_1, std::placeholders::_2),
                              UiBind(&VirtualListBox::OnModelCountChanged, this));
    }
}

VirtualListBoxElement* VirtualListBox::GetDataProvider() const
{
    return m_pDataProvider;
}

bool VirtualListBox::HasDataProvider() const
{
    return (m_pDataProvider != nullptr) && (m_pVirtualLayout != nullptr);
}

bool VirtualListBox::IsMultiSelect() const
{
    return BaseClass::IsMultiSelect();
}

void VirtualListBox::SetMultiSelect(bool bMultiSelect)
{
    bool bOldValue = m_bEnableUpdateProvider;
    m_bEnableUpdateProvider = false;
    bool bChanged = BaseClass::IsMultiSelect() != bMultiSelect;
    BaseClass::SetMultiSelect(bMultiSelect);
    if (m_pDataProvider != nullptr) {
        if (!bChanged) {
            bChanged = m_pDataProvider->IsMultiSelect() != bMultiSelect;
        }
        m_pDataProvider->SetMultiSelect(bMultiSelect);
        if (!bMultiSelect) {
            // When switching to single selection, synchronize the single selected item
            size_t nCurSel = GetCurSel();
            if (nCurSel < GetItemCount()) {
                size_t nCurSelItemIndex = GetDisplayItemElementIndex(nCurSel);
                if (nCurSelItemIndex != Box::InvalidIndex) {
                    if (!bChanged) {
                        bChanged = !m_pDataProvider->IsElementSelected(nCurSelItemIndex);
                    }
                    m_pDataProvider->SetElementSelected(nCurSelItemIndex, true);
                }
            }
        }
    }
    if (bChanged) {
        Refresh();
    }
    m_bEnableUpdateProvider = bOldValue;
}

Control* VirtualListBox::CreateElement()
{
    Control* pListBoxItem = nullptr;
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider != nullptr) {
        pListBoxItem = m_pDataProvider->CreateElement(this);
        ASSERT(dynamic_cast<IListBoxItem*>(pListBoxItem) != nullptr);
    }    
    return pListBoxItem;
}

void VirtualListBox::FillElementData(Control* pControl, size_t nElementIndex)
{
    ASSERT(pControl != nullptr);
    if (pControl == nullptr) {
        return;
    }
    IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
    ASSERT(pListBoxItem != nullptr);
    if (pListBoxItem == nullptr) {
        return;
    }
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider == nullptr) {
        return;
    }
    bool bOldValue = m_bEnableUpdateProvider;
    m_bEnableUpdateProvider = false;

    bool bSelected = m_pDataProvider->IsElementSelected(nElementIndex);
    // Update the selection state first, then fill in the data, to avoid conflicting with the Check state
    pListBoxItem->SetItemSelected(bSelected);
    // Set the element index
    pListBoxItem->SetElementIndex(nElementIndex);
    bool bFilled = m_pDataProvider->FillElement(pControl, nElementIndex);    
    ASSERT_UNUSED_VARIABLE(bFilled);

    // Update the element index (to avoid it being changed)
    pListBoxItem->SetElementIndex(nElementIndex);
    ASSERT(GetItemIndex(pControl) == pListBoxItem->GetListBoxIndex());
    ASSERT(pListBoxItem->IsSelected() == bSelected);

    m_bEnableUpdateProvider = bOldValue;
}

void VirtualListBox::OnListBoxItemAdded(Control* pControl)
{
    if (pControl == nullptr) {
        return;
    }
    if (dynamic_cast<IListBoxItem*>(pControl) == nullptr) {
        return;
    }
    const EventCallbackID callbackID = (EventCallbackID)(Control*)this;
    Control* pListBoxItem = pControl;

    // Attach mouse events, forward them to the VirtualListBox itself, and dispatch them to the application layer
    pListBoxItem->AttachMouseEnter([this](const EventArgs& args) {
        VFireMouseEnterLeaveEvent(args);
        return true;
        }, callbackID);
    pListBoxItem->AttachMouseLeave([this](const EventArgs& args) {
        VFireMouseEnterLeaveEvent(args);
        return true;
        }, callbackID);
    pListBoxItem->AttachDoubleClick([this](const EventArgs& args) {
        VSendEvent(args, true);
        return true;
        }, callbackID);
    pListBoxItem->AttachClick([this](const EventArgs& args) {
        VSendEvent(args, true);
        return true;
        }, callbackID);
    pListBoxItem->AttachRClick([this](const EventArgs& args) {
        VSendEvent(args, true);
        return true;
        }, callbackID);
    pListBoxItem->AttachEvent(kEventReturn, [this](const EventArgs& args) {
        VSendEvent(args, true);
        return true;
        }, callbackID);
    pListBoxItem->AttachEvent(kEventKeyDown, [this](const EventArgs& args) {
        VSendEvent(args, true, true); // For keyboard messages, only raise the message event without handling it, to avoid duplicate handling
        return true;
        }, callbackID);
    pListBoxItem->AttachEvent(kEventKeyUp, [this](const EventArgs& args) {
        VSendEvent(args, true, true); // For keyboard messages, only raise the message event without handling it, to avoid duplicate handling
        return true;
        }, callbackID);
}

void VirtualListBox::OnListBoxItemRemoved(Control* pControl)
{
    if (pControl == nullptr) {
        return;
    }
    if (dynamic_cast<IListBoxItem*>(pControl) == nullptr) {
        return;
    }
    const EventCallbackID callbackID = (EventCallbackID)(Control*)this;
    pControl->DetachEventByID(callbackID);
}

void VirtualListBox::OnItemSelectedChanged(size_t /*iIndex*/, IListBoxItem* pListBoxItem)
{
    if (!m_bEnableUpdateProvider) {
        return;
    }
    ASSERT(pListBoxItem != nullptr);
    if ((pListBoxItem == nullptr) || (m_pDataProvider == nullptr)) {
        return;
    }
    // Update the selection state of this element
    bool bSelected = pListBoxItem->IsSelected();
    size_t nElementIndex = pListBoxItem->GetElementIndex();
    if (nElementIndex != Box::InvalidIndex) {
        m_pDataProvider->SetElementSelected(nElementIndex, bSelected);
    }
}

size_t VirtualListBox::GetElementCount() const
{
    ASSERT(m_pDataProvider != nullptr);
    size_t elementCount = 0;
    if (m_pDataProvider != nullptr) {
        elementCount = m_pDataProvider->GetElementCount();
    }
    return elementCount;
}

void VirtualListBox::SetElementSelected(size_t nElementIndex, bool bSelected)
{
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider != nullptr) {
        bool bChanged = m_pDataProvider->IsElementSelected(nElementIndex) != bSelected;
        m_pDataProvider->SetElementSelected(nElementIndex, bSelected);
        if (bChanged) {
            RefreshElements(nElementIndex, nElementIndex);
        }
    }
}

bool VirtualListBox::SetSelectedElements(const std::vector<size_t>& selectedIndexs, bool bClearOthers)
{
    std::vector<size_t> refreshIndexs;
    SetSelectedElements(selectedIndexs, bClearOthers, refreshIndexs);
    if (!refreshIndexs.empty()) {
        RefreshElements(refreshIndexs);
    }
    return !refreshIndexs.empty();
}

void VirtualListBox::SetSelectedElements(const std::vector<size_t>& selectedIndexs,
                                         bool bClearOthers,
                                         std::vector<size_t>& refreshIndexs)
{
    refreshIndexs.clear();
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider == nullptr) {
        return;
    }
    if (!m_pDataProvider->IsMultiSelect()) {
        return;
    }
    std::set<size_t> selectSet;
    for (auto index : selectedIndexs) {
        selectSet.insert(index);
    }
    std::set<size_t> refreshSet;
    std::vector<size_t> oldSelectedIndexs;
    if (bClearOthers) {        
        m_pDataProvider->GetSelectedElements(oldSelectedIndexs);
        if (!oldSelectedIndexs.empty()) {
            for (size_t nElementIndex : oldSelectedIndexs) {
                if (selectSet.find(nElementIndex) != selectSet.end()) {
                    // Filter out those about to be selected
                    continue;
                }
                m_pDataProvider->SetElementSelected(nElementIndex, false);
                refreshSet.insert(nElementIndex);
            }
        }
    }
    for (size_t nElementIndex : selectedIndexs) {
        if (m_pDataProvider->IsElementSelected(nElementIndex)) {
            continue;
        }
        m_pDataProvider->SetElementSelected(nElementIndex, true);
        refreshSet.insert(nElementIndex);
    }
    for (auto index : refreshSet) {
        refreshIndexs.push_back(index);
    }
}

bool VirtualListBox::IsElementSelected(size_t nElementIndex) const
{
    bool bSelected = false;
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider != nullptr) {
        bSelected = m_pDataProvider->IsElementSelected(nElementIndex);
    }
    return bSelected;
}

void VirtualListBox::GetSelectedElements(std::vector<size_t>& selectedIndexs) const
{
    selectedIndexs.clear();
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider != nullptr) {
        m_pDataProvider->GetSelectedElements(selectedIndexs);
    }
}

bool VirtualListBox::SetSelectAll()
{
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider == nullptr) {
        return false;
    }
    if (!m_pDataProvider->IsMultiSelect()) {
        return false;
    }
    std::vector<size_t> selectedIndexs;
    size_t nCount = m_pDataProvider->GetElementCount();
    for (size_t nElementIndex = 0; nElementIndex < nCount; ++nElementIndex) {
        if (IsSelectableElement(nElementIndex) && 
            !m_pDataProvider->IsElementSelected(nElementIndex)) {
            m_pDataProvider->SetElementSelected(nElementIndex, true);
            selectedIndexs.push_back(nElementIndex);
        }
    }
    if (!selectedIndexs.empty()) {
        RefreshElements(selectedIndexs);
    }
    return !selectedIndexs.empty();
}

bool VirtualListBox::SetSelectNone()
{
    std::vector<size_t> refreshIndexs;
    SetSelectNone(refreshIndexs);
    if (!refreshIndexs.empty()) {
        RefreshElements(refreshIndexs);
    }
    return !refreshIndexs.empty();
}

void VirtualListBox::SetSelectNone(std::vector<size_t>& refreshIndexs)
{
    SetSelectNoneExclude(std::vector<size_t>(), refreshIndexs);
}

void VirtualListBox::SetSelectNoneExclude(const std::vector<size_t>& excludeIndexs,
                                          std::vector<size_t>& refreshIndexs)
{
    refreshIndexs.clear();
    ASSERT(m_pDataProvider != nullptr);
    if (m_pDataProvider == nullptr) {
        return;
    }
    std::vector<size_t> selectedIndexs;
    m_pDataProvider->GetSelectedElements(selectedIndexs);
    if (!selectedIndexs.empty()) {
        std::set<size_t> indexSet;
        for (size_t nElementIndex : excludeIndexs) {
            indexSet.insert(nElementIndex);
        }
        for (size_t nElementIndex : selectedIndexs) {
            if (!indexSet.empty()) {
                if (indexSet.find(nElementIndex) != indexSet.end()) {
                    // Exclude
                    continue;
                }
            }
            m_pDataProvider->SetElementSelected(nElementIndex, false);
        }
        refreshIndexs.swap(selectedIndexs);
    }
}

bool VirtualListBox::SetEnableRefresh(bool bEnable)
{
    bool bOldEnable = m_bEnableRefresh;
    m_bEnableRefresh = bEnable;
    return bOldEnable;
}

bool VirtualListBox::IsEnableRefresh() const
{
    return m_bEnableRefresh;
}

void VirtualListBox::RefreshElements(size_t nStartElementIndex, size_t nEndElementIndex)
{
    // The refresh-allowed check is handled centrally in OnModelDataChanged
    OnModelDataChanged(nStartElementIndex, nEndElementIndex);
}

void VirtualListBox::RefreshElements(const std::vector<size_t>& elementIndexs)
{
    if (!IsEnableRefresh()) {
        return;// Refreshing the UI is disabled
    }
    if (elementIndexs.empty()) {
        return;
    }
    // Sort and deduplicate, then use binary search to determine whether an element needs refreshing (replaces std::set to avoid per-node heap allocations)
    std::vector<size_t> sortedIndexs = elementIndexs;
    std::sort(sortedIndexs.begin(), sortedIndexs.end());
    sortedIndexs.erase(std::unique(sortedIndexs.begin(), sortedIndexs.end()), sortedIndexs.end());
    RefreshVisibleElements([&sortedIndexs](size_t nElementIndex) {
        return std::binary_search(sortedIndexs.begin(), sortedIndexs.end(), nElementIndex);
        }, sortedIndexs.size());
}

void VirtualListBox::OnModelDataChanged(size_t nStartElementIndex, size_t nEndElementIndex)
{
    if (!IsEnableRefresh()) {
        return;// Refreshing the UI is disabled
    }
    if (nEndElementIndex < nStartElementIndex) {
        return;
    }
    // Number of elements to refresh: each element is bound to only one UI control, so the scan can stop early once enough elements are matched
    // (also valid when the range length is greater than 1)
    const size_t nTargetCount = nEndElementIndex - nStartElementIndex + 1;
    RefreshVisibleElements([nStartElementIndex, nEndElementIndex](size_t nElementIndex) {
        return (nElementIndex >= nStartElementIndex) && (nElementIndex <= nEndElementIndex);
        }, nTargetCount);
}

void VirtualListBox::RefreshVisibleElements(const std::function<bool(size_t)>& isElementNeedRefresh,
                                            size_t nTargetCount)
{
    ASSERT(isElementNeedRefresh != nullptr);

    VirtualListBox::RefreshDataList refreshDataList;
    VirtualListBox::RefreshData refreshData;
    const size_t nItemCount = m_items.size();
    refreshDataList.reserve(nItemCount);

    size_t nFilledCount = 0;
    for (size_t nItemIndex = 0; nItemIndex < nItemCount; ++nItemIndex) {
        Control* pControl = m_items[nItemIndex];
        if ((pControl == nullptr) || !pControl->IsVisible()) {
            continue;
        }
        IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
        if (pListBoxItem == nullptr) {
            continue;
        }
        const size_t nElementIndex = pListBoxItem->GetElementIndex();
        if (nElementIndex == Box::InvalidIndex) {
            // This control is currently not bound to a data element and does not need refreshing
            continue;
        }
        if (!isElementNeedRefresh(nElementIndex)) {
            continue;
        }
        FillElementData(pControl, nElementIndex);
        pControl->Invalidate();

        refreshData.nItemIndex = nItemIndex;
        refreshData.pControl = pControl;
        refreshData.nElementIndex = nElementIndex;
        refreshDataList.push_back(refreshData);

        ++nFilledCount;
        if ((nTargetCount != 0) && (nFilledCount >= nTargetCount)) {
            // All elements needing refresh have been covered; end the scan early
            break;
        }
    }
    if (!refreshDataList.empty()) {
        OnRefreshElements(refreshDataList);
        OnFilledElements(refreshDataList);
    }
}

void VirtualListBox::OnFilledElements(const RefreshDataList& refreshDataList)
{
    if (!HasEventCallback(kEventElementFilled)) {
        // No callback is registered on this control (Bubbled events registered on parent/ancestor controls are not supported, to avoid performance impact)
        return;
    }
    auto weakFLag = GetWeakFlag();
    for (const VirtualListBox::RefreshData& itemData : refreshDataList) {
        if (weakFLag.expired()) {
            break;
        }
        EventArgs msg;
        msg.eventType = kEventElementFilled;
        msg.SetSender(this);
        msg.wParam = (WPARAM)itemData.nItemIndex;
        msg.lParam = (LPARAM)itemData.nElementIndex;
        msg.pEventData = itemData.pControl;
        FireAllEvents(msg);
    }
}

void VirtualListBox::OnModelCountChanged()
{
    // The element count changed (items were added or removed)
    // The refresh-allowed check is handled centrally in Refresh
    Refresh();
}

bool VirtualListBox::IsEnableUpdateProvider() const
{
    return m_bEnableUpdateProvider;
}

void VirtualListBox::Refresh(bool bSync)
{
    if (!IsEnableRefresh()) {
        return;// Refreshing the UI is disabled
    }
    if (!HasDataProvider()) {
        return;
    }
    // Maximum item count
    size_t nMaxItemCount = m_pVirtualLayout->AjustMaxItem(GetPosWithoutPadding());
    if (nMaxItemCount == 0) {
        return;
    }

    // Current total data count
    size_t nElementCount = GetElementCount();

    // Current item count
    size_t nItemCount = GetItemCount();

    // Item count after refresh
    size_t nNewItemCount = nElementCount;
    if (nNewItemCount > nMaxItemCount) {
        nNewItemCount = nMaxItemCount;
    }
    
    if (nItemCount > nNewItemCount) {
        // If the current total item count exceeds the newly computed item count, remove the excess items beyond the data count (from the end)
        size_t n = nItemCount - nNewItemCount;
        for (size_t i = 0; i < n; ++i) {
            size_t itemCount = GetItemCount();
            if (itemCount > 0) {
                RemoveItemAt(itemCount - 1);
            }            
        }
    }
    else if (nItemCount < nNewItemCount) {
        // If the current total item count is less than the newly computed item count, add the missing items up to the data count
        size_t n = nNewItemCount - nItemCount;
        for (size_t i = 0; i < n; ++i) {
            Control* pControl = CreateElement();
            if (pControl == nullptr) {
                // Stop adding when creation fails, to avoid null pointers in the container
                break;
            }
            AddItem(pControl);
        }
    }
    if (nElementCount > 0) {
        ReArrangeChild(true);
        Arrange();
    }

    if (bSync) {
        // Re-layout immediately
        SetPos(GetPos());
    }
}

void VirtualListBox::GetDisplayElements(std::vector<size_t>& collection) const
{
    collection.clear();
    ASSERT(m_pVirtualLayout != nullptr);
    if (m_pVirtualLayout != nullptr) {
        m_pVirtualLayout->GetDisplayElements(GetPosWithoutPadding(), collection);
    }

#ifdef _DEBUG
    // Verify that the visible elements computed by layout match the element indices bound to UI controls
    std::vector<size_t> collection2;
    size_t nItemCount = GetItemCount();
    for (size_t nItemIndex = 0; nItemIndex < nItemCount; ++nItemIndex) {
        Control* pControl = GetItemAt(nItemIndex);
        IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
        if (pListBoxItem != nullptr) {
            size_t iElementIndex = pListBoxItem->GetElementIndex();
            if (iElementIndex == Box::InvalidIndex) {
                // When all data is already displayed, trailing controls are not bound to data and need no verification
                continue;
            }
            collection2.push_back(iElementIndex);
        }
    }
    if (collection2.size() > collection.size()) {
        // There may be more controls than visible elements (extra controls display partially visible rows); extra controls are not verified
        collection2.resize(collection.size());
    }
    ASSERT(collection2 == collection);
#endif
}

size_t VirtualListBox::GetDisplayItemIndex(size_t nElementIndex) const
{
    size_t nFoundItemIndex = Box::InvalidIndex;
    const size_t nItemCount = GetItemCount();
    for (size_t nItemIndex = 0; nItemIndex < nItemCount; ++nItemIndex) {
        Control* pControl = GetItemAt(nItemIndex);
        if (pControl == nullptr) {
            continue;
        }
        IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
        if (pListBoxItem != nullptr) {
            if (nElementIndex == pListBoxItem->GetElementIndex()) {
                nFoundItemIndex = nItemIndex;
                break;
            }
        }
    }
    return nFoundItemIndex;
}

size_t VirtualListBox::GetDisplayItemElementIndex(size_t nItemIndex) const
{
    size_t nElementIndex = Box::InvalidIndex;
    Control* pControl = GetItemAt(nItemIndex);
    if (pControl != nullptr) {
        IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
        if (pListBoxItem != nullptr) {
            nElementIndex = pListBoxItem->GetElementIndex();
        }
    }
    return nElementIndex;
}

size_t VirtualListBox::GetCurSelElement() const
{
    size_t nElementIndex = Box::InvalidIndex;
    size_t nCurSel = GetCurSel();
    if (nCurSel < GetItemCount()) {
        nElementIndex = GetDisplayItemElementIndex(nCurSel);
    }
    return nElementIndex;
}

void VirtualListBox::EnsureVisible(size_t nElementIndex, bool bToTop)
{
    ASSERT(m_pVirtualLayout != nullptr);
    if (m_pVirtualLayout != nullptr) {
        m_pVirtualLayout->EnsureVisible(GetPosWithoutPadding(), nElementIndex, bToTop);
    }
}

void VirtualListBox::EnsureVisible(const UiRect& rcItem,
                                   ListBoxVerVisible vVisibleType,
                                   ListBoxHorVisible hVisibleType)
{
    BaseClass::EnsureVisible(rcItem, vVisibleType, hVisibleType);
}

size_t VirtualListBox::EnsureVisible(size_t iIndex, ListBoxVerVisible vVisibleType, ListBoxHorVisible hVisibleType)
{
    size_t nNewIndex = iIndex;
    size_t nElementIndex = GetDisplayItemElementIndex(iIndex);
    if (nElementIndex >= GetElementCount()) {
        nNewIndex = BaseClass::EnsureVisible(iIndex, vVisibleType, hVisibleType);
    }
    else {
        EnsureVisible(nElementIndex, false);
        nNewIndex = GetDisplayItemIndex(nElementIndex);
    }
    ASSERT(nNewIndex < GetItemCount());
    return nNewIndex;
}

void VirtualListBox::SetScrollPos(UiSize64 szPos)
{
    bool isChanged = (GetScrollPos().cy != szPos.cy) || (GetScrollPos().cx != szPos.cx);
    ListBox::SetScrollPos(szPos);
    if (isChanged) {
        ReArrangeChild(false);
    }
}

void VirtualListBox::SetPos(ui::UiRect rc)
{
    bool bChange = false;
    if (!GetRect().Equals(rc)) {
        bChange = true;
    }
    ListBox::SetPos(rc);
    if (bChange) {
        // A synchronous refresh is needed here; otherwise some controls do not draw their UI on first display
        Refresh(true);
    }
}

void VirtualListBox::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    ReArrangeChild(false);
    BaseClass::PaintChild(pRender, rcPaint);
}

void VirtualListBox::SendEventMsg(const EventArgs& msg)
{
    VSendEvent(msg, false);
}

void VirtualListBox::VSendEvent(const EventArgs& msg, bool bFromItem, bool bFireEventOnly)
{
    EventArgs newMsg = msg;
    if (bFromItem) {
        newMsg.SetSender(this);
        size_t nItemIndex = GetItemIndex(msg.GetSender());
        if (nItemIndex < GetItemCount()) {
            newMsg.wParam = nItemIndex;
            newMsg.lParam = GetDisplayItemElementIndex(nItemIndex);
        }
        else {
            newMsg.wParam = Box::InvalidIndex;
            newMsg.lParam = Box::InvalidIndex;
        }
    }
    else if ((msg.eventType == kEventMouseDoubleClick) ||
             (msg.eventType == kEventClick) ||
             (msg.eventType == kEventRClick) ||
             (msg.eventType == kEventKeyDown) ||
             (msg.eventType == kEventKeyUp)) {
        // wParam and lParam need to be set; set these two parameter values according to the corresponding Attach function
        if (msg.GetSender() == this) {
            newMsg.wParam = Box::InvalidIndex;
            newMsg.lParam = Box::InvalidIndex;
        }
    }
    else if (msg.eventType == kEventSelect) {
        size_t nItemIndex = (size_t)msg.wParam;
        ASSERT(nItemIndex < GetItemCount());
        if (nItemIndex < GetItemCount()) {
            newMsg.wParam = nItemIndex;
            newMsg.lParam = GetDisplayItemElementIndex(nItemIndex);
        }
        else {
            newMsg.wParam = Box::InvalidIndex;
            newMsg.lParam = Box::InvalidIndex;
        }
    }
    if (bFireEventOnly) {
        BaseClass::FireAllEvents(newMsg);
    }
    else {
        BaseClass::SendEventMsg(newMsg);
    }
}

void VirtualListBox::VFireMouseEnterLeaveEvent(const EventArgs& msg)
{
    EventArgs newMsg = msg;
    newMsg.SetSender(this);
    if (msg.eventType == kEventMouseEnter) {
        newMsg.eventType = kEventItemMouseEnter;
    }
    else if (msg.eventType == kEventMouseLeave) {
        newMsg.eventType = kEventItemMouseLeave;
    }
    else {
        ASSERT(0);
        return;
    }
    size_t nItemIndex = GetItemIndex(msg.GetSender());
    if (nItemIndex < GetItemCount()) {
        newMsg.wParam = nItemIndex;
        newMsg.lParam = GetDisplayItemElementIndex(nItemIndex);
    }
    else {
        newMsg.wParam = Box::InvalidIndex;
        newMsg.lParam = Box::InvalidIndex;
    }
    BaseClass::FireAllEvents(newMsg);
}

bool VirtualListBox::RemoveItem(Control* pControl)
{
    return BaseClass::RemoveItem(pControl);
}

bool VirtualListBox::RemoveItemAt(size_t iIndex)
{
    return BaseClass::RemoveItemAt(iIndex);
}

void VirtualListBox::RemoveAllItems()
{
    return BaseClass::RemoveAllItems();
}

void VirtualListBox::ReArrangeChild(bool bForce)
{
    if (!HasDataProvider()) {
        return;
    }
    if (!bForce) {
        if (!m_pVirtualLayout->NeedReArrange()) {
            return;
        }
    }
    m_pVirtualLayout->LazyArrangeChild(GetPosWithoutPadding());
    ASSERT(!m_pVirtualLayout->NeedReArrange());
}

bool VirtualListBox::OnFindSelectable(size_t nCurSel, SelectableMode mode,
                                      size_t nCount, size_t& nDestItemIndex)
{
    nDestItemIndex = Box::InvalidIndex;
    const size_t nElementCount = GetElementCount();
    const size_t itemCount = GetItemCount();
    if ((nElementCount == 0) || (itemCount == 0)) {
        return false;
    }
    size_t nElementIndex = Box::InvalidIndex;
    size_t nIndex = nCurSel;
    bool bForward = (mode == SelectableMode::kForward) ||
                    (mode == SelectableMode::kHome);
    if (mode == SelectableMode::kSelect) {
        // Position to the currently selected data element
        bool bRet = false;
        std::vector<size_t> selectedIndexs;
        GetSelectedElements(selectedIndexs);
        for (size_t index = 0; index < selectedIndexs.size(); ++index) {
            nElementIndex = selectedIndexs[index];
            if (!IsSelectableElement(nElementIndex)) {
                continue;
            }
            EnsureVisible(nElementIndex, false);
            size_t nSelItemIndex = GetDisplayItemIndex(nElementIndex);
            ASSERT(nSelItemIndex < GetItemCount());            
            if (nSelItemIndex < GetItemCount()) {
                SetCurSel(nSelItemIndex);
                nDestItemIndex = nSelItemIndex;
                bRet = true;
                break;
            }
        }
        return bRet;
    }
    else if (mode == SelectableMode::kHome) {
        // Position to the first data element
        nElementIndex = 0;
        nIndex = 0;
    }
    else if (mode == SelectableMode::kEnd) {
        // Position to the last data element
        nElementIndex = nElementCount - 1;        
        if (itemCount > 0) {
            nIndex = itemCount - 1;
        }
    }
    else if ((mode == SelectableMode::kForward) || 
             (mode == SelectableMode::kBackward)) {
        // Position forward or backward by nCount data elements
        if ((nCount == 0) || (nCount == Box::InvalidIndex)) {
            nCount = 1;
        }
        nElementIndex = GetDisplayItemElementIndex(nCurSel);
        if (nElementIndex >= GetElementCount()) {
            // Cannot determine the currently selected element index
            return false;
        }
        if (bForward) {
            // Backward
            nElementIndex += nCount;
            if (nElementIndex >= nElementCount) {
                nElementIndex = nElementCount - 1;
            }
            nIndex = nCurSel + nCount;
            if (nIndex >= itemCount) {
                nIndex = itemCount - 1;
            }
        }
        else {
            // Forward
            if (nCount > nElementIndex) {
                // Already at the first item
                nElementIndex = 0;
            }
            else {
                nElementIndex -= nCount;
            }
            if (nCount > nCurSel) {
                nIndex = 0;
            }
            else {
                nIndex = nCurSel - nCount;
            }
        }
    }
    else {
        // Does not exist
        ASSERT(0);
        return false;
    }
    if (nElementIndex >= GetElementCount()) {
        // Cannot determine the currently selected element index
        return false;
    }
    if (!IsSelectableElement(nElementIndex)) {
        nElementIndex = FindSelectableElement(nElementIndex, bForward);
        if (nElementIndex >= GetElementCount()) {
            // Cannot determine the currently selected element index
            return false;
        }
    }

    bool bLoaded = false;
    if (GetDisplayItemElementIndex(nIndex) != nElementIndex) {
        // Load this element so it is in a displayable state
        EnsureVisible(nElementIndex, false);
        bLoaded = true;

        // Check and get the latest target control index
        bool bCheckOk = false;
        size_t n = GetItemCount();
        for (size_t i = 0; i < n; ++i) {
            if (GetDisplayItemElementIndex(i) == nElementIndex) {
                nDestItemIndex = i;
                bCheckOk = true;
                break;
            }
        }
        ASSERT(bCheckOk);
        if (!bCheckOk) {
            bLoaded = false;
        }
    }
    return bLoaded;
}

size_t VirtualListBox::GetItemCountBefore(size_t nCurSel)
{
    size_t nElementIndex = GetDisplayItemElementIndex(nCurSel);
    if (nElementIndex == Box::InvalidIndex) {
        nElementIndex = 0;
    }
    return nElementIndex;
}

size_t VirtualListBox::GetItemCountAfter(size_t nCurSel)
{
    size_t nElementIndex = GetDisplayItemElementIndex(nCurSel);
    if (nElementIndex < GetElementCount()) {
        nElementIndex = GetElementCount() - nElementIndex - 1;
    }
    else {
        nElementIndex = 0;
    }
    return nElementIndex;
}

bool VirtualListBox::IsSelectableElement(size_t /*nElementIndex*/) const
{
    return true;
}

size_t VirtualListBox::FindSelectableElement(size_t nElementIndex, bool /*bForward*/) const
{
    return nElementIndex;
}

bool VirtualListBox::SortItems(PFNCompareFunc /*pfnCompare*/, void* /*pCompareContext*/)
{
    // External sorting is not supported
    ASSERT(!"SortItems no impl!");
    return false;
}

void VirtualListBox::SetLastNoShiftItem(size_t nLastNoShiftItem)
{
    BaseClass::SetLastNoShiftItem(nLastNoShiftItem);
    // Synchronize data indices
    SetLastNoShiftIndex(GetDisplayItemElementIndex(nLastNoShiftItem));
}

void VirtualListBox::SetLastNoShiftIndex(size_t nLastNoShiftIndex)
{
    m_nLastNoShiftIndex = nLastNoShiftIndex;
}

size_t VirtualListBox::GetLastNoShiftIndex() const
{
    return m_nLastNoShiftIndex;
}

void VirtualListBox::CalcTileElementRectV(size_t nElemenetIndex, const UiSize& szItem,
                                          int32_t nColumns, int32_t childMarginX, int32_t childMarginY,
                                          int64_t& iLeft, int64_t& iTop,
                                          int64_t& iRight, int64_t& iBottom) const
{
    iLeft = 0;
    iRight = 0;
    iTop = 0;
    iBottom = 0;
    ASSERT(nColumns > 0);
    if (nColumns <= 0) {
        return;
    }
    if (childMarginX < 0) {
        childMarginX = 0;
    }
    if (childMarginY < 0) {
        childMarginY = 0;
    }
    ASSERT((szItem.cx > 0) || (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return;
    }

    size_t nRowIndex = nElemenetIndex / nColumns;
    size_t nColumnIndex = nElemenetIndex % nColumns;

    iBottom = (nRowIndex + 1) * szItem.cy + nRowIndex * childMarginY;
    iTop = iBottom - szItem.cy;

    iRight = (nColumnIndex + 1) * szItem.cx + nColumnIndex * childMarginX;
    iLeft = iRight - szItem.cx;
}

void VirtualListBox::CalcTileElementRectH(size_t nElemenetIndex, const UiSize& szItem,
                                          int32_t nRows, int32_t childMarginX, int32_t childMarginY,
                                          int64_t& iLeft, int64_t& iTop,
                                          int64_t& iRight, int64_t& iBottom) const
{
    iLeft = 0;
    iRight = 0;
    iTop = 0;
    iBottom = 0;
    ASSERT(nRows > 0);
    if (nRows <= 0) {
        return;
    }
    if (childMarginX < 0) {
        childMarginX = 0;
    }
    if (childMarginY < 0) {
        childMarginY = 0;
    }
    ASSERT((szItem.cx > 0) || (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return;
    }

    size_t nColumnIndex = nElemenetIndex / nRows;
    size_t nRowIndex = nElemenetIndex % nRows;

    iRight = (nColumnIndex + 1) * szItem.cx + nColumnIndex * childMarginX;
    iLeft = iRight - szItem.cx;

    iBottom = (nRowIndex + 1) * szItem.cy + nRowIndex * childMarginY;
    iTop = iBottom - szItem.cy;
}

bool VirtualListBox::OnFrameSelection(int64_t left, int64_t right, int64_t top, int64_t bottom)
{
    ASSERT((top <= bottom) && (left <= right));
    if ((top > bottom) || (left > right)) {
        return false;
    }
    VirtualListBoxElement* pDataProvider = GetDataProvider();
    ASSERT(pDataProvider != nullptr);
    if (pDataProvider == nullptr) {
        return false;
    }
    const size_t dataItemCount = pDataProvider->GetElementCount();
    if (dataItemCount == 0) {
        return false;
    }
    Layout* pLayout = GetLayout();
    ASSERT(pLayout != nullptr);
    if (pLayout == nullptr) {
        return false;
    }
    VirtualHTileLayout* pHTileLayout = dynamic_cast<VirtualHTileLayout*>(pLayout);
    VirtualVTileLayout* pVTileLayout = dynamic_cast<VirtualVTileLayout*>(pLayout);

    VirtualHLayout* pHLayout = dynamic_cast<VirtualHLayout*>(pLayout);
    VirtualVLayout* pVLayout = dynamic_cast<VirtualVLayout*>(pLayout);

    bool bHLayout = (pHTileLayout != nullptr) || (pHLayout != nullptr);
    bool bVLayout = (pVTileLayout != nullptr) || (pVLayout != nullptr);
    ASSERT(bHLayout || bVLayout);
    if (!bHLayout && !bVLayout) {
        return false;
    }

    UiSize szItem;
    if (pHTileLayout != nullptr) {
        szItem = pHTileLayout->GetItemSize();
    }
    else if (pVTileLayout != nullptr) {
        szItem = pVTileLayout->GetItemSize();
    }
    else if (pHLayout != nullptr) {
        szItem = pHLayout->GetItemSize();
    }
    else if (pVLayout != nullptr) {
        szItem = pVLayout->GetItemSize();
    }

    ASSERT((szItem.cx > 0) && (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return false;
    }

    int64_t iLeft = 0;
    int64_t iTop = 0;
    int64_t iRight = 0;
    int64_t iBottom = 0;

    int64_t cLeft = 0;
    int64_t cTop = 0;
    int64_t cRight = 0;
    int64_t cBottom = 0;

    bool bRet = false;
    if (bHLayout) {
        // Horizontal layout
        int32_t childMarginY = pLayout->GetChildMarginY();
        if (childMarginY < 0) {
            childMarginY = 0;
        }
        int32_t nRows = 1;// VirtualVLayout has only 1 row
        if (pHTileLayout != nullptr) {
            nRows = CalcHTileRows(pHTileLayout);
        }

        // Hiding is not supported
        std::vector<size_t> itemIndexList;
        int32_t childMarginX = pLayout->GetChildMarginX();
        if (childMarginX < 0) {
            childMarginX = 0;
        }
        int64_t nStartIndex = ((int64_t)left / ((int64_t)szItem.cx + childMarginX)) * nRows;
        if (nStartIndex < 0) {
            // When the coordinate is negative, prevent it from becoming a huge value after conversion to size_t
            nStartIndex = 0;
        }
        const size_t nCount = GetElementCount();
        for (size_t nElemenetIndex = (size_t)nStartIndex; nElemenetIndex < nCount; ++nElemenetIndex) {
            CalcTileElementRectH(nElemenetIndex, szItem, nRows, childMarginX, childMarginY,
                                 iLeft, iTop, iRight, iBottom);
            cLeft = std::max(left, iLeft);
            cTop = std::max(top, iTop);
            cRight = std::min(right, iRight);
            cBottom = std::min(bottom, iBottom);
            if ((cRight > cLeft) && (cBottom > cTop)) {
                itemIndexList.push_back(nElemenetIndex);
            }
            if (iLeft > right) {
                break;
            }
        }
        bRet = SetSelectedElements(itemIndexList, true);
    }
    else if (bVLayout) {
        // Vertical layout
        int32_t childMarginX = pLayout->GetChildMarginX();
        if (childMarginX < 0) {
            childMarginX = 0;
        }
        int32_t nColumns = 1;// VirtualHLayout has only 1 column
        if (pVTileLayout != nullptr) {
            nColumns = CalcVTileColumns(pVTileLayout);
        }

        // Hiding is not supported
        std::vector<size_t> itemIndexList;
        int32_t childMarginY = pLayout->GetChildMarginY();
        if (childMarginY < 0) {
            childMarginY = 0;
        }
        int64_t nStartIndex = ((int64_t)top / ((int64_t)szItem.cy + childMarginY)) * nColumns;
        if (nStartIndex < 0) {
            // When the coordinate is negative, prevent it from becoming a huge value after conversion to size_t
            nStartIndex = 0;
        }
        const size_t nCount = GetElementCount();
        for (size_t nElemenetIndex = (size_t)nStartIndex; nElemenetIndex < nCount; ++nElemenetIndex) {
            CalcTileElementRectV(nElemenetIndex, szItem, nColumns, childMarginX, childMarginY,
                                 iLeft, iTop, iRight, iBottom);
            cLeft = std::max(left, iLeft);
            cTop = std::max(top, iTop);
            cRight = std::min(right, iRight);
            cBottom = std::min(bottom, iBottom);
            if ((cRight > cLeft) && (cBottom > cTop)) {
                itemIndexList.push_back(nElemenetIndex);
            }
            if (iTop > bottom) {
                break;
            }
        }
        bRet = SetSelectedElements(itemIndexList, true);
    }
    return bRet;
}

bool VirtualListBox::SelectItem(size_t iIndex, bool bTakeFocus, bool bTriggerEvent, uint64_t vkFlag)
{
    if (!IsSelectLikeListCtrl()) {
        // This feature is not enabled
        return BaseClass::SelectItem(iIndex, bTakeFocus, bTriggerEvent, vkFlag);
    }
    return ListCtrlSelectItem(iIndex, bTakeFocus, bTriggerEvent, vkFlag);
}

bool VirtualListBox::ListCtrlSelectItem(size_t iIndex, bool bTakeFocus,
                                        bool bTriggerEvent, uint64_t vkFlag)
{
    // Event triggering must happen before the function returns, not in the middle of the code
    bool bSelectStatusChanged = false;
    bool bRet = false;
    if (IsMultiSelect()) {
        // Multi-selection mode
        const size_t nCurElementIndex = GetDisplayItemElementIndex(iIndex);
        if (nCurElementIndex >= GetElementCount()) {
            // No valid selection; handle as multi-selection (for example, a ListCtrl header)
            bRet = SelectItemMulti(iIndex, bTakeFocus, bTriggerEvent);
            return bRet;
        }
        else if (!IsSelectableElement(nCurElementIndex)) {
            // Selecting the pinned data item is handled as single selection
            std::vector<size_t> refreshDataIndexs;
            std::vector<size_t> excludeIndexs;
            excludeIndexs.push_back(nCurElementIndex);
            SetSelectNoneExclude(excludeIndexs, refreshDataIndexs);
            SetCurSel(iIndex);
            bRet = SelectItemSingle(iIndex, bTakeFocus, false);
            RefreshElements(refreshDataIndexs);
            ASSERT(IsElementSelected(nCurElementIndex));
            ASSERT(nCurElementIndex == GetDisplayItemElementIndex(iIndex));
            bSelectStatusChanged = true;
            bRet = true;
        }
        else {
            bool bRbuttonDown = vkFlag & kVkRButton;
            bool bShiftDown = vkFlag & kVkShift;
            bool bControlDown = vkFlag & kVkControl;
            if (bShiftDown && bControlDown) {
                // Shift and Ctrl pressed together: ignore
                bShiftDown = false;
                bControlDown = false;
            }
            if (bRbuttonDown || (!bShiftDown && !bControlDown)) {
                // Right button: if the current item is not selected, use single-selection logic and keep only one selected item;
                //             if it is already selected, keep the existing selection and leave all items' selection states unchanged (allowing a context menu to act on the selected items)
                // With neither Control nor Shift pressed: use single-selection logic and keep only one selected item
                size_t nElementIndex = GetDisplayItemElementIndex(iIndex);
                if (bRbuttonDown && IsElementSelected(nElementIndex)) {
                    bRet = true;
                }
                else {
                    std::vector<size_t> refreshDataIndexs;
                    SetLastNoShiftIndex(nElementIndex);
                    if (nElementIndex == Box::InvalidIndex) {
                        SetSelectNone(refreshDataIndexs);
                    }
                    else {
                        std::vector<size_t> excludeIndexs;
                        excludeIndexs.push_back(nElementIndex);
                        SetSelectNoneExclude(excludeIndexs, refreshDataIndexs);
                    }
                    SetCurSel(iIndex);
                    bRet = SelectItemSingle(iIndex, bTakeFocus, false);
                    RefreshElements(refreshDataIndexs);
                    ASSERT(IsElementSelected(nElementIndex));
                    ASSERT(nElementIndex == GetDisplayItemElementIndex(iIndex));
                    bSelectStatusChanged = true;
                    bRet = true;
                }
            }
            else {
                if (bShiftDown) {
                    // Left button: Shift is also pressed
                    size_t nIndexStart = GetLastNoShiftIndex();
                    if (nIndexStart >= GetElementCount()) {
                        nIndexStart = 0;
                    }
                    size_t nElementIndex = GetDisplayItemElementIndex(iIndex);
                    if (nElementIndex < GetElementCount()) {
                        std::vector<size_t> selectedIndexs;
                        size_t iStart = std::min(nIndexStart, nElementIndex);
                        size_t iEnd = std::max(nIndexStart, nElementIndex);
                        for (size_t i = iStart; i <= iEnd; ++i) {
                            if (IsSelectableElement(i)) {
                                selectedIndexs.push_back(i);
                            }
                        }
                        std::vector<size_t> refreshDataIndexs;
                        SetSelectedElements(selectedIndexs, true, refreshDataIndexs);
                        SetCurSel(iIndex);
                        bRet = SelectItemSingle(iIndex, bTakeFocus, false);
                        RefreshElements(refreshDataIndexs);
                        ASSERT(IsElementSelected(nElementIndex));
                        ASSERT(nElementIndex == GetDisplayItemElementIndex(iIndex));
                        bSelectStatusChanged = true;
                        bRet = true;
                    }
                    else {
                        // Unknown case; normally unreachable
                        bRet = SelectItemMulti(iIndex, bTakeFocus, false);
                    }
                }
                else {
                    // Left button: Control is also pressed; keep multi-selection
                    bRet = SelectItemMulti(iIndex, bTakeFocus, false);
                    if (bRet) {
                        SetLastNoShiftIndex(GetDisplayItemElementIndex(iIndex));
                    }
                }
            }
        }
    }
    else {
        // Single selection
        bRet = SelectItemSingle(iIndex, bTakeFocus, false);
    }
    if (bSelectStatusChanged) {
        OnSelectStatusChanged();
    }
    if (bTriggerEvent && bRet) {
        SendEvent(kEventSelect, iIndex, Box::InvalidIndex);
    }
    return bRet;
}

int32_t VirtualListBox::CalcRows() const
{
    VirtualHLayout* pHLayout = dynamic_cast<VirtualHLayout*>(GetLayout());
    if (pHLayout != nullptr) {
        // This layout always has 1 row
        return 1;
    }
    VirtualHTileLayout* pHTileLayout = dynamic_cast<VirtualHTileLayout*>(GetLayout());
    return CalcHTileRows(pHTileLayout);
}

int32_t VirtualListBox::CalcColumns() const
{
    VirtualVLayout* pVLayout = dynamic_cast<VirtualVLayout*>(GetLayout());
    if (pVLayout != nullptr) {
        // This layout always has 1 column
        return 1;
    }
    VirtualVTileLayout* pVTileLayout = dynamic_cast<VirtualVTileLayout*>(GetLayout());
    return CalcVTileColumns(pVTileLayout);
}

bool VirtualListBox::OnListCtrlKeyDown(const EventArgs& msg)
{
    ASSERT(msg.eventType == kEventKeyDown);
    bool bHandled = false;
    bool bCtrlADown = Keyboard::IsKeyDown(kVK_CONTROL) && (msg.eventType == kEventKeyDown) &&
                      ((msg.vkCode == 'A') || (msg.vkCode == 'a'));
    if (bCtrlADown) {
        // Ctrl + A select-all operation
        bHandled = true;
        bool bRet = SetSelectAll();
        if (bRet) {
            OnSelectStatusChanged();
            SendEvent(kEventSelChanged);
        }
        return bHandled;
    }

    // Arrow key handling
    bool bArrowKeyDown = (msg.eventType == kEventKeyDown) &&
                         ((msg.vkCode == kVK_UP) || (msg.vkCode == kVK_DOWN) ||
                          (msg.vkCode == kVK_LEFT) || (msg.vkCode == kVK_RIGHT) ||
                          (msg.vkCode == kVK_PRIOR) || (msg.vkCode == kVK_NEXT) ||
                          (msg.vkCode == kVK_HOME) || (msg.vkCode == kVK_END));
    const size_t nElementCount = GetElementCount();
    if (!bArrowKeyDown || !IsMultiSelect() || (nElementCount == 0)) {
        // For arrow key down messages, when there is no data or multi-selection is unsupported, use the default handling path
        return bHandled;
    }

    bool bShiftDown = Keyboard::IsKeyDown(kVK_SHIFT);
    bool bControlDown = Keyboard::IsKeyDown(kVK_CONTROL);
    bool bAltDown = Keyboard::IsKeyDown(kVK_MENU);

    if (bAltDown || bControlDown) {
        // If Ctrl or Alt is held, use the default path
        return bHandled;
    }

    // The following handles arrow key operations
    // Handles arrow keys in multi-selection mode; mostly similar to single-selection, but GetCurSel() may not be accurate in multi-selection mode and needs calibration
    size_t nCurSel = GetCurSel();
    if (nCurSel < GetItemCount()) {
        // Check whether it is selectable: pinned items are non-selectable and must be filtered out
        Control* pControl = GetItemAt(nCurSel);
        if ((pControl == nullptr) || !pControl->IsVisible() || !pControl->IsSelectableType()) {
            nCurSel = Box::InvalidIndex;
        }
    }
    if (nCurSel >= GetItemCount()) {
        // Find the first selectable item in the current view as the starting point
        size_t nCount = GetItemCount();
        for (size_t index = 0; index < nCount; ++index) {
            Control* pControl = GetItemAt(index);
            if ((pControl == nullptr) || !pControl->IsVisible() || !pControl->IsSelectableType()) {
                continue;
            }
            IListBoxItem* pItem = dynamic_cast<IListBoxItem*>(pControl);
            if ((pItem != nullptr) && pItem->IsSelected()) {
                nCurSel = index;
                break;
            }
        }
    }
    if (nCurSel >= GetItemCount()) {
        // Try to find a selected element not shown in the current view
        size_t nDestItemIndex = Box::InvalidIndex;
        if (OnFindSelectable(GetCurSel(), SelectableMode::kSelect, 1, nDestItemIndex)) {
            nCurSel = GetCurSel();
            ASSERT(nCurSel == nDestItemIndex);
        }
    }
    if (nCurSel >= GetItemCount()) {
        // If all attempts fail, use the first element in the current view as the starting point
        size_t nCount = GetItemCount();
        for (size_t index = 0; index < nCount; ++index) {
            Control* pControl = GetItemAt(index);
            if ((pControl == nullptr) || !pControl->IsVisible()) {
                continue;
            }
            IListBoxItem* pItem = dynamic_cast<IListBoxItem*>(pControl);
            if ((pItem != nullptr) &&
                (pItem->GetElementIndex() < nElementCount) &&
                pControl->IsSelectableType()) {
                nCurSel = index;
                SetCurSel(nCurSel);
                break;
            }
        }
    }

    size_t nIndexCurSel = Box::InvalidIndex;
    if (nCurSel < GetItemCount()) {
        nIndexCurSel = GetDisplayItemElementIndex(nCurSel);
    }
    const bool bForward = (msg.vkCode == kVK_DOWN) || (msg.vkCode == kVK_RIGHT) || 
                          (msg.vkCode == kVK_NEXT) || (msg.vkCode == kVK_END);
    if (nIndexCurSel < nElementCount) {
        // Match a selectable item
        nIndexCurSel = FindSelectableElement(nIndexCurSel, bForward);
    }
    if (nIndexCurSel >= nElementCount) {
        // No valid data selection
        return bHandled;
    }

    const int32_t nRows = CalcRows();
    const int32_t nColumns = CalcColumns();

    size_t nIndexEnsureVisible = Box::InvalidIndex; // Element that must be made visible
    size_t nIndexEnd = Box::InvalidIndex;
    // Implements Shift + arrow key selection logic
    switch (msg.vkCode) {
    case kVK_UP:
        if (IsHorizontalLayout()) {
            // Horizontal layout
            if (nIndexCurSel >= 1) {
                nIndexEnd = nIndexCurSel - 1;
            }
            else {
                nIndexEnsureVisible = 0;
            }
        }
        else {
            // Vertical layout
            if ((int32_t)nIndexCurSel >= nColumns) {
                nIndexEnd = nIndexCurSel - nColumns;
            }
            else {
                nIndexEnsureVisible = 0;
            }
        }
        break;
    case kVK_DOWN:
        if (IsHorizontalLayout()) {
            // Horizontal layout
            if ((nIndexCurSel + 1) < nElementCount) {
                nIndexEnd = nIndexCurSel + 1;
            }
            else {
                nIndexEnsureVisible = nElementCount - 1;
            }
        }
        else {
            // Vertical layout
            if ((nIndexCurSel + nColumns) < nElementCount) {
                nIndexEnd = nIndexCurSel + nColumns;
            }
            else {
                nIndexEnsureVisible = nElementCount - 1;
            }
        }
        break;
    case kVK_LEFT:
        if (IsHorizontalLayout()) {
            // Horizontal layout
            if ((int32_t)nIndexCurSel >= nRows) {
                nIndexEnd = nIndexCurSel - nRows;
            }
            else {
                nIndexEnsureVisible = 0;
            }
        }
        else {
            // Vertical layout
            if (nColumns <= 1) {
                // When there is only 1 column, treat it as scrolling
                LineLeft();
                bHandled = true;
            }
            else {
                if (nIndexCurSel >= 1) {
                    nIndexEnd = nIndexCurSel - 1;
                }
                else {
                    nIndexEnsureVisible = 0;
                }
            }
        }
        break;
    case kVK_RIGHT:
        if (IsHorizontalLayout()) {
            // Horizontal layout
            if ((nIndexCurSel + nRows) < nElementCount) {
                nIndexEnd = nIndexCurSel + nRows;
            }
            else {
                nIndexEnsureVisible = nElementCount - 1;
            }
        }
        else {
            if (nColumns <= 1) {
                // When there is only 1 column, treat it as scrolling
                LineRight();
                bHandled = true;
            }
            else {
                // Vertical layout
                if ((nIndexCurSel + 1) < nElementCount) {
                    nIndexEnd = nIndexCurSel + 1;
                }
                else {
                    nIndexEnsureVisible = nElementCount - 1;
                }
            }
        }
        break;
    case kVK_PRIOR:
    {
        size_t nShowColumns = 0;
        size_t nShowRows = 0;
        if (IsHorizontalLayout()) {
            // Horizontal layout
            GetDisplayItemCount(true, nShowColumns, nShowRows);
        }
        else {
            // Vertical layout
            GetDisplayItemCount(false, nShowColumns, nShowRows);
        }
        size_t nScrollCount = nShowColumns * nShowRows;
        if (nIndexCurSel >= nScrollCount) {
            nIndexEnd = nIndexCurSel - nScrollCount;
        }
        else {
            if (IsHorizontalLayout()) {
                for (int32_t nColumn = (int32_t)nShowColumns - 1; nColumn >= 0; --nColumn) {
                    nScrollCount = (size_t)nColumn * nShowRows;
                    if (nIndexCurSel >= nScrollCount) {
                        // Jump to the first column in the same row
                        nIndexEnd = nIndexCurSel - nScrollCount;
                        break;
                    }
                }
            }
            else {
                for (int32_t nRow = (int32_t)nShowRows - 1; nRow >= 0; --nRow) {
                    nScrollCount = nShowColumns * (size_t)nRow;
                    if (nIndexCurSel >= nScrollCount) {
                        // Jump to the first row in the same column
                        nIndexEnd = nIndexCurSel - nScrollCount;
                        break;
                    }
                }
            }
        }
    }
    break;
    case kVK_NEXT:
    {
        size_t nShowColumns = 0;
        size_t nShowRows = 0;
        if (IsHorizontalLayout()) {
            // Horizontal layout
            GetDisplayItemCount(true, nShowColumns, nShowRows);            
        }
        else {
            // Vertical layout
            GetDisplayItemCount(false, nShowColumns, nShowRows);            
        }
        size_t nScrollCount = nShowColumns * nShowRows;
        if ((nIndexCurSel + nScrollCount) < nElementCount) {
            nIndexEnd = nIndexCurSel + nScrollCount;
        }
        else {
            if (IsHorizontalLayout()) {
                for (int32_t nColumn = (int32_t)nShowColumns - 1; nColumn >= 0; --nColumn) {
                    nScrollCount = (size_t)nColumn * nShowRows;
                    if ((nIndexCurSel + nScrollCount) < nElementCount) {
                        // Jump to the last column in the same row
                        nIndexEnd = nIndexCurSel + nScrollCount;
                        nIndexEnsureVisible = nElementCount - 1;
                        break;
                    }
                }
            }
            else {
                for (int32_t nRow = (int32_t)nShowRows - 1; nRow >= 0; --nRow) {
                    nScrollCount = nShowColumns * (size_t)nRow;
                    if ((nIndexCurSel + nScrollCount) < nElementCount) {
                        // Jump to the last row in the same column
                        nIndexEnd = nIndexCurSel + nScrollCount;
                        nIndexEnsureVisible = nElementCount - 1;
                        break;
                    }
                }
            }
        }
    }
    break;
    case kVK_HOME:
        nIndexEnd = 0;
        break;
    case kVK_END:
        nIndexEnd = nElementCount - 1;
        break;
    default:
        break;
    }

    if (nIndexEnd >= nElementCount) {
        if (nIndexEnsureVisible != Box::InvalidIndex) {
            EnsureVisible(nIndexEnsureVisible, false);
        }
        return bHandled;
    }

    // Match a selectable item
    nIndexEnd = FindSelectableElement(nIndexEnd, bForward);
    if (nIndexEnd >= nElementCount) {
        return bHandled;
    }

    bHandled = true;
    std::vector<size_t> selectedIndexs; // List of elements to select
    if (bShiftDown) {
        // Shift held: select all data in the range
        size_t nLastNoShiftIndex = GetLastNoShiftIndex();// Starting element index
        if (nLastNoShiftIndex >= nElementCount) {
            nLastNoShiftIndex = 0;
        }
        size_t nStartElementIndex = std::min(nLastNoShiftIndex, nIndexEnd);
        size_t nEndElementIndex = std::max(nLastNoShiftIndex, nIndexEnd);
        for (size_t i = nStartElementIndex; i <= nEndElementIndex; ++i) {
            if (IsSelectableElement(i)) {
                selectedIndexs.push_back(i);
            }
        }
    }
    else {
        // Shift not held: select only the last data element
        selectedIndexs.push_back(nIndexEnd);
    }

    // Select all elements in this range
    std::vector<size_t> refreshIndexs;
    SetSelectedElements(selectedIndexs, true, refreshIndexs);
    RefreshElements(refreshIndexs);
    if (nIndexEnsureVisible != Box::InvalidIndex) {
        EnsureVisible(nIndexEnsureVisible, false);
    }
    else {
        EnsureVisible(nIndexEnd, false);
    }    
    nCurSel = GetDisplayItemIndex(nIndexEnd);
    ASSERT(nCurSel < GetItemCount());
    bool bTriggerEvent = false;
    if (nCurSel < GetItemCount()) {
        SetCurSel(nCurSel);
        SelectItemSingle(nCurSel, true, false);
        if (!bShiftDown) {
            SetLastNoShiftIndex(GetDisplayItemElementIndex(nCurSel));
        }
        bTriggerEvent = true;
        ASSERT(GetItemAt(nCurSel)->IsFocused());
        ASSERT(IsElementSelected(nIndexEnd));
#ifdef _DEBUG
        std::vector<size_t> selected;
        GetSelectedItems(selected);
        ASSERT(std::find(selected.begin(), selected.end(), nCurSel) != selected.end());
#endif
    }
    OnSelectStatusChanged();
    if (bTriggerEvent) {
        SendEvent(kEventSelect, nCurSel, Box::InvalidIndex);
    }
    return bHandled;
}

} //namespace ui

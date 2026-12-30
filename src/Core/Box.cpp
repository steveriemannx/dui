#include "dui/Core/Box.h"
#include "dui/Core/Window.h"
#include "dui/Utils/StringUtil.h"

namespace ui
{
Box::Box(Window* pWindow) :
    Box(pWindow, std::make_unique<Layout>())
{
}

Box::Box(Window* pWindow, Layout* pLayout) :
    Box(pWindow, std::unique_ptr<Layout>(pLayout))
{
}

Box::Box(Window* pWindow, std::unique_ptr<Layout> layout) :
    Control(pWindow),
    m_pLayout(std::move(layout)),
    m_bAutoDestroyChild(true),
    m_bMouseChildEnabled(true),
    m_items(),
    m_nDropInId(0),
    m_nDragOutId(0)
{
    ASSERT(m_pLayout != nullptr);
    if (m_pLayout) {
        m_pLayout->SetOwner(this);
    }
}

Box::~Box()
{
    // Borrowed children outlive the borrower; clear their back-pointer only if
    // the checked observer still proves the child is alive.
    for (ControlPtrT<Control>& observer : m_borrowedObservers) {
        Control* pControl = observer.get();
        if (pControl != nullptr) {
            pControl->SetParent(nullptr);
        }
    }
    m_borrowedObservers.clear();

    if (m_bAutoDestroyChild) {
        for (std::unique_ptr<Control>& owned : m_ownedItems) {
            if (owned != nullptr) {
                owned->SetParent(nullptr);
            }
        }
        m_ownedItems.clear();
    }
    else {
        // Legacy compatibility mode: do not destroy children.
        for (std::unique_ptr<Control>& owned : m_ownedItems) {
            owned.release();
        }
        m_ownedItems.clear();
    }
    m_items.clear();
}

std::string Box::GetType() const { return DUI_CTR_BOX; }

void Box::SetAttribute(const std::string& strName, const std::string& strValue)
{
    if (m_pLayout->SetAttribute(strName, strValue, Dpi())) {
        return;
    }
    else if ((strName == "mouse_child") || (strName == "mousechild")) {
        SetMouseChildEnabled(strValue == "true");
    }
    else if (strName == "drag_out_id") {
        uint8_t nValue = ui::TruncateToUInt8(StringUtil::StringToInt32(strValue));
        SetDragOutId(nValue);
    }
    else if (strName == "drop_in_id") {
        uint8_t nValue = ui::TruncateToUInt8(StringUtil::StringToInt32(strValue));
        SetDropInId(nValue);
    }
    else {
        Control::SetAttribute(strName, strValue);
    }
}

void Box::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    if (m_pLayout != nullptr) {
        m_pLayout->ChangeDpiScale(Dpi(), nOldDpiScale);
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    for (auto pControl : m_items) {
        if (pControl != nullptr) {
            pControl->ChangeDpiScale(nOldDpiScale, nNewDpiScale);
        }
    }
}

void Box::OnLanguageChanged()
{
    BaseClass::OnLanguageChanged();
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if (pControl != nullptr) {
            pControl->OnLanguageChanged();
        }
    }
}

void Box::SetParent(Box* pParent)
{
    Control::SetParent(pParent);
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if (pControl != nullptr) {
            pControl->SetParent(this);
        }
    }
}

void Box::SetWindow(Window* pWindow)
{
    Control::SetWindow(pWindow);
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if (pControl != nullptr) {
            pControl->SetWindow(pWindow);
        }
    }    
}

void Box::SetPos(UiRect rc)
{
    Control::SetPos(rc);
    if (m_pLayout != nullptr) {
        m_pLayout->ArrangeChildren(m_items, rc);    
    }
}

UiRect Box::GetPosWithoutPadding() const
{
    UiRect rc = GetPos();
    rc.Deflate(GetPadding());
    rc.Validate();
    return rc;
}

UiRect Box::GetRectWithoutPadding() const
{
    UiRect rc = GetRect();
    rc.Deflate(GetPadding());
    rc.Validate();
    return rc;
}

void Box::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    if (GetRect().IsEmpty()) {
        return;
    }
    UiRect rcTemp;
    if (!UiRect::Intersect(rcTemp, rcPaint, GetRect())) {
        return;
    }

    std::vector<Control*> delayItems;
    for (auto pControl : m_items) {
        if (pControl == nullptr) {
            continue;
        }
        if (!pControl->IsVisible()) {
            continue;
        }
        if (pControl->GetPaintOrder() != 0) {
            // Set the paint order, add to the delayed paint list
            delayItems.push_back(pControl);
            continue;
        }
        pControl->AlphaPaint(pRender, rcPaint);
    }

    if (!delayItems.empty()) {
        std::sort(delayItems.begin(), delayItems.end(), [](const Control* a, const Control* b) {
            return a->GetPaintOrder() < b->GetPaintOrder();
            });
        // Paint the delayed paint controls
        for (auto pControl : delayItems) {
            if (pControl != nullptr) {
                pControl->AlphaPaint(pRender, rcPaint);
            }            
        }
    }
    // The focus rectangle is drawn uniformly in AlphaPaint (after the border); do not draw it here
}

void Box::OnSetEnabled(bool bChanged)
{
    BaseClass::OnSetEnabled(bChanged);
    bool bAncestorEnabled = IsEnabled();
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if (pControl != nullptr) {
            pControl->SetAncestorEnabled(bAncestorEnabled);
        }
    }
    if (bChanged) {
        Invalidate();
    }
}

void Box::OnSetVisible(bool bChanged)
{
    BaseClass::OnSetVisible(bChanged);
    bool bAncestorVisible = IsVisible();
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if (pControl != nullptr) {
            pControl->SetAncestorVisible(bAncestorVisible);
        }
    }
}

UiEstSize Box::EstimateSize(UiSize szAvailable)
{
    UiFixedSize fixedSize;
    UiEstSize returnEstSize;
    if (!PreEstimateSize(szAvailable, fixedSize, returnEstSize)) {
        return returnEstSize;
    }

    // The size of the Box control itself, not including the outer margin (it is also a control, can have text/background images, etc.)
    UiPadding rcPadding = GetPadding();
    UiSize szNewAvailable = szAvailable;
    szNewAvailable.cx -= (rcPadding.left + rcPadding.right);
    szNewAvailable.cy -= (rcPadding.top + rcPadding.bottom);
    UiEstSize estSizeBySelf = BaseClass::EstimateSize(szNewAvailable);
    UiSize sizeBySelf;
    if (estSizeBySelf.cx.IsInt32()) {
        sizeBySelf.cx = estSizeBySelf.cx.GetInt32() + rcPadding.left + rcPadding.right;
    }
    if (estSizeBySelf.cy.IsInt32()) {
        sizeBySelf.cy = estSizeBySelf.cy.GetInt32() + rcPadding.top + rcPadding.bottom;
    }

    // The size of the child controls, including the inner padding, but not the outer margin
    UiSize64 layoutSize = m_pLayout->EstimateLayoutSize(m_items, szAvailable);
    UiSize sizeByChild(ui::TruncateToInt32(layoutSize.cx), ui::TruncateToInt32(layoutSize.cy));
    
    SetReEstimateSize(false);
    for (auto pControl : m_items) {
        ASSERT(pControl != nullptr);
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }
        if ((pControl->GetFixedWidth().IsAuto()) || 
            (pControl->GetFixedHeight().IsAuto())) {
            if (pControl->IsReEstimateSize(szAvailable)) {
                SetReEstimateSize(true);
                break;
            }
        }
    }
    if (fixedSize.cx.IsAuto()) {
        fixedSize.cx.SetInt32(std::max(sizeByChild.cx, sizeBySelf.cx));
    }
    if (fixedSize.cy.IsAuto()) {
        fixedSize.cy.SetInt32(std::max(sizeByChild.cy, sizeBySelf.cy));
    }

    UiEstSize estSize = MakeEstSize(fixedSize);
    SetEstimateSize(estSize, szAvailable);
    return estSize;
}

Control* Box::FindControl(FINDCONTROLPROC Proc, void* pProcData,
                          uint32_t uFlags, const UiPoint& ptMouse, const UiPoint& scrollPos)
{
    // Match and find in child controls and itself
    return FindControlInItems(m_items, Proc, pProcData, uFlags, ptMouse, scrollPos);
}

Control* Box::FindControlInItems(const std::vector<Control*>& items,
                                 FINDCONTROLPROC Proc, void* pProcData,
                                 uint32_t uFlags, 
                                 const UiPoint& ptMouse, 
                                 const UiPoint& scrollPos)
{
    // ptMouse: coordinates already adapted to the container itself
    // scrollPos: the scroll bar offset of the current container
    if ((uFlags & UIFIND_VISIBLE) != 0 && !IsVisible()) {
        return nullptr;
    }
    if ((uFlags & UIFIND_ENABLED) != 0 && !IsEnabled()) {
        return nullptr;
    }
    if ((uFlags & UIFIND_HITTEST) != 0) {
        if (!GetRect().ContainsPt(ptMouse)) {
            return nullptr;
        }
        if (!IsMouseChildEnabled() && ((uFlags & UIFIND_TOOLTIP) == 0)) {
            Control* pResult = Control::FindControl(Proc, pProcData, uFlags, ptMouse);
            return pResult;
        }
    }

    if ((uFlags & UIFIND_ME_FIRST) != 0) {
        Control* pControl = Control::FindControl(Proc, pProcData, uFlags, ptMouse);
        if (pControl != nullptr) {
            return pControl;
        }
    }
#ifdef _DEBUG
    if (((uFlags & UIFIND_HITTEST) != 0) && ((uFlags & UIFIND_DRAG_DROP) == 0) && (pProcData != nullptr)) {
        UiPoint ptOrg(*(UiPoint*)pProcData);
        ptOrg.Offset(this->GetScrollOffsetInScrollBox());
        ASSERT(ptOrg == ptMouse);
    }
#endif // _DEBUG
    UiPoint boxPt(ptMouse);
    boxPt.Offset(scrollPos);
    UiRect rc = GetRectWithoutPadding();
    // Floating child controls are positioned independently by float coordinates (they may lie inside the padding area, e.g. a Panel title bar slot),
    // and controls hit in their subtree are not constrained by the body rectangle; otherwise buttons on the title bar would be misjudged as non-hit-testable
    if ((uFlags & UIFIND_TOP_FIRST) != 0) {
        // Reverse order
        for (int32_t it = (int32_t)items.size() - 1; it >= 0; --it) {
            if (items[it] == nullptr) {
                continue;
            }
            Control* pControl = items[it]->FindControl(Proc, pProcData, uFlags, boxPt);
            if (pControl != nullptr) {
                if ((uFlags & UIFIND_HITTEST) != 0 &&
                    !pControl->IsFloat() && !items[it]->IsFloat() && !rc.ContainsPt(ptMouse)) {
                    continue;
                }
                else {
                    return pControl;
                }
            }
        }
    }
    else {
        // Normal order
        for (Control* pItemControl : items) {
            if (pItemControl == nullptr) {
                continue;
            }
            Control* pControl = pItemControl->FindControl(Proc, pProcData, uFlags, boxPt);
            if (pControl != nullptr) {
                if ((uFlags & UIFIND_HITTEST) != 0 && 
                    !pControl->IsFloat() && !pItemControl->IsFloat() && !rc.ContainsPt(ptMouse)) {
                    continue;
                }
                else {
                    return pControl;
                }
            }
        }
    }

    Control* pResult = nullptr;
    if ((uFlags & UIFIND_ME_FIRST) == 0) {
        pResult = Control::FindControl(Proc, pProcData, uFlags, ptMouse);
    }
    return pResult;
}

Control* Box::FindSubControl(const std::string& pstrSubControlName)
{
    Control* pSubControl = GetWindow()->FindSubControlByName(this, pstrSubControlName);
    return pSubControl;
}

size_t Box::FindSelectable(size_t iIndex, bool bForward /*= true*/) const
{
    // NOTE: This is actually a helper-function for the list/combo/ect controls
    //       that allow them to find the next enabled/available selectable item
    const size_t itemCount = GetItemCount();
    if (itemCount == 0) {
        return Box::InvalidIndex;
    }
    if (!Box::IsValidItemIndex(iIndex)) {
        iIndex = 0;
    }
    if (iIndex >= (itemCount - 1)) {
        iIndex = itemCount - 1;
    }
    if (bForward) {
        for (size_t i = iIndex; i < itemCount; ++i) {
            Control* pControl = GetItemAt(i);
            if (pControl == nullptr) {
                continue;
            }
            if (pControl->IsSelectableType() &&
                pControl->IsVisible()        &&
                pControl->IsEnabled()) {
                return i;
            }
        }
        return Box::InvalidIndex;
    }
    else {
        for (int i = (int)iIndex; i >= 0; --i) {
            Control* pControl = GetItemAt(static_cast<size_t>(i));
            if (pControl == nullptr) {
                continue;
            }
            if (pControl->IsSelectableType() &&
                pControl->IsVisible()        &&
                pControl->IsEnabled()) {
                return static_cast<size_t>(i);
            }
        }
        return FindSelectable(0, true);
    }
}

Control* Box::GetItemAt(size_t iIndex) const
{
    if (iIndex >= m_items.size()) {
        return nullptr;
    }
    return m_items[iIndex];
}

size_t Box::GetItemIndex(Control* pControl) const
{
    if (pControl == nullptr) {
        return Box::InvalidIndex;
    }
    auto it = std::find(m_items.begin(), m_items.end(), pControl);
    if (it == m_items.end()) {
        return Box::InvalidIndex;
    }
    return static_cast<size_t>(it - m_items.begin());
}

bool Box::SetItemIndex(Control* pControl, size_t iIndex)
{
    if (pControl == nullptr) {
        return false;
    }
    if (iIndex >= m_items.size()) {
        return false;
    }
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        if( *it == pControl ) {
            const size_t nOldIndex = static_cast<size_t>(it - m_items.begin());
            if (nOldIndex == iIndex) {
                // The index did not change; no reordering or relayout is needed
                return true;
            }
            // Reorder first, then relayout (previously Arrange was called before reordering, so layout used the pre-reorder positions)
            m_items.erase(it);
            m_items.insert(m_items.begin() + iIndex, pControl);
            Arrange();
            return true;
        }
    }
    return false;
}

size_t Box::GetItemCount() const
{
    return m_items.size();
}

bool Box::AddItem(Control* pControl)
{
    return DoAddItemAt(pControl, m_items.size());
}

bool Box::AddItemAt(Control* pControl, size_t iIndex)
{
    return DoAddItemAt(pControl, iIndex);
}

bool Box::AddOwnedItem(std::unique_ptr<Control> pControl)
{
    return InsertOwnedItem(std::move(pControl), m_items.size());
}

bool Box::AddOwnedItemAt(std::unique_ptr<Control> pControl, size_t iIndex)
{
    return InsertOwnedItem(std::move(pControl), iIndex);
}

bool Box::AddBorrowedItem(Control* pControl)
{
    return InsertBorrowedItem(pControl, m_items.size());
}

bool Box::AddBorrowedItemAt(Control* pControl, size_t iIndex)
{
    return InsertBorrowedItem(pControl, iIndex);
}

bool Box::IsItemOwned(const Control* pControl) const
{
    if (pControl == nullptr) {
        return false;
    }
    return std::any_of(m_ownedItems.begin(), m_ownedItems.end(),
        [pControl](const std::unique_ptr<Control>& owned) { return owned.get() == pControl; });
}

bool Box::DoAddItemAt(Control* pControl, size_t iIndex)
{
    if (pControl == nullptr) {
        return false;
    }
    if (iIndex > m_items.size()) {
        ASSERT(0);
        return false;
    }
    if (!m_bAutoDestroyChild) {
        return InsertBorrowedItem(pControl, iIndex);
    }
    // Legacy raw AddItem transfers ownership on success only; reject before
    // creating the guard so a failed legacy call leaves pControl with the caller.
    if ((pControl->GetParent() != nullptr) && (pControl->GetParent() != this)) {
        ASSERT(0);
        return false;
    }
    if ((pControl->GetParent() == this) && (GetItemIndex(pControl) != Box::InvalidIndex)) {
        return false;
    }
    return InsertOwnedItem(std::unique_ptr<Control>(pControl), iIndex);
}

bool Box::InsertOwnedItem(std::unique_ptr<Control> pControl, size_t iIndex)
{
    if (!pControl || (iIndex > m_items.size())) {
        return false;
    }
    Control* pRawControl = pControl.get();
    if ((pRawControl->GetParent() != nullptr) && (pRawControl->GetParent() != this)) {
        ASSERT(0);
        return false;
    }
    if ((pRawControl->GetParent() == this) && (GetItemIndex(pRawControl) != Box::InvalidIndex)) {
        return false;
    }
    m_items.insert(m_items.begin() + iIndex, pRawControl);
    try {
        m_ownedItems.push_back(std::move(pControl));
    }
    catch (...) {
        m_items.erase(m_items.begin() + iIndex);
        throw;
    }
    FinalizeAddedItem(pRawControl);
    return true;
}

bool Box::InsertBorrowedItem(Control* pControl, size_t iIndex)
{
    if ((pControl == nullptr) || (iIndex > m_items.size())) {
        return false;
    }
    if ((pControl->GetParent() == this) && (GetItemIndex(pControl) != Box::InvalidIndex)) {
        return false;
    }
    m_items.insert(m_items.begin() + iIndex, pControl);
    try {
        m_borrowedObservers.emplace_back(pControl);
    }
    catch (...) {
        m_items.erase(m_items.begin() + iIndex);
        throw;
    }
    FinalizeAddedItem(pControl);
    return true;
}

void Box::FinalizeAddedItem(Control* pControl)
{
    Window* pWindow = GetWindow();
    if (pWindow != nullptr) {
        pWindow->InitControls(pControl);
    }
    pControl->SetParent(this);

    // Synchronize the Enable and Visible properties
    pControl->SetAncestorEnabled(IsEnabled());
    pControl->SetAncestorVisible(IsVisible());

    // Call the initialization function after being added to the parent container
    pControl->Init();
    if (IsVisible()) {
        Arrange();
    }
}

bool Box::RemoveItem(Control* pControl)
{
    return DoRemoveItem(pControl);
}

bool Box::RemoveItemAt(size_t iIndex)
{
    Control* pControl = GetItemAt(iIndex);
    if (pControl != nullptr) {
        return DoRemoveItem(pControl);
    }
    return false;
}

bool Box::DoRemoveItem(Control* pControl)
{
    if (pControl == nullptr) {
        return false;
    }
    for (auto it = m_items.begin(); it != m_items.end(); ++it) {
        if (*it == pControl) {
            m_items.erase(it);
            auto ownedIt = std::find_if(m_ownedItems.begin(), m_ownedItems.end(),
                [pControl](const std::unique_ptr<Control>& owned) { return owned.get() == pControl; });
            if (ownedIt != m_ownedItems.end()) {
                if (m_bAutoDestroyChild) {
                    std::unique_ptr<Control> owned = std::move(*ownedIt);
                    m_ownedItems.erase(ownedIt);
                    if (owned->HasDestroyEventCallback()) {
                        owned->SendEvent(kEventDestroy);
                    }
                    owned.reset();
                }
                else {
                    // Legacy compatibility: release ownership without deleting.
                    ownedIt->release();
                    m_ownedItems.erase(ownedIt);
                    pControl->SetParent(nullptr);
                }
            }
            else {
                // Borrowed control: unlink without destroying it and clear its back-pointer.
                auto observerIt = std::find_if(m_borrowedObservers.begin(), m_borrowedObservers.end(),
                    [pControl](const ControlPtrT<Control>& observer) { return observer == pControl; });
                if (observerIt != m_borrowedObservers.end()) {
                    m_borrowedObservers.erase(observerIt);
                }
                pControl->SetParent(nullptr);
            }
            Arrange();
            return true;
        }
    }
    return false;
}

void Box::RemoveAllItems()
{
    std::vector<Control*> items;
    items.swap(m_items);
    std::vector<std::unique_ptr<Control>> ownedItems;
    ownedItems.swap(m_ownedItems);
    std::vector<ControlPtrT<Control>> borrowedObservers;
    borrowedObservers.swap(m_borrowedObservers);
    for (Control* pControl : items) {
        if (pControl == nullptr) {
            continue;
        }
        auto ownedIt = std::find_if(ownedItems.begin(), ownedItems.end(),
            [pControl](const std::unique_ptr<Control>& owned) { return owned.get() == pControl; });
        if (ownedIt != ownedItems.end()) {
            if (m_bAutoDestroyChild) {
                std::unique_ptr<Control> owned = std::move(*ownedIt);
                ownedItems.erase(ownedIt);
                if (owned->HasDestroyEventCallback()) {
                    owned->SendEvent(kEventDestroy);
                }
                owned.reset();
            }
            else {
                ownedIt->release();
                ownedItems.erase(ownedIt);
                pControl->SetParent(nullptr);
            }
        }
        else {
            auto observerIt = std::find_if(borrowedObservers.begin(), borrowedObservers.end(),
                [pControl](const ControlPtrT<Control>& observer) { return observer == pControl; });
            if (observerIt != borrowedObservers.end()) {
                borrowedObservers.erase(observerIt);
                pControl->SetParent(nullptr);
            }
        }
    }
    for (std::unique_ptr<Control>& owned : ownedItems) {
        if (m_bAutoDestroyChild) {
            owned.reset();
        }
        else {
            owned.release();
        }
    }
    if (!items.empty()) {
        Arrange();
    }
}

Control* Box::ReleaseItem(Control* pControl)
{
    if (pControl == nullptr) {
        return nullptr;
    }
    if (std::find(m_items.begin(), m_items.end(), pControl) == m_items.end()) {
        //Not one of this container's child controls: nothing to release
        return nullptr;
    }

    // Temporarily move ownership out so the virtual RemoveItem path (which
    // preserves subclass bookkeeping) treats the item as borrowed and does not
    // destroy it.
    std::unique_ptr<Control> detachedOwner;
    auto ownedIt = std::find_if(m_ownedItems.begin(), m_ownedItems.end(),
        [pControl](const std::unique_ptr<Control>& owned) { return owned.get() == pControl; });
    if (ownedIt != m_ownedItems.end()) {
        detachedOwner = std::move(*ownedIt);
        m_ownedItems.erase(ownedIt);
    }
    bool bRemoved = RemoveItem(pControl);
    if (!bRemoved || (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end())) {
        bRemoved = DoRemoveItem(pControl);
    }
    if (!bRemoved || (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end())) {
        if (detachedOwner) {
            m_ownedItems.push_back(std::move(detachedOwner));
        }
        return nullptr;
    }

    //Ownership has been handed over: the control no longer belongs to a container
    pControl->SetParent(nullptr);
    if (detachedOwner) {
        return detachedOwner.release();
    }
    // A borrowed item remains a non-owning borrow; returning the raw pointer
    // tells the caller to detach/reparent it without destroying it.
    return pControl;
}

Layout* Box::ResetLayout(Layout* pNewLayout)
{
    ASSERT(pNewLayout != nullptr);
    if (pNewLayout == nullptr || pNewLayout == GetLayout()) {
        return nullptr;
    }
    std::unique_ptr<Layout> replacement(pNewLayout);
    replacement->SetOwner(this);
    m_pLayout.swap(replacement);
    if (replacement) {
        replacement->SetOwner(nullptr);
    }
    return replacement.release();
}

void Box::FreeLayout(Layout* pLayout)
{
    ASSERT(GetLayout() != pLayout || pLayout == nullptr);
    if (pLayout != GetLayout()) {
        std::unique_ptr<Layout> detached(pLayout);
    }
}

void Box::ClearImageCache()
{
    BaseClass::ClearImageCache();
    for (Control* pControl : m_items) {
        if (pControl != nullptr) {
            pControl->ClearImageCache();
        }
    }
}

uint32_t Box::GetControlFlags() const
{
    return UIFLAG_DEFAULT; // Box does not support TAB focus switching by default
}

void Box::SetDropInId(uint8_t nDropInId)
{
    m_nDropInId = nDropInId;
}

uint8_t Box::GetDropInId() const
{
    return m_nDropInId;
}

void Box::SetDragOutId(uint8_t nDragOutId)
{
    m_nDragOutId = nDragOutId;
}

uint8_t Box::GetDragOutId() const
{
    return m_nDragOutId;
}

} // namespace ui

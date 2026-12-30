#include "dui/Core/Box.h"
#include "dui/Box/ListBox.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Core/Window.h"
#include "dui/Utils/StringUtil.h"
#include <cstdint>
#include <functional>
#include <utility>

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
    m_pLayout(layout ? std::move(layout) : std::make_unique<Layout>()),
    m_bAutoDestroyChild(true),
    m_bMouseChildEnabled(true),
    m_items(),
    m_nDropInId(0),
    m_nDragOutId(0)
{
    ASSERT(m_pLayout != nullptr);
    m_pLayout->SetOwner(this);
}

Control* Box::OwnedIndexTombstone()
{
    return reinterpret_cast<Control*>(static_cast<std::uintptr_t>(1));
}

namespace
{
size_t HashOwnedPointer(const ui::Control* pControl)
{
    std::uintptr_t value = reinterpret_cast<std::uintptr_t>(pControl);
    value ^= value >> 16;
    value *= static_cast<std::uintptr_t>(0x9E3779B1u);
    value ^= value >> 16;
    return static_cast<size_t>(value);
}
}

bool Box::FindOwnedIndex(const Control* pControl, size_t& iIndex, size_t* pEntryPos) const
{
    if (pEntryPos != nullptr) {
        *pEntryPos = static_cast<size_t>(-1);
    }
    if ((pControl == nullptr) || m_ownedItems.empty()) {
        return false;
    }
    if (!m_bOwnedIndexBuilt) {
        if (m_ownedItems.size() <= 8) {
            for (size_t i = 0; i < m_ownedItems.size(); ++i) {
                if ((m_ownedItems[i] != nullptr) && (m_ownedItems[i].get() == pControl)) {
                    iIndex = i;
                    return true;
                }
            }
            return false;
        }
        BuildOwnedIndex();
    }
    if (m_ownedIndex.empty()) {
        return false;
    }
    const size_t nMask = m_ownedIndex.size() - 1;
    size_t nPos = HashOwnedPointer(pControl) & nMask;
    for (size_t nProbe = 0; nProbe < m_ownedIndex.size(); ++nProbe) {
        const OwnedIndexEntry& entry = m_ownedIndex[nPos];
        if (entry.key == nullptr) {
            return false;
        }
        if (entry.key == pControl) {
            iIndex = entry.value;
            if (pEntryPos != nullptr) {
                *pEntryPos = nPos;
            }
            return true;
        }
        nPos = (nPos + 1) & nMask;
    }
    return false;
}

void Box::BuildOwnedIndex() const
{
    size_t nCapacity = 16;
    const size_t nNeeded = (m_ownedItems.size() * 5) / 4 + 1;
    while (nCapacity < nNeeded) {
        nCapacity *= 2;
    }
    m_ownedIndex.assign(nCapacity, OwnedIndexEntry());
    m_ownedFreeSlots.reserve(m_ownedItems.size());
    m_nOwnedIndexCount = 0;
    m_nOwnedIndexUsed = 0;
    m_bOwnedIndexBuilt = true;
    const size_t nMask = nCapacity - 1;
    for (size_t i = 0; i < m_ownedItems.size(); ++i) {
        Control* pKey = m_ownedItems[i].get();
        if (pKey == nullptr) {
            continue;
        }
        size_t nPos = HashOwnedPointer(pKey) & nMask;
        while (m_ownedIndex[nPos].key != nullptr) {
            nPos = (nPos + 1) & nMask;
        }
        m_ownedIndex[nPos].key = pKey;
        m_ownedIndex[nPos].value = i;
        ++m_nOwnedIndexCount;
        ++m_nOwnedIndexUsed;
    }
}

void Box::InsertOwnedIndex(Control* pControl, size_t iIndex) const
{
    if (!m_bOwnedIndexBuilt) {
        return;
    }
    if (m_ownedIndex.empty() ||
        ((m_nOwnedIndexUsed + 1) * 5 >= m_ownedIndex.size() * 4)) {
        const size_t nMinCapacity = 16;
        const size_t nDoubled = m_ownedIndex.empty() ? nMinCapacity : m_ownedIndex.size() * 2;
        RehashOwnedIndex((nDoubled < nMinCapacity) ? nMinCapacity : nDoubled);
    }
    const size_t nMask = m_ownedIndex.size() - 1;
    size_t nPos = HashOwnedPointer(pControl) & nMask;
    size_t nTombstonePos = static_cast<size_t>(-1);
    for (;;) {
        OwnedIndexEntry& entry = m_ownedIndex[nPos];
        if (entry.key == nullptr) {
            const size_t nTarget = (nTombstonePos != static_cast<size_t>(-1)) ? nTombstonePos : nPos;
            if (nTombstonePos == static_cast<size_t>(-1)) {
                ++m_nOwnedIndexUsed;
            }
            m_ownedIndex[nTarget].key = pControl;
            m_ownedIndex[nTarget].value = iIndex;
            ++m_nOwnedIndexCount;
            return;
        }
        if (entry.key == OwnedIndexTombstone()) {
            if (nTombstonePos == static_cast<size_t>(-1)) {
                nTombstonePos = nPos;
            }
        }
        else if (entry.key == pControl) {
            entry.value = iIndex;
            return;
        }
        nPos = (nPos + 1) & nMask;
    }
}

bool Box::EraseOwnedIndex(Control* pControl, size_t nEntryPos) const
{
    if (!m_bOwnedIndexBuilt || (pControl == nullptr) || m_ownedIndex.empty()) {
        return false;
    }
    size_t nPos = nEntryPos;
    if ((nPos >= m_ownedIndex.size()) || (m_ownedIndex[nPos].key != pControl)) {
        const size_t nMask = m_ownedIndex.size() - 1;
        nPos = HashOwnedPointer(pControl) & nMask;
        bool bFound = false;
        for (size_t nProbe = 0; nProbe < m_ownedIndex.size(); ++nProbe) {
            const OwnedIndexEntry& entry = m_ownedIndex[nPos];
            if (entry.key == nullptr) {
                return false;
            }
            if (entry.key == pControl) {
                bFound = true;
                break;
            }
            nPos = (nPos + 1) & nMask;
        }
        if (!bFound) {
            return false;
        }
    }
    m_ownedIndex[nPos].key = OwnedIndexTombstone();
    m_ownedIndex[nPos].value = 0;
    if (m_nOwnedIndexCount > 0) {
        --m_nOwnedIndexCount;
    }
    return true;
}

void Box::RehashOwnedIndex(size_t nCapacity) const
{
    size_t nTargetCapacity = 16;
    while (nTargetCapacity < nCapacity) {
        nTargetCapacity *= 2;
    }
    std::vector<OwnedIndexEntry> newIndex(nTargetCapacity);
    std::swap(m_ownedIndex, newIndex);
    // Reinsert every live entry into the new table.
    std::vector<OwnedIndexEntry> oldEntries = std::move(newIndex);
    m_nOwnedIndexCount = 0;
    m_nOwnedIndexUsed = 0;
    const size_t nMask = m_ownedIndex.size() - 1;
    for (const OwnedIndexEntry& oldEntry : oldEntries) {
        if ((oldEntry.key == nullptr) || (oldEntry.key == OwnedIndexTombstone())) {
            continue;
        }
        size_t nPos = HashOwnedPointer(oldEntry.key) & nMask;
        while (m_ownedIndex[nPos].key != nullptr) {
            nPos = (nPos + 1) & nMask;
        }
        m_ownedIndex[nPos].key = oldEntry.key;
        m_ownedIndex[nPos].value = oldEntry.value;
        ++m_nOwnedIndexCount;
        ++m_nOwnedIndexUsed;
    }
}

void Box::ClearOwnedIndex() const
{
    m_ownedFreeSlots.clear();
    m_ownedIndex.clear();
    m_nOwnedIndexCount = 0;
    m_nOwnedIndexUsed = 0;
    m_bOwnedIndexBuilt = false;
}

std::unique_ptr<Control> Box::DetachOwnedSlot(size_t iIndex, Control* pControl, size_t nEntryPos)
{
    std::unique_ptr<Control> owned;
    if ((iIndex >= m_ownedItems.size()) || (m_ownedItems[iIndex] == nullptr)) {
        return owned;
    }
    const bool bIndexBuilt = m_bOwnedIndexBuilt;
    if (bIndexBuilt) {
        EraseOwnedIndex(pControl, nEntryPos);
    }
    owned = std::move(m_ownedItems[iIndex]);
    m_ownedFreeSlots.push_back(iIndex);
    return owned;
}

void Box::AppendOwnedSlot(std::unique_ptr<Control> pControl)
{
    Control* pRawControl = pControl.get();
    size_t nSlot = 0;
    if (!m_ownedFreeSlots.empty()) {
        nSlot = m_ownedFreeSlots.back();
        m_ownedFreeSlots.pop_back();
        m_ownedItems[nSlot] = std::move(pControl);
    }
    else {
        nSlot = m_ownedItems.size();
        m_ownedItems.push_back(std::move(pControl));
    }
    if (m_bOwnedIndexBuilt) {
        InsertOwnedIndex(pRawControl, nSlot);
    }
}

Box::~Box()
{
    // Fast path for the common owned-only case in insertion order: avoid hash
    // bookkeeping during teardown while preserving child destruction order.
    if (m_borrowedObservers.empty() && (m_items.size() == m_ownedItems.size())) {
        bool bSameOrder = true;
        for (size_t i = 0; i < m_items.size(); ++i) {
            if (m_items[i] != m_ownedItems[i].get()) {
                bSameOrder = false;
                break;
            }
        }
        if (bSameOrder) {
            for (std::unique_ptr<Control>& owned : m_ownedItems) {
                if (owned != nullptr) {
                    owned->SetParent(nullptr);
                }
            }
            // Entries in m_ownedItems are explicit owners regardless of the
            // legacy auto-destroy switch, which only affects raw AddItem adoption.
            m_ownedItems.clear();
            ClearOwnedIndex();
            m_items.clear();
            return;
        }
    }

    // Borrowed children outlive the borrower; clear their back-pointer only if
    // the checked observer still proves the child is alive.
    for (ControlPtrT<Control>& observer : m_borrowedObservers) {
        Control* pControl = observer.get();
        if (pControl != nullptr) {
            pControl->SetParent(nullptr);
        }
    }
    m_borrowedObservers.clear();

    // Explicitly owned children are always destroyed; the legacy auto-destroy
    // flag only decides whether raw AddItem adopts or borrows on insertion.
    for (Control* pControl : m_items) {
        size_t iSlot = 0;
        if ((pControl != nullptr) && FindOwnedIndex(pControl, iSlot) &&
            (iSlot < m_ownedItems.size()) && (m_ownedItems[iSlot] != nullptr)) {
            m_ownedItems[iSlot]->SetParent(nullptr);
        }
    }
    // Destroy in ordered child order while detaching from the index.
    for (Control* pControl : m_items) {
        size_t iSlot = 0;
        size_t nEntryPos = static_cast<size_t>(-1);
        if ((pControl != nullptr) && FindOwnedIndex(pControl, iSlot, &nEntryPos)) {
            std::unique_ptr<Control> owned = DetachOwnedSlot(iSlot, pControl, nEntryPos);
            owned.reset();
        }
    }
    for (std::unique_ptr<Control>& owned : m_ownedItems) {
        if (owned != nullptr) {
            owned->SetParent(nullptr);
            owned.reset();
        }
    }
    m_ownedItems.clear();
    ClearOwnedIndex();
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
    size_t iIndex = 0;
    return FindOwnedIndex(pControl, iIndex);
}

bool Box::AdoptItemAt(Control* pControl, size_t iIndex)
{
    if ((pControl == nullptr) || (iIndex > m_items.size())) {
        return false;
    }
    if ((pControl->GetParent() != nullptr) && (pControl->GetParent() != this)) {
        ASSERT(0);
        return false;
    }
    if (GetItemIndex(pControl) != Box::InvalidIndex) {
        return false;
    }
    size_t nExistingSlot = 0;
    if (FindOwnedIndex(pControl, nExistingSlot)) {
        return false;
    }
    m_items.insert(m_items.begin() + iIndex, pControl);
    bool bPoppedFreeSlot = false;
    bool bAppendedSlot = false;
    size_t nSlot = 0;
    try {
        if (!m_ownedFreeSlots.empty()) {
            nSlot = m_ownedFreeSlots.back();
            m_ownedFreeSlots.pop_back();
            bPoppedFreeSlot = true;
        }
        else {
            nSlot = m_ownedItems.size();
            m_ownedItems.push_back(nullptr);
            bAppendedSlot = true;
        }
        if (m_bOwnedIndexBuilt) {
            InsertOwnedIndex(pControl, nSlot);
        }
    }
    catch (...) {
        if (bAppendedSlot) {
            m_ownedItems.pop_back();
        }
        else if (bPoppedFreeSlot) {
            m_ownedFreeSlots.push_back(nSlot);
        }
        m_items.erase(m_items.begin() + iIndex);
        throw;
    }
    m_ownedItems[nSlot].reset(pControl);
    FinalizeAddedItem(pControl);
    return true;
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
        AppendOwnedSlot(std::move(pControl));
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
    if ((pControl->GetParent() != nullptr) && (pControl->GetParent() != this)) {
        ASSERT(0);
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

void Box::InvalidateBorrowedChild(Control* pControl)
{
    GlobalManager::Instance().AssertUIThread();
    if (pControl == nullptr) {
        return;
    }
    pControl->SetParent(nullptr);
    auto observerIt = std::find_if(m_borrowedObservers.begin(), m_borrowedObservers.end(),
        [pControl](const ControlPtrT<Control>& observer) { return observer.get() == pControl; });
    if (observerIt == m_borrowedObservers.end()) {
        // Owned children are detached before destruction, and a bulk removal
        // may already have moved this borrow into a local teardown list.
        return;
    }
    m_borrowedObservers.erase(observerIt);

    auto itemIt = std::find(m_items.begin(), m_items.end(), pControl);
    if (itemIt == m_items.end()) {
        return;
    }
    const size_t iIndex = static_cast<size_t>(itemIt - m_items.begin());
    m_items.erase(itemIt);

    // The item is already gone from the ordered list and owner index, so
    // ListBox index/selection bookkeeping can be updated consistently.
    if (ListBox* pListBox = dynamic_cast<ListBox*>(this)) {
        pListBox->OnBorrowedItemDestroyed(iIndex);
    }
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
            size_t iSlot = 0;
            size_t nEntryPos = static_cast<size_t>(-1);
            if (FindOwnedIndex(pControl, iSlot, &nEntryPos)) {
                std::unique_ptr<Control> owned = std::move(m_ownedItems[iSlot]);
                if (m_bOwnedIndexBuilt && (nEntryPos < m_ownedIndex.size()) &&
                    (m_ownedIndex[nEntryPos].key == pControl)) {
                    m_ownedIndex[nEntryPos].key = OwnedIndexTombstone();
                    m_ownedIndex[nEntryPos].value = 0;
                    if (m_nOwnedIndexCount > 0) {
                        --m_nOwnedIndexCount;
                    }
                }
                m_ownedFreeSlots.push_back(iSlot);
                // Explicitly owned children are always destroyed on removal;
                // use DetachOwnedItem/ReleaseItem for an explicit transfer.
                if (owned != nullptr) {
                    owned->SetParent(nullptr);
                    if (owned->HasDestroyEventCallback()) {
                        owned->SendEvent(kEventDestroy);
                    }
                }
                owned.reset();
            }
            else {
                // Borrowed control: unlink without destroying it and clear its back-pointer.
                auto observerIt = std::find_if(m_borrowedObservers.begin(), m_borrowedObservers.end(),
                    [pControl](const ControlPtrT<Control>& observer) { return observer == pControl; });
                if (observerIt != m_borrowedObservers.end()) {
                    Control* pBorrowed = observerIt->get();
                    m_borrowedObservers.erase(observerIt);
                    if (pBorrowed != nullptr) {
                        pBorrowed->SetParent(nullptr);
                    }
                }
                else {
                    pControl->SetParent(nullptr);
                }
            }
            Arrange();
            return true;
        }
    }
    return false;
}

void Box::RemoveAllItems()
{
    if (m_items.empty() && m_ownedItems.empty() && m_borrowedObservers.empty()) {
        return;
    }

    // Fast path for owned-only children in matching order: no per-child index
    // lookups or hash updates are needed for bulk removal.
    if (m_borrowedObservers.empty() && (m_items.size() == m_ownedItems.size())) {
        bool bSameOrder = true;
        for (size_t i = 0; i < m_items.size(); ++i) {
            if (m_items[i] != m_ownedItems[i].get()) {
                bSameOrder = false;
                break;
            }
        }
        if (bSameOrder) {
            // Detach the container's ordered view and index before destruction so
            // destroy callbacks observe an empty container and cannot see items
            // whose owners were already released.
            const bool bHadItems = !m_items.empty();
            std::vector<std::unique_ptr<Control>> ownedItems;
            ownedItems.swap(m_ownedItems);
            m_items.clear();
            ClearOwnedIndex();
            // Explicit owners are always destroyed; legacy raw AddItem under
            // SetAutoDestroyChild(false) lives in m_borrowedObservers instead.
            for (std::unique_ptr<Control>& owned : ownedItems) {
                if (owned != nullptr) {
                    owned->SetParent(nullptr);
                    if (owned->HasDestroyEventCallback()) {
                        owned->SendEvent(kEventDestroy);
                    }
                    owned.reset();
                }
            }
            if (bHadItems) {
                Arrange();
            }
            return;
        }
    }

    std::vector<Control*> items;
    items.swap(m_items);
    std::vector<ControlPtrT<Control>> borrowedObservers;
    borrowedObservers.swap(m_borrowedObservers);

    // Resolve the owner for each ordered item before detaching the pool so the
    // container is completely empty before any destroy callback runs. This
    // keeps callbacks seeing a consistent state and preserves children added
    // reentrantly by a callback.
    constexpr size_t nInvalidSlot = static_cast<size_t>(-1);
    std::vector<size_t> ownedSlots(items.size(), nInvalidSlot);
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i] == nullptr) {
            continue;
        }
        size_t iSlot = 0;
        if (FindOwnedIndex(items[i], iSlot)) {
            ownedSlots[i] = iSlot;
        }
    }
    std::vector<std::unique_ptr<Control>> ownedPool;
    ownedPool.swap(m_ownedItems);
    ClearOwnedIndex();

    for (size_t i = 0; i < items.size(); ++i) {
        Control* pControl = items[i];
        if (pControl == nullptr) {
            continue;
        }
        const size_t iSlot = ownedSlots[i];
        if ((iSlot != nInvalidSlot) && (iSlot < ownedPool.size()) &&
            (ownedPool[iSlot] != nullptr) && (ownedPool[iSlot].get() == pControl)) {
            std::unique_ptr<Control> owned = std::move(ownedPool[iSlot]);
            owned->SetParent(nullptr);
            if (owned->HasDestroyEventCallback()) {
                owned->SendEvent(kEventDestroy);
            }
            owned.reset();
            continue;
        }
        // Borrowed control: match its checked observer so an already-expired
        // legacy borrow is never dereferenced.
        auto observerIt = std::find_if(borrowedObservers.begin(), borrowedObservers.end(),
            [pControl](const ControlPtrT<Control>& observer) { return observer == pControl; });
        if (observerIt != borrowedObservers.end()) {
            Control* pBorrowed = observerIt->get();
            borrowedObservers.erase(observerIt);
            if (pBorrowed != nullptr) {
                pBorrowed->SetParent(nullptr);
            }
        }
    }
    for (std::unique_ptr<Control>& owned : ownedPool) {
        if (owned != nullptr) {
            owned->SetParent(nullptr);
            owned.reset();
        }
    }
    if (!items.empty()) {
        Arrange();
    }
}

std::unique_ptr<Control> Box::DetachOwnedItem(Control* pControl)
{
    if (pControl == nullptr) {
        return nullptr;
    }
    if (std::find(m_items.begin(), m_items.end(), pControl) == m_items.end()) {
        //Not one of this container's child controls: nothing to release
        return nullptr;
    }

    size_t iSlot = 0;
    size_t nEntryPos = static_cast<size_t>(-1);
    if (!FindOwnedIndex(pControl, iSlot, &nEntryPos)) {
        // Borrowed children are owned elsewhere; never convert a borrow into owner.
        return nullptr;
    }

    // Temporarily move ownership out so the virtual RemoveItem path (which
    // preserves subclass bookkeeping) treats the item as borrowed and does not
    // destroy it.
    std::unique_ptr<Control> detachedOwner = DetachOwnedSlot(iSlot, pControl, nEntryPos);
    if (!detachedOwner) {
        return nullptr;
    }
    RemoveItem(pControl);
    if (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end()) {
        DoRemoveItem(pControl);
    }
    if (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end()) {
        try {
            AppendOwnedSlot(std::move(detachedOwner));
        }
        catch (...) {
            // Reattachment bookkeeping failed; avoid leaking the detached owner.
            detachedOwner.reset();
            throw;
        }
        return nullptr;
    }

    //Ownership has been handed over: the control no longer belongs to a container
    pControl->SetParent(nullptr);
    return detachedOwner;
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

    size_t iSlot = 0;
    size_t nEntryPos = static_cast<size_t>(-1);
    if (FindOwnedIndex(pControl, iSlot, &nEntryPos)) {
        return DetachOwnedItem(pControl).release();
    }

    // Legacy borrowed-item path: unlink without taking ownership.
    RemoveItem(pControl);
    if (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end()) {
        DoRemoveItem(pControl);
    }
    if (std::find(m_items.begin(), m_items.end(), pControl) != m_items.end()) {
        return nullptr;
    }
    pControl->SetParent(nullptr);
    // A borrowed item remains a non-owning borrow; returning the raw pointer
    // tells the caller to detach/reparent it without destroying it.
    return pControl;
}

std::unique_ptr<Layout> Box::ResetLayoutOwned(std::unique_ptr<Layout> pNewLayout)
{
    if (!pNewLayout) {
        return nullptr;
    }
    if (pNewLayout.get() == GetLayout()) {
        // The box already owns this layout; never create a second owner.
        ASSERT(!"Box::ResetLayoutOwned rejects the currently attached layout");
        pNewLayout.release();
        return nullptr;
    }
    pNewLayout->SetOwner(this);
    if (m_pLayout) {
        m_pLayout->SetOwner(nullptr);
    }
    return std::exchange(m_pLayout, std::move(pNewLayout));
}

Layout* Box::ResetLayout(Layout* pNewLayout)
{
    ASSERT(pNewLayout != nullptr);
    if (pNewLayout == nullptr || pNewLayout == GetLayout()) {
        return nullptr;
    }
    return ResetLayoutOwned(std::unique_ptr<Layout>(pNewLayout)).release();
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

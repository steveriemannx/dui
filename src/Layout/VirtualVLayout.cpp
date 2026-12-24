#include "dui/Layout/VirtualVLayout.h"
#include "dui/Box/VirtualListBox.h"
#include "dui/Utils/AttributeUtil.h"

namespace ui 
{

VirtualVLayout::VirtualVLayout():
    m_bAutoCalcItemWidth(false)
{
    // Center-aligned by default
    SetChildHAlignType(HorAlignType::kAlignCenter);
}

bool VirtualVLayout::SetAttribute(const std::string& strName, const std::string& strValue, const DpiManager& dpiManager)
{
    bool hasAttribute = true;
    if ((strName == "item_size") || (strName == "itemsize")) {
        UiSize szItem;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szItem);
        dpiManager.ScaleSize(szItem);
        SetItemSize(szItem);
    }
    else if (strName == "auto_calc_item_size") {
        SetAutoCalcItemWidth(strValue == "true");
    }
    else {
        hasAttribute = BaseClass::SetAttribute(strName, strValue, dpiManager);
    }
    return hasAttribute;
}

VirtualListBox* VirtualVLayout::GetOwnerBox() const
{
    VirtualListBox* pList = dynamic_cast<VirtualListBox*>(GetOwner());
    ASSERT(pList != nullptr);
    return pList;
}

UiSize64 VirtualVLayout::ArrangeChildren(const std::vector<ui::Control*>& items, ui::UiRect rc, bool bEstimateOnly)
{
    VirtualListBox* pList = dynamic_cast<VirtualListBox*>(GetOwner());
    if ((pList == nullptr) || !pList->HasDataProvider()) {
        // If no data provider is set, fall back to the base class functionality
        return BaseClass::ArrangeChildren(items, rc, bEstimateOnly);
    }
    DeflatePadding(rc);
    if (IsAutoCalcItemWidth()) {
        // Auto-calculate the child item width: 1 column fills the entire width
        UiSize szNewItemSize = GetItemSize();
        szNewItemSize.cx = rc.Width();
        SetItemSize(szNewItemSize, false);
    }
    int64_t nTotalHeight = GetElementsHeight(rc, Box::InvalidIndex);
    UiSize64 sz(rc.Width(), rc.Height());
    sz.cx = std::max((int64_t)GetItemSize().cx, sz.cx);// support horizontal scroll bar
    sz.cy = std::max(nTotalHeight, sz.cy);
    if (!bEstimateOnly) {
        LazyArrangeChild(rc);
    }    
    return sz;
}

UiSize64 VirtualVLayout::EstimateLayoutSize(const std::vector<Control*>& items, ui::UiSize szAvailable)
{
    // When estimating the control size (mainly for the case where the width/height is "auto"), only estimate the container's own size, not including the list data size
    // Because the virtual table data can be large, it is not suitable for estimating the size of "auto" controls
    VirtualListBox* pList = dynamic_cast<VirtualListBox*>(GetOwner());
    if ((pList == nullptr) || !pList->HasDataProvider()) {
        // If no data provider is set, fall back to the base class functionality
        return BaseClass::EstimateLayoutSize(items, szAvailable);
    }
    szAvailable.Validate();
    UiPadding rcPadding;
    if (GetOwner() != nullptr) {
        rcPadding = GetOwner()->GetPadding();
    }
    UiSize szAvailableLocal = szAvailable;
    szAvailableLocal.cx -= (rcPadding.left + rcPadding.right);
    szAvailableLocal.cy -= (rcPadding.top + rcPadding.bottom);
    szAvailableLocal.Validate();

    if (IsAutoCalcItemWidth()) {
        // Fixed columns are set, and auto-calculation of the child item width is enabled
        UiSize szNewItemSize = GetItemSize();
        szNewItemSize.cx = szAvailableLocal.cx;
        SetItemSize(szNewItemSize, false);
    }

    UiEstSize estSize;
    if (GetOwner() != nullptr) {
        estSize = GetOwner()->Control::EstimateSize(szAvailableLocal);
    }
    int32_t nTotalWidth = estSize.cx.GetInt32();
    int32_t nTotalHeight = estSize.cy.GetInt32();
    if (estSize.cx.IsStretch()) {
        nTotalWidth = CalcStretchValue(estSize.cx, szAvailableLocal.cx);
        if (nTotalWidth > 0) {
            nTotalWidth += (rcPadding.left + rcPadding.right);
        }
    }
    if (estSize.cy.IsStretch()) {
        nTotalHeight = CalcStretchValue(estSize.cy, szAvailableLocal.cy);
        if (nTotalHeight > 0) {
            nTotalHeight += (rcPadding.top + rcPadding.bottom);
        }
    }
    if (nTotalWidth == 0) {
        UiSize szItem = GetItemSize();
        if (szItem.cx > 0) {
            nTotalWidth = szItem.cx + (rcPadding.left + rcPadding.right);
        }
    }
    if (nTotalHeight == 0) {
        UiSize szItem = GetItemSize();
        if (szItem.cy > 0) {
            nTotalHeight = szItem.cy + (rcPadding.top + rcPadding.bottom);
        }
    }
    nTotalWidth = std::max(nTotalWidth, 0);
    nTotalHeight = std::max(nTotalHeight, 0);
    return UiSize64(nTotalWidth, nTotalHeight);
}

void VirtualVLayout::ChangeDpiScale(const DpiManager& dpiManager, uint32_t nOldDpiScale)
{
    UiSize szItem = GetItemSize();
    szItem = dpiManager.GetScaleSize(szItem, nOldDpiScale);
    SetItemSize(szItem);
    BaseClass::ChangeDpiScale(dpiManager, nOldDpiScale);
}

void VirtualVLayout::SetItemSize(UiSize szItem, bool bArrange)
{
    szItem.cx = std::max(szItem.cx, 0);
    szItem.cy = std::max(szItem.cy, 0);
    ASSERT((szItem.cx > 0) && (szItem.cy > 0));
    if ((m_szItem.cx != szItem.cx) || (m_szItem.cy != szItem.cy)) {
        m_szItem = szItem;
        if (bArrange && (GetOwner() != nullptr)) {
            GetOwner()->Arrange();
        }
    }
}

const UiSize& VirtualVLayout::GetItemSize() const
{
    return m_szItem;
}

void VirtualVLayout::SetAutoCalcItemWidth(bool bAutoCalcItemWidth)
{
    if (m_bAutoCalcItemWidth != bAutoCalcItemWidth) {
        m_bAutoCalcItemWidth = bAutoCalcItemWidth;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool VirtualVLayout::IsAutoCalcItemWidth() const
{
    return m_bAutoCalcItemWidth;
}

int64_t VirtualVLayout::GetElementsHeight(UiRect /*rc*/, size_t nCount) const
{
    UiSize szItem = GetItemSize();
    ASSERT((szItem.cx > 0) || (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return 0;
    }
    if (nCount <= 1) {
        return (int64_t)szItem.cy + GetChildMarginY();
    }
    if (!Box::IsValidItemIndex(nCount)) {
        VirtualListBox* pList = GetOwnerBox();
        ASSERT(pList != nullptr);
        if (pList != nullptr) {
            nCount = pList->GetElementCount();
        }
    }
    if (!Box::IsValidItemIndex(nCount)) {
        ASSERT(0);
        return (int64_t)szItem.cy + GetChildMarginY();
    }
    if (nCount == 0) {
        //没有数据项时，总高度为0（避免下面计算出现负数）
        return 0;
    }

    int64_t rows = nCount;
    int64_t iChildMargin = 0;
    if (GetChildMarginY() > 0) {
        iChildMargin = GetChildMarginY();
    }
    int64_t childMarginTotal = ((int64_t)nCount - 1) * iChildMargin;
    return szItem.cy * rows + childMarginTotal;
}

void VirtualVLayout::LazyArrangeChild(UiRect rc) const
{
    UiSize szItem = GetItemSize();
    ASSERT((szItem.cx > 0) && (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return;
    }
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return;
    }
    if (!pOwnerBox->HasDataProvider()) {
        return;
    }

    // The left starting position of child items
    int32_t iPosLeft = rc.left;

    // Determine the alignment
    if (szItem.cx < rc.Width()) {
        HorAlignType hAlign = GetChildHAlignType();
        if (hAlign == HorAlignType::kAlignCenter) {
            iPosLeft = rc.CenterX() - szItem.cx / 2;
        }
        else if (hAlign == HorAlignType::kAlignRight) {
            iPosLeft = rc.right - szItem.cx;
        }
    }

    // The Y-axis offset must be preserved to avoid deviations when the interface is refreshed after the scroll position changes
    int32_t yOffset = 0;
    int64_t itemHeight = GetElementsHeight(rc, 1);
    if (itemHeight > 0) {
        yOffset = TruncateToInt32(pOwnerBox->GetScrollPos().cy % itemHeight);
    }

    // The top starting position of child items
    int32_t iPosTop = rc.top - yOffset;

    // Set the virtual offset; otherwise, when the data volume is large, the height of the 32-bit rect rc may overflow and require a 64-bit integer
    pOwnerBox->SetScrollVirtualOffsetY(pOwnerBox->GetScrollPos().cy);

    // The top-left corner coordinates of the control
    ui::UiPoint ptTile(iPosLeft, iPosTop);

    VirtualListBox::RefreshDataList refreshDataList;
    VirtualListBox::RefreshData refreshData;
    // Top index
    size_t nTopIndex = GetTopElementIndex(rc);
    size_t iCount = 0;
    size_t nItemCount = pOwnerBox->m_items.size();
    refreshDataList.reserve(nItemCount);
    for (size_t nItemIndex = 0; nItemIndex < nItemCount; ++nItemIndex) {
        Control* pControl = pOwnerBox->m_items[nItemIndex];
        if (pControl == nullptr) {
            continue;
        }
        // Determine size
        ui::UiRect rcTile(ptTile.x, ptTile.y, ptTile.x + szItem.cx, ptTile.y + szItem.cy);
        pControl->SetPos(rcTile);

        // Fill data
        size_t nElementIndex = nTopIndex + iCount;
        if (nElementIndex < pOwnerBox->GetElementCount()) {
            if (!pControl->IsVisible()) {
                pControl->SetVisible(true);
            }
            pOwnerBox->FillElementData(pControl, nElementIndex);
            refreshData.nItemIndex = nItemIndex;
            refreshData.pControl = pControl;
            refreshData.nElementIndex = nElementIndex;
            refreshDataList.push_back(refreshData);
        }
        else {
            if (pControl->IsVisible()) {
                pControl->SetVisible(false);
            }
            // Need to clear the ElementIndex
            IListBoxItem* pListBoxItem = dynamic_cast<IListBoxItem*>(pControl);
            if (pListBoxItem != nullptr) {
                pListBoxItem->SetElementIndex(Box::InvalidIndex);
            }
        }
        ++iCount;

        // Move to the next row
        ptTile.x = iPosLeft;
        ptTile.y += szItem.cy + GetChildMarginY();
    }
    if (!refreshDataList.empty()) {
        pOwnerBox->OnRefreshElements(refreshDataList);
        pOwnerBox->OnFilledElements(refreshDataList);
    }
}

size_t VirtualVLayout::AjustMaxItem(UiRect rc) const
{
    UiSize szItem = GetItemSize();
    ASSERT((szItem.cx > 0) || (szItem.cy > 0));
    if ((szItem.cx <= 0) || (szItem.cy <= 0)) {
        return 0;
    }
    if (rc.IsEmpty()) {
        return 0;
    }
    int32_t nRows = rc.Height() / (szItem.cy + GetChildMarginY() / 2);
    // Verify and correct
    if (nRows > 1) {
        int32_t calcHeight = nRows * szItem.cy + (nRows - 1) * GetChildMarginY();
        if (calcHeight < rc.Height()) {
            nRows += 1;
        }
    }
    // Add 1 extra row to ensure the real controls fill the entire displayable area
    nRows += 1;
    return nRows;
}

size_t VirtualVLayout::GetTopElementIndex(UiRect rc) const
{
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return 0;
    }
    int64_t nPos = pOwnerBox->GetScrollPos().cy;
    if (nPos < 0) {
        nPos = 0;
    }
    int64_t nHeight = GetElementsHeight(rc, 1);
    ASSERT(nHeight >= 0);
    if (nHeight <= 0) {
        return 0;
    }
    int64_t iIndex = nPos / nHeight;
    return static_cast<size_t>(iIndex);
}

bool VirtualVLayout::IsElementDisplay(UiRect rc, size_t iIndex) const
{
    if (!Box::IsValidItemIndex(iIndex)) {
        return false;
    }
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return false;
    }

    int64_t nScrollPos = pOwnerBox->GetScrollPos().cy;
    int64_t nElementPos = GetElementsHeight(rc, iIndex + 1);
    int64_t nElementHeight = GetElementsHeight(rc, 1);
    if ((nElementPos - nElementHeight) > nScrollPos) { // the top position of the rect
        int64_t nBoxHeight = pOwnerBox->GetHeight();
        if (nElementPos <= (nScrollPos + nBoxHeight)) {// the bottom position of the rect
            return true;
        }
    }
    return false;
}

bool VirtualVLayout::NeedReArrange() const
{
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return false;
    }
    if (!pOwnerBox->HasDataProvider()) {
        return false;
    }
    size_t nCount = pOwnerBox->GetItemCount();
    if (nCount == 0) {
        return false;
    }

    if (pOwnerBox->GetElementCount() <= nCount) {
        return false;
    }

    ui::UiRect rcThis = pOwnerBox->GetPos();
    if (rcThis.IsEmpty()) {
        return false;
    }

    int64_t nScrollPosY = pOwnerBox->GetScrollPos().cy;
    int64_t nVirtualOffsetY = pOwnerBox->GetScrollVirtualOffset().cy;
    return nVirtualOffsetY != nScrollPosY;
}

void VirtualVLayout::GetDisplayElements(UiRect rc, std::vector<size_t>& collection) const
{
    collection.clear();
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return;
    }

    if (pOwnerBox->GetItemCount() == 0) {
        return;
    }

    int64_t nEleHeight = GetElementsHeight(rc, 1);
    if (nEleHeight <= 0) {
        return;
    }

    size_t min = (size_t)(pOwnerBox->GetScrollPos().cy / nEleHeight);
    size_t max = min + (size_t)(rc.Height() / nEleHeight);

    size_t nCount = pOwnerBox->GetElementCount();
    if (nCount > 0) {
        if (max >= nCount) {
            max = nCount - 1;
        }
    }
    else {
        return;
    }

    for (size_t i = min; i <= max; ++i) {
        collection.push_back(i);
    }
}

void VirtualVLayout::EnsureVisible(UiRect rc, size_t iIndex, bool bToTop) const
{
    VirtualListBox* pOwnerBox = GetOwnerBox();
    if (pOwnerBox == nullptr) {
        return;
    }
    if (!Box::IsValidItemIndex(iIndex) || iIndex >= pOwnerBox->GetElementCount()) {
        return;
    }
    if (pOwnerBox->GetVScrollBar() == nullptr) {
        return;
    }
    int64_t nPos = pOwnerBox->GetScrollPos().cy;
    int64_t elementHeight = GetElementsHeight(rc, 1);
    if (elementHeight <= 0) {
        return;
    }
    int64_t nTopIndex = 0;
    if (elementHeight > 0) {
        nTopIndex = (nPos / elementHeight);
    }
    int64_t nNewPos = 0;

    if (bToTop) {
        //把目标项滚动到最上方：与"向上"分支一致，需按 iIndex+1 计算边界
        nNewPos = GetElementsHeight(rc, iIndex + 1);
        if (nNewPos >= elementHeight) {
            nNewPos -= elementHeight;
        }
    }
    else {
        if (IsElementDisplay(rc, iIndex)) {
            return;
        }

        if ((int64_t)iIndex > nTopIndex) {
            // Scroll down
            int64_t height = GetElementsHeight(rc, iIndex + 1);
            nNewPos = height - pOwnerBox->GetRect().Height();
        }
        else {
            // Scroll up
            nNewPos = GetElementsHeight(rc, iIndex + 1);
            if (nNewPos >= elementHeight) {
                nNewPos -= elementHeight;
            }
        }
    }
    if (nNewPos < 0) {
        nNewPos = 0;
    }
    if (nNewPos > pOwnerBox->GetVScrollBar()->GetScrollRange()) {
        nNewPos = pOwnerBox->GetVScrollBar()->GetScrollRange();
    }
    ui::UiSize64 sz(0, nNewPos);
    pOwnerBox->SetScrollPos(sz);
}
} // namespace ui

#include "dui/Layout/VFlowLayout.h"
#include "dui/Box/ScrollBox.h"
#include <unordered_map>

namespace ui 
{

namespace
{
/** Parse the justify attribute value
*/
bool ParseJustify(const std::string& strValue, VFlowLayout::JustifyContent& justifyContent)
{
    if ((strValue == "none") || (strValue == "not-set") || (strValue == "not_set")) {
        //Reset to unset, restoring the original child_valign behavior
        justifyContent = VFlowLayout::JustifyContent::kNotSet;
    }
    else if (strValue == "start") {
        justifyContent = VFlowLayout::JustifyContent::kStart;
    }
    else if (strValue == "center") {
        justifyContent = VFlowLayout::JustifyContent::kCenter;
    }
    else if (strValue == "end") {
        justifyContent = VFlowLayout::JustifyContent::kEnd;
    }
    else if ((strValue == "space-between") || (strValue == "space_between") || (strValue == "spacebetween")) {
        justifyContent = VFlowLayout::JustifyContent::kSpaceBetween;
    }
    else if ((strValue == "space-around") || (strValue == "space_around") || (strValue == "spacearound")) {
        justifyContent = VFlowLayout::JustifyContent::kSpaceAround;
    }
    else if ((strValue == "space-evenly") || (strValue == "space_evenly") || (strValue == "spaceevenly")) {
        justifyContent = VFlowLayout::JustifyContent::kSpaceEvenly;
    }
    else {
        return false;
    }
    return true;
}

/** Calculate the distribution offset of remaining main-axis space (returned vector length = nCount, unit: pixels)
*/
std::vector<int32_t> CalcJustifyOffsets(size_t nCount, int32_t nExtra, VFlowLayout::JustifyContent justifyContent)
{
    std::vector<int32_t> offsets(nCount, 0);
    if ((nCount == 0) || (nExtra <= 0)) {
        return offsets;
    }
    switch (justifyContent) {
    case VFlowLayout::JustifyContent::kCenter:
        for (int32_t& nOffset : offsets) {
            nOffset = nExtra / 2;
        }
        break;
    case VFlowLayout::JustifyContent::kEnd:
        for (int32_t& nOffset : offsets) {
            nOffset = nExtra;
        }
        break;
    case VFlowLayout::JustifyContent::kSpaceBetween:
        if (nCount > 1) {
            const int64_t nDivisor = (int64_t)(nCount - 1);
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                offsets[nIndex] = (int32_t)((int64_t)nExtra * (int64_t)nIndex / nDivisor);
            }
        }
        break;
    case VFlowLayout::JustifyContent::kSpaceAround:
        //Each item occupies half the spacing on each side: before item i there are (2i + 1) half-spacings
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            offsets[nIndex] = (int32_t)((int64_t)nExtra * (int64_t)(2 * nIndex + 1) / (int64_t)(2 * nCount));
        }
        break;
    case VFlowLayout::JustifyContent::kSpaceEvenly:
        //Gaps at the ends and between adjacent items are equal: before item i there are (i + 1) spacings
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            offsets[nIndex] = (int32_t)((int64_t)nExtra * (int64_t)(nIndex + 1) / (int64_t)(nCount + 1));
        }
        break;
    default:
        break;
    }
    return offsets;
}
} // namespace

VFlowLayout::VFlowLayout() :
    m_justifyContent(JustifyContent::kNotSet)
{
    //Default alignment: top
    SetChildVAlignType(VerAlignType::kAlignTop);
}

void VFlowLayout::SetJustifyContent(JustifyContent justifyContent)
{
    if (m_justifyContent != justifyContent) {
        m_justifyContent = justifyContent;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool VFlowLayout::SetAttribute(const std::string& strName, const std::string& strValue, const DpiManager& dpiManager)
{
    if ((strName == "justify") || (strName == "justify_content")) {
        JustifyContent justifyContent = JustifyContent::kNotSet;
        if (!ParseJustify(strValue, justifyContent)) {
            ASSERT(0);
            return false;
        }
        SetJustifyContent(justifyContent);
        return true;
    }
    return BaseClass::SetAttribute(strName, strValue, dpiManager);
}

UiSize64 VFlowLayout::ArrangeChildInternal(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly, bool bEstimateLayoutSize) const
{
    if (items.empty()) {
        return UiSize64();
    }
    // Preprocessing: filter all visible, non-floating controls
    std::vector<Control*> visibleControls;
    visibleControls.reserve(items.size());
    for (auto pControl : items) {
        if ((pControl != nullptr) && pControl->IsVisible() && !pControl->IsFloat()) {
            visibleControls.push_back(pControl);
        }
    }
    if (visibleControls.empty()) {
        //No visible controls; adjust child control layout (floating controls), then return directly
        if (!bEstimateOnly) {
            UiRect rcFloat = rc;
            DeflatePadding(rcFloat); //Floating control positions are relative to the content area (excluding padding)
            for (auto pControl : items) {
                if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsFloat()) {
                    //Floating control (the container's own alignment does not apply)
                    SetFloatPos(pControl, rcFloat);
                }
            }
        }
        return UiSize64();
    }

    if (!bEstimateOnly) {
        bEstimateLayoutSize = false;
    }
    DeflatePadding(rc);
    const UiRect rcBox = rc; //Container rectangle bounds
    const UiSize szAvailable(rc.Width(), rc.Height());

    //All controls that need layout processing (KEY is control, VALUE is width and height)
    std::unordered_map<Control*, UiEstSize> itemsMap;
    itemsMap.reserve(visibleControls.size());

    //Calculate the width and height of each control and record them in the map
    for (auto pControl : visibleControls) {
        UiEstSize estSize = pControl->EstimateSize(szAvailable);
        UiSize sz = UiSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());
        UiMargin rcMargin = pControl->GetMargin();

        //Calculate width
        if (estSize.cx.IsStretch()) {
            if (bEstimateLayoutSize) {
                //Stretch-type child controls are not counted; if a minimum value is specified, calculate using the minimum value
                sz.cx = 0;
                if (sz.cx < pControl->GetMinWidth()) {
                    sz.cx = pControl->GetMinWidth();
                }
            }
            else {
                if (estSize.cx.GetStretchPercentValue() >= 100) {
                    //Width fully stretched: cannot be displayed
                    ASSERT(0);
                    sz.cx = 0;
                }
                else {
                    sz.cx = (CalcStretchValue(estSize.cx, szAvailable.cx) - rcMargin.left - rcMargin.right);
                }
            }            
            sz.cx = std::max(sz.cx, 0);
        }
        sz.cx = std::clamp(sz.cx, pControl->GetMinWidth(), pControl->GetMaxWidth());
        sz.cx = std::max(sz.cx, 0);
        estSize.cx.SetInt32(sz.cx);//cx is an already computed definite value, no longer stretch or auto type values

        //Calculate height
        if (estSize.cy.IsStretch()) {
            if (bEstimateLayoutSize) {
                //Stretch-type child controls are not counted; if a minimum value is specified, calculate using the minimum value
                sz.cy = 0;
                if (sz.cy < pControl->GetMinHeight()) {
                    sz.cy = pControl->GetMinHeight();
                }
            }
            else {
                sz.cy = (CalcStretchValue(estSize.cy, szAvailable.cy) - rcMargin.top - rcMargin.bottom);
            }            
            sz.cy = std::max(sz.cy, 0);
        }
        sz.cy = std::clamp(sz.cy, pControl->GetMinHeight(), pControl->GetMaxHeight());
        sz.cy = std::max(sz.cy, 0);
        estSize.cy.SetInt32(sz.cy);//cy is an already computed definite value, no longer stretch or auto type values

        itemsMap[pControl] = estSize;
    }
    struct TColumnControls
    {
        //Rectangle bounds occupied by the data of this column
        UiRect m_columnRect;

        //Control list of this column
        std::vector<Control*> m_pControlList;

        //Positions and sizes of controls in this column
        std::vector<UiRect> m_pControlRects;
    };

    //Split into columns
    int32_t nPosY = rc.top;
    int32_t nPosX = rc.left;
    std::vector<TColumnControls> columnControlList; //Row height of controls in each column

    //Total number of columns
    size_t nColumnCount = 1;

    const size_t nItemCount = visibleControls.size();
    for (size_t nItem = 0; nItem < nItemCount; ++nItem) {
        Control* pControl = visibleControls[nItem];

        //Mark whether this is the last control
        bool bLastControl = (nItem == (nItemCount - 1)) ? true : false;

        //Lay out one control
        UiMargin rcMargin = pControl->GetMargin();//Child control's margins
        nPosY += rcMargin.top;

        UiEstSize estSize = itemsMap[pControl];
        UiRect rcChild;
        rcChild.left = nPosX + rcMargin.left;
        rcChild.top = nPosY;
        rcChild.right = rcChild.left + estSize.cx.GetInt32();
        rcChild.bottom = rcChild.top + estSize.cy.GetInt32();

        nPosY += rcChild.Height();
        nPosY += rcMargin.bottom;

        //Statistics
        if (nColumnCount != columnControlList.size()) {
            columnControlList.resize(nColumnCount);
        }
        TColumnControls& controls = columnControlList[nColumnCount - 1];
        controls.m_pControlList.push_back(pControl);
        controls.m_pControlRects.push_back(rcChild);

        //Actual occupied space (including margins)
        rcChild.top -= rcMargin.top;
        rcChild.bottom += rcMargin.bottom;
        rcChild.left -= rcMargin.left;
        rcChild.right += rcMargin.right;
        controls.m_columnRect.Union(rcChild);

        if (!bLastControl) {
            //Not yet at the last control
            nPosY += GetChildMarginY(); //Increase control spacing

            bool bNeedNewColumn = false;
            if (nPosY > rc.bottom) {
                bNeedNewColumn = true;
            }
            else if (nItem < (nItemCount - 1)) {
                //Check whether the next control fits; if it exceeds the boundary, wrap to a new line
                Control* pNextControl = visibleControls[nItem + 1];//Next control
                UiMargin rcNextMargin = pNextControl->GetMargin();//Child control's margins
                UiEstSize estNextSize = itemsMap[pNextControl];
                int32_t nNextHeight = rcNextMargin.top + estNextSize.cy.GetInt32() + rcNextMargin.bottom;
                if ((nPosY + nNextHeight) > rc.bottom) {
                    bNeedNewColumn = true;
                }
            }

            if (bNeedNewColumn) {
                //Wrap to the next column
                nColumnCount += 1;
                nPosY = rc.top;
                nPosX += controls.m_columnRect.Width();
                nPosX += GetChildMarginX();
            }
        }
    }

    UiRect childrenRect;
    for (const TColumnControls& control : columnControlList) {
        childrenRect.Union(control.m_columnRect);
    }
    const int32_t cxNeeded = childrenRect.Width(); //Total width needed
    const int32_t cyNeeded = childrenRect.Height();//Total height needed
    UiSize64 szChildren((int64_t)cxNeeded, (int64_t)cyNeeded);
    UiPadding rcPadding;
    if (GetOwner() != nullptr) {
        rcPadding = GetOwner()->GetPadding();
    }
    if (szChildren.cx > 0) {
        szChildren.cx += ((int64_t)rcPadding.left + rcPadding.right);
    }
    if (szChildren.cy > 0) {
        szChildren.cy += ((int64_t)rcPadding.top + rcPadding.bottom);
    }

    if (bEstimateLayoutSize) {
        //Estimate mode: return the result directly (when container width and height are set to "auto")
        return szChildren;
    }

    //Handle overall alignment (child control alignment set on the Box container layout)
    if (cxNeeded < rcBox.Width()) {
        //In ScrollBox, vertical alignment takes effect only when no vertical scrollbar appears
        UiRect rcRealBox;
        bool bEnableHScrollBar = false;
        ScrollBox* pScrollBox = dynamic_cast<ScrollBox*>(GetOwner());
        if (pScrollBox != nullptr) {
            bEnableHScrollBar = pScrollBox->GetHScrollBar() != nullptr;
            rcRealBox = pScrollBox->GetPos();
        }
        if (!bEnableHScrollBar || (cxNeeded < rcRealBox.Width())) {
            //Horizontal alignment: arrange all items as a single whole
            int32_t nOffsetX = 0;
            const HorAlignType hAlignType = GetChildHAlignType();
            if (hAlignType == HorAlignType::kAlignCenter) {
                //Center vertically
                nOffsetX = (rcBox.Width() - cxNeeded) / 2;
            }
            else if (hAlignType == HorAlignType::kAlignRight) {
                //Align right
                nOffsetX = rcBox.Width() - cxNeeded;
            }
            if (nOffsetX != 0) {
                for (TColumnControls& control : columnControlList) {
                    control.m_columnRect.Offset(nOffsetX, 0);
                    for (UiRect& rcChild : control.m_pControlRects) {
                        rcChild.Offset(nOffsetX, 0);
                    }
                    //The returned area size must include the rightward adjustment offset
                    childrenRect.Union(control.m_columnRect);
                }
            }
        }
    }

    //Handle main-axis (vertical) alignment and distribution
    if (m_justifyContent == JustifyContent::kNotSet) {
        //justify not set: keep the original logic strictly; only offset each column as a whole when child_valign is center/bottom
        if ((GetChildVAlignType() == VerAlignType::kAlignCenter) || (GetChildVAlignType() == VerAlignType::kAlignBottom)) {
            //Vertical alignment: set alignment per column
            const VerAlignType vAlignType = GetChildVAlignType();
            for (TColumnControls& control : columnControlList) {
                UiRect& columnRect = control.m_columnRect;
                if (columnRect.Height() < rcBox.Height()) {
                    int32_t nOffsetY = 0;
                    if (vAlignType == VerAlignType::kAlignCenter) {
                        //Center vertically
                        nOffsetY = (rcBox.Height() - columnRect.Height()) / 2;
                    }
                    else if (vAlignType == VerAlignType::kAlignBottom) {
                        //Align bottom
                        nOffsetY = rcBox.Height() - columnRect.Height();
                    }
                    if (nOffsetY != 0) {
                        columnRect.Offset(0, nOffsetY);
                        for (UiRect& rcChild : control.m_pControlRects) {
                            rcChild.Offset(0, nOffsetY);
                        }

                        //The returned area size must include the downward adjustment offset
                        childrenRect.Union(control.m_columnRect);
                    }
                }
            }
        }
    }
    else if (m_justifyContent != JustifyContent::kStart) {
        //justify explicitly set: distribute remaining space per column
        for (TColumnControls& control : columnControlList) {
            const size_t nCount = control.m_pControlRects.size();
            if ((nCount == 0) || (nCount != control.m_pControlList.size())) {
                continue;
            }
            const int32_t nExtra = rcBox.Height() - control.m_columnRect.Height();
            if (nExtra <= 0) {
                continue;
            }
            const std::vector<int32_t> offsets = CalcJustifyOffsets(nCount, nExtra, m_justifyContent);
            UiRect columnRect;
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                UiRect& rcChild = control.m_pControlRects[nIndex];
                rcChild.Offset(0, offsets[nIndex]);

                //Recalculate the rectangle bounds of this column (including child control margins)
                UiRect rcItem = rcChild;
                rcItem.Inflate(control.m_pControlList[nIndex]->GetMargin());
                columnRect.Union(rcItem);
            }
            control.m_columnRect = columnRect;

            //The returned area size must include the offset after distribution adjustment
            childrenRect.Union(control.m_columnRect);
        }
    }

    //Adjust child control layout
    if (!bEstimateOnly) {
        //Adjust child control layout (non-floating controls)
        for (TColumnControls& control : columnControlList) {
            ASSERT(control.m_pControlRects.size() == control.m_pControlList.size());
            if (control.m_pControlRects.size() != control.m_pControlList.size()) {
                //Error
                return szChildren;
            }
            const UiRect& rowRect = control.m_columnRect;
            const size_t nCount = control.m_pControlList.size();
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                Control* pControl = control.m_pControlList[nIndex];
                UiRect& rcChild = control.m_pControlRects[nIndex];

                //Handle control alignment (alignment set on the control itself)
                //Only horizontal alignment of the control needs to be handled
                const HorAlignType hAlignType = pControl->GetHorAlignType();
                if ((hAlignType == HorAlignType::kAlignCenter) || (hAlignType == HorAlignType::kAlignRight)) {
                    UiRect rcFullRect = rowRect;
                    UiMargin rcMargin = pControl->GetMargin();//Child control's margins
                    rcFullRect.left += rcMargin.left;
                    rcFullRect.right -= rcMargin.right;
                    if (rcChild.Width() < rcFullRect.Width()) {
                        int32_t nOffset = rcFullRect.Width() - rcChild.Width();
                        if (hAlignType == HorAlignType::kAlignCenter) {
                            rcChild.Offset(nOffset / 2, 0);
                        }
                        else if (hAlignType == HorAlignType::kAlignRight) {
                            rcChild.Offset(nOffset, 0);
                        }
                    }
                }

                //Adjust child control layout
                pControl->SetPos(rcChild);
            }
        }

        //Adjust child control layout (floating controls)
        for (auto pControl : items) {
            if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsFloat()) {
                //Floating control (the container's own alignment does not apply)
                SetFloatPos(pControl, rc);
            }
        }
    }

    //Needs to be recalculated because alignment changes the bounds
    szChildren.cx = (int64_t)childrenRect.Width();
    szChildren.cy = (int64_t)childrenRect.Height();
    if (szChildren.cx > 0) {
        szChildren.cx += ((int64_t)rcPadding.left + rcPadding.right);
    }
    if (szChildren.cy > 0) {
        szChildren.cy += ((int64_t)rcPadding.top + rcPadding.bottom);
    }
    return szChildren;
}

UiSize64 VFlowLayout::ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly)
{
    return ArrangeChildInternal(items, rc, bEstimateOnly, false);
}

UiSize64 VFlowLayout::EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable)
{
    UiRect rc(0, 0, szAvailable.cx, szAvailable.cy);
    return ArrangeChildInternal(items, rc, true, true);
}

} // namespace ui


#include "dui/Layout/HFlowLayout.h"
#include "dui/Box/ScrollBox.h"
#include <unordered_map>

namespace ui 
{

namespace
{
/** Parses the justify attribute value
*/
bool ParseJustify(const std::string& strValue, HFlowLayout::JustifyContent& justifyContent)
{
    if ((strValue == "none") || (strValue == "not-set") || (strValue == "not_set")) {
        // Reset to not-set, restoring the original child_halign behavior
        justifyContent = HFlowLayout::JustifyContent::kNotSet;
    }
    else if (strValue == "start") {
        justifyContent = HFlowLayout::JustifyContent::kStart;
    }
    else if (strValue == "center") {
        justifyContent = HFlowLayout::JustifyContent::kCenter;
    }
    else if (strValue == "end") {
        justifyContent = HFlowLayout::JustifyContent::kEnd;
    }
    else if ((strValue == "space-between") || (strValue == "space_between") || (strValue == "spacebetween")) {
        justifyContent = HFlowLayout::JustifyContent::kSpaceBetween;
    }
    else if ((strValue == "space-around") || (strValue == "space_around") || (strValue == "spacearound")) {
        justifyContent = HFlowLayout::JustifyContent::kSpaceAround;
    }
    else if ((strValue == "space-evenly") || (strValue == "space_evenly") || (strValue == "spaceevenly")) {
        justifyContent = HFlowLayout::JustifyContent::kSpaceEvenly;
    }
    else {
        return false;
    }
    return true;
}

/** Calculates the distribution offsets for the remaining main-axis space (return value length = nCount, unit: pixels)
*/
std::vector<int32_t> CalcJustifyOffsets(size_t nCount, int32_t nExtra, HFlowLayout::JustifyContent justifyContent)
{
    std::vector<int32_t> offsets(nCount, 0);
    if ((nCount == 0) || (nExtra <= 0)) {
        return offsets;
    }
    switch (justifyContent) {
    case HFlowLayout::JustifyContent::kCenter:
        for (int32_t& nOffset : offsets) {
            nOffset = nExtra / 2;
        }
        break;
    case HFlowLayout::JustifyContent::kEnd:
        for (int32_t& nOffset : offsets) {
            nOffset = nExtra;
        }
        break;
    case HFlowLayout::JustifyContent::kSpaceBetween:
        if (nCount > 1) {
            const int64_t nDivisor = (int64_t)(nCount - 1);
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                offsets[nIndex] = (int32_t)((int64_t)nExtra * (int64_t)nIndex / nDivisor);
            }
        }
        break;
    case HFlowLayout::JustifyContent::kSpaceAround:
        // Each item occupies half a gap on both sides: before item i there are (2i + 1) half-gaps
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            offsets[nIndex] = (int32_t)((int64_t)nExtra * (int64_t)(2 * nIndex + 1) / (int64_t)(2 * nCount));
        }
        break;
    case HFlowLayout::JustifyContent::kSpaceEvenly:
        // Gaps at both ends and between adjacent items are equal: before item i there are (i + 1) gaps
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

HFlowLayout::HFlowLayout() :
    m_justifyContent(JustifyContent::kNotSet)
{
    // Default to left alignment
    SetChildHAlignType(HorAlignType::kAlignLeft);
}

void HFlowLayout::SetJustifyContent(JustifyContent justifyContent)
{
    if (m_justifyContent != justifyContent) {
        m_justifyContent = justifyContent;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool HFlowLayout::SetAttribute(const std::string& strName, const std::string& strValue, const DpiManager& dpiManager)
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

UiSize64 HFlowLayout::ArrangeChildInternal(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly, bool bEstimateLayoutSize) const
{
    if (items.empty()) {
        return UiSize64();
    }
    // Preprocessing: collect all visible, non-floating controls
    std::vector<Control*> visibleControls;
    visibleControls.reserve(items.size());
    for (auto pControl : items) {
        if ((pControl != nullptr) && pControl->IsVisible() && !pControl->IsFloat()) {
            visibleControls.push_back(pControl);
        }
    }
    if (visibleControls.empty()) {
        // No visible controls: arrange the layout of child controls (floating controls), then return immediately
        if (!bEstimateOnly) {
            UiRect rcFloat = rc;
            DeflatePadding(rcFloat); // Floating control positions are relative to the content area (excluding padding)
            for (auto pControl : items) {
                if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsFloat()) {
                    // Floating control (container alignment does not apply)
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
    const UiRect rcBox = rc; // Container rectangle
    const UiSize szAvailable(rc.Width(), rc.Height());

    // All controls that need layout (KEY is the control, VALUE is width and height)
    std::unordered_map<Control*, UiEstSize> itemsMap;
    itemsMap.reserve(visibleControls.size());

    // Calculate the width and height of each control and record them in the map
    for (auto pControl : visibleControls) {
        UiEstSize estSize = pControl->EstimateSize(szAvailable);
        UiSize sz = UiSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());
        UiMargin rcMargin = pControl->GetMargin();

        // Calculate width
        if (estSize.cx.IsStretch()) {
            if (bEstimateLayoutSize) {
                // Stretch-type child controls are not counted; if a minimum value is specified, use the minimum value
                sz.cx = 0;
                if (sz.cx < pControl->GetMinWidth()) {
                    sz.cx = pControl->GetMinWidth();
                }
            }
            else {
                sz.cx = (CalcStretchValue(estSize.cx, szAvailable.cx) - rcMargin.left - rcMargin.right);
            }
            sz.cx = std::max(sz.cx, 0);
        }
        sz.cx = std::clamp(sz.cx, pControl->GetMinWidth(), pControl->GetMaxWidth());
        sz.cx = std::max(sz.cx, 0);
        estSize.cx.SetInt32(sz.cx);// cx is now a definite computed value, no longer stretch or auto type values

        // Calculate height
        if (estSize.cy.IsStretch()) {
            if (bEstimateLayoutSize) {
                // Stretch-type child controls are not counted; if a minimum value is specified, use the minimum value
                sz.cy = 0;
                if (sz.cy < pControl->GetMinHeight()) {
                    sz.cy = pControl->GetMinHeight();
                }
            }
            else {
                if (estSize.cy.GetStretchPercentValue() >= 100) {
                    // Fully stretched height: cannot be displayed
                    ASSERT(0);
                    sz.cy = 0;
                }
                else {
                    sz.cy = (CalcStretchValue(estSize.cy, szAvailable.cy) - rcMargin.top - rcMargin.bottom);
                }
            }
            sz.cy = std::max(sz.cy, 0);
        }
        sz.cy = std::clamp(sz.cy, pControl->GetMinHeight(), pControl->GetMaxHeight());
        sz.cy = std::max(sz.cy, 0);
        estSize.cy.SetInt32(sz.cy);// cy is now a definite computed value, no longer stretch or auto type values

        itemsMap[pControl] = estSize;
    }
    struct TRowControls
    {
        // Rectangle occupied by the data in this row
        UiRect m_rowRect;

        // List of controls in this row
        std::vector<Control*> m_pControlList;

        // Positions and sizes of controls in this row
        std::vector<UiRect> m_pControlRects;
    };

    // Break into rows
    int32_t nPosY = rc.top;
    int32_t nPosX = rc.left;
    std::vector<TRowControls> rowControlList; // Controls and row height for each row

    // Total number of rows
    size_t nRowCount = 1;

    const size_t nItemCount = visibleControls.size();
    for (size_t nItem = 0; nItem < nItemCount; ++nItem) {
        Control* pControl = visibleControls[nItem];

        // Mark whether this is the last control
        bool bLastControl = (nItem == (nItemCount - 1)) ? true : false;

        // Lay out a control
        UiMargin rcMargin = pControl->GetMargin();// Child control's margin
        nPosX += rcMargin.left;

        UiEstSize estSize = itemsMap[pControl];
        UiRect rcChild;
        rcChild.left = nPosX;
        rcChild.top = nPosY + rcMargin.top;
        rcChild.right = rcChild.left + estSize.cx.GetInt32();
        rcChild.bottom = rcChild.top + estSize.cy.GetInt32();

        nPosX += rcChild.Width();
        nPosX += rcMargin.right;

        // Collect statistics
        if (nRowCount != rowControlList.size()) {
            rowControlList.resize(nRowCount);
        }
        TRowControls& controls = rowControlList[nRowCount - 1];
        controls.m_pControlList.push_back(pControl);
        controls.m_pControlRects.push_back(rcChild);

        // Actual occupied space (including margins)
        rcChild.top -= rcMargin.top;
        rcChild.bottom += rcMargin.bottom;
        rcChild.left -= rcMargin.left;
        rcChild.right += rcMargin.right;
        controls.m_rowRect.Union(rcChild);

        if (!bLastControl) {
            // Not yet at the last control
            nPosX += GetChildMarginX();// Add control spacing

            bool bNeedNewRow = false;
            if (nPosX > rc.right) {
                bNeedNewRow = true;
            }
            else if (nItem < (nItemCount - 1)) {
                // Check whether the next control fits; if it exceeds the boundary, wrap to a new row
                Control* pNextControl = visibleControls[nItem + 1];// Next control
                UiMargin rcNextMargin = pNextControl->GetMargin();// Child control's margin
                UiEstSize estNextSize = itemsMap[pNextControl];
                int32_t nNextWidth = rcNextMargin.left + estNextSize.cx.GetInt32() + rcNextMargin.right;
                if ((nPosX + nNextWidth) > rc.right) {
                    bNeedNewRow = true;
                }
            }

            if (bNeedNewRow) {
                // Wrap to a new row
                nRowCount += 1;
                nPosX = rc.left;
                nPosY += controls.m_rowRect.Height();
                nPosY += GetChildMarginY();
            }
        }
    }

    UiRect childrenRect;
    for (const TRowControls& control : rowControlList) {
        childrenRect.Union(control.m_rowRect);
    }
    const int32_t cxNeeded = childrenRect.Width(); // Required total width
    const int32_t cyNeeded = childrenRect.Height();// Required total height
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
        // Estimate mode: return the result directly (when the container width and height are set to "auto")
        return szChildren;
    }

    // Handle main-axis (horizontal) alignment and distribution
    if (m_justifyContent == JustifyContent::kNotSet) {
        // justify not set: strictly keep the original logic, shifting whole rows only when child_halign is center/right
        const HorAlignType hAlignType = GetChildHAlignType();
        if ((hAlignType == HorAlignType::kAlignCenter) || (hAlignType == HorAlignType::kAlignRight)) {
            // Horizontal alignment: align per row
            for (TRowControls& control : rowControlList) {
                UiRect& rowRect = control.m_rowRect;
                if (rowRect.Width() < rcBox.Width()) {
                    int32_t nOffsetX = 0;
                    if (hAlignType == HorAlignType::kAlignCenter) {
                        // Horizontal center alignment
                        nOffsetX = (rcBox.Width() - rowRect.Width()) / 2;
                    }
                    else if (hAlignType == HorAlignType::kAlignRight) {
                        // Right alignment
                        nOffsetX = rcBox.Width() - rowRect.Width();
                    }
                    if (nOffsetX != 0) {
                        rowRect.Offset(nOffsetX, 0);
                        for (UiRect& rcChild : control.m_pControlRects) {
                            rcChild.Offset(nOffsetX, 0);
                        }

                        // The returned area size must include the offset adjusted to the right
                        childrenRect.Union(control.m_rowRect);
                    }
                }
            }
        }
    }
    else if (m_justifyContent != JustifyContent::kStart) {
        // justify explicitly set: distribute remaining space per row
        for (TRowControls& control : rowControlList) {
            const size_t nCount = control.m_pControlRects.size();
            if ((nCount == 0) || (nCount != control.m_pControlList.size())) {
                continue;
            }
            const int32_t nExtra = rcBox.Width() - control.m_rowRect.Width();
            if (nExtra <= 0) {
                continue;
            }
            const std::vector<int32_t> offsets = CalcJustifyOffsets(nCount, nExtra, m_justifyContent);
            UiRect rowRect;
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                UiRect& rcChild = control.m_pControlRects[nIndex];
                rcChild.Offset(offsets[nIndex], 0);

                // Recompute this row's rectangle (including child control margins)
                UiRect rcItem = rcChild;
                rcItem.Inflate(control.m_pControlList[nIndex]->GetMargin());
                rowRect.Union(rcItem);
            }
            control.m_rowRect = rowRect;

            // The returned area size must include the offset after distribution
            childrenRect.Union(control.m_rowRect);
        }
    }

    if (cyNeeded < rcBox.Height()) {
        // In a ScrollBox, vertical alignment takes effect only when no vertical scroll bar appears
        UiRect rcRealBox;
        bool bEnableVScrollBar = false;
        ScrollBox* pScrollBox = dynamic_cast<ScrollBox*>(GetOwner());
        if (pScrollBox != nullptr) {
            bEnableVScrollBar = pScrollBox->GetVScrollBar() != nullptr;
            rcRealBox = pScrollBox->GetPos();
        }
        if (!bEnableVScrollBar || (cyNeeded < rcRealBox.Height())) {
            // Vertical alignment: arrange all items as a single unit
            int32_t nOffsetY = 0;
            const VerAlignType vAlignType = GetChildVAlignType();
            if (vAlignType == VerAlignType::kAlignCenter) {
                // Vertical center alignment
                nOffsetY = (rcBox.Height() - cyNeeded) / 2;
            }
            else if (vAlignType == VerAlignType::kAlignBottom) {
                // Bottom alignment
                nOffsetY = rcBox.Height() - cyNeeded;
            }
            if (nOffsetY != 0) {
                for (TRowControls& control : rowControlList) {
                    control.m_rowRect.Offset(0, nOffsetY);
                    for (UiRect& rcChild : control.m_pControlRects) {
                        rcChild.Offset(0, nOffsetY);
                    }

                    // The returned area size must include the offset adjusted downward
                    childrenRect.Union(control.m_rowRect);
                }
            }
        }
    }

    // Apply child control layout
    if (!bEstimateOnly) {
        // Apply child control layout (non-floating controls)
        for (TRowControls& control : rowControlList) {
            ASSERT(control.m_pControlRects.size() == control.m_pControlList.size());
            if (control.m_pControlRects.size() != control.m_pControlList.size()) {
                // Error
                return szChildren;
            }
            const UiRect& rowRect = control.m_rowRect;
            const size_t nCount = control.m_pControlList.size();
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                Control* pControl = control.m_pControlList[nIndex];
                UiRect& rcChild = control.m_pControlRects[nIndex];

                // Handle the control's alignment (the alignment set on the control itself)
                // Only vertical alignment of the control needs to be handled
                const VerAlignType vAlignType = pControl->GetVerAlignType();
                if ((vAlignType == VerAlignType::kAlignCenter) || (vAlignType == VerAlignType::kAlignBottom)) {
                    UiRect rcFullRect = rowRect;
                    UiMargin rcMargin = pControl->GetMargin();// Child control's margin
                    rcFullRect.top += rcMargin.top;
                    rcFullRect.bottom -= rcMargin.bottom;
                    if (rcChild.Height() < rcFullRect.Height()) {
                        int32_t nOffset = rcFullRect.Height() - rcChild.Height();
                        if (vAlignType == VerAlignType::kAlignCenter) {
                            rcChild.Offset(0, nOffset / 2);
                        }
                        else if (vAlignType == VerAlignType::kAlignBottom) {
                            rcChild.Offset(0, nOffset);
                        }
                    }
                }

                // Apply child control layout
                pControl->SetPos(rcChild);
            }
        }

        // Apply child control layout (floating controls)
        for (auto pControl : items) {
            if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsFloat()) {
                // Floating control (container alignment does not apply)
                SetFloatPos(pControl, rc);
            }
        }
    }

    // Recompute because alignment may change the area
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

UiSize64 HFlowLayout::ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly)
{
    return ArrangeChildInternal(items, rc, bEstimateOnly, false);
}

UiSize64 HFlowLayout::EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable)
{
    UiRect rc(0, 0, szAvailable.cx, szAvailable.cy);
    return ArrangeChildInternal(items, rc, true, true);
}

} // namespace ui

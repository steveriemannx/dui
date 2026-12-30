#include "dui/Layout/HLayout.h"
#include "dui/Core/Box.h"
#include <unordered_map>

namespace ui 
{

HLayout::HLayout()
{
    //Default alignment: left
    SetChildHAlignType(HorAlignType::kAlignLeft);
}

/** Layout algorithm description
1. Layout scheme:
    Arrange sequentially by control width; order: [control left margin] + [control width] + [control right margin] + GetChildMarginX() + ... (no spacing after the last control).
2. When there are stretch controls, their widths are calculated as follows:
    1. Total distributable space = total width (rc.Width()) - total width of fixed controls (their own width, excluding margins) - sum of all controls' (left margin + right margin) - (total control count - 1) * GetChildMarginX().
    2. A control's stretch ratio applies directly to the total distributable space (the ratio's base is "total distributable space").
    3. Width is limited by min/max: the final width must be within [minWidth, maxWidth].
    4. When space is insufficient (total distributable space < sum of minimum widths of all stretch controls), satisfy the minimum width requirements of earlier controls first, in order.
    5. The total width after stretching will not exceed the container range (only applies when total fixed control width < total width rc.Width()).
    6. If the sum of stretch ratios of all stretch controls is >= 100%, and total fixed control width < total width rc.Width(),
       the total laid-out width must equal rc.Width() (achieved by distributing remaining space or shrinking excess space).
    7. If the sum of stretch ratios of all stretch controls is < 100%, and total fixed control width < total width rc.Width(),
       the total laid-out width is not required to equal rc.Width() (total width < rc.Width() is allowed; remaining space need not be distributed).
    8. Regardless of whether the sum of stretch ratios is >= 100%, if the sum of target widths of stretch controls exceeds the total distributable space (due to min/max limits),
       the excess must be shrunk to ensure total width does not exceed the container range (supplementary rule, corresponding to the "shrink on space overflow" logic in the code).
    9. If a control's width is 0, it is ignored by layout, and its margins (left margin + right margin) are not included in layout.
*/
UiSize64 HLayout::ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly)
{
    if (items.empty()) {
        return UiSize64();
    }
    DeflatePadding(rc);
    const UiSize szAvailable(rc.Width(), rc.Height());

    // Stores sizes of controls to be laid out (key: control, value: width/height info)
    std::unordered_map<Control*, UiEstSize> itemsMap;       // Non-stretch child controls
    std::vector<Control*> stretchControls;                  // Stretch controls stored in order
    std::unordered_map<Control*, UiEstSize> stretchItemsMap;// Temporary storage for stretch control sizes
    //Preallocate capacity: layout is called frequently, avoiding repeated reallocation and hash table rehashing
    itemsMap.reserve(items.size());
    stretchControls.reserve(items.size());
    stretchItemsMap.reserve(items.size());

    int32_t cxStretchPercentageTotal = 0;  // Total percentage of stretch controls
    int32_t cxFixedSelfTotal = 0;          // Total own width of fixed controls (excluding margins and spacing)
    int32_t cxFixedTotal = 0;              // Total width of fixed controls (including margins, excluding spacing)
    int32_t totalAllControlsCount = 0;     // Total number of controls participating in layout (fixed + stretch, non-floating, visible)
    int64_t totalAllMargin = 0;            // Sum of margins (left + right) of all participating controls -- use int64_t to avoid accumulation overflow

    // Compute each control's base size, store by category, and collect key statistics
    for (auto pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }

        UiMargin rcMargin = pControl->GetMargin();
        UiEstSize estSize = pControl->EstimateSize(szAvailable);
        UiSize sz = UiSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());

        // Handle height (stretch type)
        if (estSize.cy.IsStretch()) {
            sz.cy = (CalcStretchValue(estSize.cy, szAvailable.cy) - rcMargin.top - rcMargin.bottom);
        }
        // Limit height to the min/max range
        sz.cy = std::clamp(sz.cy, pControl->GetMinHeight(), pControl->GetMaxHeight());
        sz.cy = std::max(sz.cy, 0);
        estSize.cy.SetInt32(sz.cy);

        // Handle width (fixed/stretch classification)
        if (estSize.cx.IsStretch()) {
            cxStretchPercentageTotal += estSize.cx.GetStretchPercentValue();
            totalAllControlsCount++;  // Count total controls participating in layout
            totalAllMargin += rcMargin.left + rcMargin.right;  // Sum margins of all controls
            stretchControls.push_back(pControl);
            stretchItemsMap[pControl] = estSize;
        }
        else {
            // Limit width to the min/max range (fixed control's own width)
            sz.cx = std::clamp(sz.cx, pControl->GetMinWidth(), pControl->GetMaxWidth());
            sz.cx = std::max(sz.cx, 0);
            estSize.cx.SetInt32(sz.cx);

            cxFixedSelfTotal += sz.cx;  // Accumulate total own width of fixed controls (excluding margins)
            // Accumulate total width of fixed controls (including margins, excluding spacing)
            if (sz.cx > 0) {
                //Fixed controls with width 0 are ignored by layout; their margins and spacing should not participate in calculation
                totalAllControlsCount++;
                totalAllMargin += rcMargin.left + rcMargin.right;
                cxFixedTotal += (sz.cx + rcMargin.left + rcMargin.right);
            }
            itemsMap[pControl] = estSize;
        }
    }

    // Ensure the stretch percentage base is at least 100 (used only for ratio calculation, does not affect rule checks)
    int32_t cxStretchPercentBase = std::max(cxStretchPercentageTotal, 100);

    // Handle width allocation for stretch controls
    if ((cxFixedTotal < rc.Width()) && !stretchControls.empty()) {
        const int32_t totalSpacing = (totalAllControlsCount - 1) * GetChildMarginX();  // Total spacing (all controls participating in layout)

        // 1. Calculate total distributable space (strictly by formula)
        // Total distributable space = total width - total own width of fixed controls - sum of all control margins - total spacing
        // Use int64_t intermediate calculation to avoid overflow, then clamp to int32_t
        int64_t totalUsableSpace64 = (int64_t)rc.Width() - (int64_t)cxFixedSelfTotal - totalAllMargin - (int64_t)totalSpacing;
        int32_t totalUsableSpace = (int32_t)std::max<int64_t>(totalUsableSpace64, 0);

        // Collect minimum/maximum width requirements of stretch controls
        struct StretchInfo {
            Control* pCtrl;
            UiEstSize estSize;
            UiMargin margin;
            int32_t minWidth;    // Control's own minimum width
            int32_t maxWidth;    // Control's own maximum width
            int32_t finalWidth;  // Final width (own)
        };
        std::vector<StretchInfo> stretchInfos;
        stretchInfos.reserve(stretchControls.size());
        int32_t totalStretchMin = 0;  // Sum of minimum widths of stretch controls (own)

        for (auto pControl : stretchControls) {
            auto& estSize = stretchItemsMap[pControl];
            UiMargin margin = pControl->GetMargin();
            int32_t minW = pControl->GetMinWidth();
            int32_t maxW = pControl->GetMaxWidth();

            stretchInfos.push_back({
                pControl, estSize, margin,
                minW, maxW, 0
                });
            totalStretchMin += minW;
        }

        // 2. Allocate widths by scenario (following all rules)
        if (totalUsableSpace == 0) {
            // Scenario 0: total distributable space is 0; set all stretch control widths to 0 (to avoid layout overflow)
            for (auto& info : stretchInfos) {
                info.finalWidth = 0;
            }
        }
        else if (totalStretchMin <= totalUsableSpace) {
            // Scenario 1: available space satisfies minimum width requirements of all stretch controls
            // 1. Calculate target width from total distributable space x ratio (rule 2)
            for (auto& info : stretchInfos) {
                int32_t targetWidth = static_cast<int32_t>((float)info.estSize.cx.GetStretchPercentValue() * totalUsableSpace / cxStretchPercentBase + 0.5f);
                // 2. Limited by min/max (rule 3)
                info.finalWidth = std::clamp(targetWidth, info.minWidth, info.maxWidth);
            }

            // 3. Calculate current total width of stretch controls and handle remaining/excess space (rules 6, 7, 8)
            int32_t currentStretchTotal = 0;
            for (auto& info : stretchInfos) {
                currentStretchTotal += info.finalWidth;
            }

            int32_t diff = totalUsableSpace - currentStretchTotal;
            if (diff > 0) {
                // Space remains: force distribution only when ratio >= 100 (rule 6)
                if (cxStretchPercentageTotal >= 100) {
                    // Calculate total additional distributable space (sum of maxWidth - finalWidth across all controls)
                    int64_t totalAdjustableSpace = 0;
                    for (auto& info : stretchInfos) {
                        totalAdjustableSpace += (info.maxWidth - info.finalWidth);
                    }
                    if (totalAdjustableSpace <= 0) {
                        // No available adjustment space; exit directly
                    }
                    else {
                        int32_t remainingDiff = diff;
                        // Batch distribution: distribute most of diff proportionally
                        for (auto& info : stretchInfos) {
                            if (remainingDiff <= 0) break;
                            int64_t ctrlAdjustable = info.maxWidth - info.finalWidth;
                            if (ctrlAdjustable <= 0) continue;

                            // Distribute the current control's adjustable space proportionally (integer arithmetic optimization to avoid floating-point precision issues)
                            int64_t batchAdd = (ctrlAdjustable * remainingDiff) / totalAdjustableSpace;
                            // Correct calculation deviation (ensure it does not exceed remaining diff or the control's adjustable space)
                            batchAdd = std::min({ batchAdd, (int64_t)remainingDiff, ctrlAdjustable });
                            if (batchAdd > 0) {
                                // Validate that batchAdd is within int32_t range
                                ASSERT(batchAdd <= static_cast<int64_t>(INT32_MAX));
                                int32_t batchAdd32 = ui::TruncateToInt32(batchAdd);
                                info.finalWidth += batchAdd32;
                                remainingDiff -= batchAdd32;
                                totalAdjustableSpace -= batchAdd;
                            }
                        }

                        // Distribute remaining small diff (usually 0 to total control count) pixel by pixel
                        while (remainingDiff > 0) {
                            bool allocated = false;
                            for (auto& info : stretchInfos) {
                                if (info.finalWidth < info.maxWidth) {
                                    info.finalWidth += 1;
                                    remainingDiff -= 1;
                                    allocated = true;
                                    if (remainingDiff <= 0) break;
                                }
                            }
                            if (!allocated) break; // No available adjustment space
                        }
                    }
                }
            }
            else if (diff < 0) {
                // Space exceeds: must shrink regardless of whether ratio >= 100 (rule 8)
                int32_t reduceDiff = -diff; // Avoid negative value operations
                // Calculate total reducible space (sum of finalWidth - minWidth across all controls)
                int64_t totalAdjustableSpace = 0;
                for (auto& info : stretchInfos) {
                    totalAdjustableSpace += (info.finalWidth - info.minWidth);
                }
                if (totalAdjustableSpace <= 0) {
                    // No available adjustment space; exit directly
                }
                else {
                    int32_t remainingDiff = reduceDiff;
                    // Batch reduction: reduce most of diff proportionally
                    for (auto& info : stretchInfos) {
                        if (remainingDiff <= 0) break;
                        int64_t ctrlAdjustable = info.finalWidth - info.minWidth;
                        if (ctrlAdjustable <= 0) continue;

                        // Reduce the current control's adjustable space proportionally (integer arithmetic to avoid precision issues)
                        int64_t batchSub = (ctrlAdjustable * remainingDiff) / totalAdjustableSpace;
                        // Correct calculation deviation (ensure it does not exceed remaining diff or the control's adjustable space)
                        batchSub = std::min({ batchSub, (int64_t)remainingDiff, ctrlAdjustable });
                        if (batchSub > 0) {
                            // Validate that batchSub is within int32_t range
                            ASSERT(batchSub <= static_cast<int64_t>(INT32_MAX));
                            int32_t batchSub32 = ui::TruncateToInt32(batchSub);
                            info.finalWidth -= batchSub32;
                            remainingDiff -= batchSub32;
                            totalAdjustableSpace -= batchSub;
                        }
                    }

                    // Reduce remaining small diff (usually 0 to total control count) pixel by pixel
                    while (remainingDiff > 0) {
                        bool reduced = false;
                        for (auto& info : stretchInfos) {
                            if (info.finalWidth > info.minWidth) {
                                info.finalWidth -= 1;
                                remainingDiff -= 1;
                                reduced = true;
                                if (remainingDiff <= 0) break;
                            }
                        }
                        if (!reduced) break; // No available adjustment space
                    }
                }
            }
        }
        else {
            // Scenario 2: available space is insufficient; prioritize earlier controls (rule 4)
            int32_t remainingSpace = totalUsableSpace;
            for (auto& info : stretchInfos) {
                if (remainingSpace <= 0) break;

                // Prioritize allocating minimum widths
                int32_t allocWidth = std::min(info.minWidth, remainingSpace);
                info.finalWidth = allocWidth;
                remainingSpace -= allocWidth;
            }

            // If space still remains, distribute it to earlier controls (proportionally; no special handling for <100% scenario)
            if (remainingSpace > 0) {
                for (auto& info : stretchInfos) {
                    if (remainingSpace <= 0) break;
                    if (info.finalWidth >= info.maxWidth) continue;

                    int32_t maxAdd = info.maxWidth - info.finalWidth;
                    int32_t addWidth = static_cast<int32_t>(
                        1.0f * info.estSize.cx.GetStretchPercentValue() * remainingSpace / cxStretchPercentBase + 0.5f
                        );
                    addWidth = std::min({ addWidth, maxAdd, remainingSpace });

                    info.finalWidth += addWidth;
                    remainingSpace -= addWidth;
                }
            }
        }

        // Update stretch control sizes into itemsMap
        for (auto& info : stretchInfos) {
            info.estSize.cx.SetInt32(info.finalWidth);
            itemsMap[info.pCtrl] = info.estSize;
        }
    }

    // Handle stretch controls that received no space (set width to 0)
    for (auto pControl : stretchControls) {
        if (itemsMap.find(pControl) == itemsMap.end()) {
            UiEstSize estSize;
            estSize.cx.SetInt32(0);
            itemsMap[pControl] = estSize;
        }
    }
    //Calculate final positions of child controls (in order: left margin + control width + right margin + spacing)
    std::vector<Control*> childrenControlList;  // Control list
    std::vector<UiRect> childrenControlRects;   // Positions and sizes of controls
    childrenControlList.reserve(items.size());
    childrenControlRects.reserve(items.size());
    UiRect childrenRect;                        // Original bounds of child controls (before alignment)
    int32_t nPosX = rc.left;
    int32_t nPosY = rc.top;
    bool isFirstControl = true; // Marks whether this is the first control; no spacing before the first control

    for (auto pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }

        UiRect rcChild;
        auto estSizeIter = itemsMap.find(pControl);
        if ((estSizeIter == itemsMap.end()) || (estSizeIter->second.cx.GetInt32() <= 0)) {
            // Width is 0; ignore layout
            rcChild = { nPosX, nPosY, nPosX, nPosY };
        }
        else {
            // Lay out one control (strictly according to the layout scheme)
            const UiEstSize& estSize = estSizeIter->second;
            UiMargin rcMargin = pControl->GetMargin();

            // Handle spacing uniformly (added before non-first controls)
            if (!isFirstControl) {
                nPosX += GetChildMarginX();
            }
            isFirstControl = false;

            // Horizontal position calculation (including margins)
            nPosX += rcMargin.left;          // Left margin
            rcChild.left = nPosX;
            rcChild.right = rcChild.left + estSize.cx.GetInt32(); // Control's own width
            nPosX = rcChild.right + rcMargin.right; // Right margin

            // Vertical position calculation (handling alignment)
            rcChild.top = nPosY + rcMargin.top;
            rcChild.bottom = rcChild.top + estSize.cy.GetInt32();

            // Handle vertical alignment (based on the container bounds with padding removed)
            VerAlignType vAlign = pControl->GetVerAlignType();
            if (vAlign == VerAlignType::kAlignCenter || vAlign == VerAlignType::kAlignBottom) {
                UiRect rcValidArea = rc; // Container valid bounds (padding already removed)

                // Clip out the control's margins
                rcValidArea.top += rcMargin.top;
                rcValidArea.bottom -= rcMargin.bottom;

                int32_t nOffset = rcValidArea.Height() - rcChild.Height();
                if (nOffset > 0) {
                    if (vAlign == VerAlignType::kAlignCenter) {
                        rcChild.Offset(0, nOffset / 2);
                    }
                    else if (vAlign == VerAlignType::kAlignBottom) {
                        rcChild.Offset(0, nOffset);
                    }
                }
            }

            // Update original bounds of child controls (including margins)
            UiRect rcChildWithMargin = rcChild;
            rcChildWithMargin.top -= rcMargin.top;
            rcChildWithMargin.bottom += rcMargin.bottom;
            rcChildWithMargin.left -= rcMargin.left;
            rcChildWithMargin.right += rcMargin.right;
            childrenRect.Union(rcChildWithMargin);
        }

        childrenControlList.push_back(pControl);
        childrenControlRects.push_back(rcChild);
    }

    // Handle overall horizontal alignment of child controls (center/right)
    UiRect fullChildrenRect = childrenRect;     // Overall bounds of child controls (including alignment offset)
    UiRect alignedChildrenRect = childrenRect;  // Actual bounds of child controls after alignment
    const HorAlignType hAlign = GetChildHAlignType();
    int32_t containerWidth = rc.Width();

    if (((hAlign == HorAlignType::kAlignCenter) || (hAlign == HorAlignType::kAlignRight)) &&
        childrenRect.Width() > 0 &&
        childrenRect.Width() < containerWidth) {

        int32_t nOffsetX = 0;
        if (hAlign == HorAlignType::kAlignCenter) {
            nOffsetX = (containerWidth - childrenRect.Width()) / 2;
        }
        else if (hAlign == HorAlignType::kAlignRight) {
            nOffsetX = containerWidth - childrenRect.Width();
        }

        // Apply horizontal offset
        if (nOffsetX != 0) {
            alignedChildrenRect.Offset(nOffsetX, 0);
            for (UiRect& rcChild : childrenControlRects) {
                rcChild.Offset(nOffsetX, 0);
            }
            fullChildrenRect.Union(alignedChildrenRect);
        }
    }

    // Apply final layout (non-estimate mode)
    if (!bEstimateOnly) {
        // Handle non-floating controls
        ASSERT(childrenControlList.size() == childrenControlRects.size());
        if (childrenControlList.size() == childrenControlRects.size()) {
            const size_t nCount = childrenControlList.size();
            for (size_t i = 0; i < nCount; ++i) {
                Control* pControl = childrenControlList[i];
                pControl->SetPos(childrenControlRects[i]);
            }
        }

        // Handle floating controls
        for (auto pControl : items) {
            if ((pControl != nullptr) && pControl->IsVisible() && pControl->IsFloat()) {
                SetFloatPos(pControl, rc);
            }
        }
    }

    // Calculate the final returned size (including parent container padding)
    UiPadding rcPadding = (GetOwner() != nullptr) ? GetOwner()->GetPadding() : UiPadding();
    UiSize64 resultSize(
        (int64_t)std::max(fullChildrenRect.Width() + rcPadding.left + rcPadding.right, 0),
        (int64_t)std::max(fullChildrenRect.Height() + rcPadding.top + rcPadding.bottom, 0)
    );
    return resultSize;
}

UiSize64 HLayout::EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable)
{
    // Width: sum of widths of all valid child controls (including margins) + child control spacing + container padding
    // Height: maximum height of all valid child controls (including margins) + container padding
    // Valid child controls: visible, non-floating; stretch controls use their minimum size in calculation
    UiSize64 totalSize(0, 0);  // 64-bit calculation to avoid overflow
    int32_t validCount = 0;    // Count valid controls for spacing calculation (with width or margins)

    // After removing container padding, the remaining area is the usable area for child controls: it must match real layout (DeflatePadding in ArrangeChildren)
    // Use the same convention, otherwise auto-wrapping child controls may estimate height using an overly large width, causing the container height to be too small and content to be clipped
    UiPadding rcPadding;
    if (GetOwner() != nullptr) {
        rcPadding = GetOwner()->GetPadding();
    }
    szAvailable.cx -= (rcPadding.left + rcPadding.right);
    szAvailable.cy -= (rcPadding.top + rcPadding.bottom);
    szAvailable.Validate();

    for (Control* pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }

        UiMargin rcMargin = pControl->GetMargin();
        UiEstSize estSize = pControl->EstimateSize(szAvailable);
        int32_t minWidth = pControl->GetMinWidth();
        int32_t maxWidth = pControl->GetMaxWidth();
        int32_t minHeight = pControl->GetMinHeight();
        int32_t maxHeight = pControl->GetMaxHeight();

        // Handle width (including stretch logic and boundary limits)
        int32_t itemWidth = 0;
        if (estSize.cx.IsStretch()) {
            itemWidth = std::max(minWidth, 0);  // Stretch controls use the minimum width (at least 0)
        }
        else {
            // Non-stretch controls: use std::clamp to limit within [minWidth, maxWidth]
            itemWidth = std::clamp(estSize.cx.GetInt32(), minWidth, maxWidth);
        }

        // Handle height (including stretch logic and boundary limits)
        int32_t itemHeight = 0;
        if (estSize.cy.IsStretch()) {
            itemHeight = std::max(minHeight, 0);  // Stretch controls use the minimum height (at least 0)
        }
        else {
            // Non-stretch controls: use std::clamp to limit within [minHeight, maxHeight]
            itemHeight = std::clamp(estSize.cy.GetInt32(), minHeight, maxHeight);
        }

        // Accumulate width (including control width and left/right margins, unconditionally)
        if (itemWidth > 0) {
            int64_t widthWithMargin = (int64_t)itemWidth + rcMargin.left + rcMargin.right;
            totalSize.cx += widthWithMargin;

            // Count valid controls (with width or margins, participating in spacing calculation)
            validCount++;
        }

        // Calculate maximum height (including control height and top/bottom margins, unconditionally compared)
        if (itemHeight > 0) {
            int64_t heightWithMargin = (int64_t)itemHeight + rcMargin.top + rcMargin.bottom;
            if (heightWithMargin > totalSize.cy) {
                totalSize.cy = heightWithMargin;
            }
        }
    }

    // Accumulate child control spacing (when valid control count > 1)
    if (validCount > 1) {
        totalSize.cx += (int64_t)(validCount - 1) * GetChildMarginX();
    }

    // Accumulate container padding (unconditionally; rcPadding was computed at the start of the function)
    totalSize.cx += rcPadding.left + rcPadding.right;
    totalSize.cy += rcPadding.top + rcPadding.bottom;

    // Check configuration only when both width and height are 0 (avoid misjudging valid stretch layout)
    if (totalSize.cx == 0 && totalSize.cy == 0) {
        CheckConfig(items);
    }

    return totalSize;
}

} // namespace ui

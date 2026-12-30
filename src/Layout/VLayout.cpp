#include "dui/Layout/VLayout.h"
#include "dui/Core/Box.h"
#include <unordered_map>

namespace ui 
{

VLayout::VLayout()
{
    //Default: top-aligned
    SetChildVAlignType(VerAlignType::kAlignTop);
}

/** Vertical layout algorithm description
I. Layout plan:
    Controls are arranged sequentially by height in the order: [control top margin] + [control height] + [control bottom margin] + GetChildMarginY() + ... (no spacing after the last control).
II. When stretch controls exist, stretch control heights are calculated as follows:
    1. Total allocatable space = total height (rc.Height()) - total height of fixed controls (their own height, excluding margins) - (top margin + bottom margin) of all controls - (total control count - 1) * GetChildMarginY().
    2. A control's stretch ratio applies directly to the total allocatable space (the ratio base is "total allocatable space").
    3. Height is subject to min/max limits: final height must be within [minHeight, maxHeight].
    4. When space is insufficient (total allocatable space < sum of minimum heights of all stretch controls), satisfy the minimum height requirements of upper controls first, in order.
    5. The total height after stretching will not exceed the container bounds (only effective when total fixed control height < total height rc.Height()).
    6. If the sum of stretch ratios of all stretch controls is >= 100% and total fixed control height < total height rc.Height(),
       the total height after layout must equal rc.Height() (achieved by distributing remaining space or shrinking excess space).
    7. If the sum of stretch ratios of all stretch controls is < 100% and total fixed control height < total height rc.Height(),
       the total height after layout need not equal rc.Height() (total height < rc.Height() is allowed; remaining space is not forcibly distributed).
    8. Regardless of whether the sum of stretch ratios is >= 100%, if the sum of target heights of stretch controls exceeds the total allocatable space (due to min/max limits),
       the excess must be shrunk to ensure the total height does not exceed the container bounds (supplementary rule, corresponding to the "shrink excess space" logic in the code).
    9. If a control's height is 0, skip its layout; the control's outer margins (top margin + bottom margin) are not counted in layout.
*/
UiSize64 VLayout::ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly)
{
    if (items.empty()) {
        return UiSize64();
    }
    DeflatePadding(rc);
    const UiSize szAvailable(rc.Width(), rc.Height());

    // Store sizes of controls to lay out (key: control, value: width/height info)
    std::unordered_map<Control*, UiEstSize> itemsMap;       // Non-stretch child controls
    std::vector<Control*> stretchControls;                  // Stretch controls stored in order
    std::unordered_map<Control*, UiEstSize> stretchItemsMap;// Temporary storage for stretch control sizes
    //Preallocate capacity: layout is called frequently; avoid repeated growth and hash-table rehashing
    itemsMap.reserve(items.size());
    stretchControls.reserve(items.size());
    stretchItemsMap.reserve(items.size());

    int32_t cyStretchPercentageTotal = 0;  // Total stretch percentage of stretch controls
    int32_t cyFixedSelfTotal = 0;          // Total own height of fixed controls (excluding margins and spacing)
    int32_t cyFixedTotal = 0;              // Total height of fixed controls (including margins, excluding spacing)
    int32_t totalAllControlsCount = 0;     // Total controls participating in layout (fixed + stretch, non-floating, visible)
    int64_t totalAllMargin = 0;            // Sum of margins (top + bottom) of all layout-participating controls -- int64_t avoids sum overflow

    // Compute each control's base size, store by category, and collect key statistics
    for (auto pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }

        UiMargin rcMargin = pControl->GetMargin();
        UiEstSize estSize = pControl->EstimateSize(szAvailable);
        UiSize sz = UiSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());

        // Handle width (stretch type)
        if (estSize.cx.IsStretch()) {
            sz.cx = (CalcStretchValue(estSize.cx, szAvailable.cx) - rcMargin.left - rcMargin.right);
        }
        // Clamp width within min/max limits
        sz.cx = std::clamp(sz.cx, pControl->GetMinWidth(), pControl->GetMaxWidth());
        sz.cx = std::max(sz.cx, 0);
        estSize.cx.SetInt32(sz.cx);

        // Handle height (fixed/stretch categorization)
        if (estSize.cy.IsStretch()) {
            cyStretchPercentageTotal += estSize.cy.GetStretchPercentValue();
            totalAllControlsCount++;  // Count total controls participating in layout
            totalAllMargin += rcMargin.top + rcMargin.bottom;  // Accumulate sum of all control margins (top + bottom)
            stretchControls.push_back(pControl);
            stretchItemsMap[pControl] = estSize;
        }
        else {
            // Clamp height within min/max limits (fixed control's own height)
            sz.cy = std::clamp(sz.cy, pControl->GetMinHeight(), pControl->GetMaxHeight());
            sz.cy = std::max(sz.cy, 0);
            estSize.cy.SetInt32(sz.cy);

            cyFixedSelfTotal += sz.cy;  // Accumulate total own height of fixed controls (excluding margins)
            // Accumulate total height of fixed controls (including margins, excluding spacing)
            if (sz.cy > 0) {
                //Fixed controls with height 0 are skipped during layout; their margins and spacing should not participate in calculation
                totalAllControlsCount++;
                totalAllMargin += rcMargin.top + rcMargin.bottom;
                cyFixedTotal += (sz.cy + rcMargin.top + rcMargin.bottom);
            }
            itemsMap[pControl] = estSize;
        }
    }

    // Ensure the stretch percentage base is at least 100 (used only for ratio calculation, does not affect rule evaluation)
    int32_t cyStretchPercentBase = std::max(cyStretchPercentageTotal, 100);

    // Handle height distribution for stretch controls
    if ((cyFixedTotal < rc.Height()) && !stretchControls.empty()) {
        const int32_t totalSpacing = (totalAllControlsCount - 1) * GetChildMarginY();  // Total spacing (for all layout-participating controls; vertical direction uses Y-axis spacing)

        // I. Calculate total allocatable space (strictly by formula; vertical direction uses height)
        // Total allocatable space = total height - total own height of fixed controls - sum of all control margins (top + bottom) - total spacing
        // Use int64_t intermediate calculations to avoid overflow, then clamp to int32_t
        int64_t totalUsableSpace64 = (int64_t)rc.Height() - (int64_t)cyFixedSelfTotal - totalAllMargin - (int64_t)totalSpacing;
        int32_t totalUsableSpace = (int32_t)std::max<int64_t>(totalUsableSpace64, 0);

        // Collect min/max height requirements of stretch controls
        struct StretchInfo {
            Control* pCtrl;
            UiEstSize estSize;
            UiMargin margin;
            int32_t minHeight;   // Control's own minimum height
            int32_t maxHeight;   // Control's own maximum height
            int32_t finalHeight; // Final height (own)
        };
        std::vector<StretchInfo> stretchInfos;
        stretchInfos.reserve(stretchControls.size());
        int32_t totalStretchMin = 0;  // Sum of minimum own heights of stretch controls

        for (auto pControl : stretchControls) {
            auto& estSize = stretchItemsMap[pControl];
            UiMargin margin = pControl->GetMargin();
            int32_t minH = pControl->GetMinHeight();
            int32_t maxH = pControl->GetMaxHeight();

            stretchInfos.push_back({
                pControl, estSize, margin,
                minH, maxH, 0
                });
            totalStretchMin += minH;
        }

        // II. Distribute height by scenario (following all rules)
        if (totalUsableSpace == 0) {
            // Scenario 0: total allocatable space is 0; set all stretch control heights to 0 (avoid layout overflow)
            for (auto& info : stretchInfos) {
                info.finalHeight = 0;
            }
        }
        else if (totalStretchMin <= totalUsableSpace) {
            // Scenario 1: available space satisfies minimum height requirements of all stretch controls
            // 1. Compute target height as total allocatable space * ratio (rule 2)
            for (auto& info : stretchInfos) {
                int32_t targetHeight = static_cast<int32_t>((float)info.estSize.cy.GetStretchPercentValue() * totalUsableSpace / cyStretchPercentBase + 0.5f);
                // 2. Subject to min/max limits (rule 3)
                info.finalHeight = std::clamp(targetHeight, info.minHeight, info.maxHeight);
            }

            // 3. Compute current total stretch height and handle remaining/excess space (rules 6, 7, 8)
            int32_t currentStretchTotal = 0;
            for (auto& info : stretchInfos) {
                currentStretchTotal += info.finalHeight;
            }

            int32_t diff = totalUsableSpace - currentStretchTotal;
            if (diff > 0) {
                // Space remains: force distribution only when ratio >= 100 (rule 6)
                if (cyStretchPercentageTotal >= 100) {
                    // Compute total distributable extra space (sum of maxHeight - finalHeight over all controls)
                    int64_t totalAdjustableSpace = 0;
                    for (auto& info : stretchInfos) {
                        totalAdjustableSpace += (info.maxHeight - info.finalHeight);
                    }
                    if (totalAdjustableSpace <= 0) {
                        // No adjustable space available; exit directly
                    }
                    else {
                        int32_t remainingDiff = diff;
                        // Batch distribution: distribute most of diff proportionally
                        for (auto& info : stretchInfos) {
                            if (remainingDiff <= 0) break;
                            int64_t ctrlAdjustable = info.maxHeight - info.finalHeight;
                            if (ctrlAdjustable <= 0) continue;

                            // Distribute the current control's adjustable space proportionally (optimized with integer arithmetic to avoid floating-point precision issues)
                            int64_t batchAdd = (ctrlAdjustable * remainingDiff) / totalAdjustableSpace;
                            // Correct calculation deviation (ensure it does not exceed remaining diff or the control's adjustable space)
                            batchAdd = std::min({ batchAdd, (int64_t)remainingDiff, ctrlAdjustable });
                            if (batchAdd > 0) {
                                // Verify batchAdd is within int32_t range
                                ASSERT(batchAdd <= static_cast<int64_t>(INT32_MAX));
                                int32_t batchAdd32 = ui::TruncateToInt32(batchAdd);
                                info.finalHeight += batchAdd32;
                                remainingDiff -= batchAdd32;
                                totalAdjustableSpace -= batchAdd;
                            }
                        }

                        // Remaining small amount of diff (usually 0 to total control count); distribute pixel by pixel
                        while (remainingDiff > 0) {
                            bool allocated = false;
                            for (auto& info : stretchInfos) {
                                if (info.finalHeight < info.maxHeight) {
                                    info.finalHeight += 1;
                                    remainingDiff -= 1;
                                    allocated = true;
                                    if (remainingDiff <= 0) break;
                                }
                            }
                            if (!allocated) break;
                        }
                    }
                }
            }
            else if (diff < 0) {
                // Space excess: must shrink regardless of whether ratio >= 100 (rule 8)
                int32_t reduceDiff = -diff; // Avoid operating on negative values
                // Compute total shrinkable space (sum of finalHeight - minHeight over all controls)
                int64_t totalAdjustableSpace = 0;
                for (auto& info : stretchInfos) {
                    totalAdjustableSpace += (info.finalHeight - info.minHeight);
                }
                if (totalAdjustableSpace <= 0) {
                    // No adjustable space available; exit directly
                }
                else {
                    int32_t remainingDiff = reduceDiff;
                    // Batch shrink: shrink most of diff proportionally
                    for (auto& info : stretchInfos) {
                        if (remainingDiff <= 0) break;
                        int64_t ctrlAdjustable = info.finalHeight - info.minHeight;
                        if (ctrlAdjustable <= 0) continue;

                        // Shrink the current control's adjustable space proportionally (integer arithmetic avoids precision issues)
                        int64_t batchSub = (ctrlAdjustable * remainingDiff) / totalAdjustableSpace;
                        // Correct calculation deviation (ensure it does not exceed remaining diff or the control's adjustable space)
                        batchSub = std::min({ batchSub, (int64_t)remainingDiff, ctrlAdjustable });
                        if (batchSub > 0) {
                            // Verify batchSub is within int32_t range
                            ASSERT(batchSub <= static_cast<int64_t>(INT32_MAX));
                            int32_t batchSub32 = ui::TruncateToInt32(batchSub);
                            info.finalHeight -= batchSub32;
                            remainingDiff -= batchSub32;
                            totalAdjustableSpace -= batchSub;
                        }
                    }

                    // Remaining small amount of diff (usually 0 to total control count); shrink pixel by pixel
                    while (remainingDiff > 0) {
                        bool reduced = false;
                        for (auto& info : stretchInfos) {
                            if (info.finalHeight > info.minHeight) {
                                info.finalHeight -= 1;
                                remainingDiff -= 1;
                                reduced = true;
                                if (remainingDiff <= 0) break;
                            }
                        }
                        if (!reduced) break; // No adjustable space available
                    }
                }
            }
        }
        else {
            // Scenario 2: insufficient available space; prioritize showing upper controls (vertical order)
            int32_t remainingSpace = totalUsableSpace;
            for (auto& info : stretchInfos) {
                if (remainingSpace <= 0) break;

                // Allocate minimum height first
                int32_t allocHeight = std::min(info.minHeight, remainingSpace);
                info.finalHeight = allocHeight;
                remainingSpace -= allocHeight;
            }

            // If space still remains, distribute it to upper controls (proportionally)
            if (remainingSpace > 0) {
                for (auto& info : stretchInfos) {
                    if (remainingSpace <= 0) break;
                    if (info.finalHeight >= info.maxHeight) continue;

                    int32_t maxAdd = info.maxHeight - info.finalHeight;
                    int32_t addHeight = static_cast<int32_t>(
                        1.0f * info.estSize.cy.GetStretchPercentValue() * remainingSpace / cyStretchPercentBase + 0.5f
                        );
                    addHeight = std::min({ addHeight, maxAdd, remainingSpace });

                    info.finalHeight += addHeight;
                    remainingSpace -= addHeight;
                }
            }
        }

        // Update stretch control sizes in itemsMap
        for (auto& info : stretchInfos) {
            info.estSize.cy.SetInt32(info.finalHeight);
            itemsMap[info.pCtrl] = info.estSize;
        }
    }

    // Handle stretch controls that received no space (set height to 0)
    for (auto pControl : stretchControls) {
        if (itemsMap.find(pControl) == itemsMap.end()) {
            UiEstSize estSize;
            estSize.cy.SetInt32(0);
            itemsMap[pControl] = estSize;
        }
    }
    //Compute final positions of child controls (in the order: top margin + control height + bottom margin + spacing)
    std::vector<Control*> childrenControlList;  // Control list
    std::vector<UiRect> childrenControlRects;   // Position and size of controls
    childrenControlList.reserve(items.size());
    childrenControlRects.reserve(items.size());
    UiRect childrenRect;                        // Original child-control bounds (before alignment)
    int32_t nPosX = rc.left;
    int32_t nPosY = rc.top;
    bool isFirstControl = true; // Marks the first control; no spacing is added before the first control

    for (auto pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible() || pControl->IsFloat()) {
            continue;
        }

        UiRect rcChild;
        auto estSizeIter = itemsMap.find(pControl);
        if ((estSizeIter == itemsMap.end()) || (estSizeIter->second.cy.GetInt32() <= 0)) {
            // Height is 0; skip layout
            rcChild = { nPosX, nPosY, nPosX, nPosY };
        }
        else {
            // Lay out a single control (strictly following the layout plan)
            const UiEstSize& estSize = estSizeIter->second;
            UiMargin rcMargin = pControl->GetMargin();

            // Handle spacing uniformly (added before every control except the first)
            if (!isFirstControl) {
                nPosY += GetChildMarginY();  // Vertical direction uses Y-axis spacing
            }
            isFirstControl = false;

            // Vertical position calculation (including margins)
            nPosY += rcMargin.top;           // Top margin
            rcChild.top = nPosY;
            rcChild.bottom = rcChild.top + estSize.cy.GetInt32(); // Control's own height
            nPosY = rcChild.bottom + rcMargin.bottom; // Bottom margin

            // Horizontal position calculation (alignment handling)
            rcChild.left = nPosX + rcMargin.left;
            rcChild.right = rcChild.left + estSize.cx.GetInt32();

            // Handle horizontal alignment (based on the container area with padding removed)
            HorAlignType hAlign = pControl->GetHorAlignType();
            if (hAlign == HorAlignType::kAlignCenter || hAlign == HorAlignType::kAlignRight) {
                UiRect rcValidArea = rc; // Valid container area (padding already removed)

                // Subtract the control's outer margins
                rcValidArea.left += rcMargin.left;
                rcValidArea.right -= rcMargin.right;

                int32_t nOffset = rcValidArea.Width() - rcChild.Width();
                if (nOffset > 0) {
                    if (hAlign == HorAlignType::kAlignCenter) {
                        rcChild.Offset(nOffset / 2, 0);
                    }
                    else if (hAlign == HorAlignType::kAlignRight) {
                        rcChild.Offset(nOffset, 0);
                    }
                }
            }

            // Update original child-control bounds (including margins)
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

    // Handle overall vertical alignment of child controls (center/bottom)
    UiRect fullChildrenRect = childrenRect;     // Overall child-control bounds (including alignment offset)
    UiRect alignedChildrenRect = childrenRect;  // Actual child-control bounds after alignment
    const VerAlignType vAlign = GetChildVAlignType();  // Vertical alignment type
    int32_t containerHeight = rc.Height();

    if (((vAlign == VerAlignType::kAlignCenter) || (vAlign == VerAlignType::kAlignBottom)) &&
        childrenRect.Height() > 0 &&
        childrenRect.Height() < containerHeight) {

        int32_t nOffsetY = 0;
        if (vAlign == VerAlignType::kAlignCenter) {
            nOffsetY = (containerHeight - childrenRect.Height()) / 2;
        }
        else if (vAlign == VerAlignType::kAlignBottom) {
            nOffsetY = containerHeight - childrenRect.Height();
        }

        // Apply vertical offset
        if (nOffsetY != 0) {
            alignedChildrenRect.Offset(0, nOffsetY);
            for (UiRect& rcChild : childrenControlRects) {
                rcChild.Offset(0, nOffsetY);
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
                SetFloatPos(pControl, rc);  // Floating control positioning logic matches horizontal layout (usually based on the parent container)
            }
        }
    }

    // Compute the final returned size (including parent container padding)
    UiPadding rcPadding = (GetOwner() != nullptr) ? GetOwner()->GetPadding() : UiPadding();
    UiSize64 resultSize(
        (int64_t)std::max(fullChildrenRect.Width() + rcPadding.left + rcPadding.right, 0),
        (int64_t)std::max(fullChildrenRect.Height() + rcPadding.top + rcPadding.bottom, 0)
    );
    return resultSize;
}

UiSize64 VLayout::EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable)
{
    // Width: maximum width of all valid child controls (including margins) + container padding
    // Height: sum of heights of all valid child controls (including margins) + spacing between child controls + container padding
    // Valid child controls: visible, non-floating; stretch controls use their minimum size in calculation
    UiSize64 totalSize(0, 0);  // 64-bit calculation avoids overflow
    int32_t validCount = 0;    // Count valid controls participating in spacing calculation (with height or margin)

    // Only after subtracting container padding is it the usable area for child controls: this must match the real layout (DeflatePadding in ArrangeChildren)
    // with the same basis, otherwise auto-wrapping child controls estimate height from an overly large width, making the container height too small and clipping content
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

        // Handle width (including stretch logic and bounds limits)
        int32_t itemWidth = 0;
        if (estSize.cx.IsStretch()) {
            itemWidth = std::max(minWidth, 0);  // Stretch controls use minimum width (at least 0)
        }
        else {
            // Non-stretch controls: clamp to [minWidth, maxWidth] with std::clamp
            itemWidth = std::clamp(estSize.cx.GetInt32(), minWidth, maxWidth);
        }

        // Handle height (including stretch logic and bounds limits)
        int32_t itemHeight = 0;
        if (estSize.cy.IsStretch()) {
            itemHeight = std::max(minHeight, 0);  // Stretch controls use minimum height (at least 0)
        }
        else {
            // Non-stretch controls: clamp to [minHeight, maxHeight] with std::clamp
            itemHeight = std::clamp(estSize.cy.GetInt32(), minHeight, maxHeight);
        }

        // Compute maximum width (including control width and left/right margins; unconditionally included in comparison)
        if (itemWidth > 0) {
            int64_t widthWithMargin = (int64_t)itemWidth + rcMargin.left + rcMargin.right;
            if (widthWithMargin > totalSize.cx) {
                totalSize.cx = widthWithMargin;
            }
        }

        // Accumulate height (including control height and top/bottom margins; unconditionally counted)
        if (itemHeight > 0) {
            int64_t heightWithMargin = (int64_t)itemHeight + rcMargin.top + rcMargin.bottom;
            totalSize.cy += heightWithMargin;

            // Count valid controls (when they have height or margin, they participate in spacing calculation)
            validCount++;
        }
    }

    // Accumulate spacing between child controls (when valid control count > 1; vertical direction uses ChildMarginY)
    if (validCount > 1) {
        totalSize.cy += (int64_t)(validCount - 1) * GetChildMarginY();
    }

    // Accumulate container padding (unconditionally counted; rcPadding was computed at the start of the function)
    totalSize.cx += rcPadding.left + rcPadding.right;
    totalSize.cy += rcPadding.top + rcPadding.bottom;

    // Only check configuration when both width and height are 0 (avoid misjudging a valid stretch layout)
    if (totalSize.cx == 0 && totalSize.cy == 0) {
        CheckConfig(items);
    }

    return totalSize;
}

} // namespace ui

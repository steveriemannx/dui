#include "dui/Layout/VTileLayout.h"
#include "dui/Core/Box.h"
#include "dui/Utils/AttributeUtil.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Utils/StringUtil.h"
#include <numeric>

namespace ui 
{
VTileLayout::VTileLayout(): 
    m_nColumns(0), 
    m_bAutoCalcColumns(false),
    m_bScaleDown(true),
    m_bAutoCalcItemWidth(false)
{
    // Center alignment by default
    SetChildHAlignType(HorAlignType::kAlignCenter);
}

bool VTileLayout::SetAttribute(const std::string& strName, const std::string& strValue, const DpiManager& dpiManager)
{
    bool hasAttribute = true;
    if ((strName == "item_size") || (strName == "itemsize")) {
        UiSize szItem;
        AttributeUtil::ParseSizeValue(strValue.c_str(), szItem);
        dpiManager.ScaleSize(szItem);
        SetItemSize(szItem, true);
    }
    else if ((strName == "columns") || (strName == "rows")) {
        if (strValue == "auto") {
            // Automatically calculate column count
            SetAutoCalcColumns(true);
        }
        else {
            SetAutoCalcColumns(false);
            SetColumns(StringUtil::StringToInt32(strValue));
        }
    }
    else if (strName == "auto_calc_item_size") {
        SetAutoCalcItemWidth(StringUtil::IsValueTrue(strValue));
    }
    else if ((strName == "scale_down") || (strName == "scaledown")) {
        SetScaleDown(StringUtil::IsValueTrue(strValue));
    }
    else {
        hasAttribute = BaseClass::SetAttribute(strName, strValue, dpiManager);
    }
    return hasAttribute;
}

UiSize VTileLayout::CalcEstimateSize(Control* pControl, const UiSize& szItem, const UiRect& rc)
{
    if ((pControl == nullptr) || !pControl->IsVisible()) {
        return UiSize();
    }
    
    // Estimated available area; always use the total area
    UiMargin rcMargin = pControl->GetMargin();
    int32_t width = rc.Width() - rcMargin.left - rcMargin.right;
    int32_t height = rc.Height() - rcMargin.top - rcMargin.bottom;
    UiSize szAvailable(width, height);
    szAvailable.Validate();
    UiEstSize estSize = pControl->EstimateSize(szAvailable);
    UiSize childSize(estSize.cx.GetInt32(), estSize.cy.GetInt32());
    if (estSize.cy.IsStretch()) {
        childSize.cy = szItem.cy;
    }
    if (childSize.cy < pControl->GetMinHeight()) {
        childSize.cy = pControl->GetMinHeight();
    }
    if (childSize.cy > pControl->GetMaxHeight()) {
        childSize.cy = pControl->GetMaxHeight();
    }

    if (estSize.cx.IsStretch()) {
        childSize.cx = szItem.cx;
    }
    if (childSize.cx < pControl->GetMinWidth()) {
        childSize.cx = pControl->GetMinWidth();
    }
    if (childSize.cx > pControl->GetMaxWidth()) {
        childSize.cx = pControl->GetMaxWidth();
    }
    return childSize;
}

void VTileLayout::CalcTileColumns(const std::vector<ItemSizeInfo>& normalItems, const UiRect& rc,
                                 int32_t tileWidth, int32_t childMarginX, int32_t childMarginY,
                                 int32_t& nColumns)
{
    nColumns = 0;
    if (tileWidth <= 0) {
        // First calculate the tile control width, then compute the column count from that width
        int32_t maxWidth = 0;
        int64_t areaTotal = 0;
        const int64_t maxArea = (int64_t)rc.Width() * rc.Height();
        for (const ItemSizeInfo& itemSizeInfo : normalItems) {
            UiMargin rcMargin = itemSizeInfo.pControl->GetMargin();
            UiSize childSize(itemSizeInfo.cx, itemSizeInfo.cy);
            if (childSize.cx > 0) {
                maxWidth = std::max(maxWidth, childSize.cx + rcMargin.left + rcMargin.right);
            }
            int32_t childWidth = childSize.cx;
            int32_t childHeight = childSize.cy;
            if (childWidth > 0) {
                childWidth += childMarginX;
            }            
            if (childHeight > 0) {
                childHeight += childMarginY;
            }
            areaTotal += ((int64_t)childWidth * childHeight);
            if (areaTotal > maxArea) {
                // Estimate based on the currently visible display area
                break;
            }
        }
        // Take the maximum visible control width as the width of each item
        tileWidth = maxWidth;
    }
    if (tileWidth > 0) {
        // Use the configured width as the tile control width and calculate the column count from it
        int32_t totalWidth = rc.Width();
        while (totalWidth > 0) {
            totalWidth -= tileWidth;
            if (nColumns != 0) {
                totalWidth -= childMarginX;
            }
            if (totalWidth >= 0) {
                ++nColumns;
            }
        }
    }
}

UiSize64 VTileLayout::EstimateFloatSize(Control* pControl, const UiRect& rc)
{
    ASSERT(pControl != nullptr);
    if ((pControl == nullptr) || !pControl->IsVisible()) {
        return UiSize64();
    }
    UiMargin margin = pControl->GetMargin();
    UiSize childSize = CalcEstimateSize(pControl, UiSize(0, 0), rc);
    if (childSize.cx > 0) {
        childSize.cx += (margin.left + margin.right);
    }
    if (childSize.cy > 0) {
        childSize.cy += (margin.top + margin.bottom);
    }    
    return UiSize64(childSize.cx, childSize.cy);
}

UiSize64 VTileLayout::ArrangeFloatChild(const std::vector<Control*>& items,
                                       const UiRect& rc,
                                       const UiSize& szItem,
                                       bool bEstimateOnly,
                                       std::vector<ItemSizeInfo>& normalItems)
{
    int64_t cxNeededFloat = 0;    // Total width needed by floating controls
    int64_t cyNeededFloat = 0;    // Total height needed by floating controls
    for (Control* pControl : items) {
        if ((pControl == nullptr) || !pControl->IsVisible()) {
            continue;
        }
        if (pControl->IsFloat()) {
            // Floating control
            UiSize64 floatSize;
            if (!bEstimateOnly) {
                // Set the floating control's position (container alignment does not apply)
                floatSize = SetFloatPos(pControl, rc);
            }
            else {
                // Calculate the floating control size
                floatSize = EstimateFloatSize(pControl, rc);
            }
            if (cxNeededFloat < floatSize.cx) {
                cxNeededFloat = floatSize.cx;
            }
            if (cyNeededFloat < floatSize.cy) {
                cyNeededFloat = floatSize.cy;
            }
        }
        else {
            // Normal control
            UiSize childSize = CalcEstimateSize(pControl, szItem, rc);
            if ((childSize.cx <= 0) || (childSize.cy <= 0)) {
                // Zero-size, non-displayable control (possibly a stretch control)
                if (!bEstimateOnly) {
                    UiRect rcPos(rc);
                    rcPos.right = rcPos.left;
                    rcPos.bottom = rcPos.top;
                    pControl->SetPos(rcPos);
                }
            }
            else {
                ItemSizeInfo info;
                info.pControl = pControl;
                info.cx = childSize.cx;
                info.cy = childSize.cy;
                normalItems.push_back(info);
            }
        }
    }
    return UiSize64(cxNeededFloat, cyNeededFloat);
}

int32_t VTileLayout::CalcTileRowHeight(const std::vector<ItemSizeInfo>& normalItems,
                                      const std::vector<ItemSizeInfo>::const_iterator iterBegin,
                                      int32_t nColumns,
                                      const UiSize& szItem)
{
    // szItem width and height include the control's margins and padding
    ASSERT(nColumns > 0);
    int32_t cyHeight = szItem.cy;
    if (cyHeight > 0) {
        // If a height is set, prefer the configured height
        return cyHeight;
    }
    if (nColumns <= 0) {
        return 0;
    }

    int32_t iIndex = 0;
    for (auto it = iterBegin; it != normalItems.end(); ++it) {
        const ItemSizeInfo& itemSizeInfo = *it;
        UiMargin rcMargin = itemSizeInfo.pControl->GetMargin();
        UiSize szTile(itemSizeInfo.cx, itemSizeInfo.cy);

        // Keep the maximum height
        if (szTile.cy > 0) {
            cyHeight = std::max(cyHeight, szTile.cy + rcMargin.top + rcMargin.bottom);
        }

        ++iIndex;
        if ((iIndex % nColumns) == 0) {
            // Break to a new line and stop
            break;
        }
    }
    return cyHeight;
}

UiSize VTileLayout::CalcTilePosition(const ItemSizeInfo& itemSizeInfo,
                                    int32_t tileWidth, int32_t tileHeight,
                                    const UiPoint& ptTile, bool bScaleDown, UiRect& szTilePos)
{
    szTilePos.Clear();
    // Target area size (width and height)
    UiSize szItem(tileWidth, tileHeight);
    szItem.Validate();

    // Tile control size (width and height), including margins
    UiMargin rcMargin = itemSizeInfo.pControl->GetMargin();
    UiSize childSize(itemSizeInfo.cx + rcMargin.left + rcMargin.right, 
                     itemSizeInfo.cy + rcMargin.top + rcMargin.bottom);
    childSize.Validate();

    if ((szItem.cx == 0) && (childSize.cx > 0)) {
        szItem.cx = childSize.cx;
    }
    if ((childSize.cx == 0) && (szItem.cx > 0)) {
        childSize.cx = szItem.cx;
    }

    if ((szItem.cy == 0) && (childSize.cy > 0)) {
        szItem.cy = childSize.cy;
    }
    if ((childSize.cy == 0) && (szItem.cy > 0)) {
        childSize.cy = szItem.cy;
    }
    
    int32_t cxWidth = szItem.cx;    // Width of each control (tile) (dynamically calculated)
    int32_t cyHeight = szItem.cy;    // Height of each control (tile) (dynamically calculated)

    // Target area rectangle (top-left coordinates, width and height)
    UiRect rcTile(ptTile.x, ptTile.y, ptTile.x + cxWidth, ptTile.y + cyHeight);

    // Scale the control proportionally (margins must be excluded when scaling)
    UiRect rcRealTile = rcTile;
    rcRealTile.Deflate(rcMargin);
    UiSize realSize(childSize.cx - rcMargin.left - rcMargin.right,
                    childSize.cy - rcMargin.top - rcMargin.bottom);
    if (bScaleDown && 
        (rcRealTile.Width() > 0) && (rcRealTile.Height() > 0) &&
        (realSize.cx > 0) && (realSize.cy > 0) ) {
        if ((realSize.cx > rcRealTile.Width()) || (realSize.cy > rcRealTile.Height())) {
            // Scaling conditions met; scale proportionally
            double cx = realSize.cx;
            double cy = realSize.cy;
            double cxRatio = cx / rcRealTile.Width();
            double cyRatio = cy / rcRealTile.Height();
            if (cxRatio > cyRatio) {
                ASSERT(realSize.cx > rcRealTile.Width());
                double ratio = cx / realSize.cy;
                realSize.cx = rcRealTile.Width();
                realSize.cy = static_cast<int32_t>(realSize.cx / ratio + 0.5);
            }
            else {
                ASSERT(realSize.cy > rcRealTile.Height());
                double ratio = cy / realSize.cx;
                realSize.cy = rcRealTile.Height();
                realSize.cx = static_cast<int32_t>(realSize.cy / ratio + 0.5);
            }
        }
    }

    // rcTile includes margins, realSize excludes margins (container alignment does not apply)
    szTilePos = GetFloatPos(itemSizeInfo.pControl, rcTile, realSize);
    if (szTilePos.left < ptTile.x) {
        // If the control is larger than the bounds, align to the left
        int32_t width = szTilePos.Width();
        szTilePos.left = ptTile.x;
        szTilePos.right = ptTile.x + width;
    }
    if (szTilePos.top < ptTile.y) {
        // If the control is larger than the bounds, align to the top
        int32_t height = szTilePos.Height();
        szTilePos.top = ptTile.y;
        szTilePos.bottom = ptTile.y + height;
    }
    return UiSize(cxWidth, cyHeight);
}

UiSize64 VTileLayout::ArrangeChildren(const std::vector<Control*>& items, UiRect rc, bool bEstimateOnly)
{
    // Overall layout strategy:
    // (1) Horizontally avoid exceeding the bounds as much as possible (unless the first element of a row is wider than rc, in which case it overflows horizontally),
    //     and vertically the bounds may be exceeded.
    // (2) Tile aspect ratio: by default keep the aspect ratio while shrinking to fit the target display area (m_bScaleDown controls this behavior).
    //     If width or height is scaled, keep the aspect ratio to avoid distortion;
    //     however SetScaleDown() provides an option not to preserve the aspect ratio, in which case bounds may be exceeded.
    // (3) In non-free mode, if m_bAutoCalcColumns is true, m_nColumns is set to zero
    // Several layout cases:
    // (1) !m_bAutoCalcColumns && (m_nColumns == 0) && (m_szItem.cx == 0)
    //     Layout strategy: 1. Columns: free layout, no fixed columns; wrap to the next line when reaching the boundary (each row may have a different column count);
    //                  2. Tile control width: display at its actual width;
    //                  3. Tile control height:
    //                    (1) If m_szItem.cy > 0: constrained to the fixed m_szItem.cy
    //                    (2) If m_szItem.cy == 0: display at its actual height;
    // (2) (m_nColumns == 0) && (m_szItem.cx > 0)
    //     Layout strategy: 1. Columns: calculate the fixed column count from rc.Width() and m_szItem.cx;
    //                  2. Tile control width: fixed at m_szItem.cx;
    //                  3. Tile control height:
    //                  (1) If m_szItem.cy > 0: constrained to the fixed m_szItem.cy
    //                  (2) If m_szItem.cy == 0: display at its actual height;
    // (3) (m_nColumns > 0) && (m_szItem.cx == 0)
    //     Layout strategy: 1. Columns: fixed at m_nColumns;
    //                  2. Tile control width: display at its actual width;
    //                  3. Tile control height:
    //                  (1) If m_szItem.cy > 0: constrained to the fixed m_szItem.cy
    //                  (2) If m_szItem.cy == 0: display at its actual height;
    // (4) (m_nColumns > 0) && (m_szItem.cx > 0)
    //     Layout strategy: 1. Columns: fixed at m_nColumns;
    //                  2. Tile control width: fixed at m_szItem.cx;
    //                  3. Tile control height:
    //                  (1) If m_szItem.cy > 0: constrained to the fixed m_szItem.cy
    //                  (2) If m_szItem.cy == 0: display at its actual height;

    if (IsFreeLayout()) {
        // Arrange controls using free layout (no fixed column count, making full use of display space to show as much content as possible)
        return ArrangeChildFreeLayout(items, rc, bEstimateOnly);
    }
    else {
        if ((GetColumns() > 0) && IsAutoCalcItemWidth()) {
            // Fixed columns are set and automatic child width calculation is enabled
            UiRect rect = rc;
            DeflatePadding(rect); // Subtract padding; the remainder is the available area
            int32_t nNewItemWidth = 0;
            if (AutoCalcItemWidth(GetColumns(), GetChildMarginX(), rect.Width(), nNewItemWidth)) {
                UiSize szNewItemSize = GetItemSize();
                szNewItemSize.cx = nNewItemWidth;
                SetItemSize(szNewItemSize, false);
            }
        }
        std::vector<int32_t> inColumnWidths;
        std::vector<int32_t> outColumnWidths;
        ArrangeChildNormal(items, rc, true, inColumnWidths, outColumnWidths);
        inColumnWidths.swap(outColumnWidths);
        return ArrangeChildNormal(items, rc, bEstimateOnly, inColumnWidths, outColumnWidths);
    }
}

bool VTileLayout::IsFreeLayout() const
{
    return (!m_bAutoCalcColumns && (m_nColumns == 0) && (m_szItem.cx == 0) && m_szItem.cy == 0);
}

UiSize64 VTileLayout::ArrangeChildNormal(const std::vector<Control*>& items,
                                        UiRect rect,
                                        bool bEstimateOnly,
                                        const std::vector<int32_t>& inColumnWidths,
                                        std::vector<int32_t>& outColumnWidths) const
{
    ASSERT(!IsFreeLayout());
    DeflatePadding(rect); // Subtract padding; the remainder is the available area
    const UiRect& rc = rect;

    // Arrange floating controls and filter out hidden and non-displayable controls
    // Stretch-type child controls: displayable if (m_szItem.cx > 0) && (m_szItem.cy > 0) is true, otherwise filtered out
    std::vector<ItemSizeInfo> normalItems;
    ArrangeFloatChild(items, rc, m_szItem, bEstimateOnly, normalItems); // Total width and height needed by floating controls

    int32_t nColumns = m_nColumns;  // Column count (configured value)
    if (m_bAutoCalcColumns) {
        // If automatic column calculation is enabled, recalculate the column count
        nColumns = 0;
    }
    if (nColumns <= 0) {
        CalcTileColumns(normalItems, rc, m_szItem.cx, GetChildMarginX(), GetChildMarginY(), nColumns);
    }
    if (nColumns < 1) {
        // When an exact calculation is not possible, default to 1
        nColumns = 1;
    }

    // Column width setting, fixed value
    std::vector<int32_t> fixedColumnWidths = inColumnWidths;
    if (m_szItem.cx > 0) {
        fixedColumnWidths.clear();
        fixedColumnWidths.resize(nColumns, m_szItem.cx);
    }

    int32_t cyRowHeight = 0;   // Height of each row of controls (tiles) (dynamically calculated)

    std::vector<int32_t> rowHeights;   // Height of each row, calculated value
    std::vector<int32_t> columnWidths; // Width of each column, calculated value
    columnWidths.resize(nColumns);
    rowHeights.resize(1);

    int32_t nRowTileCount = 0;  // Number of tile controls in this row
    int32_t nRowIndex = 0;      // Current row index

    int32_t xPosLeft = rc.left; // Left coordinate of the first column
    // Left coordinate of the control display content
    if (!bEstimateOnly && !fixedColumnWidths.empty()) {
        int32_t cxTotal = std::accumulate(fixedColumnWidths.begin(), fixedColumnWidths.end(), 0);
        if (fixedColumnWidths.size() > 1) {
            cxTotal += ((int32_t)fixedColumnWidths.size() - 1) * GetChildMarginX();
        }
        if (cxTotal < rc.Width()) {
            HorAlignType hAlign = GetChildHAlignType();
            if (hAlign == HorAlignType::kAlignCenter) {
                // Center alignment
                xPosLeft = rc.CenterX() - cxTotal / 2;
            }
            else if (hAlign == HorAlignType::kAlignRight) {
                // Right alignment
                xPosLeft = rc.right - cxTotal;
            }
        }
    }

    UiPoint ptTile(xPosLeft, rc.top);    // Top-left coordinates of each control (tile)
    for( auto it = normalItems.begin(); it != normalItems.end(); ++it ) {
        const ItemSizeInfo& itemSizeInfo = *it;
        Control* pControl = itemSizeInfo.pControl;
        if (pControl == nullptr) {
            continue;
        }
        if (nRowTileCount == 0) {
            // Start of a row; calculate its height
            nRowTileCount = nColumns;
            cyRowHeight = CalcTileRowHeight(normalItems, it, nColumns, m_szItem);
            ASSERT(cyRowHeight > 0);// Cannot be zero
        }
        
        const int32_t colIndex = nColumns - nRowTileCount;// Current column index [0, nColumns)
        int32_t fixedColumnWidth = 0; // Current column width passed in, fixed value
        if (((int32_t)fixedColumnWidths.size() == nColumns) &&
            (colIndex < (int32_t)fixedColumnWidths.size())) {
            fixedColumnWidth = fixedColumnWidths[colIndex];
        }

        // Calculate the current tile control's position, width (cxWidth), and height (cyHeight)
        UiRect rcTilePos;

        UiPoint posLeftTop = ptTile;         // Top-left coordinates of this control
        int32_t posWidth = fixedColumnWidth; // Maximum available width of this control
        int32_t posHeight = cyRowHeight;     // Maximum available height of this control
        UiSize szTileSize = CalcTilePosition(itemSizeInfo, posWidth, posHeight,
                                             posLeftTop, m_bScaleDown, rcTilePos);// Return value includes the control's margins
        
        if (!bEstimateOnly) {
            pControl->SetPos(rcTilePos);
        }

        int32_t cxWidth = szTileSize.cx;
        if (fixedColumnWidth > 0) {
            cxWidth = fixedColumnWidth;
        }

        // Calculate the maximum height of this row; height includes margins
        int32_t tileHeight = (m_szItem.cy > 0) ? m_szItem.cy : szTileSize.cy;
        rowHeights[nRowIndex] = std::max(tileHeight, rowHeights[nRowIndex]);

        --nRowTileCount;
        if(nRowTileCount == 0 ) {
            // Wrap to next row
            rowHeights.push_back(0);
            nRowIndex = (int32_t)rowHeights.size() - 1;            
            
            // Reset X and Y coordinates (start of row)
            ptTile.x = xPosLeft;
            // Move Y to the next row using the row height
            ptTile.y += cyRowHeight + GetChildMarginY();
        }
        else {
            // Same row: advance X by the current tile control width
            ptTile.x += cxWidth + GetChildMarginX();
        }        
        // Record each column width (maximum control width in that column, including margins)
        if (colIndex < (int32_t)columnWidths.size()) {
            int32_t tileWidth = (m_szItem.cx > 0) ? m_szItem.cx : cxWidth;    
            columnWidths[colIndex] = std::max(tileWidth, columnWidths[colIndex]);
        }
    }
    // When the last row is exactly full, an extra empty row (height 0) is produced; remove it to avoid counting an extra row spacing
    if ((rowHeights.size() > 1) && (rowHeights.back() == 0)) {
        rowHeights.pop_back();
    }

    // Because padding was subtracted, add padding back when calculating width and height
    UiPadding rcPadding;
    if (GetOwner() != nullptr) {
        rcPadding = GetOwner()->GetPadding();
    }
    // Calculate required width
    int64_t cxNeeded = std::accumulate(columnWidths.begin(), columnWidths.end(), 0);
    if (columnWidths.size() > 1) {
        cxNeeded += (columnWidths.size() - 1) * GetChildMarginX();
    }
    cxNeeded += ((int64_t)rcPadding.left + rcPadding.right);

    // Calculate required height
    int64_t cyNeeded = std::accumulate(rowHeights.begin(), rowHeights.end(), 0);
    if (rowHeights.size() > 1) {
        cyNeeded += (rowHeights.size() - 1) * GetChildMarginY();
    }
    cyNeeded += ((int64_t)rcPadding.top + rcPadding.bottom);

    outColumnWidths.swap(columnWidths);
    UiSize64 size(cxNeeded, cyNeeded);
    return size;
}

UiSize64 VTileLayout::ArrangeChildFreeLayout(const std::vector<Control*>& items, 
                                            UiRect rect, bool bEstimateOnly) const
{
    const UiRect rcBox = rect; // Container rectangle
    DeflatePadding(rect); // Subtract padding; the remainder is the available area
    const UiRect& rc = rect;

    // Arrange floating controls and filter out hidden and non-displayable controls
    // Stretch-type child controls: displayable if (m_szItem.cx > 0) && (m_szItem.cy > 0) is true, otherwise filtered out
    std::vector<ItemSizeInfo> normalItems;
    ArrangeFloatChild(items, rc, m_szItem, bEstimateOnly, normalItems); // Total width and height needed by floating controls

    int64_t cxNeeded = 0;        // Total width needed by non-floating controls
    int64_t cyNeeded = 0;        // Total height needed by non-floating controls

    int32_t cyRowHeight = 0;    // Height of each row of controls (tiles) (dynamically calculated)

    std::vector<std::pair<Control*, UiRect>> childPosList; // Record each control's position and size
    const int32_t xPosLeft = rc.left;         // Left coordinate of the control display content; always left-aligned
    UiPoint ptTile(xPosLeft, rc.top);    // Top-left coordinates of each control (tile)
    const size_t itemCount = normalItems.size();
    for (size_t index = 0; index < itemCount; ++index) {
        const ItemSizeInfo& itemSizeInfo = normalItems[index];
        Control* pControl = itemSizeInfo.pControl;
        if (pControl == nullptr) {
            continue;
        }

        // Calculate the current tile control's position, width, and height
        UiRect rcTilePos;
        UiSize szTileSize = CalcTilePosition(itemSizeInfo, 0, 0,
                                             ptTile, m_bScaleDown, rcTilePos);
        if (rcTilePos.right >= rc.right) {
            // The right side exceeds the bounds; if not near the far left, wrap first, then display
            if (ptTile.x != xPosLeft) {
                // Wrap first, then display
                ptTile.x = xPosLeft;
                ptTile.y += cyRowHeight + GetChildMarginY();// Next row
                cyRowHeight = 0;

                szTileSize = CalcTilePosition(itemSizeInfo, 0, 0,
                                              ptTile, m_bScaleDown, rcTilePos);                
            }
        }
        if (!bEstimateOnly) {
            childPosList.push_back(std::pair<Control*, UiRect>(pControl, rcTilePos));// Record position and size for later adjustment
        }

        UiMargin rcMargin = pControl->GetMargin();
        cxNeeded = std::max((int64_t)rcTilePos.right + rcMargin.right, cxNeeded);
        cyNeeded = std::max((int64_t)rcTilePos.bottom + rcMargin.bottom, cyNeeded);

        // Update control width and row height
        int32_t cxWidth = rcTilePos.Width() + rcMargin.left + rcMargin.right;
        cyRowHeight = std::max(rcTilePos.Height() + rcMargin.top + rcMargin.bottom, cyRowHeight);

        if (rcTilePos.right >= rc.right) {
            // The current control exceeds the bounds; wrap to the next row
            ptTile.x = xPosLeft;
            ptTile.y += cyRowHeight + GetChildMarginY();// Next row
            cyRowHeight = 0;
        }
        else {
            // Do not wrap; advance X coordinate
            ptTile.x += cxWidth + GetChildMarginX();
        }
    }

    // Since right and bottom coordinates are used, subtract left and top to obtain the true width and height
    cxNeeded -= rc.left;
    cyNeeded -= rc.top;

    // Because padding was subtracted, add padding back when calculating width and height
    UiPadding rcPadding;
    if (GetOwner() != nullptr) {
        rcPadding = GetOwner()->GetPadding();
    }
    cxNeeded += (rcPadding.left + rcPadding.right);
    cyNeeded += (rcPadding.top + rcPadding.bottom);

    if (bEstimateOnly) {
        // The returned width does not exceed the outer container space, since this return value becomes the container's final width
        if (cxNeeded > (rect.Width())) {
            cxNeeded = rect.Width();
        }
    }
    UiSize64 size(cxNeeded, cyNeeded);
    if (!bEstimateOnly) {
        if (size.cx < rcBox.Width()) {
            HorAlignType hAlign = GetChildHAlignType();
            int32_t nOffset = 0;
            if (hAlign == HorAlignType::kAlignCenter) {
                // Center alignment
                nOffset = (int32_t)(rcBox.Width() - size.cx) / 2;
            }
            else if (hAlign == HorAlignType::kAlignRight) {
                // Right alignment
                nOffset = (int32_t)(rcBox.Width() - size.cx);
            }
            if (nOffset != 0) {
                for (auto& iter : childPosList) {
                    Control* pControl = iter.first;
                    UiRect& rcChildPos = iter.second;
                    if (!pControl->IsFloat()) {
                        rcChildPos.Offset(nOffset, 0);
                    }
                }
            }
        }
        // Adjust child control positions
        for (const auto& iter : childPosList) {
            Control* pControl = iter.first;
            const UiRect& rcChildPos = iter.second;
            if (pControl->IsFloat()) {
                // Floating control (container alignment does not apply)
                SetFloatPos(pControl, rcChildPos);
            }
            else {
                pControl->SetPos(rcChildPos);
            }
        }
    }
    return size;
}

UiSize64 VTileLayout::EstimateLayoutSize(const std::vector<Control*>& items, UiSize szAvailable)
{
    szAvailable.Validate();
    UiRect rc(0, 0, szAvailable.Width(), szAvailable.Height());
    UiSize64 requiredSize;
    if (IsFreeLayout()) {
        requiredSize = ArrangeChildFreeLayout(items, rc, true);
    }
    else {
        if ((GetColumns() > 0) && IsAutoCalcItemWidth()) {
            // Fixed columns are set and automatic child width calculation is enabled
            UiRect rect = rc;
            DeflatePadding(rect); // Subtract padding; the remainder is the available area
            int32_t nNewItemWidth = 0;
            if (AutoCalcItemWidth(GetColumns(), GetChildMarginX(), rect.Width(), nNewItemWidth)) {
                UiSize szNewItemSize = GetItemSize();
                szNewItemSize.cx = nNewItemWidth;
                SetItemSize(szNewItemSize, false);
            }
        }
        std::vector<int32_t> inColumnWidths;
        std::vector<int32_t> outColumnWidths;
        requiredSize = ArrangeChildNormal(items, rc, true, inColumnWidths, outColumnWidths);
    }
    return requiredSize;
}

void VTileLayout::ChangeDpiScale(const DpiManager& dpiManager, uint32_t nOldDpiScale)
{
    UiSize szItem = GetItemSize();
    szItem = dpiManager.GetScaleSize(szItem, nOldDpiScale);
    SetItemSize(szItem, true);
    BaseClass::ChangeDpiScale(dpiManager, nOldDpiScale);
}

const UiSize& VTileLayout::GetItemSize() const
{
    return m_szItem;
}

void VTileLayout::SetItemSize(UiSize szItem, bool bArrange)
{
    szItem.cx = std::max(szItem.cx, 0);
    szItem.cy = std::max(szItem.cy, 0);
    if( (m_szItem.cx != szItem.cx) || (m_szItem.cy != szItem.cy) ) {
        m_szItem = szItem;
        if (bArrange && (GetOwner() != nullptr)) {
            GetOwner()->Arrange();
        }        
    }
}

int32_t VTileLayout::GetColumns() const
{
    return m_nColumns;
}

void VTileLayout::SetColumns(int32_t nCols)
{
    nCols = std::max(nCols, 0);
    if (m_nColumns != nCols) {
        m_nColumns = nCols;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }    
}

void VTileLayout::SetAutoCalcColumns(bool bAutoCalcColumns)
{
    if (m_bAutoCalcColumns != bAutoCalcColumns) {
        m_bAutoCalcColumns = bAutoCalcColumns;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool VTileLayout::IsAutoCalcColumns() const
{
    return m_bAutoCalcColumns;
}

void VTileLayout::SetScaleDown(bool bScaleDown)
{
    if (m_bScaleDown != bScaleDown) {
        m_bScaleDown = bScaleDown;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool VTileLayout::IsScaleDown() const
{
    return m_bScaleDown;
}

void VTileLayout::SetAutoCalcItemWidth(bool bAutoCalcItemWidth)
{
    if (m_bAutoCalcItemWidth != bAutoCalcItemWidth) {
        m_bAutoCalcItemWidth = bAutoCalcItemWidth;
        if (GetOwner() != nullptr) {
            GetOwner()->Arrange();
        }
    }
}

bool VTileLayout::IsAutoCalcItemWidth() const
{
    return m_bAutoCalcItemWidth;
}

bool VTileLayout::AutoCalcItemWidth(int32_t nColumns, int32_t nMarginX, int32_t szAvailable, int32_t& nItemWidth) const
{
    if ((nColumns < 1) || (szAvailable < 1)) {
        return false;
    }
    if (nMarginX < 0) {
        nMarginX = 0;
    }
    nItemWidth  = (szAvailable - (nColumns - 1) * nMarginX) / nColumns;
    return nItemWidth > 0;
}

} // namespace ui

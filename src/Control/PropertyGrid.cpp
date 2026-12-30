#include "dui/Control/PropertyGrid.h"
#include "dui/Core/GlobalManager.h"
#include "dui/Render/IRender.h"
#include "dui/Control/ColorPicker.h"
#include "dui/Control/ColorPickerRegular.h"
#include "dui/Core/WindowCreateParam.h"
#include "dui/Utils/StringConvert.h"
#include "third_party/xml/pugixml.hpp"
#include <algorithm>

namespace ui
{

PropertyGrid::PropertyGrid(Window* pWindow):
    VBox(pWindow),
    m_bHeaderCtrl(true),
    m_pHeaderCtrl(nullptr),
    m_pHeaderLeft(nullptr),
    m_pHeaderRight(nullptr),
    m_pHeaderSplit(nullptr),
    m_pDescriptionArea(nullptr),
    m_bDescriptionArea(true),
    m_pDescriptionAreaSplit(nullptr),
    m_pTreeView(nullptr),
    m_nSelectedItemIndex(Box::InvalidIndex),
    m_nLeftColumnWidth(0),
    m_bShowDescriptionToolTip(false),
    m_bEnableFilterBox(false),
    m_bEnableFilterBoxSet(false),
    m_pSearchBox(nullptr),
    m_fRowGridLineWidth(0),
    m_fColumnGridLineWidth(0)
{
    SetLeftColumnWidth(130, true);
    SetRowGridLineWidth(1.0f, true);
    SetColumnGridLineWidth(1.0f, true);

    //Set the default font for property values
    m_propertyNormalFontId = "system_regular_14";
    m_propertyModifiedFontId = "system_bold_14";
}

std::string PropertyGrid::GetType() const { return DUI_CTR_PROPERTY_GRID; }

void PropertyGrid::SetAttribute(const std::string& strName, const std::string& strValue2)
{
    std::string strValue = GetExpandVarStrings(strValue2);
    if (strName == "property_grid_xml") {
        if (!strValue.empty()) {
            m_configXml = strValue;
        }
    }
    else if (strName == "row_grid_line_width") {
        SetRowGridLineWidth(StringUtil::StringToFloat(strValue.c_str()), true);
    }
    else if (strName == "row_grid_line_color") {
        SetRowGridLineColor(strValue);
    }
    else if (strName == "column_grid_line_width") {
        SetColumnGridLineWidth(StringUtil::StringToFloat(strValue.c_str()), true);
    }
    else if (strName == "column_grid_line_color") {
        SetColumnGridLineColor(strValue);
    }
    else if (strName == "header_class") {
        SetHeaderClass(strValue);
    }
    else if (strName == "group_class") {
        SetGroupClass(strValue);
    }
    else if (strName == "group_label_class") {
        SetGroupLabelClass(strValue);
    }
    else if (strName == "property_class") {
        SetPropertyClass(strValue);
    }
    else if (strName == "property_name_label_class") {
        SetPropertyNameLabelClass(strValue);
    }
    else if (strName == "property_value_label_class") {
        SetPropertyValueLabelClass(strValue);
    }
    else if (strName == "property_edit_class") {
        SetPropertyEditClass(strValue);
    }
    else if (strName == "property_combo_class") {
        SetPropertyComboClass(strValue);
    }
    else if (strName == "property_combo_button_class") {
        SetPropertyComboButtonClass(strValue);
    }
    else if (strName == "property_date_time_class") {
        SetPropertyDateTimeClass(strValue);
    }
    else if (strName == "property_ip_address_class") {
        SetPropertyIPAddressClass(strValue);
    }
    else if (strName == "property_hot_key_class") {
        SetPropertyHotKeyClass(strValue);
    }
    else if (strName == "property_button_class") {
        SetPropertyButtonClass(strValue);
    }
    else if (strName == "property_spin_class") {
        SetPropertySpinClass(strValue);
    }
    else if (strName == "property_check_box_class") {
        SetPropertyCheckBoxClass(strValue);
    }
    else if (strName == "property_multi_line_edit_class") {
        SetPropertyMultiLineEditClass(strValue);
    }
    else if (strName == "show_description_tooltip") {
        SetShowDescriptionToolTip(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "enable_filter_box") {
        SetEnableFilterBox(StringUtil::IsValueTrue(strValue));
    }
    else if (strName == "left_column_width") {
        SetLeftColumnWidth(StringUtil::StringToInt32(strValue), true);
    }
    else if (strName == "property_font_normal") {
        SetPropertyNormalFontId(strValue);
    }
    else if (strName == "property_font_modified") {
        SetPropertyModifiedFontId(strValue);
    }
    else {
        BaseClass::SetAttribute(strName, strValue);
    }
}

void PropertyGrid::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    if (!Dpi().CheckDisplayScaleFactor(nNewDpiScale)) {
        return;
    }
    float fValue = GetRowGridLineWidth();
    fValue = Dpi().GetScaleFloat(fValue, nOldDpiScale);
    SetRowGridLineWidth(fValue, false);

    fValue = GetColumnGridLineWidth();
    fValue = Dpi().GetScaleFloat(fValue, nOldDpiScale);
    SetColumnGridLineWidth(fValue, false);

    if (!IsInited() || (m_pHeaderLeft == nullptr)) {
        m_nLeftColumnWidth = Dpi().GetScaleInt(m_nLeftColumnWidth, nOldDpiScale);
    }
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    if (IsInited() && (m_pHeaderLeft != nullptr)) {
        m_nLeftColumnWidth = GetLeftColumnWidth();
    }
}

void PropertyGrid::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    //Initialize the basic structure
    if (m_configXml.empty()) {
        //Default configuration file
        m_configXml = std::string(DUI_PUBLIC_RES_DIR) + "/property_grid/property_grid.xml";
    }
    ui::GlobalManager::Instance().FillBoxWithCache(this, FilePath(m_configXml.c_str()));
    m_pHeaderCtrl = FindSubControl("dui_property_grid_header");
    m_pHeaderLeft = dynamic_cast<Label*>(FindSubControl("dui_property_grid_header_left"));
    m_pHeaderRight = dynamic_cast<Label*>(FindSubControl("dui_property_grid_header_right"));
    m_pHeaderSplit = dynamic_cast<Split*>(FindSubControl("dui_property_grid_header_split"));
    if (m_pHeaderCtrl != nullptr) {
        ASSERT(m_pHeaderLeft != nullptr);
        ASSERT(m_pHeaderRight != nullptr);
        ASSERT(m_pHeaderSplit != nullptr);
        m_pHeaderCtrl->SetClass(GetHeaderClass());
    }
    else {
        m_bHeaderCtrl = false;
    }

    m_pDescriptionArea = dynamic_cast<RichText*>(FindSubControl("dui_property_grid_description_area"));
    m_bDescriptionArea = m_pDescriptionArea != nullptr;
    m_pDescriptionAreaSplit = dynamic_cast<Split*>(FindSubControl("dui_property_grid_description_area_split"));

    m_pTreeView = dynamic_cast<TreeView*>(FindSubControl("dui_property_grid_tree"));
    ASSERT(m_pTreeView != nullptr);

    //Attach drag response events to adjust column widths
    if (m_pHeaderSplit != nullptr) {
        m_pHeaderSplit->AttachSplitDraged([this](const EventArgs& /*args*/) {
            OnHeaderColumnResized();
            return true;
            });
    }

    //Initialize the first column width
    SetLeftColumnWidth(GetLeftColumnWidthValue(), false);

    //Associate the description area
    if ((m_pDescriptionArea != nullptr) && (m_pTreeView != nullptr)) {
        m_pTreeView->AttachSelect([this](const EventArgs& args) {
            m_nSelectedItemIndex = args.wParam;
            UpdateDescriptionArea();
            return true;
            });
    }

    //When the tree control scrolls, handle popup subwindow positions of all properties uniformly (avoid registering callbacks per property)
    if (m_pTreeView != nullptr) {
        m_pTreeView->AttachScrollPosChanged([this](const EventArgs& /*args*/) {
            OnTreeViewScrollPosChanged();
            return true;
            });
    }

    //F2/Enter key: put the currently selected property into edit state
    //Note: key events bubble up from the focused control, so AttachBubbledEvent is needed to receive them
    AttachBubbledEvent(kEventKeyDown, [this](const EventArgs& args) {
        if ((args.vkCode != kVK_F2) && (args.vkCode != kVK_RETURN)) {
            return false;
        }
        PropertyGridProperty* pProperty = GetSelectedProperty();
        if (pProperty == nullptr) {
            return false;
        }
        //Respond only when focus is on the property tree / property row / property name / property value, to avoid reentrancy from keys in the edit control
        Window* pWindow = GetWindow();
        Control* pFocus = (pWindow != nullptr) ? pWindow->GetFocusControl() : nullptr;
        if ((pFocus != m_pTreeView) && (pFocus != this) && (pFocus != pProperty) &&
            (pFocus != pProperty->GetLabelBoxLeft()) && (pFocus != pProperty->GetLabelBoxRight())) {
            return false;
        }
        if (!pProperty->IsReadOnly() && pProperty->IsEnabled()) {
            pProperty->BeginEdit();
        }
        return true;
        }, 0);

    //Filter box (effective when a search box control is declared in the configuration file)
    m_pSearchBox = dynamic_cast<RichEdit*>(FindSubControl("dui_property_grid_search_box"));
    if (m_pSearchBox != nullptr) {
        m_pSearchBox->AttachEvent(kEventTextChanged, [this](const EventArgs& /*args*/) {
            if (m_pSearchBox != nullptr) {
                SetFilterText(m_pSearchBox->GetText());
            }
            return true;
            }, 0);
        if (m_bEnableFilterBoxSet) {
            //When the enable_filter_box attribute was set in XML, apply that setting after initialization
            SetEnableFilterBox(m_bEnableFilterBox);
        }
        //Filter box close button: clicking closes the filter box and clears the search condition
        Button* pFilterCloseButton = dynamic_cast<Button*>(FindSubControl("dui_property_grid_filter_close"));
        if (pFilterCloseButton != nullptr) {
            pFilterCloseButton->AttachClick([this](const EventArgs& /*args*/) {
                SetEnableFilterBox(false);
                return true;
                });
        }
    }
}

void PropertyGrid::UpdateDescriptionArea()
{
    if (m_pDescriptionArea == nullptr) {
        return;
    }
    Control* pItem = nullptr;
    if ((m_pTreeView != nullptr) && (m_nSelectedItemIndex != Box::InvalidIndex)) {
        pItem = m_pTreeView->GetItemAt(m_nSelectedItemIndex);
    }

    std::string description;
    std::string name;
    if (pItem != nullptr) {
        PropertyGridGroup* pGroup = dynamic_cast<PropertyGridGroup*>(pItem);
        if (pGroup != nullptr) {
            description = pGroup->GetDescription();
            name = pGroup->GetGroupName();
        }
        else {
            PropertyGridProperty* pProperty = dynamic_cast<PropertyGridProperty*>(pItem);
            if (pProperty != nullptr) {
                description = pProperty->GetDescription();
                name = pProperty->GetPropertyName();
            }
        }
    }
    if (!name.empty()) {
        //Property names need escaping to avoid rich text markup contained in the name being parsed
        std::string escapedName = name;
        StringUtil::ReplaceAll("&", "&amp;", escapedName);
        StringUtil::ReplaceAll("<", "&lt;", escapedName);
        StringUtil::ReplaceAll(">", "&gt;", escapedName);
        description = "<b>" + escapedName + "</b><br/>" + description;
    }
    m_pDescriptionArea->SetText(description);
}

void PropertyGrid::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    UpdateDescriptionToolTips();
    if (!m_filterText.empty()) {
        //Property names may change; re-apply filtering
        SetFilterText(m_filterText.c_str());
    }
    UpdateDescriptionArea();
    if (bRedraw) {
        Invalidate();
    }
}

void PropertyGrid::OnTreeViewScrollPosChanged()
{
    if (m_pTreeView == nullptr) {
        return;
    }
    const UiRect viewRect = m_pTreeView->GetRect();
    const size_t itemCount = m_pTreeView->GetItemCount();
    for (size_t index = 0; index < itemCount; ++index) {
        PropertyGridProperty* pProperty = dynamic_cast<PropertyGridProperty*>(m_pTreeView->GetItemAt(index));
        if ((pProperty == nullptr) || !pProperty->IsVisible()) {
            continue;
        }
        //Handle only currently visible properties to avoid useless traversal when there are many properties
        const UiRect itemRect = pProperty->GetRect();
        if (itemRect.IsEmpty() || (itemRect.bottom <= viewRect.top) || (itemRect.top >= viewRect.bottom)) {
            continue;
        }
        pProperty->OnScrollPosChanged();
    }
}

void PropertyGrid::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    BaseClass::PaintChild(pRender, rcPaint);

    //Grid line painting
    PaintGridLines(pRender);
}

void PropertyGrid::PaintGridLines(IRender* pRender)
{
    if ((m_pTreeView == nullptr) || (pRender == nullptr)) {
        return;
    }
    const float fColumnLineWidth = GetColumnGridLineWidth();//Vertical line width
    const float fRowLineWidth = GetRowGridLineWidth();      //Horizontal line width
    UiColor columnLineColor;
    UiColor rowLineColor;
    std::string color = GetColumnGridLineColor();
    if (!color.empty()) {
        columnLineColor = GetUiColor(color);
    }
    color = GetRowGridLineColor();
    if (!color.empty()) {
        rowLineColor = GetUiColor(color);
    }
    if (((fColumnLineWidth <= 0.01) || columnLineColor.IsEmpty()) &&
        ((fRowLineWidth <= 0.01) || rowLineColor.IsEmpty())) {
        return;
    }

    const UiRect viewRect = m_pTreeView->GetRect();
    if (viewRect.IsEmpty()) {
        return;
    }
    const size_t itemCount = m_pTreeView->GetItemCount();
    if (itemCount == 0) {
        return;
    }

    //Horizontal grid line positions: use the tree control's layout margin (each row is laid out by the tree control)
    int32_t nChildMarginY = 0;
    Layout* pLayout = m_pTreeView->GetLayout();
    if (pLayout != nullptr) {
        nChildMarginY = pLayout->GetChildMarginY();
    }

    //Do not paint horizontal grid lines in the scroll bar area
    int32_t nVScrollBarWidth = 0;
    ScrollBar* pVScrollBar = m_pTreeView->GetVScrollBar();
    if ((pVScrollBar != nullptr) && pVScrollBar->IsVisible() && !m_pTreeView->IsVScrollBarAtLeft()) {
        nVScrollBarWidth = pVScrollBar->GetWidth();
    }

    const bool bDrawRowLine = (fRowLineWidth > 0.01) && !rowLineColor.IsEmpty();
    const UiPoint treeScrollBoxOffset = m_pTreeView->GetScrollOffsetInScrollBox();
    int32_t xColumnLine = -1;
    int32_t nLastRowBottom = viewRect.top;
    for (size_t index = 0; index < itemCount; ++index) {
        PropertyGridProperty* pItem = dynamic_cast<PropertyGridProperty*>(m_pTreeView->GetItemAt(index));
        if ((pItem == nullptr) || !pItem->IsVisible()) {
            continue;
        }
        const UiRect itemRect = pItem->GetRect();
        if (itemRect.IsEmpty()) {
            continue;
        }
        //Vertical grid line position: take the right bound of the left cell of the first visible property (column widths are consistent across rows, so compute once)
        if ((xColumnLine < 0) && (pItem->GetLabelBoxLeft() != nullptr)) {
            xColumnLine = pItem->GetLabelBoxLeft()->GetRect().right;
        }

        //Vertical coordinate at the bottom of each sub-item control (no line is drawn at the Header control's bottom)
        const UiPoint scrollBoxOffset = pItem->GetScrollOffsetInScrollBox();
        UiRect rcItemRect = itemRect;
        rcItemRect.Offset(-(scrollBoxOffset.x - treeScrollBoxOffset.x), -(scrollBoxOffset.y - treeScrollBoxOffset.y));
        if (rcItemRect.bottom > nLastRowBottom) {
            //Record the bottom position of the last visible row to limit the painting extent of vertical grid lines
            nLastRowBottom = rcItemRect.bottom;
        }
        if (!bDrawRowLine) {
            continue;
        }
        const int32_t yPos = rcItemRect.bottom + nChildMarginY / 2;
        if (yPos <= viewRect.top) {
            //Position is outside the rectangle region; no line needed
            continue;
        }
        if (yPos > viewRect.bottom) {
            //Already past the bottom edge; stop painting
            break;
        }

        UiRect leftRect = viewRect;
        if (pItem->GetLabelBoxLeft() != nullptr) {
            leftRect = pItem->GetLabelBoxLeft()->GetRect();
        }
        UiRect rightRect = viewRect;
        if (pItem->GetLabelBoxRight() != nullptr) {
            rightRect = pItem->GetLabelBoxRight()->GetRect();
            rightRect.right -= nVScrollBarWidth;
        }
        pRender->DrawLine(UiPointF(leftRect.left, yPos), UiPointF(rightRect.right, yPos), rowLineColor, fRowLineWidth);
    }

    //Paint vertical grid lines: only down to the bottom of the last visible row, to avoid lines running through blank areas when all groups are collapsed
    int32_t nColumnLineBottom = nLastRowBottom + nChildMarginY;
    if (nColumnLineBottom > viewRect.bottom) {
        nColumnLineBottom = viewRect.bottom;
    }
    if ((fColumnLineWidth > 0.01) && !columnLineColor.IsEmpty() &&
        (xColumnLine > viewRect.left) && (nColumnLineBottom > viewRect.top)) {
        pRender->DrawLine(UiPointF(xColumnLine, viewRect.top), UiPointF(xColumnLine, nColumnLineBottom),
                          columnLineColor, fColumnLineWidth);
    }
}

void PropertyGrid::OnHeaderColumnResized()
{
    Control* pLeftHeaderItem = m_pHeaderLeft;
    Control* pRightHeaderItem = m_pHeaderRight;
    if ((pLeftHeaderItem == nullptr) && (pRightHeaderItem == nullptr)) {
        return;
    }
    ASSERT(m_pTreeView != nullptr);
    if (m_pTreeView == nullptr) {
        return;
    }
    int32_t nLeftColumnWidth = GetLeftColumnWidth();
    if (nLeftColumnWidth < 0) {
        return;
    }
    TreeNode* pRootNode = m_pTreeView->GetRootNode();
    if (pRootNode == nullptr) {
        return;
    }
    size_t nCount = pRootNode->GetChildNodeCount();
    for (size_t i = 0; i < nCount; ++i) {
        //The first level is group nodes; no adjustment needed
        TreeNode* pNode = pRootNode->GetChildNode(i);
        if (pNode == nullptr) {
            continue;
        }
        size_t nChildCount = pNode->GetChildNodeCount();
        for (size_t iChild = 0; iChild < nChildCount; ++iChild) {
            //The second level is property nodes; adjustment needed
            TreeNode* pChildNode = pNode->GetChildNode(iChild);
            if (pChildNode == nullptr) {
                continue;
            }
            ResizePropertyColumn(pChildNode, nLeftColumnWidth);
        }
    }
    //Repaint the tree control so grid lines are refreshed
    m_pTreeView->Invalidate();
}

void PropertyGrid::ResizePropertyColumn(TreeNode* pPropertyNode, int32_t nLeftColumnWidth)
{
    PropertyGridProperty* pProperty = dynamic_cast<PropertyGridProperty*>(pPropertyNode);
    if (pProperty == nullptr) {
        return;
    }
    if (nLeftColumnWidth < 0) {
        return;
    }
    LabelBox* pLabelBoxLeft = pProperty->GetLabelBoxLeft();
    LabelBox* pLabelBoxRight = pProperty->GetLabelBoxRight();
    if ((pLabelBoxLeft != nullptr) && (nLeftColumnWidth >= 0)) {
        int32_t nLabelWidth = nLeftColumnWidth;
        UiPadding rcPadding = pProperty->GetPadding();
        nLabelWidth -= rcPadding.left;
        pLabelBoxLeft->SetFixedWidth(UiFixedInt(nLabelWidth), true, false);
    }
    if (pLabelBoxRight != nullptr) {
        pLabelBoxRight->SetFixedWidth(UiFixedInt::MakeStretch(), true, false);
    }
}

void PropertyGrid::SetEnableHeaderCtrl(bool bEnable, const std::string& sLeftColumn,
                                       const std::string& sRightColumn, bool bTextId)
{
    m_bHeaderCtrl = bEnable;
    if (m_pHeaderCtrl != nullptr) {
        m_pHeaderCtrl->SetVisible(bEnable);
    }
    if (IsEnableHeaderCtrl()) {
        //When no text ID is specified, use the default language resource ID
        std::string sLeft = sLeftColumn;
        std::string sRight = sRightColumn;
        if (bTextId) {
            if (sLeft.empty()) {
                sLeft = "STRID_PUBLIC_PROPERTY_NAME";
            }
            if (sRight.empty()) {
                sRight = "STRID_PUBLIC_PROPERTY_VALUE";
            }
        }
        if (m_pHeaderLeft != nullptr) {
            if (bTextId) {
                m_pHeaderLeft->SetTextId(sLeft);
            }
            else {
                m_pHeaderLeft->SetText(sLeft);
            }
        }
        if (m_pHeaderRight != nullptr) {
            if (bTextId) {
                m_pHeaderRight->SetTextId(sRight);
            }
            else {
                m_pHeaderRight->SetText(sRight);
            }            
        }
    }
}

void PropertyGrid::SetEnableDescriptionArea(bool bEnable)
{
    ASSERT(IsInited());
    m_bDescriptionArea = bEnable;
    if (m_pDescriptionArea != nullptr) {
        m_pDescriptionArea->SetVisible(bEnable);
    }
    //When the description area is hidden, hide the splitter as well
    if (m_pDescriptionAreaSplit != nullptr) {
        m_pDescriptionAreaSplit->SetVisible(bEnable);
    }
}

void PropertyGrid::SetDescriptionAreaHeight(int32_t nHeight, bool bNeedDpiScale)
{
    ASSERT(IsInited());
    if (nHeight < 0) {
        nHeight = 0;
    }
    if (m_pDescriptionArea != nullptr) {
        m_pDescriptionArea->SetFixedHeight(UiFixedInt(nHeight), true, bNeedDpiScale);
    }
}

int32_t PropertyGrid::GetDescriptionAreaHeight() const
{
    int32_t nHeight = 0;
    if (m_pDescriptionArea != nullptr) {
        nHeight = m_pDescriptionArea->GetFixedHeight().GetInt32();
        if (nHeight <= 0) {
            //When no fixed height is set, return the actual displayed height
            nHeight = m_pDescriptionArea->GetRect().Height();
        }
    }
    return nHeight;
}

void PropertyGrid::SetRowGridLineWidth(float fLineWidth, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fLineWidth = Dpi().GetScaleFloat(fLineWidth);
    }
    if (fLineWidth < 0) {
        fLineWidth = 0;
    }
    if (m_fRowGridLineWidth != fLineWidth) {
        m_fRowGridLineWidth = fLineWidth;
        Invalidate();
    }
}

float PropertyGrid::GetRowGridLineWidth() const
{
    return m_fRowGridLineWidth;
}

void PropertyGrid::SetRowGridLineColor(const std::string& color)
{
    if (m_rowGridLineColor != color) {
        m_rowGridLineColor = color;
        Invalidate();
    }
}

std::string PropertyGrid::GetRowGridLineColor() const
{
    return m_rowGridLineColor.c_str();
}

void PropertyGrid::SetColumnGridLineWidth(float fLineWidth, bool bNeedDpiScale)
{
    if (bNeedDpiScale) {
        fLineWidth = Dpi().GetScaleFloat(fLineWidth);
    }
    if (fLineWidth < 0) {
        fLineWidth = 0;
    }
    if (m_fColumnGridLineWidth != fLineWidth) {
        m_fColumnGridLineWidth = fLineWidth;
        Invalidate();
    }
}

float PropertyGrid::GetColumnGridLineWidth() const
{
    return m_fColumnGridLineWidth;
}

void PropertyGrid::SetColumnGridLineColor(const std::string& color)
{
    if (m_columnGridLineColor != color) {
        m_columnGridLineColor = color;
        Invalidate();
    }
}

std::string PropertyGrid::GetColumnGridLineColor() const
{
    return m_columnGridLineColor.c_str();
}

void PropertyGrid::SetHeaderClass(const std::string& headerClass)
{
    if (m_headerClass != headerClass) {
        m_headerClass = headerClass;
        if (m_pHeaderCtrl != nullptr) {
            m_pHeaderCtrl->SetClass(headerClass);
        }
    }
}

std::string PropertyGrid::GetHeaderClass() const
{
    return m_headerClass.c_str();
}

void PropertyGrid::SetGroupClass(const std::string& groupClass)
{
    if (m_groupClass != groupClass) {
        m_groupClass = groupClass;
        std::vector<PropertyGridGroup*> groups;
        GetGroups(groups);
        for (PropertyGridGroup* pGroup : groups) {
            if (pGroup != nullptr) {
                pGroup->SetClass(groupClass);
            }
        }
    }
}

std::string PropertyGrid::GetGroupClass() const
{
    return m_groupClass.c_str();
}

void PropertyGrid::SetGroupLabelClass(const std::string& groupLabelClass)
{
    if (m_groupLabelClass != groupLabelClass) {
        m_groupLabelClass = groupLabelClass;
        std::vector<PropertyGridGroup*> groups;
        GetGroups(groups);
        for (PropertyGridGroup* pGroup : groups) {
            if ((pGroup != nullptr) && (pGroup->GetLabelBox() != nullptr)) {
                pGroup->GetLabelBox()->SetClass(groupLabelClass);
            }
        }
    }
}

std::string PropertyGrid::GetGroupLabelClass() const
{
    return m_groupLabelClass.c_str();
}

void PropertyGrid::SetPropertyClass(const std::string& propertyClass)
{
    if (m_propertyClass != propertyClass) {
        m_propertyClass = propertyClass;

        std::vector<PropertyGridProperty*> properties;
        std::vector<PropertyGridGroup*> groups;
        GetGroups(groups);
        for (PropertyGridGroup* pGroup : groups) {
            if (pGroup != nullptr) {
                pGroup->GetProperties(properties);
                for (PropertyGridProperty* pProperty : properties) {
                    if (pProperty != nullptr) {
                        pProperty->SetClass(propertyClass);
                    }
                }
            }
        }
    }
}

std::string PropertyGrid::GetPropertyClass() const
{
    return m_propertyClass.c_str();
}

void PropertyGrid::SetPropertyNameLabelClass(const std::string& propertyNameLabelClass)
{
    if (m_propertyNameLabelClass != propertyNameLabelClass) {
        m_propertyNameLabelClass = propertyNameLabelClass;

        std::vector<PropertyGridProperty*> properties;
        std::vector<PropertyGridGroup*> groups;
        GetGroups(groups);
        for (PropertyGridGroup* pGroup : groups) {
            if (pGroup != nullptr) {
                pGroup->GetProperties(properties);
                for (PropertyGridProperty* pProperty : properties) {
                    if ((pProperty != nullptr) && (pProperty->GetLabelBoxLeft() != nullptr)) {
                        pProperty->GetLabelBoxLeft()->SetClass(propertyNameLabelClass);
                    }
                }
            }
        }
    }
}

std::string PropertyGrid::GetPropertyNameLabelClass() const
{
    return m_propertyNameLabelClass.c_str();
}

void PropertyGrid::SetPropertyValueLabelClass(const std::string& propertyValueLabelClass)
{
    if (m_propertyValueLabelClass != propertyValueLabelClass) {
        m_propertyValueLabelClass = propertyValueLabelClass;

        std::vector<PropertyGridProperty*> properties;
        std::vector<PropertyGridGroup*> groups;
        GetGroups(groups);
        for (PropertyGridGroup* pGroup : groups) {
            if (pGroup != nullptr) {
                pGroup->GetProperties(properties);
                for (PropertyGridProperty* pProperty : properties) {
                    if ((pProperty != nullptr) && (pProperty->GetLabelBoxRight() != nullptr)) {
                        pProperty->GetLabelBoxRight()->SetClass(propertyValueLabelClass);
                    }
                }
            }
        }
    }
}

std::string PropertyGrid::GetPropertyValueLabelClass() const
{
    return m_propertyValueLabelClass.c_str();
}

void PropertyGrid::SetPropertyEditClass(const std::string& editClass)
{
    m_propertyEditClass = editClass;
}

std::string PropertyGrid::GetPropertyEditClass() const
{
    return m_propertyEditClass.c_str();
}

void PropertyGrid::SetPropertyComboClass(const std::string& comboClass)
{
    m_propertyComboClass = comboClass;
}

std::string PropertyGrid::GetPropertyComboClass() const
{
    return m_propertyComboClass.c_str();
}

void PropertyGrid::SetPropertyComboButtonClass(const std::string& comboButtonClass)
{
    m_propertyComboButtonClass = comboButtonClass;
}

std::string PropertyGrid::GetPropertyComboButtonClass() const
{
    return m_propertyComboButtonClass.c_str();
}

void PropertyGrid::SetPropertyDateTimeClass(const std::string& dateTimeClass)
{
    m_propertyDateTimeClass = dateTimeClass;
}

std::string PropertyGrid::GetPropertyDateTimeClass() const
{
    return m_propertyDateTimeClass.c_str();
}

void PropertyGrid::SetPropertyIPAddressClass(const std::string& ipAddressClass)
{
    m_propertyIPAddressClass = ipAddressClass;
}

std::string PropertyGrid::GetPropertyIPAddressClass() const
{
    return m_propertyIPAddressClass.c_str();
}

void PropertyGrid::SetPropertyHotKeyClass(const std::string& hotKeyClass)
{
    m_propertyHotKeyClass = hotKeyClass;
}

std::string PropertyGrid::GetPropertyHotKeyClass() const
{
    return m_propertyHotKeyClass.c_str();
}

void PropertyGrid::SetPropertyButtonClass(const std::string& buttonClass)
{
    m_propertyButtonClass = buttonClass;
}

std::string PropertyGrid::GetPropertyButtonClass() const
{
    return m_propertyButtonClass.c_str();
}

void PropertyGrid::SetPropertySpinClass(const std::string& spinClass)
{
    m_propertySpinClass = spinClass;
}

std::string PropertyGrid::GetPropertySpinClass() const
{
    return m_propertySpinClass.c_str();
}

void PropertyGrid::SetPropertyCheckBoxClass(const std::string& checkBoxClass)
{
    m_propertyCheckBoxClass = checkBoxClass;
}

std::string PropertyGrid::GetPropertyCheckBoxClass() const
{
    return m_propertyCheckBoxClass.c_str();
}

void PropertyGrid::SetPropertyMultiLineEditClass(const std::string& editClass)
{
    m_propertyMultiLineEditClass = editClass;
}

std::string PropertyGrid::GetPropertyMultiLineEditClass() const
{
    return m_propertyMultiLineEditClass.c_str();
}

void PropertyGrid::ExpandAllGroups()
{
    SetExpandAllGroups(true);
}

void PropertyGrid::CollapseAllGroups()
{
    SetExpandAllGroups(false);
}

void PropertyGrid::SetExpandAllGroups(bool bExpand)
{
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup != nullptr) {
            pGroup->SetExpand(bExpand, false);
        }
    }
}

void PropertyGrid::SortProperties(bool bAscending)
{
    if (m_pTreeView == nullptr) {
        return;
    }
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    bool bAutoDestroy = m_pTreeView->IsAutoDestroyChild();
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        std::vector<PropertyGridProperty*> properties;
        pGroup->GetProperties(properties);
        if (properties.size() < 2) {
            continue;
        }
        std::stable_sort(properties.begin(), properties.end(),
                         [bAscending](PropertyGridProperty* pProperty1, PropertyGridProperty* pProperty2) {
                             std::string name1 = StringUtil::MakeUpperString(pProperty1->GetPropertyName());
                             std::string name2 = StringUtil::MakeUpperString(pProperty2->GetPropertyName());
                             return bAscending ? (name1 < name2) : (name1 > name2);
                         });
        //Reorder nodes: temporarily disable "auto-destroy child controls" to avoid destroying nodes when they are removed
        m_pTreeView->SetAutoDestroyChild(false);
        pGroup->RemoveAllChildNodes();
        for (PropertyGridProperty* pProperty : properties) {
            pGroup->AddChildNode(pProperty);
        }
        m_pTreeView->SetAutoDestroyChild(bAutoDestroy);
    }
    //After reordering nodes, re-adjust the column widths of each property
    OnHeaderColumnResized();
}

void PropertyGrid::SetShowDescriptionToolTip(bool bShow)
{
    if (m_bShowDescriptionToolTip != bShow) {
        m_bShowDescriptionToolTip = bShow;
        UpdateDescriptionToolTips();
    }
}

PropertyGridProperty* PropertyGrid::GetSelectedProperty() const
{
    if (m_pTreeView == nullptr) {
        return nullptr;
    }
    std::vector<size_t> selectedIndexes;
    m_pTreeView->GetSelectedItems(selectedIndexes);
    if (selectedIndexes.empty()) {
        return nullptr;
    }
    Control* pControl = m_pTreeView->GetItemAt(selectedIndexes[0]);
    return dynamic_cast<PropertyGridProperty*>(pControl);
}

void PropertyGrid::UpdateDescriptionToolTips()
{
    if (m_pTreeView == nullptr) {
        return;
    }
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        std::vector<PropertyGridProperty*> properties;
        pGroup->GetProperties(properties);
        for (PropertyGridProperty* pProperty : properties) {
            LabelBox* pLabelBox = pProperty->GetLabelBoxLeft();
            if (pLabelBox == nullptr) {
                continue;
            }
            if (m_bShowDescriptionToolTip) {
                std::string description = pProperty->GetDescription();
                if (!description.empty()) {
                    pLabelBox->SetToolTipText(description);
                }
            }
            else {
                pLabelBox->SetToolTipText(std::string());
            }
        }
    }
}

void PropertyGrid::SetFilterText(const std::string& filterText)
{
    m_filterText = filterText;
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    const std::string filterUpper = StringUtil::MakeUpperString(filterText);
    const bool bFiltering = !filterUpper.empty();

    //First compute the filter results for each group
    struct GroupFilterState
    {
        PropertyGridGroup* m_pGroup = nullptr;
        bool m_bGroupVisible = true;
        std::vector<PropertyGridProperty*> m_properties;
        std::vector<bool> m_propertyVisible;
    };
    std::vector<GroupFilterState> filterStates;
    filterStates.reserve(groups.size());
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        GroupFilterState state;
        state.m_pGroup = pGroup;
        bool bGroupNameMatched = false;
        if (bFiltering) {
            bGroupNameMatched = StringUtil::MakeUpperString(pGroup->GetGroupName()).find(filterUpper) != std::string::npos;
        }
        state.m_bGroupVisible = bGroupNameMatched;
        pGroup->GetProperties(state.m_properties);
        state.m_propertyVisible.reserve(state.m_properties.size());
        for (PropertyGridProperty* pProperty : state.m_properties) {
            bool bVisible = true;
            if (bFiltering && !bGroupNameMatched) {
                bVisible = StringUtil::MakeUpperString(pProperty->GetPropertyName()).find(filterUpper) != std::string::npos;
            }
            state.m_propertyVisible.push_back(bVisible);
            if (bVisible) {
                state.m_bGroupVisible = true;
            }
        }
        if (!bFiltering) {
            state.m_bGroupVisible = true;
        }
        filterStates.push_back(std::move(state));
    }

    //Step 1: update the visibility of groups (property node visibility depends on the parent node, so groups must be updated first)
    for (const GroupFilterState& state : filterStates) {
        state.m_pGroup->SetVisible(state.m_bGroupVisible);
        if (bFiltering && state.m_bGroupVisible) {
            //When there is matching content, expand the group so filter results are visible
            state.m_pGroup->SetExpand(true, false);
        }
    }
    //Step 2: update the visibility of properties
    for (const GroupFilterState& state : filterStates) {
        for (size_t i = 0; i < state.m_properties.size(); ++i) {
            state.m_properties[i]->SetVisible(state.m_propertyVisible[i]);
        }
    }

    //After visibility changes, relayout and repaint
    if (m_pTreeView != nullptr) {
        m_pTreeView->Arrange();
        m_pTreeView->Invalidate();
    }
}

void PropertyGrid::SetEnableFilterBox(bool bEnable)
{
    m_bEnableFilterBox = bEnable;
    m_bEnableFilterBoxSet = true;
    if (m_pSearchBox == nullptr) {
        //Control not yet initialized; apply this setting in OnInit
        return;
    }
    //Show/hide the entire row containing the filter box together
    Control* pFilterArea = m_pSearchBox->GetParent();
    if ((pFilterArea != nullptr) && (pFilterArea->GetName() == "dui_property_grid_filter_area")) {
        pFilterArea->SetVisible(bEnable);
    }
    else {
        m_pSearchBox->SetVisible(bEnable);
    }
    if (!bEnable) {
        if (m_pSearchBox != nullptr) {
            m_pSearchBox->SetText("");
        }
        SetFilterText(std::string());
    }
}

bool PropertyGrid::IsFilterBoxVisible() const
{
    if (m_pSearchBox == nullptr) {
        return false;
    }
    Control* pFilterArea = m_pSearchBox->GetParent();
    if ((pFilterArea != nullptr) && (pFilterArea->GetName() == "dui_property_grid_filter_area")) {
        return pFilterArea->IsVisible();
    }
    return m_pSearchBox->IsVisible();
}

void PropertyGrid::ShowDescriptionMessage(const std::string& message)
{
    if (m_pDescriptionArea == nullptr) {
        return;
    }
    if (message.empty()) {
        UpdateDescriptionArea();
    }
    else {
        m_pDescriptionArea->SetText(message);
    }
}

void PropertyGrid::ResetAllValues()
{
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        std::vector<PropertyGridProperty*> properties;
        pGroup->GetProperties(properties);
        for (PropertyGridProperty* pProperty : properties) {
            pProperty->ResetPropertyValue();
        }
    }
}

bool PropertyGrid::IsModified() const
{
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        std::vector<PropertyGridProperty*> properties;
        pGroup->GetProperties(properties);
        for (PropertyGridProperty* pProperty : properties) {
            if (pProperty->IsModified()) {
                return true;
            }
        }
    }
    return false;
}

void PropertyGrid::GetModifiedProperties(std::vector<PropertyGridProperty*>& properties) const
{
    properties.clear();
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        std::vector<PropertyGridProperty*> groupProperties;
        pGroup->GetProperties(groupProperties);
        for (PropertyGridProperty* pProperty : groupProperties) {
            if (pProperty->IsModified()) {
                properties.push_back(pProperty);
            }
        }
    }
}

bool PropertyGrid::SaveValuesToFile(const FilePath& filePath) const
{
    if (filePath.IsEmpty()) {
        return false;
    }
    pugi::xml_document doc;
    pugi::xml_node root = doc.append_child("PropertyGrid");
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    for (PropertyGridGroup* pGroup : groups) {
        if (pGroup == nullptr) {
            continue;
        }
        pugi::xml_node groupNode = root.append_child("Group");
        std::string groupName = pGroup->GetGroupName();
        std::string groupNameId = pGroup->GetGroupNameId();
        groupNode.append_attribute("name") = groupName.c_str();
        if (!groupNameId.empty()) {
            groupNode.append_attribute("name_id") = groupNameId.c_str();
        }
        std::vector<PropertyGridProperty*> properties;
        pGroup->GetProperties(properties);
        for (PropertyGridProperty* pProperty : properties) {
            pugi::xml_node propertyNode = groupNode.append_child("Property");
            std::string propertyName = pProperty->GetPropertyName();
            std::string propertyNameId = pProperty->GetPropertyNameId();
            std::string propertyValue = pProperty->GetPropertyNewValue();
            propertyNode.append_attribute("name") = propertyName.c_str();
            if (!propertyNameId.empty()) {
                propertyNode.append_attribute("name_id") = propertyNameId.c_str();
            }
            propertyNode.append_attribute("value") = propertyValue.c_str();
        }
    }
    //Note: save with a wide-character path (UTF16); a narrow-character path can only represent characters in the local Ansi encoding, so paths containing Chinese and other characters fail to save under some system code pages
    return doc.save_file(filePath.ToStringW().c_str());
}

bool PropertyGrid::LoadValuesFromFile(const FilePath& filePath)
{
    if (filePath.IsEmpty()) {
        return false;
    }
    pugi::xml_document doc;
    //Note: load with a wide-character path (UTF16); a narrow-character path can only represent characters in the local Ansi encoding, so paths containing Chinese and other characters fail to open under some system code pages
    pugi::xml_parse_result loadResult = doc.load_file(filePath.ToStringW().c_str());
    if (!loadResult) {
        return false;
    }
    pugi::xml_node root = doc.child("PropertyGrid");
    if (!root) {
        return false;
    }
    std::vector<PropertyGridGroup*> groups;
    GetGroups(groups);
    bool bLoaded = false;
    for (pugi::xml_node groupNode : root.children("Group")) {
        std::string groupName = groupNode.attribute("name").as_string();
        std::string groupNameId = groupNode.attribute("name_id").as_string();
        for (PropertyGridGroup* pGroup : groups) {
            if (pGroup == nullptr) {
                continue;
            }
            //Prefer matching by name ID (to avoid failing to match when the name changes after switching languages)
            bool bGroupMatched = false;
            if (!groupNameId.empty()) {
                bGroupMatched = (pGroup->GetGroupNameId() == groupNameId);
            }
            if (!bGroupMatched) {
                bGroupMatched = (pGroup->GetGroupName() == groupName);
            }
            if (!bGroupMatched) {
                continue;
            }
            std::vector<PropertyGridProperty*> properties;
            pGroup->GetProperties(properties);
            for (pugi::xml_node propertyNode : groupNode.children("Property")) {
                std::string propertyName = propertyNode.attribute("name").as_string();
                std::string propertyNameId = propertyNode.attribute("name_id").as_string();
                std::string propertyValue = propertyNode.attribute("value").as_string();
                for (PropertyGridProperty* pProperty : properties) {
                    bool bPropertyMatched = false;
                    if (!propertyNameId.empty()) {
                        bPropertyMatched = (pProperty->GetPropertyNameId() == propertyNameId);
                    }
                    if (!bPropertyMatched) {
                        bPropertyMatched = (pProperty->GetPropertyName() == propertyName);
                    }
                    if (!bPropertyMatched) {
                        continue;
                    }
                    if (pProperty->SetPropertyNewValue(propertyValue)) {
                        bLoaded = true;
                    }
                    break;
                }
            }
            break;
        }
    }
    return bLoaded;
}

int32_t PropertyGrid::AutoAdjustLeftColumnWidth(int32_t nMinWidth, int32_t nMaxWidth, int32_t nExtraWidth)
{
    if (m_pTreeView == nullptr) {
        return GetLeftColumnWidth();
    }
    IRender* pRender = nullptr;
    if (GetWindow() != nullptr) {
        pRender = GetWindow()->GetRender();
    }
    if (pRender == nullptr) {
        return GetLeftColumnWidth();
    }

    //Take the widest text among all property names, plus indentation, padding and extra whitespace
    int32_t nMaxTextWidth = 0;
    const int32_t nIndent = m_pTreeView->GetIndent();
    const size_t nCount = m_pTreeView->GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        PropertyGridProperty* pProperty = dynamic_cast<PropertyGridProperty*>(m_pTreeView->GetItemAt(i));
        if ((pProperty == nullptr) || (pProperty->GetLabelBoxLeft() == nullptr)) {
            continue;
        }
        LabelBox* pLabelBox = pProperty->GetLabelBoxLeft();
        MeasureStringParam measureParam = pLabelBox->GetMeasureParam();
        if (measureParam.pFont == nullptr) {
            continue;
        }
        const int32_t nTextWidth = pRender->MeasureString(pLabelBox->GetText(), measureParam).Width();
        const UiPadding rcTextPadding = pLabelBox->GetTextPadding();
        const UiPadding rcControlPadding = pLabelBox->GetControlPadding();
        const UiPadding rcRowPadding = pProperty->GetPadding();
        int32_t nWidth = nTextWidth + rcTextPadding.left + rcTextPadding.right
                         + rcControlPadding.left + rcControlPadding.right
                         + rcRowPadding.left + rcRowPadding.right
                         + nIndent * static_cast<int32_t>(pProperty->GetDepth());
        if (nWidth > nMaxTextWidth) {
            nMaxTextWidth = nWidth;
        }
    }
    if (nMaxTextWidth <= 0) {
        return GetLeftColumnWidth();
    }

    int32_t nWidth = nMaxTextWidth + nExtraWidth;
    if ((nMinWidth > 0) && (nWidth < nMinWidth)) {
        nWidth = nMinWidth;
    }
    if ((nMaxWidth > 0) && (nWidth > nMaxWidth)) {
        nWidth = nMaxWidth;
    }
    SetLeftColumnWidth(nWidth, false);
    return nWidth;
}

PropertyGridGroup* PropertyGrid::AddGroup(const std::string& groupName,
                                          const std::string& description,
                                          size_t nGroupData)
{
    ASSERT(m_pTreeView != nullptr);
    if (m_pTreeView == nullptr) {
        return nullptr;
    }
    PropertyGridGroup* pGroup = new PropertyGridGroup(GetWindow(), groupName, description, nGroupData);
    pGroup->SetWindow(GetWindow());
    pGroup->SetClass(GetGroupClass());
    pGroup->SetPropertyGrid(this);
    if (!m_pTreeView->GetRootNode()->AddChildNode(pGroup)) {
        delete pGroup;
        return nullptr;
    }
    pGroup->SetExpand(true);
    return pGroup;
}

PropertyGridGroup* PropertyGrid::AddGroupById(const std::string& groupNameId,
                                              const std::string& descriptionId,
                                              size_t nGroupData)
{
    ASSERT(m_pTreeView != nullptr);
    if (m_pTreeView == nullptr) {
        return nullptr;
    }
    PropertyGridGroup* pGroup = new PropertyGridGroup(GetWindow(), true, groupNameId, true, descriptionId, nGroupData);
    pGroup->SetWindow(GetWindow());
    pGroup->SetClass(GetGroupClass());
    pGroup->SetPropertyGrid(this);
    if (!m_pTreeView->GetRootNode()->AddChildNode(pGroup)) {
        delete pGroup;
        return nullptr;
    }
    pGroup->SetExpand(true);
    return pGroup;
}

void PropertyGrid::GetGroups(std::vector<PropertyGridGroup*>& groups) const
{
    groups.clear();
    if (m_pTreeView == nullptr) {
        return;
    }
    size_t nCount = m_pTreeView->GetItemCount();
    for (size_t i = 0; i < nCount; ++i) {
        PropertyGridGroup* pGroup = dynamic_cast<PropertyGridGroup*>(m_pTreeView->GetItemAt(i));
        if (pGroup != nullptr) {
            ASSERT(pGroup->GetPropertyGrid() == this);
            groups.push_back(pGroup);
        }
    }
}

bool PropertyGrid::RemoveGroup(PropertyGridGroup* pGroup)
{
    if ((m_pTreeView == nullptr) || (pGroup == nullptr)){
        return false;
    }
    return m_pTreeView->GetRootNode()->RemoveChildNode(pGroup);
}

void PropertyGrid::RemoveAllGroups()
{
    if (m_pTreeView != nullptr) {
        m_pTreeView->GetRootNode()->RemoveAllChildNodes();
    }
}

namespace
{
/** Mask character for displaying property values in password mode: ● (U+25CF)
*   Uses the UTF-8 encoding of this character as the single source, converted via StringConvert to the encoding of std::string in the current build mode:
*   - Windows Unicode build: std::string is UTF-16/UTF-32, converted to wide characters;
*   - Windows MBCS build: std::string is UTF-8 encoded (independent of the system code page), keep UTF-8;
*   - Linux/macOS/FreeBSD: std::string is UTF-8 encoded, keep UTF-8.
*/
const std::string& GetPasswordMaskChar()
{
    //UTF-8 byte sequence of "●" (U+25CF): E2 97 8F
    static const std::string kPasswordMaskChar = StringConvert::UTF8ToT("\xE2\x97\x8F");
    return kPasswordMaskChar;
}

/** Generate mask text for password mode: each character of the original text is displayed as one mask character
*/
std::string MakePasswordMaskText(const std::string& text)
{
    //First convert uniformly to wide characters, then generate the mask by character count, to avoid incorrect counts caused by counting bytes in some build modes:
    //Windows Unicode builds use UTF-16/UTF-32 directly; Windows MBCS builds and other platforms decode from UTF-8 via StringConvert
    const std::wstring textW = StringConvert::TToWString(text);
    const std::string& maskChar = GetPasswordMaskChar();
    std::string maskText;
    maskText.reserve(textW.size() * maskChar.size());
    for (size_t nIndex = 0; nIndex < textW.size(); ++nIndex) {
        maskText += maskChar;
    }
    return maskText;
}

/** Construct property parameters (plain text form)
*/
PropertyGridParam MakePropertyParam(const std::string& propertyName,
                                    const std::string& propertyValue,
                                    const std::string& description,
                                    size_t nPropertyData)
{
    PropertyGridParam param;
    param.m_propertyName = propertyName;
    param.m_propertyValue = propertyValue;
    param.m_description = description;
    param.m_nPropertyData = nPropertyData;
    return param;
}

/** Construct property parameters (text ID form)
*/
PropertyGridParam MakePropertyParamById(const std::string& propertyNameId,
                                        const std::string& propertyValue,
                                        const std::string& descriptionId,
                                        size_t nPropertyData,
                                        bool bPropertyValueId)
{
    PropertyGridParam param;
    param.m_propertyNameId = propertyNameId;
    if (bPropertyValueId) {
        param.m_propertyValueId = propertyValue;
    }
    else {
        param.m_propertyValue = propertyValue;
    }
    param.m_descriptionId = descriptionId;
    param.m_nPropertyData = nPropertyData;
    return param;
}
}//namespace

bool PropertyGrid::AddProperty(PropertyGridGroup* pGroup, PropertyGridProperty* pProperty)
{
    ASSERT((pGroup != nullptr) && (pProperty != nullptr));
    if ((pGroup == nullptr) || (pProperty == nullptr)){
        return false;
    }
    ASSERT(pGroup->GetPropertyGrid() == this);
    if (pGroup->GetPropertyGrid() != this) {
        return false;
    }
    size_t nIndex = pGroup->GetChildNodeIndex(pProperty);
    ASSERT(nIndex == Box::InvalidIndex);
    if (nIndex != Box::InvalidIndex) {
        return false;
    }
    pProperty->SetWindow(GetWindow());
    pProperty->SetClass(GetPropertyClass());
    pProperty->SetPropertyGrid(this);
    if (pGroup->IsReadOnly() && !pProperty->IsReadOnly()) {
        //When the group is read-only, newly added properties must also be set read-only
        pProperty->SetReadOnly(true);
    }
    if (!pGroup->IsPropertiesEnabled()) {
        //When the group is disabled, newly added properties must also be disabled
        pProperty->SetEnabled(false);
    }
    if (!pGroup->AddChildNode(pProperty)) {
        return false;
    }
    int32_t nLeftColumnWidth = GetLeftColumnWidth();
    if (nLeftColumnWidth >= 0) {
        ResizePropertyColumn(pProperty, nLeftColumnWidth);
    }
    if (!m_filterText.empty()) {
        //When filtering is active, newly added properties must also have the filter rule applied
        SetFilterText(m_filterText.c_str());
    }
    return true;
}

PropertyGridTextProperty* PropertyGrid::AddTextProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName,
                                                        const std::string& propertyValue,
                                                        const std::string& description,
                                                        size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridTextProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridTextProperty* PropertyGrid::AddTextPropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId,
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId,
                                                            size_t nPropertyData,
                                                            bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridTextProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridTextProperty* PropertyGrid::AddTextProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridTextProperty>(pGroup, param);
}

PropertyGridComboProperty* PropertyGrid::AddComboProperty(PropertyGridGroup* pGroup,
                                                          const std::string& propertyName,
                                                          const std::string& propertyValue,
                                                          const std::string& description,
                                                          size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridComboProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridComboProperty* PropertyGrid::AddComboPropertyById(PropertyGridGroup* pGroup,
                                                              const std::string& propertyNameId,
                                                              const std::string& propertyValue,
                                                              const std::string& descriptionId,
                                                              size_t nPropertyData,
                                                              bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridComboProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridComboProperty* PropertyGrid::AddComboProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridComboProperty>(pGroup, param);
}

PropertyGridFontProperty* PropertyGrid::AddFontProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName,
                                                        const std::string& propertyValue,
                                                        const std::string& description,
                                                        size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridFontProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridFontProperty* PropertyGrid::AddFontPropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId,
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId,
                                                            size_t nPropertyData,
                                                            bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridFontProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridFontProperty* PropertyGrid::AddFontProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridFontProperty>(pGroup, param);
}

PropertyGridFontSizeProperty* PropertyGrid::AddFontSizeProperty(PropertyGridGroup* pGroup,
                                                                const std::string& propertyName,
                                                                const std::string& propertyValue,
                                                                const std::string& description,
                                                                size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridFontSizeProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridFontSizeProperty* PropertyGrid::AddFontSizePropertyById(PropertyGridGroup* pGroup,
                                                                    const std::string& propertyNameId,
                                                                    const std::string& propertyValue,
                                                                    const std::string& descriptionId,
                                                                    size_t nPropertyData,
                                                                    bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridFontSizeProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridFontSizeProperty* PropertyGrid::AddFontSizeProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridFontSizeProperty>(pGroup, param);
}

PropertyGridColorProperty* PropertyGrid::AddColorProperty(PropertyGridGroup* pGroup,
                                                          const std::string& propertyName,
                                                          const std::string& propertyValue,
                                                          const std::string& description,
                                                          size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridColorProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridColorProperty* PropertyGrid::AddColorPropertyById(PropertyGridGroup* pGroup,
                                                             const std::string& propertyNameId,
                                                             const std::string& propertyValue,
                                                             const std::string& descriptionId,
                                                             size_t nPropertyData,
                                                             bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridColorProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridColorProperty* PropertyGrid::AddColorProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridColorProperty>(pGroup, param);
}

PropertyGridDateTimeProperty* PropertyGrid::AddDateTimeProperty(PropertyGridGroup* pGroup,
                                                                const std::string& propertyName,
                                                                const std::string& dateTimeValue,                                                                
                                                                const std::string& description,
                                                                size_t nPropertyData,
                                                                DateTime::EditFormat editFormat)
{
    return AddPropertyImpl<PropertyGridDateTimeProperty>(pGroup, MakePropertyParam(propertyName, dateTimeValue, description, nPropertyData), editFormat);
}

PropertyGridDateTimeProperty* PropertyGrid::AddDateTimePropertyById(PropertyGridGroup* pGroup,
                                                                    const std::string& propertyNameId,
                                                                    const std::string& dateTimeValue,
                                                                    const std::string& descriptionId,
                                                                    size_t nPropertyData,
                                                                    bool bPropertyValueId,
                                                                    DateTime::EditFormat editFormat)
{
    return AddPropertyImpl<PropertyGridDateTimeProperty>(pGroup, MakePropertyParamById(propertyNameId, dateTimeValue, descriptionId, nPropertyData, bPropertyValueId), editFormat);
}

PropertyGridDateTimeProperty* PropertyGrid::AddDateTimeProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param,
                                                                ui::DateTime::EditFormat editFormat)
{
    return AddPropertyImpl<PropertyGridDateTimeProperty>(pGroup, param, editFormat);
}

PropertyGridIPAddressProperty* PropertyGrid::AddIPAddressProperty(PropertyGridGroup* pGroup,
                                                                  const std::string& propertyName,
                                                                  const std::string& propertyValue,
                                                                  const std::string& description,
                                                                  size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridIPAddressProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridIPAddressProperty* PropertyGrid::AddIPAddressPropertyById(PropertyGridGroup* pGroup,
                                                                      const std::string& propertyNameId,
                                                                      const std::string& propertyValue,
                                                                      const std::string& descriptionId,
                                                                      size_t nPropertyData,
                                                                      bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridIPAddressProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridIPAddressProperty* PropertyGrid::AddIPAddressProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridIPAddressProperty>(pGroup, param);
}

PropertyGridHotKeyProperty* PropertyGrid::AddHotKeyProperty(PropertyGridGroup* pGroup,
                                                            const std::string& propertyName,
                                                            const std::string& propertyValue,
                                                            const std::string& description,
                                                            size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridHotKeyProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridHotKeyProperty* PropertyGrid::AddHotKeyPropertyById(PropertyGridGroup* pGroup,
                                                                const std::string& propertyNameId,
                                                                const std::string& propertyValue,
                                                                const std::string& descriptionId,
                                                                size_t nPropertyData,
                                                                bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridHotKeyProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridHotKeyProperty* PropertyGrid::AddHotKeyProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridHotKeyProperty>(pGroup, param);
}

PropertyGridFileProperty* PropertyGrid::AddFileProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName,
                                                        const std::string& propertyValue,                                                        
                                                        const std::string& description,
                                                        size_t nPropertyData,
                                                        bool bOpenFileDialog,
                                                        const std::vector<FileDialog::FileType>& fileTypes,
                                                        int32_t nFileTypeIndex,
                                                        const std::string& defaultExt)
{
    return AddPropertyImpl<PropertyGridFileProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData),
                                                     bOpenFileDialog, fileTypes, nFileTypeIndex, defaultExt);
}

PropertyGridFileProperty* PropertyGrid::AddFilePropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId,
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId,
                                                            size_t nPropertyData,
                                                            bool bPropertyValueId,
                                                            bool bOpenFileDialog,
                                                            const std::vector<FileDialog::FileType>& fileTypes,
                                                            int32_t nFileTypeIndex,
                                                            const std::string& defaultExt)
{
    return AddPropertyImpl<PropertyGridFileProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId),
                                                     bOpenFileDialog, fileTypes, nFileTypeIndex, defaultExt);
}

PropertyGridFileProperty* PropertyGrid::AddFileProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param,
                                                        bool bOpenFileDialog,
                                                        const std::vector<FileDialog::FileType>& fileTypes,
                                                        int32_t nFileTypeIndex,
                                                        const std::string& defaultExt)
{
    return AddPropertyImpl<PropertyGridFileProperty>(pGroup, param, bOpenFileDialog, fileTypes, nFileTypeIndex, defaultExt);
}

PropertyGridDirectoryProperty* PropertyGrid::AddDirectoryProperty(PropertyGridGroup* pGroup,
                                                                  const std::string& propertyName,
                                                                  const std::string& propertyValue,
                                                                  const std::string& description,
                                                                  size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridDirectoryProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridDirectoryProperty* PropertyGrid::AddDirectoryPropertyById(PropertyGridGroup* pGroup,
                                                                      const std::string& propertyNameId,
                                                                      const std::string& propertyValue,
                                                                      const std::string& descriptionId,
                                                                      size_t nPropertyData,
                                                                      bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridDirectoryProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridDirectoryProperty* PropertyGrid::AddDirectoryProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridDirectoryProperty>(pGroup, param);
}

PropertyGridBoolProperty* PropertyGrid::AddBoolProperty(PropertyGridGroup* pGroup,
                                                        const std::string& propertyName,
                                                        const std::string& propertyValue,
                                                        const std::string& description,
                                                        size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridBoolProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridBoolProperty* PropertyGrid::AddBoolPropertyById(PropertyGridGroup* pGroup,
                                                            const std::string& propertyNameId,
                                                            const std::string& propertyValue,
                                                            const std::string& descriptionId,
                                                            size_t nPropertyData,
                                                            bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridBoolProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridBoolProperty* PropertyGrid::AddBoolProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridBoolProperty>(pGroup, param);
}

PropertyGridNumberProperty* PropertyGrid::AddNumberProperty(PropertyGridGroup* pGroup,
                                                            const std::string& propertyName,
                                                            const std::string& propertyValue,
                                                            const std::string& description,
                                                            size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridNumberProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridNumberProperty* PropertyGrid::AddNumberPropertyById(PropertyGridGroup* pGroup,
                                                                const std::string& propertyNameId,
                                                                const std::string& propertyValue,
                                                                const std::string& descriptionId,
                                                                size_t nPropertyData,
                                                                bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridNumberProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridNumberProperty* PropertyGrid::AddNumberProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridNumberProperty>(pGroup, param);
}

PropertyGridMultiLineTextProperty* PropertyGrid::AddMultiLineTextProperty(PropertyGridGroup* pGroup,
                                                                          const std::string& propertyName,
                                                                          const std::string& propertyValue,
                                                                          const std::string& description,
                                                                          size_t nPropertyData)
{
    return AddPropertyImpl<PropertyGridMultiLineTextProperty>(pGroup, MakePropertyParam(propertyName, propertyValue, description, nPropertyData));
}

PropertyGridMultiLineTextProperty* PropertyGrid::AddMultiLineTextPropertyById(PropertyGridGroup* pGroup,
                                                                              const std::string& propertyNameId,
                                                                              const std::string& propertyValue,
                                                                              const std::string& descriptionId,
                                                                              size_t nPropertyData,
                                                                              bool bPropertyValueId)
{
    return AddPropertyImpl<PropertyGridMultiLineTextProperty>(pGroup, MakePropertyParamById(propertyNameId, propertyValue, descriptionId, nPropertyData, bPropertyValueId));
}

PropertyGridMultiLineTextProperty* PropertyGrid::AddMultiLineTextProperty(PropertyGridGroup* pGroup, const PropertyGridParam& param)
{
    return AddPropertyImpl<PropertyGridMultiLineTextProperty>(pGroup, param);
}

void PropertyGrid::SetLeftColumnWidth(int32_t nLeftColumnWidth, bool bNeedDpiScale)
{
    if (nLeftColumnWidth <= 0) {
        return;
    }
    if (bNeedDpiScale) {
        Dpi().ScaleInt(nLeftColumnWidth);
    }
    if (m_nLeftColumnWidth != nLeftColumnWidth) {
        m_nLeftColumnWidth = nLeftColumnWidth;
    }
    if (IsInited()) {
        int32_t nSplitWidth = 0;
        if (m_pHeaderSplit != nullptr) {
            nSplitWidth = m_pHeaderSplit->GetFixedWidth().GetInt32();
        }
        nLeftColumnWidth -= nSplitWidth / 2;
        if (nLeftColumnWidth < 0) {
            nLeftColumnWidth = 0;
        }
        if (m_pHeaderLeft != nullptr) {
            m_pHeaderLeft->SetFixedWidth(UiFixedInt(nLeftColumnWidth), true, false);
        }
        if (m_pHeaderRight != nullptr) {
            m_pHeaderRight->SetFixedWidth(UiFixedInt::MakeStretch(), true, false);
        }
        OnHeaderColumnResized();
    }
}

int32_t PropertyGrid::GetLeftColumnWidth() const
{
    int32_t nLeftColumnWidth = GetLeftColumnWidthValue();
    if (IsInited() && (m_pHeaderLeft != nullptr)) {
        int32_t nSplitWidth = 0;
        if (m_pHeaderSplit != nullptr) {
            nSplitWidth = m_pHeaderSplit->GetFixedWidth().GetInt32();
        }
        nLeftColumnWidth = m_pHeaderLeft->GetFixedWidth().GetInt32() + nSplitWidth / 2;
    }
    return nLeftColumnWidth;
}

int32_t PropertyGrid::GetLeftColumnWidthValue() const
{
    return m_nLeftColumnWidth;
}

void PropertyGrid::SetPropertyNormalFontId(const std::string& fontId)
{
    m_propertyNormalFontId = fontId;
}

std::string PropertyGrid::GetPropertyNormalFontId() const
{
    return m_propertyNormalFontId.c_str();
}

void PropertyGrid::SetPropertyModifiedFontId(const std::string& fontId)
{
    m_propertyModifiedFontId = fontId;
}

std::string PropertyGrid::GetPropertyModifiedFontId() const
{
    return m_propertyModifiedFontId.c_str();
}

////////////////////////////////////////////////////////////////////////////
///

PropertyGridGroup::PropertyGridGroup(Window* pWindow):
    TreeNode(pWindow),
    m_pLabelBox(nullptr),
    m_nGroupData(0),
    m_pPropertyGrid(nullptr),
    m_bReadOnly(false),
    m_bPropertiesEnabled(true)
{
}

PropertyGridGroup::PropertyGridGroup(Window* pWindow,
                                     const std::string& groupName,
                                     const std::string& description,
                                     size_t nGroupData) :
    PropertyGridGroup(pWindow)
{
    m_groupName = groupName;
    m_description = description;
    m_nGroupData = nGroupData;
}

PropertyGridGroup::PropertyGridGroup(Window* pWindow,
                                     bool bGroupNameId,
                                     const std::string& groupName,
                                     bool bDescriptionId,
                                     const std::string& description,
                                     size_t nGroupData):
    PropertyGridGroup(pWindow)
{
    if (bGroupNameId) {
        m_groupNameId = groupName;
    }
    else {
        m_groupName = groupName;
    }
    if (bDescriptionId) {
        m_descriptionId = description;
    }
    else {
        m_description = description;
    }
    m_nGroupData = nGroupData;
}

std::string PropertyGridGroup::GetGroupName() const
{
    if (!m_groupName.empty()) {
        return m_groupName.c_str();
    }
    else if (!m_groupNameId.empty()) {
        return GlobalManager::GetTextById(m_groupNameId.c_str());
    }
    return std::string();
}

void PropertyGridGroup::SetGroupName(const std::string& groupName)
{
    if (m_groupName != groupName) {
        m_groupName = groupName;
        if (m_pLabelBox != nullptr) {
            m_pLabelBox->SetText(groupName);
        }
    }
}

std::string PropertyGridGroup::GetGroupNameId() const
{
    return m_groupNameId.c_str();
}

void PropertyGridGroup::SetGroupNameId(const std::string& groupNameId)
{
    if (m_groupNameId != groupNameId) {
        m_groupNameId = groupNameId;
        if (m_pLabelBox != nullptr) {
            m_pLabelBox->SetTextId(groupNameId);
        }
    }
}

std::string PropertyGridGroup::GetDescription() const
{
    if (!m_description.empty()) {
        return m_description.c_str();
    }
    else if (!m_descriptionId.empty()) {
        return GlobalManager::GetTextById(m_descriptionId.c_str());
    }
    return std::string();
}

void PropertyGridGroup::SetDescription(const std::string& description)
{
    m_description = description;
    if (GetPropertyGrid() != nullptr) {
        GetPropertyGrid()->UpdateDescriptionArea();
    }
}

std::string PropertyGridGroup::GetDescriptionId() const
{
    return m_descriptionId.c_str();
}

void PropertyGridGroup::SetDescriptionId(const std::string& descriptionId)
{
    m_descriptionId = descriptionId;
    if (GetPropertyGrid() != nullptr) {
        GetPropertyGrid()->UpdateDescriptionArea();
    }
}

void PropertyGridGroup::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    SetTabStop(false);

    HBox* pHBox = new HBox(GetWindow());
    AddItem(pHBox);

    pHBox->SetMouseEnabled(false);
    pHBox->SetNoFocus();

    m_pLabelBox = new LabelBox(GetWindow());
    pHBox->AddItem(m_pLabelBox.get());
    ASSERT(m_pPropertyGrid != nullptr);
    if (m_pPropertyGrid != nullptr) {
        std::string groupLabelClass = m_pPropertyGrid->GetGroupLabelClass();
        if (!groupLabelClass.empty()) {
            m_pLabelBox->SetClass(groupLabelClass);
        }
    }
    m_pLabelBox->SetMouseEnabled(false);
    m_pLabelBox->SetNoFocus();

    //Set the group name
    m_pLabelBox->SetTextId(m_groupNameId.c_str());
    m_pLabelBox->SetText(m_groupName.c_str());

    TreeView* pTreeView = GetTreeView();
    if (pTreeView != nullptr) {
        //Set alignment with properties
        int32_t nIndent = pTreeView->GetIndent();
        UiPadding rcPadding = m_pLabelBox->GetPadding();
        rcPadding.left += GetDepth() * nIndent;
        m_pLabelBox->SetPadding(rcPadding, false);
    }
}

void PropertyGridGroup::GetProperties(std::vector<PropertyGridProperty*>& properties) const
{
    properties.clear();
    size_t nCount = GetChildNodeCount();
    for (size_t i = 0; i < nCount; ++i) {
        PropertyGridProperty* pProperty = dynamic_cast<PropertyGridProperty*>(GetChildNode(i));
        if (pProperty != nullptr) {
            properties.push_back(pProperty);
        }
    }
}

bool PropertyGridGroup::RemoveProperty(PropertyGridProperty* pProperty)
{
    if (pProperty == nullptr) {
        return false;
    }
    return RemoveChildNode(pProperty);
}

void PropertyGridGroup::RemoveAllProperties()
{
    RemoveAllChildNodes();
}

void PropertyGridGroup::SetReadOnly(bool bReadOnly)
{
    m_bReadOnly = bReadOnly;
    std::vector<PropertyGridProperty*> properties;
    GetProperties(properties);
    for (PropertyGridProperty* pProperty : properties) {
        pProperty->SetReadOnly(bReadOnly);
    }
}

void PropertyGridGroup::SetEnableProperties(bool bEnable)
{
    m_bPropertiesEnabled = bEnable;
    std::vector<PropertyGridProperty*> properties;
    GetProperties(properties);
    for (PropertyGridProperty* pProperty : properties) {
        pProperty->SetEnabled(bEnable);
    }
}

void PropertyGridGroup::SetPropertyGrid(PropertyGrid* pPropertyGrid)
{
    m_pPropertyGrid = pPropertyGrid;
}

PropertyGrid* PropertyGridGroup::GetPropertyGrid() const
{
    return m_pPropertyGrid.get();
}

////////////////////////////////////////////////////////////////////////////
///

class PropertyGridLabelBox : public LabelBox
{
    typedef LabelBox BaseClass;
public:
    explicit PropertyGridLabelBox(Window* pWindow):
        LabelBox(pWindow)
    {
        SetAutoToolTip(true);
    }
    /** Message handler
    * @param [in] msg Message content
    */
    virtual void HandleEvent(const EventArgs& msg) override
    {
        Box* pParent = GetParent();
        if (pParent != nullptr) {
            pParent->SendEventMsg(msg);
        }
        if (!IsDisabledEvents(msg)) {
            BaseClass::HandleEvent(msg);
        }
    }

    /** Initialization function
     */
    virtual void OnInit() override
    {
        if (IsInited()) {
            return;
        }
        BaseClass::OnInit();
        //Selection is indicated by highlighting the whole row; do not show a cell-level focus rectangle here
        SetShowFocusedRect(false);
    }

    /** Get the control's properties
    */
    virtual uint32_t GetControlFlags() const override
    {
        //Box does not participate in Tab switching by default; the property value area needs to participate in Tab switching,
        //so pressing Tab to switch to a property value automatically enters edit state
        return IsAllowTabStop() ? UIFLAG_TABSTOP : UIFLAG_DEFAULT;
    }
};

PropertyGridProperty::PropertyGridProperty(Window* pWindow):
    TreeNode(pWindow),
    m_pHBox(nullptr),
    m_pLabelBoxLeft(nullptr),
    m_pLabelBoxRight(nullptr),
    m_nPropertyData(0),
    m_bReadOnly(false),
    m_pPropertyGrid(nullptr)
{
}

PropertyGridProperty::PropertyGridProperty(Window* pWindow, 
                                           const std::string& propertyName,
                                           const std::string& propertyValue,
                                           const std::string& description,
                                           size_t nPropertyData):
    PropertyGridProperty(pWindow)
{
    m_propertyName = propertyName;
    m_propertyValue = propertyValue;
    m_description = description;
    m_nPropertyData = nPropertyData;
}

PropertyGridProperty::PropertyGridProperty(Window* pWindow,
                                           bool bPropertyNameId,
                                           const std::string& propertyName,
                                           bool bPropertyValueId,
                                           const std::string& propertyValue,
                                           bool bDescriptionId,
                                           const std::string& description,
                                           size_t nPropertyData):
    PropertyGridProperty(pWindow)
{
    if (bPropertyNameId) {
        m_propertyNameId = propertyName;
    }
    else {
        m_propertyName = propertyName;
    }
    if (bPropertyValueId) {
        m_propertyValueId = propertyValue;
    }
    else {
        m_propertyValue = propertyValue;
    }
    if (bDescriptionId) {
        m_descriptionId = description;
    }
    else {
        m_description = description;
    }
    m_nPropertyData = nPropertyData;
}

PropertyGridProperty::PropertyGridProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow)
{
    m_propertyName = param.m_propertyName;
    m_propertyNameId = param.m_propertyNameId;
    m_propertyValue = param.m_propertyValue;
    m_propertyValueId = param.m_propertyValueId;
    m_description = param.m_description;
    m_descriptionId = param.m_descriptionId;
    m_nPropertyData = param.m_nPropertyData;
}

std::string PropertyGridProperty::GetPropertyName() const
{
    if (!m_propertyName.empty()) {
        return m_propertyName.c_str();
    }
    else if (!m_propertyNameId.empty()) {
        return ui::GlobalManager::GetTextById(m_propertyNameId.c_str());
    }
    return std::string();
}

void PropertyGridProperty::SetPropertyName(const std::string& propertyName)
{
    if (m_propertyName != propertyName) {
        m_propertyName = propertyName;
        if (m_pLabelBoxLeft != nullptr) {
            m_pLabelBoxLeft->SetText(propertyName);
        }
    }
}

std::string PropertyGridProperty::GetPropertyNameId() const
{
    return m_propertyNameId.c_str();
}

void PropertyGridProperty::SetPropertyNameId(const std::string& propertyNameId)
{
    if (m_propertyNameId != propertyNameId) {
        m_propertyNameId = propertyNameId;
        if (m_pLabelBoxLeft != nullptr) {
            m_pLabelBoxLeft->SetTextId(propertyNameId);
        }
    }
}

std::string PropertyGridProperty::GetPropertyValue() const
{
    if (!m_propertyValue.empty()) {
        return m_propertyValue.c_str();
    }
    else if (!m_propertyValueId.empty()) {
        return ui::GlobalManager::GetTextById(m_propertyValueId.c_str());
    }
    return std::string();
}

void PropertyGridProperty::SetPropertyValue(const std::string& propertyValue)
{
    if (m_propertyValue != propertyValue) {
        m_propertyValue = propertyValue;
        m_propertyValueId.clear();
        if (m_pLabelBoxRight != nullptr) {
            m_pLabelBoxRight->SetText(propertyValue);
            m_pLabelBoxRight->SetTextId("");
            //When restoring the original value, restore the normal font (clear the "modified" display state)
            std::string propertyNormalFontId;
            if (m_pPropertyGrid != nullptr) {
                propertyNormalFontId = m_pPropertyGrid->GetPropertyNormalFontId();
            }
            if (!propertyNormalFontId.empty()) {
                m_pLabelBoxRight->SetFontId(propertyNormalFontId);
            }
        }
        OnPropertyValueChanged();
    }
}

std::string PropertyGridProperty::GetPropertyValueId() const
{
    return m_propertyValueId.c_str();
}

void PropertyGridProperty::SetPropertyValueId(const std::string& propertyValueId)
{
    if (m_propertyValueId != propertyValueId) {
        m_propertyValueId = propertyValueId;
        m_propertyValue.clear();
        if (m_pLabelBoxRight != nullptr) {
            m_pLabelBoxRight->SetText("");
            m_pLabelBoxRight->SetTextId(propertyValueId);
            //When restoring the original value, restore the normal font (clear the "modified" display state)
            std::string propertyNormalFontId;
            if (m_pPropertyGrid != nullptr) {
                propertyNormalFontId = m_pPropertyGrid->GetPropertyNormalFontId();
            }
            if (!propertyNormalFontId.empty()) {
                m_pLabelBoxRight->SetFontId(propertyNormalFontId);
            }
        }
        OnPropertyValueChanged();
    }
}

bool PropertyGridProperty::UsingPropertyValueId() const
{
    return m_propertyValue.empty() && !m_propertyValueId.empty();
}

void PropertyGridProperty::SetDefaultValue(const std::string& defaultValue)
{
    m_defaultValue = defaultValue;
}

std::string PropertyGridProperty::GetDefaultValue() const
{
    return m_defaultValue.c_str();
}

void PropertyGridProperty::ResetPropertyValue()
{
    std::string newValue;
    if (!m_defaultValue.empty()) {
        newValue = m_defaultValue.c_str();
    }
    else {
        newValue = GetPropertyValue();
    }
    m_propertyValue = newValue;
    m_propertyValueId.clear();
    m_lastErrorText.clear();
    //After reset it equals the original value; display with normal font
    UpdatePropertyDisplayText(newValue, false);
    //Synchronize the edit control in the subclass with the internal data
    OnPropertyValueChanged();
}

bool PropertyGridProperty::IsModified() const
{
    return GetPropertyNewValue() != GetPropertyValue();
}

void PropertyGridProperty::SetValueValidator(std::function<std::string(const std::string&)> validator)
{
    m_valueValidator = std::move(validator);
}

std::string PropertyGridProperty::GetLastErrorText() const
{
    return m_lastErrorText.c_str();
}

std::string PropertyGridProperty::GetDescription() const
{
    if (!m_description.empty()) {
        return m_description.c_str();
    }
    else if (!m_descriptionId.empty()) {
        return ui::GlobalManager::GetTextById(m_descriptionId.c_str());
    }
    return std::string();
}

void PropertyGridProperty::SetDescription(const std::string& description)
{
    m_description = description;
    if (GetPropertyGrid() != nullptr) {
        GetPropertyGrid()->UpdateDescriptionArea();
    }
}

std::string PropertyGridProperty::GetDescriptionId() const
{
    return m_descriptionId.c_str();
}

void PropertyGridProperty::SetDescriptionId(const std::string& descriptionId)
{
    m_descriptionId = descriptionId;
    if (GetPropertyGrid() != nullptr) {
        GetPropertyGrid()->UpdateDescriptionArea();
    }
}

void PropertyGridProperty::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    SetTabStop(false);

    m_pHBox = new HBox(GetWindow());
    AddItem(m_pHBox.get());

    m_pHBox->SetMouseEnabled(false);
    m_pHBox->SetNoFocus();

    m_pLabelBoxLeft = new PropertyGridLabelBox(GetWindow());
    m_pHBox->AddItem(m_pLabelBoxLeft.get());
    //Property names do not participate in Tab switching; only property values participate in Tab switching
    m_pLabelBoxLeft->SetTabStop(false);
    ASSERT(m_pPropertyGrid != nullptr);
    if (m_pPropertyGrid != nullptr) {
        std::string nameLabelClass = m_pPropertyGrid->GetPropertyNameLabelClass();
        if (!nameLabelClass.empty()) {
            m_pLabelBoxLeft->SetClass(nameLabelClass);
        }
    }
    //Property value
    m_pLabelBoxLeft->SetText(m_propertyName.c_str());
    m_pLabelBoxLeft->SetTextId(m_propertyNameId.c_str());

    m_pLabelBoxRight = new PropertyGridLabelBox(GetWindow());
    m_pHBox->AddItem(m_pLabelBoxRight.get());
    if (m_pPropertyGrid != nullptr) {
        std::string valueLabelClass = m_pPropertyGrid->GetPropertyValueLabelClass();
        if (!valueLabelClass.empty()) {
            m_pLabelBoxRight->SetClass(valueLabelClass);
        }
    }
    //Property value
    m_pLabelBoxRight->SetText(m_propertyValue.c_str());
    m_pLabelBoxRight->SetTextId(m_propertyValueId.c_str());

    std::string propertyNormalFontId;
    ASSERT(m_pPropertyGrid != nullptr);
    if (m_pPropertyGrid != nullptr) {
        propertyNormalFontId = m_pPropertyGrid->GetPropertyNormalFontId();
    }
    if (!propertyNormalFontId.empty()) {
        m_pLabelBoxRight->SetFontId(propertyNormalFontId.c_str());
    }    

    //Attach the left mouse button press event
    m_pLabelBoxRight->AttachButtonDown([this](const EventArgs&) {
        if (!IsReadOnly() && IsEnabled()) {
            BeginEdit();
        }
        return true;
        });

    //The property value display control participates in Tab switching: when Tab moves focus to this property, automatically enter edit state
    m_pLabelBoxRight->SetTabStop(!IsReadOnly());
    m_pLabelBoxRight->AttachEvent(kEventSetFocus, [this](const EventArgs&) {
        Window* pWindow = GetWindow();
        if ((pWindow != nullptr) && pWindow->IsTabFocusChange() &&
            !IsReadOnly() && IsEnabled()) {
            BeginEdit();
        }
        return true;
        }, 0);

    //F2/Enter key handling is done uniformly by PropertyGrid when it receives the bubbled key event

    //Show property description information on hover
    if ((m_pPropertyGrid != nullptr) && m_pPropertyGrid->IsShowDescriptionToolTip() && (m_pLabelBoxLeft != nullptr)) {
        std::string description = GetDescription();
        if (!description.empty()) {
            m_pLabelBoxLeft->SetToolTipText(description);
        }
    }

    //Edit controls are created on demand (on first click of the property value), not pre-created here
    //Edit control-related events are attached by the concrete property subclass when it creates the edit control
}

int32_t PropertyGridProperty::GetEditControlMarginRight() const
{
    int32_t nWidth = 0;
    ScrollBar* pVScrollBar = nullptr;
    TreeView* pTreeView = GetTreeView();
    if (pTreeView != nullptr) {
        pVScrollBar = pTreeView->GetVScrollBar();
    }
    if ((pVScrollBar != nullptr) && pVScrollBar->IsValid()) {
        nWidth = pVScrollBar->GetWidth();
    }
    if (nWidth < 0) {
        nWidth = 0;
    }
    return nWidth;
}

std::string PropertyGridProperty::GetValueEditorClass(const std::string& defaultClass) const
{
    if (m_pPropertyGrid == nullptr) {
        return defaultClass;
    }
    std::string className;
    switch (GetPropertyType()) {
    case PropertyGridPropertyType::kText:
    case PropertyGridPropertyType::kFont:
    case PropertyGridPropertyType::kFontSize:
    case PropertyGridPropertyType::kFile:
    case PropertyGridPropertyType::kDirectory:
    case PropertyGridPropertyType::kNumber:
        className = m_pPropertyGrid->GetPropertyEditClass();
        break;
    case PropertyGridPropertyType::kMultiLineText:
        className = m_pPropertyGrid->GetPropertyMultiLineEditClass();
        break;
    case PropertyGridPropertyType::kBool:
        className = m_pPropertyGrid->GetPropertyCheckBoxClass();
        break;
    case PropertyGridPropertyType::kCombo:
        className = m_pPropertyGrid->GetPropertyComboClass();
        break;
    case PropertyGridPropertyType::kColor:
        className = m_pPropertyGrid->GetPropertyComboButtonClass();
        break;
    case PropertyGridPropertyType::kDateTime:
        className = m_pPropertyGrid->GetPropertyDateTimeClass();
        break;
    case PropertyGridPropertyType::kIPAddress:
        className = m_pPropertyGrid->GetPropertyIPAddressClass();
        break;
    case PropertyGridPropertyType::kHotKey:
        className = m_pPropertyGrid->GetPropertyHotKeyClass();
        break;
    default:
        break;
    }
    if (className.empty()) {
        className = defaultClass;
    }
    return className;
}

std::string PropertyGridProperty::GetValueButtonClass(const std::string& defaultClass) const
{
    std::string className;
    if (m_pPropertyGrid != nullptr) {
        className = m_pPropertyGrid->GetPropertyButtonClass();
    }
    if (className.empty()) {
        className = defaultClass;
    }
    return className;
}

std::string PropertyGridProperty::GetValueSpinClass(const std::string& defaultClass) const
{
    std::string className;
    if (m_pPropertyGrid != nullptr) {
        className = m_pPropertyGrid->GetPropertySpinClass();
    }
    if (className.empty()) {
        className = defaultClass;
    }
    return className;
}

bool PropertyGridProperty::SetPropertyText(const std::string& text, bool bChanged, bool bTriggerEvent)
{
    std::string oldText;
    if (m_pLabelBoxRight != nullptr) {
        oldText = m_pLabelBoxRight->GetText();
    }

    if (bTriggerEvent && bChanged && (text != oldText)) {
        //Property value validation: on failure, restore the original display content and return failure
        if (m_valueValidator) {
            std::string errorText = m_valueValidator(text);
            m_lastErrorText = errorText;
            if (!errorText.empty()) {
                UpdatePropertyDisplayText(oldText, oldText != GetPropertyValue());
                if (m_pPropertyGrid != nullptr) {
                    m_pPropertyGrid->ShowDescriptionMessage(errorText);
                }
                return false;
            }
        }
        else {
            m_lastErrorText.clear();
        }
    }

    UpdatePropertyDisplayText(text, bChanged);

    if (bTriggerEvent && bChanged && (text != oldText)) {
        //Callback function for subclasses
        if (OnPropertyTextChanged(oldText, text)) {
            //Fire the event for the application layer
            SendEvent(kEventValueChanged, (WPARAM)&oldText, (LPARAM)&text);
        }
    }
    return true;
}

void PropertyGridProperty::UpdatePropertyDisplayText(const std::string& text, bool bChanged)
{
    ASSERT(m_pLabelBoxRight != nullptr);
    if (m_pLabelBoxRight == nullptr) {
        return;
    }
    m_pLabelBoxRight->SetText(text);
    m_pLabelBoxRight->SetTextId(""); //Need to clear the text ID because when the text value is empty the text ID value would be used

    std::string fontId;
    if (m_pPropertyGrid != nullptr) {
        fontId = bChanged ? m_pPropertyGrid->GetPropertyModifiedFontId() : m_pPropertyGrid->GetPropertyNormalFontId();
    }
    if (!fontId.empty()) {
        m_pLabelBoxRight->SetFontId(fontId);
    }
}

void PropertyGridProperty::SetPropertyTextColor(const std::string& textColor)
{
    if (GetUiColor(textColor).IsEmpty()) {
        //Invalid color value
        return;
    }
    ASSERT(m_pLabelBoxRight != nullptr);
    if (m_pLabelBoxRight != nullptr) {
        m_pLabelBoxRight->SetStateTextColor(kControlStateNormal, textColor);
    }
}

std::string PropertyGridProperty::GetPropertyText() const
{
    std::string text;
    ASSERT(m_pLabelBoxRight != nullptr);
    if (m_pLabelBoxRight != nullptr) {
        text = m_pLabelBoxRight->GetText();
    }
    return text;
}

void PropertyGridProperty::SetPropertyFocus()
{
    ASSERT(m_pLabelBoxRight != nullptr);
    if (m_pLabelBoxRight != nullptr) {
        m_pLabelBoxRight->SetFocus();
    }
}

void PropertyGridProperty::BeginEdit()
{
    Control* pControl = ShowEditControl(true, false);
    if (pControl != nullptr) {
        int32_t nWidth = GetEditControlMarginRight();
        UiMargin rcMargin = pControl->GetMargin();
        rcMargin.right = nWidth;
        pControl->SetMargin(rcMargin, false);
    }
}

void PropertyGridProperty::FinishEdit(bool bCancel, bool bMoveFocus)
{
    ShowEditControl(false, bCancel);
    if (bMoveFocus) {
        //After editing ends, return focus to the property value display control
        SetPropertyFocus();
    }
}

void PropertyGridProperty::HandleEvent(const EventArgs& msg)
{
    if ((msg.eventType == kEventKeyDown) && (msg.vkCode == kVK_RETURN) &&
        !IsReadOnly() && IsEnabled()) {
        //Enter key: enter edit state
        //(ListBoxItem stops bubbling after handling Enter, so it must be intercepted in this control)
        Window* pWindow = GetWindow();
        Control* pFocus = (pWindow != nullptr) ? pWindow->GetFocusControl() : nullptr;
        if ((pFocus == this) || (pFocus == m_pLabelBoxLeft.get()) || (pFocus == m_pLabelBoxRight.get())) {
            BeginEdit();
            return;
        }
    }
    BaseClass::HandleEvent(msg);
}

void PropertyGridProperty::UpdateValueLabelTabStop(bool bEditing)
{
    if (m_pLabelBoxRight != nullptr) {
        m_pLabelBoxRight->SetTabStop(!bEditing && !IsReadOnly());
    }
}

bool PropertyGridProperty::AddPropertySubItem(Control* pControl)
{
    bool bRet = false;
    ASSERT(m_pLabelBoxRight != nullptr);
    ASSERT(pControl != nullptr);
    if ((m_pLabelBoxRight != nullptr) && (pControl != nullptr)) {
        bRet = m_pLabelBoxRight->AddItem(pControl);
    }
    return bRet;
}

bool PropertyGridProperty::RemovePropertySubItem(Control* pControl)
{
    bool bRet = false;
    ASSERT(m_pLabelBoxRight != nullptr);
    ASSERT(pControl != nullptr);
    if ((m_pLabelBoxRight != nullptr) && (pControl != nullptr)) {
        bRet = m_pLabelBoxRight->RemoveItem(pControl);
    }
    return bRet;
}

bool PropertyGridProperty::HasPropertySubItem(Control* pControl) const
{
    bool bRet = false;
    ASSERT(m_pLabelBoxRight != nullptr);
    ASSERT(pControl != nullptr);
    if ((m_pLabelBoxRight != nullptr) && (pControl != nullptr)) {
        bRet = m_pLabelBoxRight->GetItemIndex(pControl) != Box::InvalidIndex;
    }
    return bRet;
}

void PropertyGridProperty::SetReadOnly(bool bReadOnly)
{
    if (m_bReadOnly != bReadOnly) {
        m_bReadOnly = bReadOnly;
        if (bReadOnly) {
            //Destroy the edit control when read-only; create on demand when no longer read-only (on first click of the property value)
            EnableEditControl(false);
        }
        //Read-only properties do not participate in Tab switching
        UpdateValueLabelTabStop(false);
    }
}

std::string PropertyGridProperty::GetPropertyNewValue() const
{
    std::string propertyValue = GetPropertyValue();
    if (!IsReadOnly() && (m_pLabelBoxRight != nullptr)) {
        //For non-text properties, the display text is the current value (only the display text is updated after editing)
        std::string propertyText = m_pLabelBoxRight->GetText();
        if (!propertyText.empty() && (propertyText != propertyValue)) {
            return propertyText;
        }
    }
    return propertyValue;
}

bool PropertyGridProperty::SetPropertyNewValue(const std::string& newValue)
{
    if (IsReadOnly()) {
        return false;
    }
    bool bChanged = (newValue != GetPropertyValue()); //Whether modified relative to the original value
    return SetPropertyText(newValue, bChanged);
}

void PropertyGridProperty::SetPropertyGrid(PropertyGrid* pPropertyGrid)
{
    m_pPropertyGrid = pPropertyGrid;
}

PropertyGrid* PropertyGridProperty::GetPropertyGrid() const
{
    return m_pPropertyGrid.get();
}

////////////////////////////////////////////////////////////////////////////
/// Control base class
template<typename InheritType = Control>
class PropertyGridEditTemplate : public InheritType
{
    typedef InheritType BaseClass;
public:
    explicit PropertyGridEditTemplate(Window* pWindow);

    /** Message handler
    * @param [in] msg Message content
    */
    virtual void HandleEvent(const EventArgs& msg) override
    {
        if (this->IsDisabledEvents(msg)) {
            //If it is a mouse or keyboard message and the control is Disabled, forward it to the upper control
            Box* pParent = this->GetParent();
            if (pParent != nullptr) {
                pParent->SendEventMsg(msg);
            }
        }
        else {
            if ((msg.eventType > kEventMouseBegin) && (msg.eventType < kEventMouseEnd)) {
                //Mouse message: forward to parent control
                Box* pParent = this->GetParent();
                if (pParent != nullptr) {
                    pParent->SendEventMsg(msg);
                }
            }
            BaseClass::HandleEvent(msg);
        }
    }

    /** Initialization function
     */
    virtual void OnInit() override
    {
        if (this->IsInited()) {
            return;
        }
        BaseClass::OnInit();
        this->SetShowFocusedRect(false);
        this->SetTabStop(false);
    }
};

template<typename InheritType>
PropertyGridEditTemplate<InheritType>::PropertyGridEditTemplate(Window* pWindow):
InheritType(pWindow)
{
}

/** Edit box control
*/
typedef PropertyGridEditTemplate<RichEdit> PropertyGridRichEdit;

PropertyGridTextProperty::PropertyGridTextProperty(Window* pWindow,
                                                   const std::string& propertyName,
                                                   const std::string& propertyValue,
                                                   const std::string& description,
                                                   size_t nPropertyData):
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pRichEdit(nullptr),
    m_bPasswordMode(false),
    m_bTextEdited(false),
    m_realText(),
    m_bSpinEnable(false),
    m_nSpinMin(0),
    m_nSpinMax(0)
{
}

PropertyGridTextProperty::PropertyGridTextProperty(Window* pWindow,
                                                   bool bPropertyNameId,
                                                   const std::string& propertyName,
                                                   bool bPropertyValueId,
                                                   const std::string& propertyValue,
                                                   bool bDescriptionId,
                                                   const std::string& description,
                                                   size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pRichEdit(nullptr),
    m_bPasswordMode(false),
    m_bTextEdited(false),
    m_realText(),
    m_bSpinEnable(false),
    m_nSpinMin(0),
    m_nSpinMax(0)
{
}

PropertyGridTextProperty::PropertyGridTextProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pRichEdit(nullptr),
    m_bPasswordMode(false),
    m_bTextEdited(false),
    m_realText(),
    m_bSpinEnable(false),
    m_nSpinMin(0),
    m_nSpinMax(0)
{
}

void PropertyGridTextProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        if (m_pRichEdit != nullptr) {
            RemovePropertySubItem(m_pRichEdit.get());
            m_pRichEdit = nullptr;
        }
        return;
    }
    if (m_pRichEdit != nullptr) {
        return;
    }
    m_bTextEdited = false;
    m_pRichEdit = new PropertyGridRichEdit(GetWindow());
    std::string defaultClass = "property_grid_property_edit";
    if (GetPropertyType() == PropertyGridPropertyType::kMultiLineText) {
        defaultClass = "property_grid_property_multiline_edit";
    }
    m_pRichEdit->SetClass(GetValueEditorClass(defaultClass));
    if (!AddPropertySubItem(m_pRichEdit.get())) {
        delete m_pRichEdit.get();
        m_pRichEdit = nullptr;
        return;
    }
    //Edit box properties: defined in property_grid.xml
    std::string initText;
    if (!m_realText.empty()) {
        initText = m_realText.c_str();
    }
    else {
        //In password mode the display text is a mask and cannot be used as the edit box's initial value
        initText = m_bPasswordMode ? GetPropertyValue() : GetPropertyText();
    }
    m_pRichEdit->SetText(initText);
    m_pRichEdit->SetVisible(false);

    //Replay the password mode and Spin control settings
    if (m_bPasswordMode) {
        m_pRichEdit->SetPasswordMode(true);
        m_pRichEdit->SetFlashPasswordChar(true);
    }
    if (m_bSpinEnable) {
        std::string spinClass = GetValueSpinClass("property_grid_spin_box,property_grid_spin_btn_up,property_grid_spin_btn_down");
        m_pRichEdit->SetEnableSpin(true, spinClass, m_nSpinMin, m_nSpinMax);
    }

    //Attach Enter and focus change events
    m_pRichEdit->AttachReturn([this](const EventArgs&) {
        //Enter: apply the edit result and exit edit state
        FinishEdit(false);
        return true;
        });
    m_pRichEdit->AttachEsc([this](const EventArgs&) {
        //ESC: cancel editing and restore the original value
        FinishEdit(true);
        return true;
        });
    m_pRichEdit->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
    if (GetPropertyType() == PropertyGridPropertyType::kMultiLineText) {
        //Multi-line text: Enter inserts a newline, Ctrl+Enter commits the modification
        //Note: handle this explicitly here without relying on want_return_msg / want_ctrl_return in the theme XML,
        //      to avoid custom edit box styles making Ctrl+Enter unable to commit
        m_pRichEdit->SetWantReturn(true);
        m_pRichEdit->SetWantCtrlReturn(false);
        m_pRichEdit->AttachEvent(kEventKeyDown, [this](const EventArgs& msg) {
            if ((msg.vkCode == kVK_RETURN) && ((msg.modifierKey & ModifierKey::kControl) != 0)) {
                FinishEdit(false);
                return false;
            }
            return true;
            }, 0);
    }
}

void PropertyGridTextProperty::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    if (!UsingPropertyValueId()) {
        //Property value ID does not use the multilingual version; nothing to handle
        return;
    }

    //Handle this event using the old value changed event
    OnPropertyValueChanged();
}

void PropertyGridTextProperty::OnPropertyValueChanged()
{
    BaseClass::OnPropertyValueChanged();

    if (!m_bTextEdited) {
        //Not edited; synchronize display and edit data
        std::string propValue = GetPropertyValue();
        m_realText = propValue;
        if (m_pRichEdit != nullptr) {
            m_pRichEdit->SetText(propValue);
        }
        std::string displayText = ConvertToDisplayText(propValue);
        if (m_bPasswordMode && !displayText.empty()) {
            SetPropertyText(MakePasswordMaskText(displayText), false);
        }
        else {
            SetPropertyText(displayText, false);
        }
    }
}

std::string PropertyGridTextProperty::ConvertToDisplayText(const std::string& editText) const
{
    return editText;
}

void PropertyGridTextProperty::ResetPropertyValue()
{
    //After reset, synchronize display with the original value and clear the edit state
    m_bTextEdited = false;
    m_realText.clear();
    BaseClass::ResetPropertyValue();
}

Control* PropertyGridTextProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pRichEdit == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pRichEdit == nullptr) {
            return nullptr;
        }
        m_bTextEdited = true;
        m_oldText = m_pRichEdit->GetText();
        m_pRichEdit->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pRichEdit->SetFocus();
    }
    else {
        if ((m_pRichEdit == nullptr) || !m_pRichEdit->IsVisible()) {
            return m_pRichEdit.get();
        }
        std::string newText;
        if (bCancel) {
            //Cancel editing
            m_pRichEdit->SetText(m_oldText.c_str());
            newText = m_oldText.c_str();
        }
        else {
            newText = m_pRichEdit->GetText();
        }
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        m_realText = newText;
        std::string displayText = ConvertToDisplayText(newText);
        bool bAccepted = true;
        if (IsPasswordMode()) {
            bAccepted = SetPropertyText(MakePasswordMaskText(displayText), bChanged);
        }
        else {
            bAccepted = SetPropertyText(displayText, bChanged);
        }
        if (!bAccepted) {
            //Intercepted by the validation function: roll back the edit data and display, keeping the original value
            m_realText = m_oldText.c_str();
            m_pRichEdit->SetText(m_oldText.c_str());
            //Whether it is still in the "modified" state after rollback depends on whether the rolled-back text matches the original value
            bChanged = (m_oldText.c_str() != GetPropertyValue());
        }
        m_pRichEdit->SetVisible(false);
        UpdateValueLabelTabStop(false);
        if (!bChanged) {
            m_bTextEdited = false;
        }
    }
    return m_pRichEdit.get();
}

void PropertyGridTextProperty::SetPasswordMode(bool bPasswordMode)
{
    if (m_bPasswordMode == bPasswordMode) {
        return;
    }
    m_bPasswordMode = bPasswordMode;

    std::string text = m_realText.empty() ? GetPropertyText() : m_realText.c_str();
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetPasswordMode(bPasswordMode);
        m_pRichEdit->SetFlashPasswordChar(true);
        m_pRichEdit->SetText(text);
    }
    bool bChanged = (text != GetPropertyValue()); //Whether modified relative to the original value
    std::string displayText = ConvertToDisplayText(text);
    if (bPasswordMode) {
        SetPropertyText(MakePasswordMaskText(displayText), bChanged);
    }
    else {
        SetPropertyText(displayText, bChanged);
    }
}

void PropertyGridTextProperty::SetEnableSpin(bool bEnable, int64_t nMin, int64_t nMax)
{
    m_bSpinEnable = bEnable;
    m_nSpinMin = nMin;
    m_nSpinMax = nMax;

    if (m_pRichEdit != nullptr) {
        std::string spinClass = GetValueSpinClass("property_grid_spin_box,property_grid_spin_btn_up,property_grid_spin_btn_down");
        m_pRichEdit->SetEnableSpin(bEnable, spinClass, nMin, nMax);
    }
}

std::string PropertyGridTextProperty::GetPropertyNewValue() const
{
    std::string propertyValue = GetPropertyValue();
    if (!IsReadOnly()) {
        if (m_pRichEdit != nullptr) {
            propertyValue = m_pRichEdit->GetText();
        }
        else if (IsPasswordMode() && !m_realText.empty()) {
            propertyValue = m_realText.c_str();
        }
    }
    return propertyValue;
}

bool PropertyGridTextProperty::SetPropertyNewValue(const std::string& newValue)
{
    return SetNewTextValue(newValue);
}

bool PropertyGridTextProperty::SetNewTextValue(const std::string& newText)
{
    if (IsReadOnly()) {
        return false;
    }
    m_bTextEdited = true;
    if (m_pRichEdit != nullptr) {
        m_pRichEdit->SetText(newText);
    }
    m_realText = newText;
    bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
    std::string displayText = ConvertToDisplayText(newText);
    bool bAccepted = true;
    if (IsPasswordMode()) {
        bAccepted = SetPropertyText(MakePasswordMaskText(displayText), bChanged);
    }
    else {
        bAccepted = SetPropertyText(displayText, bChanged);
    }
    if (!bAccepted) {
        //Intercepted by the validation function: roll back internal data and synchronize display with the current property value to avoid display/data inconsistency
        m_bTextEdited = false;
        OnPropertyValueChanged();
    }
    return bAccepted;
}

////////////////////////////////////////////////////////////////////////////
///

/** Edit box control
*/
typedef PropertyGridEditTemplate<Combo> PropertyGridCombo;

PropertyGridComboProperty::PropertyGridComboProperty(Window* pWindow, 
                                                     const std::string& propertyName,
                                                     const std::string& propertyValue,
                                                     const std::string& description,
                                                     size_t nPropertyData) :
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pCombo(nullptr),
    m_oldText(),
    m_oldSelItem(Box::InvalidIndex),
    m_bComboEdited(false),
    m_bComboEditing(false),
    m_optionList(),
    m_curSel(Box::InvalidIndex),
    m_bListMode(false)
{
}

PropertyGridComboProperty::PropertyGridComboProperty(Window* pWindow,
                                                     bool bPropertyNameId,
                                                     const std::string& propertyName,
                                                     bool bPropertyValueId,
                                                     const std::string& propertyValue,
                                                     bool bDescriptionId,
                                                     const std::string& description,
                                                     size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pCombo(nullptr),
    m_oldText(),
    m_oldSelItem(Box::InvalidIndex),
    m_bComboEdited(false),
    m_bComboEditing(false),
    m_optionList(),
    m_curSel(Box::InvalidIndex),
    m_bListMode(false)
{
}

PropertyGridComboProperty::PropertyGridComboProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pCombo(nullptr),
    m_oldText(),
    m_oldSelItem(Box::InvalidIndex),
    m_bComboEdited(false),
    m_bComboEditing(false),
    m_optionList(),
    m_curSel(Box::InvalidIndex),
    m_bListMode(false)
{
}

void PropertyGridComboProperty::ApplyComboOptions()
{
    if (m_pCombo == nullptr) {
        return;
    }
    m_pCombo->DeleteAllItems();
    for (size_t i = 0; i < m_optionList.size(); ++i) {
        const ComboOption& option = m_optionList[i];
        if (!option.m_textId.empty()) {
            m_pCombo->AddTextIdItem(option.m_textId.c_str());
        }
        else {
            m_pCombo->AddTextItem(option.m_text.c_str());
        }
        if (option.m_bHasData) {
            m_pCombo->SetItemData(i, option.m_nData);
        }
    }
    if ((m_curSel != Box::InvalidIndex) && (m_curSel < m_optionList.size())) {
        m_pCombo->SetCurSel(m_curSel, false);
    }
}

void PropertyGridComboProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        if (m_pCombo != nullptr) {
            RemovePropertySubItem(m_pCombo.get());
            m_pCombo = nullptr;
        }
        return;
    }
    if (m_pCombo != nullptr) {
        return;
    }
    m_bComboEdited = false;
    m_pCombo = new PropertyGridCombo(GetWindow());
    m_pCombo->SetClass(GetValueEditorClass("property_grid_combo"));
    if (!AddPropertySubItem(m_pCombo.get())) {
        delete m_pCombo.get();
        m_pCombo = nullptr;
        return;
    }
    //Edit box properties: defined in property_grid.xml
    m_pCombo->SetVisible(false);
    m_pCombo->SetComboType(m_bListMode ? Combo::ComboType::kCombo_DropList : Combo::ComboType::kCombo_DropDown);

    //Replay the cached options
    ApplyComboOptions();
    m_pCombo->SetText(GetPropertyText());

    //Attach events
    m_pCombo->AttachKillFocus([this](const EventArgs&) {
        //Hide the combo box after losing focus
        ShowEditControl(false, false);
        return true;
        });
    m_pCombo->AttachSelect([this](const EventArgs&) {
        //Hide the combo box after selecting a list item
        ShowEditControl(false, false);
        return true;
        });
    m_pCombo->AttachWindowClose([this](const EventArgs& args) {
        //After the drop-down list closes, exit edit state (closing the drop-down with ESC is treated as cancel)
        //Focus may already have been moved to another control by the user; do not steal focus here
        FinishEdit(args.wParam != 0, false);
        return true;
        });
    RichEdit* pRichEdit = m_pCombo->GetEditControl();
    if (pRichEdit != nullptr) {
        pRichEdit->AttachReturn([this](const EventArgs&) {
            //Pressing Enter applies the edit result and exits edit state
            FinishEdit(false);
            return true;
            });
        pRichEdit->AttachEsc([this](const EventArgs&) {
            //Pressing ESC cancels editing and exits edit state
            FinishEdit(true);
            return true;
            });
    }
}

Control* PropertyGridComboProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pCombo == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pCombo == nullptr) {
            return nullptr;
        }
        m_bComboEditing = true;
        m_bComboEdited = true;
        m_pCombo->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pCombo->SetFocus();
        m_oldSelItem = m_pCombo->GetCurSel();
        m_oldText = m_pCombo->GetText();
    }
    else {
        if ((m_pCombo == nullptr) || !m_pCombo->IsVisible()) {
            return m_pCombo.get();
        }
        //Cancel
        if (bCancel) {
            m_pCombo->SetCurSel(m_oldSelItem, false);
            if (m_pCombo->GetCurSel() != m_oldSelItem) {
                m_pCombo->SetText(m_oldText.c_str());
            }            
            m_oldText.clear();
            m_oldSelItem = Box::InvalidIndex;
        }

        std::string newText = m_pCombo->GetText();
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        m_pCombo->SetVisible(false);
        UpdateValueLabelTabStop(false);
        if (!bChanged) {
            m_bComboEdited = false;
        }
        m_bComboEditing = false; //Must be placed last
    }
    return m_pCombo.get();
}

void PropertyGridComboProperty::OnScrollPosChanged()
{
    if ((m_pCombo != nullptr) && m_pCombo->IsVisible()) {
        m_pCombo->UpdateComboWndPos();
    }
}

void PropertyGridComboProperty::OnLanguageChanged(bool bRedraw)
{
    BaseClass::OnLanguageChanged(bRedraw);
    if (!UsingPropertyValueId()) {
        //Property value ID does not use the multilingual version; nothing to handle
        return;
    }

    //Handle this event using the old value changed event
    OnPropertyValueChanged();
}

void PropertyGridComboProperty::OnPropertyValueChanged()
{
    BaseClass::OnPropertyValueChanged();
    if (m_pCombo != nullptr) {
        //Only in edit state, or when the property value uses a multilingual text ID, overwrite the display value with the drop-down text
        //to avoid the old drop-down text overwriting a new display value when the application calls SetPropertyValue
        if (m_pCombo->IsVisible() || UsingPropertyValueId()) {
            std::string newText = m_pCombo->GetText();
            bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
            SetPropertyText(newText, bChanged);
        }
    }
}

std::string PropertyGridComboProperty::GetPropertyNewValue() const
{
    std::string propertyValue = GetPropertyValue();
    if (!IsReadOnly()) {
        if (m_pCombo != nullptr) {
            propertyValue = m_pCombo->GetText();
        }
        else if (m_curSel != Box::InvalidIndex) {
            propertyValue = GetOption(m_curSel);
        }
    }
    return propertyValue;
}

size_t PropertyGridComboProperty::AddOption(const std::string& optionText)
{
    ComboOption option;
    option.m_text = optionText;
    m_optionList.push_back(option);

    size_t nIndex = m_optionList.size() - 1;
    if (m_pCombo != nullptr) {
        ASSERT(m_pCombo->AddTextItem(optionText) == nIndex);
    }
    return nIndex;
}

size_t PropertyGridComboProperty::AddOptionById(const std::string& optionTextId)
{
    ComboOption option;
    option.m_textId = optionTextId;
    m_optionList.push_back(option);

    size_t nIndex = m_optionList.size() - 1;
    if (m_pCombo != nullptr) {
        ASSERT(m_pCombo->AddTextIdItem(optionTextId) == nIndex);
    }
    return nIndex;
}

void PropertyGridComboProperty::SetOptionData(size_t nIndex, size_t nOptionData)
{
    ASSERT(nIndex < m_optionList.size());
    if (nIndex < m_optionList.size()) {
        m_optionList[nIndex].m_nData = nOptionData;
        m_optionList[nIndex].m_bHasData = true;
    }
    if (m_pCombo != nullptr) {
        m_pCombo->SetItemData(nIndex, nOptionData);
    }
}

size_t PropertyGridComboProperty::GetOptionData(size_t nIndex) const
{
    size_t nOptionData = 0;
    if (nIndex < m_optionList.size()) {
        nOptionData = m_optionList[nIndex].m_nData;
    }
    return nOptionData;
}

bool PropertyGridComboProperty::HasOptionData(size_t nIndex) const
{
    if (nIndex < m_optionList.size()) {
        return m_optionList[nIndex].m_bHasData;
    }
    return false;
}

size_t PropertyGridComboProperty::GetOptionCount() const
{
    return m_optionList.size();
}

std::string PropertyGridComboProperty::GetOption(size_t nIndex) const
{
    std::string text;
    if (nIndex < m_optionList.size()) {
        const ComboOption& option = m_optionList[nIndex];
        if (!option.m_text.empty()) {
            text = option.m_text.c_str();
        }
        else if (!option.m_textId.empty()) {
            text = GlobalManager::GetTextById(option.m_textId.c_str());
        }
    }
    return text;
}

bool PropertyGridComboProperty::RemoveOption(size_t nIndex)
{
    if (nIndex >= m_optionList.size()) {
        return false;
    }
    m_optionList.erase(m_optionList.begin() + nIndex);
    if (m_curSel == nIndex) {
        m_curSel = Box::InvalidIndex;
    }
    else if ((m_curSel != Box::InvalidIndex) && (m_curSel > nIndex)) {
        m_curSel -= 1;
    }
    if (m_pCombo != nullptr) {
        m_pCombo->DeleteItem(nIndex);
    }
    return true;
}

void PropertyGridComboProperty::RemoveAllOptions()
{
    m_optionList.clear();
    m_curSel = Box::InvalidIndex;
    if (m_pCombo != nullptr) {
        m_pCombo->DeleteAllItems();
    }
}

size_t PropertyGridComboProperty::GetCurSel() const
{
    if (m_pCombo != nullptr) {
        return m_pCombo->GetCurSel();
    }
    return m_curSel;
}

bool PropertyGridComboProperty::SetCurSel(size_t nIndex, bool bTriggerEvent)
{
    if (nIndex >= m_optionList.size()) {
        return false;
    }
    m_curSel = nIndex;
    if (m_pCombo != nullptr) {
        return m_pCombo->SetCurSel(nIndex, bTriggerEvent);
    }
    return true;
}

void PropertyGridComboProperty::SetComboListMode(bool bListMode)
{
    m_bListMode = bListMode;
    if (m_pCombo != nullptr) {
        m_pCombo->SetComboType(bListMode ? Combo::ComboType::kCombo_DropList : Combo::ComboType::kCombo_DropDown);
    }
}

void PropertyGridComboProperty::UpdateEditText(bool bTriggerEvent)
{
    std::string newText = GetOption(GetCurSel());
    if (m_pCombo != nullptr) {
        m_pCombo->SetText(newText);
    }
    bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
    SetPropertyText(newText, bChanged, bTriggerEvent);
}

bool PropertyGridComboProperty::IsComboEditing() const
{
    return m_bComboEditing;
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridFontProperty::PropertyGridFontProperty(Window* pWindow, 
                                                   const std::string& propertyName,
                                                   const std::string& propertyValue,
                                                   const std::string& description,
                                                   size_t nPropertyData) :
    PropertyGridComboProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_bCheckingNewValue(false),
    m_bFontNameValidation(true)
{
}

PropertyGridFontProperty::PropertyGridFontProperty(Window* pWindow,
                                                   bool bPropertyNameId,
                                                   const std::string& propertyName,
                                                   bool bPropertyValueId,
                                                   const std::string& propertyValue,
                                                   bool bDescriptionId,
                                                   const std::string& description,
                                                   size_t nPropertyData):
    PropertyGridComboProperty(pWindow, bPropertyNameId, propertyName,
                              bPropertyValueId, propertyValue,
                              bDescriptionId, description,
                              nPropertyData),
    m_bCheckingNewValue(false),
    m_bFontNameValidation(true)
{
}

PropertyGridFontProperty::PropertyGridFontProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridComboProperty(pWindow, param),
    m_bCheckingNewValue(false),
    m_bFontNameValidation(true)
{
}

std::string PropertyGridFontProperty::GetPropertyNewValue() const
{
    return BaseClass::GetPropertyNewValue();
}

void PropertyGridFontProperty::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();
    if (m_fontNameList.empty()) {
        size_t nSelItemIndex = Box::InvalidIndex;
        std::string defaultFontName = GetPropertyValue();
        GlobalManager::Instance().Font().GetFontNameList(m_fontNameList);
        const size_t nCount = m_fontNameList.size();
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            const std::string& fontName = m_fontNameList[nIndex];
            size_t nItem = AddOption(fontName);
            SetOptionData(nItem, nIndex);
            if (fontName == defaultFontName) {
                nSelItemIndex = nIndex;
            }
        }
        if (nSelItemIndex != Box::InvalidIndex) {
            SetCurSel(nSelItemIndex, false);
            UpdateEditText(false); //Force synchronization of options and display
        }
    }
}

void PropertyGridFontProperty::SetFontNameValidation(bool bValidation)
{
    m_bFontNameValidation = bValidation;
}

bool PropertyGridFontProperty::OnPropertyTextChanged(const std::string& /*oldText*/, const std::string& newText)
{
    //When the property value changes, validate whether its value is valid
    bool bRet = true;
    if (m_bCheckingNewValue) {
        //Function to avoid reentrancy
        return bRet;
    }
    struct AutoCheckFlag
    {
        explicit AutoCheckFlag(bool* bFlag) : m_bFlag(bFlag) {
            *m_bFlag = true;
        }
        ~AutoCheckFlag() {
            *m_bFlag = false;
        }
        bool* m_bFlag;
    };
    AutoCheckFlag checkFlag(&m_bCheckingNewValue);

    //Validate whether the new value is legal
    size_t nNewItemIndex = Box::InvalidIndex;
    const size_t nCount = m_fontNameList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fontNameList[nIndex] == newText) {
            nNewItemIndex = nIndex;
            break;
        }
    }
    if (nNewItemIndex != Box::InvalidIndex) {
        //Valid value: select the corresponding list item, then exit
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (GetOptionData(nIndex) == nNewItemIndex) {
                SetCurSel(nIndex, false);
                break;
            }
        }
        return bRet;
    }

    if (!m_bFontNameValidation) {
        //Validation forbidden: exit
        return bRet;
    }
    /////////////////////////////

    //Old option content
    std::string oldFontName;
    const size_t nOldSelItem = GetCurSel();
    if (Box::IsValidItemIndex(nOldSelItem) && HasOptionData(nOldSelItem)) {
        size_t nOldSelIndex = GetOptionData(nOldSelItem);
        if (nOldSelIndex < m_fontNameList.size()) {
            oldFontName = m_fontNameList[nOldSelIndex];
        }
    }
    if (oldFontName.empty()) {
        oldFontName = GetPropertyValue();
    }
    size_t nSelectedIndex = Box::InvalidIndex;
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fontNameList[nIndex] == oldFontName) {
            //Same name: select this item
            nSelectedIndex = nIndex;
            break;
        }
    }
    bool bChecked = false;
    if (nSelectedIndex != Box::InvalidIndex) {
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (GetOptionData(nIndex) == nSelectedIndex) {
                SetCurSel(nIndex, false);
                UpdateEditText(false); //Force synchronization of options and display
                bChecked = true;
                break;
            }
        }
    }
    if (bChecked) {
        bRet = false;//Intercept the event
    }
    return bRet;
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridFontSizeProperty::PropertyGridFontSizeProperty(Window* pWindow, 
                                                           const std::string& propertyName,
                                                           const std::string& propertyValue,
                                                           const std::string& description,
                                                           size_t nPropertyData) :
    PropertyGridComboProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_bCheckingNewValue(false),
    m_bFontSizeValidation(true)
{
}

PropertyGridFontSizeProperty::PropertyGridFontSizeProperty(Window* pWindow,
                                                           bool bPropertyNameId,
                                                           const std::string& propertyName,
                                                           bool bPropertyValueId,
                                                           const std::string& propertyValue,
                                                           bool bDescriptionId,
                                                           const std::string& description,
                                                           size_t nPropertyData):
    PropertyGridComboProperty(pWindow, bPropertyNameId, propertyName,
                              bPropertyValueId, propertyValue,
                              bDescriptionId, description,
                              nPropertyData),
    m_bCheckingNewValue(false),
    m_bFontSizeValidation(true)
{
}

PropertyGridFontSizeProperty::PropertyGridFontSizeProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridComboProperty(pWindow, param),
    m_bCheckingNewValue(false),
    m_bFontSizeValidation(true)
{
}

std::string PropertyGridFontSizeProperty::GetPropertyNewValue() const
{
    return BaseClass::GetPropertyNewValue();
}

void PropertyGridFontSizeProperty::SetFontSizeList(const std::vector<FontSizeInfo>& fontSizeList)
{
    m_externfontSizeList = fontSizeList;
    if (IsInited()) {
        //Already initialized: refresh the option list immediately
        UpdateFontSizeOptionList();
    }
}

void PropertyGridFontSizeProperty::GetFontSizeList(std::vector<FontSizeInfo>& fontSizeList) const
{
    if (!m_externfontSizeList.empty()) {
        fontSizeList = m_externfontSizeList;
    }
    else {
        GlobalManager::Instance().Font().GetFontSizeList(fontSizeList);
    }
}

void PropertyGridFontSizeProperty::GetDpiFontSizeList(std::vector<FontSizeInfo>& dpiFontSizeList) const
{
    GetFontSizeList(dpiFontSizeList);
    GlobalManager::Instance().Font().DpiScaleFontSizeList(dpiFontSizeList, Dpi());
}

void PropertyGridFontSizeProperty::UpdateFontSizeOptionList()
{
    //Record the old option content
    FontSizeInfo oldSelSizeInfo;
    const size_t nOldSelItem = GetCurSel();
    if (Box::IsValidItemIndex(nOldSelItem) && HasOptionData(nOldSelItem)) {
        size_t nOldSelIndex = GetOptionData(nOldSelItem);
        if (nOldSelIndex < m_fillFontSizeList.size()) {
            oldSelSizeInfo = m_fillFontSizeList[nOldSelIndex];
        }
    }
    std::string propValue = GetPropertyNewValue();
    if (!oldSelSizeInfo.fontSizeName.empty() && (propValue == oldSelSizeInfo.fontSizeName)) {
        propValue.clear();
    }

    //Remove all old option content
    RemoveAllOptions();

    //Default selected item
    size_t nSelItem = Box::InvalidIndex;

    std::vector<FontSizeInfo> dpiFontSizeList;
    GetDpiFontSizeList(dpiFontSizeList);
    const size_t nCount = dpiFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        size_t nItem = AddOption(dpiFontSizeList[nIndex].fontSizeName);
        SetOptionData(nItem, nIndex);
        if (!propValue.empty() && (dpiFontSizeList[nIndex].fontSizeName == propValue)) {
            nSelItem = nItem;
        }
    }
    m_fillFontSizeList = dpiFontSizeList;

    //Set list selection
    if (nSelItem != Box::InvalidIndex) {
        SetCurSel(nSelItem, false);
        UpdateEditText(false);
    }
    else if (!oldSelSizeInfo.fontSizeName.empty()) {
        size_t nSelectedIndex = Box::InvalidIndex;
        for (int32_t nIndex = (int32_t)nCount - 1; nIndex >= 0; --nIndex) {
            //Match in reverse order
            if (std::abs(dpiFontSizeList[nIndex].fFontSize - oldSelSizeInfo.fFontSize) < 0.001f) {
                //Same font size: select this item
                nSelectedIndex = nIndex;
                break;
            }
        }

        if (nSelectedIndex != Box::InvalidIndex) {
            for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
                if (GetOptionData(nIndex) == nSelectedIndex) {
                    SetCurSel(nIndex, false);
                    UpdateEditText(false);
                }
            }
        }
    }
}

void PropertyGridFontSizeProperty::SetFontSizeValidation(bool bValidation)
{
    m_bFontSizeValidation = bValidation;
}

void PropertyGridFontSizeProperty::OnInit()
{
    if (IsInited()) {
        return;
    }
    BaseClass::OnInit();

    //Initialize the font list
    UpdateFontSizeOptionList();
}

void PropertyGridFontSizeProperty::OnLanguageChanged(bool /*bRedraw*/)
{
    //Refill the font list
    UpdateFontSizeOptionList();
}

void PropertyGridFontSizeProperty::ChangeDpiScale(uint32_t nOldDpiScale, uint32_t nNewDpiScale)
{
    BaseClass::ChangeDpiScale(nOldDpiScale, nNewDpiScale);
    if (!m_fillFontSizeList.empty()) {
        //Update the DPI-scaled font size value
        GlobalManager::Instance().Font().DpiScaleFontSizeList(m_fillFontSizeList, Dpi());
    }
}

bool PropertyGridFontSizeProperty::OnPropertyTextChanged(const std::string& /*oldText*/, const std::string& newText)
{
    //When the property value changes, validate whether its value is valid
    bool bRet = true;
    if (m_fillFontSizeList.empty()) {
        return bRet;
    }
    if (m_bCheckingNewValue) {
        //Function to avoid reentrancy
        return bRet;
    }
    struct AutoCheckFlag
    {
        explicit AutoCheckFlag(bool* bFlag) : m_bFlag(bFlag) {
            *m_bFlag = true;
        }
        ~AutoCheckFlag() {
            *m_bFlag = false;
        }
        bool* m_bFlag;
    };
    AutoCheckFlag checkFlag(&m_bCheckingNewValue);

    //Validate whether the new value is legal
    size_t nNewItemIndex = Box::InvalidIndex;
    const size_t nCount = m_fillFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fillFontSizeList[nIndex].fontSizeName == newText) {
            nNewItemIndex = nIndex;
            break;
        }
    }
    if (nNewItemIndex != Box::InvalidIndex) {
        //Valid value: select the corresponding list item, then exit
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (GetOptionData(nIndex) == nNewItemIndex) {
                SetCurSel(nIndex, false);
                break;
            }
        }
        return bRet;
    }

    if (!m_bFontSizeValidation) {
        //Validation forbidden: exit
        return bRet;
    }

    //Old option content
    FontSizeInfo oldSelSizeInfo;
    const size_t nOldSelItem = GetCurSel();
    if (Box::IsValidItemIndex(nOldSelItem) && HasOptionData(nOldSelItem)) {
        size_t nOldSelIndex = GetOptionData(nOldSelItem);
        if (nOldSelIndex < m_fillFontSizeList.size()) {
            oldSelSizeInfo = m_fillFontSizeList[nOldSelIndex];
        }
    }
    size_t nSelectedIndex = Box::InvalidIndex;
    if (IsComboEditing() && !oldSelSizeInfo.fontSizeName.empty()) {
        //In edit state, prefer matching the font name
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (m_fillFontSizeList[nIndex].fontSizeName == oldSelSizeInfo.fontSizeName) {
                //Same name: select this item
                nSelectedIndex = nIndex;
                break;
            }
        }
    }
    if (nSelectedIndex == Box::InvalidIndex) {
        for (int32_t nIndex = (int32_t)nCount - 1; nIndex >= 0; --nIndex) {
            //Match in reverse order
            if (std::abs(m_fillFontSizeList[nIndex].fFontSize - oldSelSizeInfo.fFontSize) < 0.001f) {
                //Same font size: select this item
                nSelectedIndex = nIndex;
                break;
            }
        }
    }
    if (nSelectedIndex == Box::InvalidIndex) {
        const std::string oldPropValue = GetPropertyValue();
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (m_fillFontSizeList[nIndex].fontSizeName == oldPropValue) {
                //Select the original value
                nSelectedIndex = nIndex;
                break;
            }
        }
    }
    if (nSelectedIndex != Box::InvalidIndex) {
        for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
            if (GetOptionData(nIndex) == nSelectedIndex) {
                SetCurSel(nIndex, false);
                UpdateEditText(false); //Force synchronization of options and display
                bRet = false;//Intercept the event
                break;
            }
        }
    }
    return bRet;
}

std::string PropertyGridFontSizeProperty::GetFontSize() const
{
    std::string fontSize;
    size_t nCurSel = GetCurSel();
    if (nCurSel != Box::InvalidIndex) {
        size_t nIndex = GetOptionData(nCurSel);
        if (nIndex < m_fillFontSizeList.size()) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fFontSize);
        }
    }
    if (fontSize.empty()) {
        fontSize = GetFontSize(GetPropertyNewValue());
    }
    return fontSize;
}

std::string PropertyGridFontSizeProperty::GetDpiFontSize() const
{
    std::string fontSize;
    size_t nCurSel = GetCurSel();
    if (nCurSel != Box::InvalidIndex) {
        size_t nIndex = GetOptionData(nCurSel);
        if (nIndex < m_fillFontSizeList.size()) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fDpiFontSize);
        }
    }
    if (fontSize.empty()) {
        fontSize = GetDpiFontSize(GetPropertyNewValue());
    }
    return fontSize;
}

std::string PropertyGridFontSizeProperty::GetFontSize(const std::string& fontSizeName) const
{
    std::string fontSize;
    const size_t nCount = m_fillFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fillFontSizeList[nIndex].fontSizeName == fontSizeName) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fFontSize);
            break;
        }
    }
    return fontSize;
}

std::string PropertyGridFontSizeProperty::GetFontSizeById(const std::string& fontSizeNameId) const
{
    std::string fontSizeName = ui::GlobalManager::GetTextById(fontSizeNameId);
    std::string fontSize;
    const size_t nCount = m_fillFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fillFontSizeList[nIndex].fontSizeName == fontSizeName) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fFontSize);
            break;
        }
    }
    return fontSize;
}

std::string PropertyGridFontSizeProperty::GetDpiFontSize(const std::string& fontSizeName) const
{
    std::string fontSize;
    const size_t nCount = m_fillFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fillFontSizeList[nIndex].fontSizeName == fontSizeName) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fDpiFontSize);
            break;
        }
    }
    return fontSize;
}

std::string PropertyGridFontSizeProperty::GetDpiFontSizeById(const std::string& fontSizeNameId) const
{
    std::string fontSizeName = ui::GlobalManager::GetTextById(fontSizeNameId);
    std::string fontSize;
    const size_t nCount = m_fillFontSizeList.size();
    for (size_t nIndex = 0; nIndex < nCount; ++nIndex) {
        if (m_fillFontSizeList[nIndex].fontSizeName == fontSizeName) {
            fontSize = StringUtil::Printf("%.01f", m_fillFontSizeList[nIndex].fDpiFontSize);
            break;
        }
    }
    return fontSize;
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridColorProperty::PropertyGridColorProperty(Window* pWindow, 
                                                     const std::string& propertyName,
                                                     const std::string& propertyValue,
                                                     const std::string& description,
                                                     size_t nPropertyData) :
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pComboButton(nullptr)
{
}

PropertyGridColorProperty::PropertyGridColorProperty(Window* pWindow,
                                                     bool bPropertyNameId,
                                                     const std::string& propertyName,
                                                     bool bPropertyValueId,
                                                     const std::string& propertyValue,
                                                     bool bDescriptionId,
                                                     const std::string& description,
                                                     size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pComboButton(nullptr)
{
}

PropertyGridColorProperty::PropertyGridColorProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pComboButton(nullptr)
{
}

void PropertyGridColorProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        RemovePropertySubItem(m_pComboButton.get());
        m_pComboButton = nullptr;
        return;
    }
    if (m_pComboButton != nullptr) {
        return;
    }
    m_pComboButton = new ComboButton(GetWindow());
    //Properties: defined in property_grid.xml
    m_pComboButton->SetClass(GetValueEditorClass("property_grid_combo_button"));
    if (!AddPropertySubItem(m_pComboButton.get())) {
        delete m_pComboButton.get();
        m_pComboButton = nullptr;
        return;
    }

    Label* pLabelText = m_pComboButton->GetLabelTop();
    if (pLabelText != nullptr) {
        pLabelText->SetText(GetPropertyText());
    }
    Label* pLabelColor = m_pComboButton->GetLabelBottom();
    if (pLabelColor != nullptr) {
        pLabelColor->SetBkColor(GetPropertyText());//The text value is the color string
    }

    //Update font color
    SetPropertyTextColor(GetPropertyText());//The text value is the color string

    m_pComboButton->SetVisible(false);

    //Attach Enter and focus change events
    m_pComboButton->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
    m_pComboButton->AttachEvent(ui::kEventKeyDown, [this](const EventArgs& args) {
        if (args.vkCode == ui::kVK_ESCAPE) {
            //Cancel editing
            FinishEdit(true);
        }
        else if (args.vkCode == ui::kVK_RETURN) {
            //Apply the edit result and exit edit state
            FinishEdit(false);
        }
        return true;
        }, 0);
    //After the drop-down list closes, exit edit state (closing the drop-down with ESC is treated as cancel)
    //Focus may already have been moved to another control by the user; do not steal focus here
    m_pComboButton->AttachWindowClose([this](const EventArgs& args) {
        FinishEdit(args.wParam != 0, false);
        return true;
        });

    InitColorCombo();
}

Control* PropertyGridColorProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pComboButton == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pComboButton == nullptr) {
            return nullptr;
        }
        m_oldColor.clear();
        Label* pColorLabel = m_pComboButton->GetLabelTop();
        if (pColorLabel != nullptr) {
            m_oldColor = pColorLabel->GetText();
        }
        m_pComboButton->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pComboButton->SetFocus();
    }
    else {
        if ((m_pComboButton == nullptr) || !m_pComboButton->IsVisible()) {
            return m_pComboButton.get();
        }
        if (bCancel) {
            //Cancel
            OnSelectColor(m_oldColor.c_str());
        }
        std::string newText;
        Label* pColorLabel = m_pComboButton->GetLabelTop();
        if (pColorLabel != nullptr) {            
            newText = pColorLabel->GetText();
        }
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        SetPropertyTextColor(newText);
        m_pComboButton->SetVisible(false);
        UpdateValueLabelTabStop(false);
    }
    return m_pComboButton.get();
}

void PropertyGridColorProperty::PaintChild(IRender* pRender, const UiRect& rcPaint)
{
    PropertyGridProperty::PaintChild(pRender, rcPaint);
    LabelBox* pLabelBoxRight = GetLabelBoxRight();
    if ((pRender == nullptr) || (pLabelBoxRight == nullptr)) {
        return;
    }
    if ((m_pComboButton != nullptr) && m_pComboButton->IsVisible()) {
        //In edit state, the color is displayed by the edit control
        return;
    }
    //Paint the current color swatch on the right of the property value so the color is visible even when not editing
    const UiColor bkColor = GetUiColor(GetPropertyText());
    if (bkColor.IsEmpty()) {
        return;
    }
    //Right bound of the property value cell: subtract the width occupied by the vertical scroll bar (row width may extend below the scroll bar)
    int32_t nVScrollBarWidth = 0;
    TreeView* pTreeView = GetTreeView();
    if (pTreeView != nullptr) {
        ScrollBar* pVScrollBar = pTreeView->GetVScrollBar();
        if ((pVScrollBar != nullptr) && pVScrollBar->IsVisible() && !pTreeView->IsVScrollBarAtLeft()) {
            nVScrollBarWidth = pVScrollBar->GetWidth();
        }
    }
    const UiRect rcLabel = pLabelBoxRight->GetRect();
    const int32_t nSize = 20;
    const int32_t nMarginRight = 10;
    const int32_t nRight = rcLabel.right - nVScrollBarWidth - nMarginRight;
    const int32_t nLeft = nRight - nSize;
    if (nLeft <= rcLabel.left) {
        //When the display area is insufficient, do not paint the swatch
        return;
    }
    const int32_t nTop = rcLabel.top + (rcLabel.Height() - nSize) / 2;
    const UiRectF rcSwatch((float)nLeft, (float)nTop, (float)nRight, (float)(nTop + nSize));
    pRender->FillRect(rcSwatch, bkColor);
    pRender->DrawRect(rcSwatch, UiColor(0xFFA0A0A0), 1.0f, true);
}

void PropertyGridColorProperty::OnScrollPosChanged()
{
    if ((m_pComboButton != nullptr) && m_pComboButton->IsVisible()) {
        m_pComboButton->UpdateComboWndPos();
    }
}

void PropertyGridColorProperty::InitColorCombo()
{
    ComboButton* pColorComboBtn = m_pComboButton.get();
    if (pColorComboBtn == nullptr) {
        return;
    }
    UiSize boxSize = pColorComboBtn->GetDropBoxSize();
    Box* pComboBox = pColorComboBtn->GetComboBox();
    if (pComboBox == nullptr) {
        return;
    }
    pComboBox->SetWindow(GetWindow());
    GlobalManager::Instance().FillBoxWithCache(pComboBox, FilePath(std::string(DUI_PUBLIC_RES_DIR) + "/property_grid/color_combox.xml"));
    pComboBox->SetFixedHeight(UiFixedInt(boxSize.cy), false, false);
    pComboBox->SetFixedWidth(UiFixedInt(boxSize.cx), false, false);

    if (pComboBox->GetItemAt(0) != nullptr) {
        pComboBox->GetItemAt(0)->SetFixedHeight(UiFixedInt(boxSize.cy), false, false);
        pComboBox->GetItemAt(0)->SetFixedWidth(UiFixedInt(boxSize.cx), false, false);
    }

    ColorPickerRegular* pColorPicker = dynamic_cast<ColorPickerRegular*>(pComboBox->FindSubControl("color_combo_picker"));
    if (pColorPicker != nullptr) {
        //Respond to the color selected event
        pColorPicker->AttachSelectColor([this, pColorComboBtn](const EventArgs& args) {
            UiColor newColor((uint32_t)args.wParam);
            //Set the selected color
            Label* pLeftColorLabel = pColorComboBtn->GetLabelBottom();
            if (pLeftColorLabel != nullptr) {
                pLeftColorLabel->SetBkColor(newColor);
                OnSelectColor(pLeftColorLabel->GetBkColor());
            }
            return true;
            });
    }

    Button* pMoreColorButton = dynamic_cast<Button*>(pComboBox->FindSubControl("color_combo_picker_more"));
    if (pMoreColorButton != nullptr) {
        pMoreColorButton->AttachClick([this](const EventArgs& /*args*/) {
            ShowColorPicker();
            return true;
            });
    }
}

void PropertyGridColorProperty::ShowColorPicker()
{
    ComboButton* pColorComboBtn = m_pComboButton.get();
    if (pColorComboBtn == nullptr) {
        return;
    }
    Label* pColorLabel = pColorComboBtn->GetLabelBottom();//Color display control
    if (pColorLabel == nullptr) {
        return;
    }
    Window* pWindow = GetWindow();
    if (pWindow == nullptr) {
        return;
    }
    std::string oldTextColor = pColorLabel->GetBkColor(); //Original color

    ColorPicker* pColorPicker = new ColorPicker;
    WindowCreateParam createWndParam;
    createWndParam.m_dwStyle = kWS_POPUPWINDOW;
    createWndParam.m_bCenterWindow = true;
    pColorPicker->CreateWnd(pWindow, createWndParam);
    pColorPicker->ShowModalFake();

    if (!oldTextColor.empty()) {
        pColorPicker->SetSelectedColor(GetUiColor(oldTextColor));
    }
    //Temporarily update the control text color when a color is selected in the UI
    pColorPicker->AttachSelectColor([this, pColorLabel](const ui::EventArgs& args) {
        ui::UiColor newColor = ui::UiColor((uint32_t)args.wParam);
        pColorLabel->SetBkColor(newColor);
        OnSelectColor(GetColorString(newColor));
        return true;
        });

    //Window close event
    pColorPicker->AttachWindowClose([this, pColorPicker, oldTextColor, pColorLabel](const ui::EventArgs& args) {
        ui::UiColor newColor = pColorPicker->GetSelectedColor();
        bool bOk = (args.wParam == kWindowCloseOK) && !newColor.IsEmpty();
        if (bOk) {
            //If it is "Confirm", set the control's text color
            pColorLabel->SetBkColor(newColor);
            OnSelectColor(GetColorString(newColor));
        }
        else {
            //If it is "Cancel" or the window was closed, restore the original color
            pColorLabel->SetBkColor(oldTextColor);
            OnSelectColor(oldTextColor);
        }
        //After color selection ends, exit edit state
        FinishEdit(!bOk);
        return true;
        });
}

void PropertyGridColorProperty::OnSelectColor(const std::string& color)
{
    if (m_pComboButton == nullptr) {
        return;
    }
    Label* pLabelText = m_pComboButton->GetLabelTop();
    if (pLabelText != nullptr) {
        pLabelText->SetText(color);
    }
    Label* pLabelColor = m_pComboButton->GetLabelBottom();
    if (pLabelColor != nullptr) {
        pLabelColor->SetBkColor(color);
    }
}

void PropertyGridColorProperty::ResetPropertyValue()
{
    PropertyGridProperty::ResetPropertyValue();
    //Synchronously update the text color and the color selection control
    std::string colorText = GetPropertyText();
    SetPropertyTextColor(colorText);
    OnSelectColor(colorText);
}

////////////////////////////////////////////////////////////////////////////
///
/** Date/time control
*/
typedef PropertyGridEditTemplate<DateTime> PropertyGridDateTime;

PropertyGridDateTimeProperty::PropertyGridDateTimeProperty(Window* pWindow, 
                                                           const std::string& propertyName,
                                                           const std::string& dateTimeValue,
                                                           const std::string& description,
                                                           size_t nPropertyData,
                                                           DateTime::EditFormat editFormat):
    PropertyGridProperty(pWindow, propertyName, dateTimeValue, description, nPropertyData),
    m_pDateTime(nullptr)
{
    m_editFormat = editFormat;
}

PropertyGridDateTimeProperty::PropertyGridDateTimeProperty(Window* pWindow,
                                                           bool bPropertyNameId,
                                                           const std::string& propertyName,
                                                           bool bDateTimeValueId,
                                                           const std::string& dateTimeValue,
                                                           bool bDescriptionId,
                                                           const std::string& description,
                                                           size_t nPropertyData,
                                                           DateTime::EditFormat editFormat):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bDateTimeValueId, dateTimeValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pDateTime(nullptr)
{
    m_editFormat = editFormat;
}

PropertyGridDateTimeProperty::PropertyGridDateTimeProperty(Window* pWindow, const PropertyGridParam& param,
                                                           DateTime::EditFormat editFormat):
    PropertyGridProperty(pWindow, param),
    m_pDateTime(nullptr)
{
    m_editFormat = editFormat;
}

void PropertyGridDateTimeProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        RemovePropertySubItem(m_pDateTime.get());
        m_pDateTime = nullptr;
        return;
    }
    if (m_pDateTime != nullptr) {
        return;
    }
    m_pDateTime = new PropertyGridDateTime(GetWindow());
    //Properties: defined in property_grid.xml
    m_pDateTime->SetClass(GetValueEditorClass("property_grid_date_time"));
    if (!AddPropertySubItem(m_pDateTime.get())) {
        delete m_pDateTime.get();
        m_pDateTime = nullptr;
        return;
    }

    m_pDateTime->SetEditFormat(m_editFormat);
    m_pDateTime->SetDateTimeString(GetPropertyText());
    m_pDateTime->SetVisible(false);
    m_pDateTime->SetText(GetPropertyText());

    //Attach focus change events
    m_pDateTime->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
    //Enter/ESC keys: apply the edit result / cancel editing
    m_pDateTime->AttachEvent(kEventReturn, [this](const EventArgs&) {
        FinishEdit(false);
        return true;
        }, 0);
    m_pDateTime->AttachEvent(kEventEsc, [this](const EventArgs&) {
        //Cancel editing: discard the edit result in the date edit window
        m_pDateTime->CancelEditDateTime();
        FinishEdit(true);
        return true;
        }, 0);
}

Control* PropertyGridDateTimeProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pDateTime == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pDateTime == nullptr) {
            return nullptr;
        }
        m_oldText = m_pDateTime->GetText();
        int32_t nWidth = GetEditControlMarginRight();
        UiMargin rcMargin = m_pDateTime->GetMargin();
        rcMargin.right = nWidth;
        m_pDateTime->SetMargin(rcMargin, false);
        m_pDateTime->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pDateTime->SetFocus();
    }
    else {
        if ((m_pDateTime == nullptr) || !m_pDateTime->IsVisible()) {
            return m_pDateTime.get();
        }
        if (bCancel) {
            //Cancel editing and restore the original value
            m_pDateTime->SetDateTimeString(m_oldText.c_str());
        }
        std::string newText = m_pDateTime->GetText();
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        m_pDateTime->SetVisible(false);
        UpdateValueLabelTabStop(false);
    }
    return m_pDateTime.get();
}

void PropertyGridDateTimeProperty::OnScrollPosChanged()
{
    if ((m_pDateTime != nullptr) && m_pDateTime->IsVisible()) {
        m_pDateTime->UpdateEditWndPos();
    }
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridIPAddressProperty::PropertyGridIPAddressProperty(Window* pWindow, 
                                                             const std::string& propertyName,
                                                             const std::string& propertyValue,
                                                             const std::string& description,
                                                             size_t nPropertyData) :
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pIPAddress(nullptr)
{
}

PropertyGridIPAddressProperty::PropertyGridIPAddressProperty(Window* pWindow,
                                                             bool bPropertyNameId,
                                                             const std::string& propertyName,
                                                             bool bPropertyValueId,
                                                             const std::string& propertyValue,
                                                             bool bDescriptionId,
                                                             const std::string& description,
                                                             size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pIPAddress(nullptr)
{
}

PropertyGridIPAddressProperty::PropertyGridIPAddressProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pIPAddress(nullptr)
{
}

void PropertyGridIPAddressProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        RemovePropertySubItem(m_pIPAddress.get());
        m_pIPAddress = nullptr;
        return;
    }
    if (m_pIPAddress != nullptr) {
        return;
    }
    m_pIPAddress = new IPAddress(GetWindow());
    //Properties: defined in property_grid.xml
    m_pIPAddress->SetClass(GetValueEditorClass("property_grid_ip_address"));
    if (!AddPropertySubItem(m_pIPAddress.get())) {
        delete m_pIPAddress.get();
        m_pIPAddress = nullptr;
        return;
    }

    m_pIPAddress->SetIPAddress(GetPropertyText());
    m_pIPAddress->SetVisible(false);

    //Attach Enter and focus change events
    m_pIPAddress->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
    m_pIPAddress->AttachEvent(kEventReturn, [this](const EventArgs&) {
        //Enter: apply the edit result and exit edit state
        FinishEdit(false);
        return true;
        }, 0);
    m_pIPAddress->AttachEvent(kEventEsc, [this](const EventArgs&) {
        //ESC: cancel editing and restore the original value
        FinishEdit(true);
        return true;
        }, 0);
}

Control* PropertyGridIPAddressProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pIPAddress == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pIPAddress == nullptr) {
            return nullptr;
        }
        m_oldText = m_pIPAddress->GetIPAddress();
        m_pIPAddress->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pIPAddress->SetFocus();
    }
    else {
        if ((m_pIPAddress == nullptr) || !m_pIPAddress->IsVisible()) {
            return m_pIPAddress.get();
        }
        if (bCancel) {
            //Cancel editing and restore the original value
            m_pIPAddress->SetIPAddress(m_oldText.c_str());
        }
        std::string newText = m_pIPAddress->GetIPAddress();
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        m_pIPAddress->SetVisible(false);
        UpdateValueLabelTabStop(false);
    }
    return m_pIPAddress.get();
}

void PropertyGridIPAddressProperty::SetNewIPAddressValue(const std::string& newIP)
{
    if (IsReadOnly() || (m_pIPAddress == nullptr)) {
        return;
    }
    m_pIPAddress->SetIPAddress(newIP);
    std::string newText = m_pIPAddress->GetIPAddress();
    bool bChanged = newText != GetPropertyValue(); //Whether modified relative to the original value
    SetPropertyText(newText, bChanged);
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridHotKeyProperty::PropertyGridHotKeyProperty(Window* pWindow, 
                                                       const std::string& propertyName,
                                                       const std::string& propertyValue,
                                                       const std::string& description,
                                                       size_t nPropertyData) :
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pHotKey(nullptr)
{
}

PropertyGridHotKeyProperty::PropertyGridHotKeyProperty(Window* pWindow,
                                                       bool bPropertyNameId,
                                                       const std::string& propertyName,
                                                       bool bPropertyValueId,
                                                       const std::string& propertyValue,
                                                       bool bDescriptionId,
                                                       const std::string& description,
                                                       size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pHotKey(nullptr)
{
}

PropertyGridHotKeyProperty::PropertyGridHotKeyProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pHotKey(nullptr)
{
}

void PropertyGridHotKeyProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        RemovePropertySubItem(m_pHotKey.get());
        m_pHotKey = nullptr;
        return;
    }
    if (m_pHotKey != nullptr) {
        return;
    }
    m_pHotKey = new HotKey(GetWindow());
    //Properties: defined in property_grid.xml
    m_pHotKey->SetClass(GetValueEditorClass("property_grid_hot_key"));
    if (!AddPropertySubItem(m_pHotKey.get())) {
        delete m_pHotKey.get();
        m_pHotKey = nullptr;
        return;
    }
    m_pHotKey->SetVisible(false);

    //Attach Enter and focus change events
    m_pHotKey->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
    m_pHotKey->AttachEvent(kEventReturn, [this](const EventArgs&) {
        //Enter: apply the edit result and exit edit state
        FinishEdit(false);
        return true;
        }, 0);
    m_pHotKey->AttachEvent(kEventEsc, [this](const EventArgs&) {
        //ESC: cancel editing and restore the original value
        FinishEdit(true);
        return true;
        }, 0);
}

Control* PropertyGridHotKeyProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pHotKey == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pHotKey == nullptr) {
            return nullptr;
        }
        //Each time edit state is entered, synchronize the hot key control with the property's current value, ensuring the current value is edited
        m_pHotKey->ClearHotKey();
        m_pHotKey->SetHotKeyName(GetPropertyText());
        m_oldText = m_pHotKey->GetHotKeyName();
        m_nOldHotKeyValue = m_pHotKey->GetHotKey();
        m_pHotKey->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pHotKey->SetFocus();
    }
    else {
        if ((m_pHotKey == nullptr) || !m_pHotKey->IsVisible()) {
            return m_pHotKey.get();
        }
        if (bCancel) {
            //Cancel editing: restore the original value; the property's displayed content remains unchanged
            m_pHotKey->SetHotKeyName(m_oldText.c_str());
            m_pHotKey->SetVisible(false);
            UpdateValueLabelTabStop(false);
            return m_pHotKey.get();
        }
        if (m_pHotKey->GetHotKey() == m_nOldHotKeyValue) {
            //Hot key value unchanged (e.g. only the property was clicked, or the same hot key was entered):
            //keep the property's original display text and font without any modification
            m_pHotKey->SetVisible(false);
            UpdateValueLabelTabStop(false);
            return m_pHotKey.get();
        }
        std::string newText = m_pHotKey->GetHotKeyName();
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        m_pHotKey->SetVisible(false);
        UpdateValueLabelTabStop(false);
    }
    return m_pHotKey.get();
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridFileProperty::PropertyGridFileProperty(Window* pWindow, 
                                                   const std::string& propertyName,
                                                   const std::string& propertyValue,
                                                   const std::string& description,
                                                   size_t nPropertyData,
                                                   bool bOpenFileDialog,
                                                   const std::vector<FileDialog::FileType>& fileTypes,
                                                   int32_t nFileTypeIndex,
                                                   const std::string& defaultExt) :
    PropertyGridTextProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pBrowseBtn(nullptr),
    m_bOpenFileDialog(bOpenFileDialog),
    m_fileTypes(fileTypes),
    m_nFileTypeIndex(nFileTypeIndex),
    m_defaultExt(defaultExt)
{
}

PropertyGridFileProperty::PropertyGridFileProperty(Window* pWindow,
                                                   bool bPropertyNameId,
                                                   const std::string& propertyName,
                                                   bool bPropertyValueId,
                                                   const std::string& propertyValue,
                                                   bool bDescriptionId,
                                                   const std::string& description,
                                                   size_t nPropertyData,
                                                   bool bOpenFileDialog,
                                                   const std::vector<FileDialog::FileType>& fileTypes,
                                                   int32_t nFileTypeIndex,
                                                   const std::string& defaultExt):
    PropertyGridTextProperty(pWindow, bPropertyNameId, propertyName,
                             bPropertyValueId, propertyValue,
                             bDescriptionId, description, nPropertyData),
    m_pBrowseBtn(nullptr),
    m_bOpenFileDialog(bOpenFileDialog),
    m_fileTypes(fileTypes),
    m_nFileTypeIndex(nFileTypeIndex),
    m_defaultExt(defaultExt)
{
}

PropertyGridFileProperty::PropertyGridFileProperty(Window* pWindow, const PropertyGridParam& param,
                                                   bool bOpenFileDialog,
                                                   const std::vector<FileDialog::FileType>& fileTypes,
                                                   int32_t nFileTypeIndex,
                                                   const std::string& defaultExt):
    PropertyGridTextProperty(pWindow, param),
    m_pBrowseBtn(nullptr),
    m_bOpenFileDialog(bOpenFileDialog),
    m_fileTypes(fileTypes),
    m_nFileTypeIndex(nFileTypeIndex),
    m_defaultExt(defaultExt)
{
}

void PropertyGridFileProperty::EnableEditControl(bool bEnable)
{
    BaseClass::EnableEditControl(bEnable);
    if (!bEnable) {
        return;
    }
    RichEdit* pRichEdit = GetRichEdit();
    if (pRichEdit == nullptr) {
        return;
    }
    if (m_pBrowseBtn != nullptr) {
        size_t nItemIndex = pRichEdit->GetItemIndex(m_pBrowseBtn.get());
        if (nItemIndex == Box::InvalidIndex) {
            m_pBrowseBtn = nullptr;
        }
    }
    if (m_pBrowseBtn == nullptr) {
        m_pBrowseBtn = new Button(GetWindow());
        m_pBrowseBtn->SetClass(GetValueButtonClass("property_grid_button"));
        m_pBrowseBtn->SetNoFocus();
        pRichEdit->AddItem(m_pBrowseBtn.get());

        //Click event
        m_pBrowseBtn->AttachClick([this](const EventArgs&) {
            OnBrowseButtonClicked();
            return true;
            });
    }
}

void PropertyGridFileProperty::OnBrowseButtonClicked()
{
    //Use the current property value (file path) as the initial directory and file name
    const FilePath currentPath(GetPropertyValue());
    FilePath defaultLocation = currentPath.GetParentPath();
    std::string fileName = currentPath.GetFileName();

    FilePath filePath;
    FileDialog fileDlg;
    if (fileDlg.BrowseForFile(GetWindow(), filePath, m_bOpenFileDialog, m_fileTypes, m_nFileTypeIndex, m_defaultExt, fileName, defaultLocation)) {
        RichEdit* pRichEdit = GetRichEdit();
        if (pRichEdit != nullptr) {
            pRichEdit->SetText(filePath.ToString());
        }
    }
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridDirectoryProperty::PropertyGridDirectoryProperty(Window* pWindow, 
                                                             const std::string& propertyName,
                                                             const std::string& propertyValue,
                                                             const std::string& description,
                                                             size_t nPropertyData) :
    PropertyGridTextProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pBrowseBtn(nullptr)
{
}

PropertyGridDirectoryProperty::PropertyGridDirectoryProperty(Window* pWindow,
                                                             bool bPropertyNameId,
                                                             const std::string& propertyName,
                                                             bool bPropertyValueId,
                                                             const std::string& propertyValue,
                                                             bool bDescriptionId,
                                                             const std::string& description,
                                                             size_t nPropertyData):
    PropertyGridTextProperty(pWindow, bPropertyNameId, propertyName,
                             bPropertyValueId, propertyValue,
                             bDescriptionId, description,
                             nPropertyData),
    m_pBrowseBtn(nullptr)
{
}

PropertyGridDirectoryProperty::PropertyGridDirectoryProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridTextProperty(pWindow, param),
    m_pBrowseBtn(nullptr)
{
}

void PropertyGridDirectoryProperty::EnableEditControl(bool bEnable)
{
    BaseClass::EnableEditControl(bEnable);
    if (!bEnable) {
        return;
    }
    RichEdit* pRichEdit = GetRichEdit();
    if (pRichEdit == nullptr) {
        return;
    }
    if (m_pBrowseBtn != nullptr) {
        size_t nItemIndex = pRichEdit->GetItemIndex(m_pBrowseBtn.get());
        if (nItemIndex == Box::InvalidIndex) {
            m_pBrowseBtn = nullptr;
        }
    }
    if (m_pBrowseBtn == nullptr) {
        m_pBrowseBtn = new Button(GetWindow());
        m_pBrowseBtn->SetClass(GetValueButtonClass("property_grid_button"));
        m_pBrowseBtn->SetNoFocus();
        pRichEdit->AddItem(m_pBrowseBtn.get());

        //Click event
        m_pBrowseBtn->AttachClick([this](const EventArgs&) {
            OnBrowseButtonClicked();
            return true;
            });
    }
}

void PropertyGridDirectoryProperty::OnBrowseButtonClicked()
{
    FilePath folderPath;
    FileDialog fileDlg;
    if (fileDlg.BrowseForFolder(GetWindow(), folderPath)) {
        RichEdit* pRichEdit = GetRichEdit();
        if (pRichEdit != nullptr) {
            pRichEdit->SetText(folderPath.ToString());
        }
    }
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridBoolProperty::PropertyGridBoolProperty(Window* pWindow,
                                                   const std::string& propertyName,
                                                   const std::string& propertyValue,
                                                   const std::string& description,
                                                   size_t nPropertyData):
    PropertyGridProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_pCheckBox(nullptr),
    m_bOldValue(false)
{
}

PropertyGridBoolProperty::PropertyGridBoolProperty(Window* pWindow,
                                                   bool bPropertyNameId,
                                                   const std::string& propertyName,
                                                   bool bPropertyValueId,
                                                   const std::string& propertyValue,
                                                   bool bDescriptionId,
                                                   const std::string& description,
                                                   size_t nPropertyData):
    PropertyGridProperty(pWindow, bPropertyNameId, propertyName,
                         bPropertyValueId, propertyValue,
                         bDescriptionId, description,
                         nPropertyData),
    m_pCheckBox(nullptr),
    m_bOldValue(false)
{
}

PropertyGridBoolProperty::PropertyGridBoolProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridProperty(pWindow, param),
    m_pCheckBox(nullptr),
    m_bOldValue(false)
{
}

void PropertyGridBoolProperty::EnableEditControl(bool bEnable)
{
    ASSERT(IsInited());
    if (!bEnable) {
        if (m_pCheckBox != nullptr) {
            RemovePropertySubItem(m_pCheckBox.get());
            m_pCheckBox = nullptr;
        }
        return;
    }
    if (m_pCheckBox != nullptr) {
        return;
    }
    m_pCheckBox = new CheckBox(GetWindow());
    std::string checkBoxClass = GetValueEditorClass("property_grid_check_box");
    if (!checkBoxClass.empty()) {
        m_pCheckBox->SetClass(checkBoxClass);
    }
    if (!AddPropertySubItem(m_pCheckBox.get())) {
        delete m_pCheckBox.get();
        m_pCheckBox = nullptr;
        return;
    }
    //Check boxes do not participate in Tab switching (Tab still switches between property value display controls)
    m_pCheckBox->SetTabStop(false);
    m_pCheckBox->SetSelected(GetBoolValue());
    m_pCheckBox->SetVisible(false);

    //Click the check box: update the property value immediately (exit edit state on focus change)
    m_pCheckBox->AttachSelect([this](const EventArgs&) {
        if (m_pCheckBox != nullptr) {
            SetBoolValue(true);
            //Keep the property value text hidden during editing to avoid overlapping display with the check box
            SetPropertyText(std::string(), false, false);
        }
        return true;
        }, 0);
    m_pCheckBox->AttachUnSelect([this](const EventArgs&) {
        if (m_pCheckBox != nullptr) {
            SetBoolValue(false);
            //Keep the property value text hidden during editing to avoid overlapping display with the check box
            SetPropertyText(std::string(), false, false);
        }
        return true;
        }, 0);

    //ESC key: cancel editing; Enter/Space key: exit edit state
    m_pCheckBox->AttachEvent(kEventKeyDown, [this](const EventArgs& args) {
        if (args.vkCode == kVK_ESCAPE) {
            FinishEdit(true);
        }
        else if ((args.vkCode == kVK_RETURN) || (args.vkCode == kVK_SPACE)) {
            FinishEdit(false);
        }
        return true;
        }, 0);
    m_pCheckBox->AttachKillFocus([this](const EventArgs&) {
        ShowEditControl(false, false);
        return true;
        });
}

Control* PropertyGridBoolProperty::ShowEditControl(bool bShow, bool bCancel)
{
    if (bShow) {
        if (IsReadOnly()) {
            return nullptr;
        }
        if (m_pCheckBox == nullptr) {
            //Create the edit control on first edit
            EnableEditControl(true);
        }
        if (m_pCheckBox == nullptr) {
            return nullptr;
        }
        if (m_pCheckBox->IsVisible()) {
            //Already in edit state
            m_pCheckBox->SetFocus();
            return m_pCheckBox.get();
        }
        m_bOldValue = GetBoolValue();
        m_pCheckBox->SetSelected(m_bOldValue);
        //Hide the property value text during editing to avoid overlapping display with the check box
        SetPropertyText(std::string(), false, false);
        m_pCheckBox->SetVisible(true);
        UpdateValueLabelTabStop(true);
        m_pCheckBox->SetFocus();
    }
    else {
        if ((m_pCheckBox == nullptr) || !m_pCheckBox->IsVisible()) {
            return m_pCheckBox.get();
        }
        bool bNewValue = false;
        if (bCancel) {
            //Cancel editing and restore the original value
            bNewValue = m_bOldValue;
        }
        else {
            bNewValue = m_pCheckBox->IsSelected();
        }
        m_pCheckBox->SetSelected(bNewValue);
        std::string newText = bNewValue ? "true" : "false";
        bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
        SetPropertyText(newText, bChanged);
        m_pCheckBox->SetVisible(false);
        UpdateValueLabelTabStop(false);
    }
    return m_pCheckBox.get();
}

std::string PropertyGridBoolProperty::GetPropertyNewValue() const
{
    if (!IsReadOnly() && (m_pCheckBox != nullptr)) {
        return m_pCheckBox->IsSelected() ? "true" : "false";
    }
    return GetPropertyValue();
}

bool PropertyGridBoolProperty::SetPropertyNewValue(const std::string& newValue)
{
    if (IsReadOnly()) {
        return false;
    }
    return SetBoolValue(StringUtil::IsValueTrue(newValue));
}

bool PropertyGridBoolProperty::SetBoolValue(bool bValue, bool bTriggerEvent)
{
    if (m_pCheckBox != nullptr) {
        m_pCheckBox->SetSelected(bValue);
    }
    std::string newText = bValue ? "true" : "false";
    bool bChanged = (newText != GetPropertyValue()); //Whether modified relative to the original value
    return SetPropertyText(newText, bChanged, bTriggerEvent);
}

bool PropertyGridBoolProperty::GetBoolValue() const
{
    return StringUtil::IsValueTrue(GetPropertyText());
}

void PropertyGridBoolProperty::ResetPropertyValue()
{
    BaseClass::ResetPropertyValue();
    if (m_pCheckBox != nullptr) {
        m_pCheckBox->SetSelected(GetBoolValue());
    }
}

////////////////////////////////////////////////////////////////////////////
///
namespace
{
/** Format a floating-point number to a string with the specified number of decimal places */
std::string FormatDoubleValue(double fValue, int32_t nPrecision)
{
    double fScale = 1.0;
    for (int32_t i = 0; i < nPrecision; ++i) {
        fScale *= 10.0;
    }
    double fScaledValue = fValue * fScale;
    int64_t nValue = static_cast<int64_t>((fScaledValue < 0) ? (fScaledValue - 0.5) : (fScaledValue + 0.5));
    bool bNegative = (nValue < 0);
    std::string digits = StringUtil::Int64ToString(bNegative ? (-nValue) : nValue);
    if (nPrecision > 0) {
        while (static_cast<int32_t>(digits.size()) <= nPrecision) {
            digits.insert(digits.begin(), '0');
        }
        digits.insert(digits.begin() + static_cast<ptrdiff_t>(digits.size() - static_cast<size_t>(nPrecision)), '.');
    }
    if (bNegative) {
        digits.insert(digits.begin(), '-');
    }
    return digits;
}
} // namespace

PropertyGridNumberProperty::PropertyGridNumberProperty(Window* pWindow,
                                                       const std::string& propertyName,
                                                       const std::string& propertyValue,
                                                       const std::string& description,
                                                       size_t nPropertyData):
    PropertyGridTextProperty(pWindow, propertyName, propertyValue, description, nPropertyData),
    m_bInteger(true),
    m_bRangeSet(false),
    m_fMin(0),
    m_fMax(0),
    m_nPrecision(0),
    m_fStep(1.0)
{
}

PropertyGridNumberProperty::PropertyGridNumberProperty(Window* pWindow,
                                                       bool bPropertyNameId,
                                                       const std::string& propertyName,
                                                       bool bPropertyValueId,
                                                       const std::string& propertyValue,
                                                       bool bDescriptionId,
                                                       const std::string& description,
                                                       size_t nPropertyData):
    PropertyGridTextProperty(pWindow, bPropertyNameId, propertyName,
                             bPropertyValueId, propertyValue,
                             bDescriptionId, description,
                             nPropertyData),
    m_bInteger(true),
    m_bRangeSet(false),
    m_fMin(0),
    m_fMax(0),
    m_nPrecision(0),
    m_fStep(1.0)
{
}

PropertyGridNumberProperty::PropertyGridNumberProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridTextProperty(pWindow, param),
    m_bInteger(true),
    m_bRangeSet(false),
    m_fMin(0),
    m_fMax(0),
    m_nPrecision(0),
    m_fStep(1.0)
{
}

void PropertyGridNumberProperty::SetNumberRange(bool bInteger, double fMin, double fMax, int32_t nPrecision, double fStep)
{
    m_bInteger = bInteger;
    if (fMin > fMax) {
        std::swap(fMin, fMax);
    }
    m_fMin = fMin;
    m_fMax = fMax;
    m_bRangeSet = true;
    if (nPrecision < 0) {
        nPrecision = 0;
    }
    else if (nPrecision > 6) {
        nPrecision = 6;
    }
    m_nPrecision = nPrecision;
    if (fStep < 1.0) {
        fStep = 1.0;
    }
    m_fStep = fStep;

    if (m_bInteger) {
        //Integer type: enable the Spin control for incrementing/decrementing values with buttons
        SetEnableSpin(true, static_cast<int64_t>(m_fMin), static_cast<int64_t>(m_fMax));
    }
    else {
        SetEnableSpin(false);
    }
    RichEdit* pRichEdit = GetRichEdit();
    if ((pRichEdit != nullptr) && m_bInteger) {
        pRichEdit->SetSpinStep(static_cast<int32_t>(m_fStep));
    }
}

bool PropertyGridNumberProperty::SetPropertyNewValue(const std::string& newValue)
{
    //Normalize the entered value according to the value range and precision
    std::string numberText = FormatNumberText(newValue);
    if (numberText.empty()) {
        numberText = newValue;
    }
    return BaseClass::SetPropertyNewValue(numberText);
}

void PropertyGridNumberProperty::EnableEditControl(bool bEnable)
{
    BaseClass::EnableEditControl(bEnable);
    RichEdit* pRichEdit = GetRichEdit();
    if (pRichEdit == nullptr) {
        return;
    }
    pRichEdit->SetNumberOnly(m_bInteger);
    if (m_bInteger) {
        pRichEdit->SetSpinStep(static_cast<int32_t>(m_fStep));
    }
}

Control* PropertyGridNumberProperty::ShowEditControl(bool bShow, bool bCancel)
{
    RichEdit* pRichEdit = GetRichEdit();
    if (!bShow && !bCancel && (pRichEdit != nullptr) && pRichEdit->IsVisible()) {
        //Normalize the entered value according to the value range and precision before committing
        std::string text = pRichEdit->GetText();
        std::string numberText = FormatNumberText(text);
        if (numberText.empty()) {
            //Invalid input: restore the current property value
            pRichEdit->SetText(GetPropertyValue());
        }
        else if (numberText != text) {
            pRichEdit->SetText(numberText);
        }
    }
    return BaseClass::ShowEditControl(bShow, bCancel);
}

std::string PropertyGridNumberProperty::FormatNumberText(const std::string& text) const
{
    std::string valueText = StringUtil::Trim(text.c_str());
    if (valueText.empty()) {
        return std::string();
    }
    //Strictly validate input characters: only digits, signs and decimal points are allowed
    bool bHasDigit = false;
    int32_t nDotCount = 0;
    for (size_t i = 0; i < valueText.size(); ++i) {
        const std::string::value_type ch = valueText[i];
        if ((ch >= '0') && (ch <= '9')) {
            bHasDigit = true;
        }
        else if (ch == '.') {
            ++nDotCount;
            if (nDotCount > 1) {
                return std::string();
            }
        }
        else if ((ch == '+') || (ch == '-')) {
            if (i != 0) {
                return std::string();
            }
        }
        else {
            return std::string();
        }
    }
    if (!bHasDigit) {
        return std::string();
    }

    double fValue = StringUtil::StringToDouble(valueText.c_str());
    if (m_bRangeSet) {
        if (fValue < m_fMin) {
            fValue = m_fMin;
        }
        if (fValue > m_fMax) {
            fValue = m_fMax;
        }
    }
    if (m_bInteger) {
        return StringUtil::Int64ToString(static_cast<int64_t>((fValue < 0) ? (fValue - 0.5) : (fValue + 0.5)));
    }
    return FormatDoubleValue(fValue, m_nPrecision);
}

////////////////////////////////////////////////////////////////////////////
///
PropertyGridMultiLineTextProperty::PropertyGridMultiLineTextProperty(Window* pWindow,
                                                                     const std::string& propertyName,
                                                                     const std::string& propertyValue,
                                                                     const std::string& description,
                                                                     size_t nPropertyData):
    PropertyGridTextProperty(pWindow, propertyName, propertyValue, description, nPropertyData)
{
}

PropertyGridMultiLineTextProperty::PropertyGridMultiLineTextProperty(Window* pWindow,
                                                                     bool bPropertyNameId,
                                                                     const std::string& propertyName,
                                                                     bool bPropertyValueId,
                                                                     const std::string& propertyValue,
                                                                     bool bDescriptionId,
                                                                     const std::string& description,
                                                                     size_t nPropertyData):
    PropertyGridTextProperty(pWindow, bPropertyNameId, propertyName,
                             bPropertyValueId, propertyValue,
                             bDescriptionId, description,
                             nPropertyData)
{
}

PropertyGridMultiLineTextProperty::PropertyGridMultiLineTextProperty(Window* pWindow, const PropertyGridParam& param):
    PropertyGridTextProperty(pWindow, param)
{
}

std::string PropertyGridMultiLineTextProperty::ConvertToDisplayText(const std::string& editText) const
{
    //Display as multi-line even when not editing: newlines normalized to "\n" (to avoid "\r" being painted as a visible character)
    std::string displayText = editText;
    StringUtil::ReplaceAll("\r\n", "\n", displayText);
    StringUtil::ReplaceAll("\r", "\n", displayText);
    return displayText;
}

void PropertyGridMultiLineTextProperty::OnInit()
{
    BaseClass::OnInit();
    //Multi-line text properties use taller property rows for easier display and editing of multi-line content
    SetFixedHeight(UiFixedInt(90), true, true);
    //Display as multi-line even when not editing: disable single-line mode and arrange text from the top
    LabelBox* pLabelBox = GetLabelBoxRight();
    if (pLabelBox != nullptr) {
        pLabelBox->SetSingleLine(false);
        pLabelBox->SetTextStyle(TEXT_LEFT | TEXT_TOP | TEXT_END_ELLIPSIS, false);
    }
    //After converting newlines according to the display rules, set the display text again
    SetPropertyText(ConvertToDisplayText(GetPropertyValue()), false, false);
}

}//namespace ui


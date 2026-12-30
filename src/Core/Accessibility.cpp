#include "dui/Core/Accessibility.h"

#include "dui/Control/CheckBox.h"
#include "dui/Control/Label.h"
#include "dui/Core/Box.h"
#include "dui/Core/Control.h"

#include <string_view>

namespace ui
{

namespace {

std::string ControlText(const Control& control)
{
    if (const auto* label = dynamic_cast<const LabelTemplate<Control>*>(&control)) {
        return label->GetText();
    }
    return {};
}

AccessibleRole RoleForType(std::string_view type)
{
    if (type == "Button" || type == "ButtonBox" || type == "ButtonHBox" || type == "ButtonVBox" ||
        type == "closebtn" || type == "minbtn" || type == "maxbtn" || type == "restorebtn" ||
        type == "fullscreenbtn") {
        return AccessibleRole::kButton;
    }
    if (type == "Label" || type == "LabelBox" || type == "LabelHBox" || type == "LabelVBox") {
        return AccessibleRole::kLabel;
    }
    if (type == "CheckBox" || type == "CheckBoxBox" || type == "CheckBoxHBox" || type == "CheckBoxVBox") {
        return AccessibleRole::kCheckBox;
    }
    if (type == "Option" || type == "OptionBox" || type == "OptionHBox" || type == "OptionVBox") {
        return AccessibleRole::kRadioButton;
    }
    if (type == "Combo" || type == "ComboButton" || type == "FilterCombo" ||
        type == "CheckCombo" || type == "AutoComplete" || type == "SearchBox") {
        return AccessibleRole::kComboBox;
    }
    if (type == "RichEdit" || type == "RichEdit2") {
        return AccessibleRole::kTextBox;
    }
    if (type == "HyperLink") {
        return AccessibleRole::kLink;
    }
    if (type == "ListBox" || type == "VListBox" || type == "HListBox" ||
        type == "VTileListBox" || type == "HTileListBox" || type == "VirtualListBox" ||
        type == "VirtualVListBox" || type == "VirtualHListBox" || type == "VirtualVTileListBox" ||
        type == "VirtualHTileListBox" || type == "ListCtrl") {
        return AccessibleRole::kList;
    }
    if (type == "ListBoxItem" || type == "ListBoxItemH" || type == "ListBoxItemV") {
        return AccessibleRole::kListItem;
    }
    if (type == "TreeView" || type == "DirectoryTree") {
        return AccessibleRole::kTree;
    }
    if (type == "TreeNode") {
        return AccessibleRole::kTreeItem;
    }
    if (type == "Menu" || type == "MenuBar") {
        return AccessibleRole::kMenu;
    }
    if (type == "MenuItem" || type == "MenuBarItem") {
        return AccessibleRole::kMenuItem;
    }
    if (type == "TabCtrl" || type == "TabCtrlItem") {
        return AccessibleRole::kTab;
    }
    if (type == "TabBox") {
        return AccessibleRole::kTabPanel;
    }
    if (type == "Slider" || type == "RangeSlider" || type == "ColorSlider") {
        return AccessibleRole::kSlider;
    }
    if (type == "Progress" || type == "CircleProgress") {
        return AccessibleRole::kProgressBar;
    }
    if (type == "ScrollBar") {
        return AccessibleRole::kScrollBar;
    }
    if (type == "IconControl" || type == "BitmapControl" || type == "Avatar") {
        return AccessibleRole::kImage;
    }
    if (type == "ChildWindow" || type == "MessageBoxWnd") {
        return AccessibleRole::kDialog;
    }
    if (type == "VBox" || type == "HBox" || type == "VFlowBox" || type == "HFlowBox" ||
        type == "ScrollBox" || type == "GroupBox" || type == "Panel" || type == "Box") {
        return AccessibleRole::kGroup;
    }
    return AccessibleRole::kUnknown;
}

void FillNode(AccessibleNode& node, const Control& control, const std::string& id,
              const std::string& parentId)
{
    node.id = id;
    node.parentId = parentId;
    node.role = RoleForType(control.GetType());
    node.value = ControlText(control);
    node.name = control.GetName();
    if (node.name.empty()) {
        node.name = node.value;
    }
    if (node.name.empty()) {
        node.name = control.GetType();
    }
    node.description = control.GetToolTipText();
    node.bounds = control.GetRect();

    if (control.IsVisible()) {
        node.stateFlags |= kAccessibleStateVisible;
    }
    if (control.IsEnabled()) {
        node.stateFlags |= kAccessibleStateEnabled;
    }
    if (control.IsFocused()) {
        node.stateFlags |= kAccessibleStateFocused;
    }
    if (const auto* checkable = dynamic_cast<const CheckBoxTemplate<Control>*>(&control)) {
        if (checkable->IsSelected()) {
            node.stateFlags |= kAccessibleStateSelected;
        }
        if (checkable->IsChecked()) {
            node.stateFlags |= kAccessibleStateChecked;
        }
    }
    if (control.GetState() == kControlStatePressed) {
        node.stateFlags |= kAccessibleStatePressed;
    }
    if (node.role == AccessibleRole::kTextBox) {
        node.stateFlags |= kAccessibleStateEditable;
    }
    if (node.role == AccessibleRole::kDialog) {
        node.stateFlags |= kAccessibleStateModal;
    }

    switch (node.role) {
    case AccessibleRole::kButton:
    case AccessibleRole::kLink:
        node.actionFlags |= kAccessibleActionPress;
        break;
    case AccessibleRole::kCheckBox:
    case AccessibleRole::kRadioButton:
        node.actionFlags |= kAccessibleActionToggle;
        break;
    case AccessibleRole::kComboBox:
        node.actionFlags |= kAccessibleActionPress;
        node.actionFlags |= kAccessibleActionExpand;
        break;
    case AccessibleRole::kSlider:
    case AccessibleRole::kTextBox:
        node.actionFlags |= kAccessibleActionSetValue;
        break;
    case AccessibleRole::kListItem:
    case AccessibleRole::kTab:
        node.actionFlags |= kAccessibleActionSelect;
        break;
    case AccessibleRole::kTreeItem:
        node.actionFlags |= kAccessibleActionSelect;
        node.actionFlags |= kAccessibleActionExpand;
        break;
    case AccessibleRole::kMenuItem:
        node.actionFlags |= kAccessibleActionExpand;
        break;
    default:
        break;
    }
    if (control.IsAllowTabStop() || control.IsFocused()) {
        node.actionFlags |= kAccessibleActionFocus;
    }
}

AccessibleNode BuildNode(const Control& control, const std::string& id,
                         const std::string& parentId, const std::string& path)
{
    AccessibleNode node;
    FillNode(node, control, id, parentId);

    const auto* box = dynamic_cast<const Box*>(&control);
    if (box != nullptr) {
        for (size_t index = 0; index < box->GetItemCount(); ++index) {
            const Control* child = box->GetItemAt(index);
            if (child == nullptr || !child->IsVisible()) {
                continue;
            }
            const std::string childPath = path + "." + std::to_string(index);
            AccessibleNode childNode = BuildNode(*child, childPath, node.id, childPath);
            node.childIds.push_back(childNode.id);
            node.children.push_back(std::move(childNode));
        }
    }
    return node;
}

} // namespace

const char* AccessibleRoleName(AccessibleRole role)
{
    switch (role) {
    case AccessibleRole::kUnknown: return "unknown";
    case AccessibleRole::kWindow: return "window";
    case AccessibleRole::kDialog: return "dialog";
    case AccessibleRole::kGroup: return "group";
    case AccessibleRole::kButton: return "button";
    case AccessibleRole::kCheckBox: return "checkbox";
    case AccessibleRole::kRadioButton: return "radiobutton";
    case AccessibleRole::kLabel: return "label";
    case AccessibleRole::kTextBox: return "textbox";
    case AccessibleRole::kComboBox: return "combobox";
    case AccessibleRole::kList: return "list";
    case AccessibleRole::kListItem: return "listitem";
    case AccessibleRole::kTree: return "tree";
    case AccessibleRole::kTreeItem: return "treeitem";
    case AccessibleRole::kMenu: return "menu";
    case AccessibleRole::kMenuItem: return "menuitem";
    case AccessibleRole::kTab: return "tab";
    case AccessibleRole::kTabPanel: return "tabpanel";
    case AccessibleRole::kSlider: return "slider";
    case AccessibleRole::kProgressBar: return "progressbar";
    case AccessibleRole::kScrollBar: return "scrollbar";
    case AccessibleRole::kImage: return "image";
    case AccessibleRole::kLink: return "link";
    case AccessibleRole::kToolTip: return "tooltip";
    }
    return "unknown";
}

AccessibleNode BuildAccessibleTree(const Control& root)
{
    return BuildNode(root, "0", "", "0");
}

const AccessibleNode* FindAccessibleNode(const AccessibleNode& root, const std::string& id)
{
    if (root.id == id) {
        return &root;
    }
    for (const AccessibleNode& child : root.children) {
        if (const AccessibleNode* found = FindAccessibleNode(child, id)) {
            return found;
        }
    }
    return nullptr;
}

} // namespace ui

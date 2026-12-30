#ifndef DUI_CORE_ACCESSIBILITY_H_
#define DUI_CORE_ACCESSIBILITY_H_

#include "dui/Core/UiRect.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ui
{

class Control;

/** Platform-neutral accessible object roles.
 * Platform bridges (UI Automation/MSAA, NSAccessibility, AT-SPI) map these roles
 * to their native constants.
 */
enum class AccessibleRole
{
    kUnknown = 0,
    kWindow,
    kDialog,
    kGroup,
    kButton,
    kCheckBox,
    kRadioButton,
    kLabel,
    kTextBox,
    kComboBox,
    kList,
    kListItem,
    kTree,
    kTreeItem,
    kMenu,
    kMenuItem,
    kTab,
    kTabPanel,
    kSlider,
    kProgressBar,
    kScrollBar,
    kImage,
    kLink,
    kToolTip
};

/** Bit flags describing accessible object states. */
enum AccessibleStateFlag : uint32_t
{
    kAccessibleStateNone = 0,
    kAccessibleStateEnabled = 1u << 0,
    kAccessibleStateVisible = 1u << 1,
    kAccessibleStateFocused = 1u << 2,
    kAccessibleStateSelected = 1u << 3,
    kAccessibleStateChecked = 1u << 4,
    kAccessibleStateExpanded = 1u << 5,
    kAccessibleStatePressed = 1u << 6,
    kAccessibleStateModal = 1u << 7,
    kAccessibleStateEditable = 1u << 8
};

/** Bit flags describing accessible actions a node can perform. */
enum AccessibleActionFlag : uint32_t
{
    kAccessibleActionNone = 0,
    kAccessibleActionPress = 1u << 0,
    kAccessibleActionToggle = 1u << 1,
    kAccessibleActionSelect = 1u << 2,
    kAccessibleActionExpand = 1u << 3,
    kAccessibleActionCollapse = 1u << 4,
    kAccessibleActionSetValue = 1u << 5,
    kAccessibleActionFocus = 1u << 6,
    kAccessibleActionScrollIntoView = 1u << 7
};

/** One platform-neutral accessible node in a control tree snapshot. */
struct AccessibleNode
{
    /** Stable path-like id within the tree snapshot (e.g. "0.1"). */
    std::string id;
    AccessibleRole role = AccessibleRole::kUnknown;
    std::string name;
    std::string description;
    std::string value;
    uint32_t stateFlags = kAccessibleStateNone;
    uint32_t actionFlags = kAccessibleActionNone;
    UiRect bounds;
    std::string parentId;
    std::vector<std::string> childIds;
    std::vector<AccessibleNode> children;
};

/** Convert a role to a stable English identifier for diagnostics/tests. */
const char* AccessibleRoleName(AccessibleRole role);

/** Build an accessible tree snapshot for a control subtree.
 * Nodes are generated from control type, name, text, tooltip, bounds and state;
 * the root receives id "0". Box children are visited in item order.
 */
AccessibleNode BuildAccessibleTree(const Control& root);

/** Find a node by id in a snapshot; returns nullptr when not found. */
const AccessibleNode* FindAccessibleNode(const AccessibleNode& root, const std::string& id);

} // namespace ui

#endif // DUI_CORE_ACCESSIBILITY_H_

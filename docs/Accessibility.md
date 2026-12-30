# Accessibility Foundation

The current accessibility layer is a **platform-neutral object model** in
`include/dui/Core/Accessibility.h` and `src/Core/Accessibility.cpp`. It is the
shared contract that native platform bridges will consume; it is not yet wired
to Windows UI Automation/MSAA, macOS `NSAccessibility` or Linux/FreeBSD AT-SPI.

## Object model

`ui::AccessibleNode` describes one accessible object with:

- `role` (`ui::AccessibleRole`): window/dialog/group, button, check box, radio
  button, label, text box, combo box, list/list item, tree/tree item,
  menu/menu item, tab/tab panel, slider, progress bar, scroll bar, image, link
  and tooltip;
- `name`, `description` (control tooltip when available) and `value` (text for
  label-derived controls);
- `stateFlags` from `AccessibleStateFlag`: enabled, visible, focused, selected,
  checked, expanded, pressed, modal and editable;
- `actionFlags` from `AccessibleActionFlag`: press, toggle, select, expand,
  collapse, set value, focus and scroll into view;
- `bounds` in control coordinates;
- `parentId`, `childIds` and nested `children` with stable path-like ids
  (`"0"`, `"0.1"`, ...).

`ui::BuildAccessibleTree(root)` snapshots a control subtree; invisible children
are omitted. `ui::FindAccessibleNode(tree, id)` looks a node up by id.
`ui::AccessibleRoleName(role)` returns a stable English name for diagnostics and
tests.

The model is covered by the `dui_behaviour_tests` tag `[accessibility-model]`.

## Still required

- Native bridges for Windows UI Automation/MSAA, macOS `NSAccessibility` and
  Linux/FreeBSD AT-SPI.
- Event delivery for focus, selection, value-change and window activation.
- Keyboard navigation auditing and real screen-reader/inspector verification,
  high-contrast themes and reduced-motion behavior.

See [docs/Roadmap.md](Roadmap.md) P0.8 for acceptance criteria.

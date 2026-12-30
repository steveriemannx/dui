# Platform Support Matrix

This page records the current implementation status of platform-dependent
capabilities. It is a statement about the code in this repository, not a claim
that every cell has been exercised on real hardware. Cells marked "partial" or
"unsupported" return explicit failure and are documented limits.

Status legend:

- **Implemented** — a native implementation exists and returns real results.
- **Partial** — some operations exist; others return explicit failure or remain placeholders.
- **Explicit unsupported** — calls return failure/false by design and callers must handle that.
- **Unverified** — code exists but has not been validated on that platform in the current tree.

| Capability | Windows | macOS | Linux/FreeBSD X11 | Linux/FreeBSD Wayland |
| --- | --- | --- | --- | --- |
| Windows, window creation and CPU rendering | Implemented / unverified on CI host | Implemented | Implemented / partial | Implemented / unverified |
| Selectable GL/Metal render backend | Partial (GL paths exist) | Partial (GL/Metal contexts exist, not default) | Raster general path | Raster general path |
| Clipboard text (UTF-8/UTF-16) | Implemented | Implemented | Explicit unsupported (`X11Platform.cpp` returns false) | Explicit unsupported (`Clipboard_Wayland.cpp` returns false) |
| File dialogs | Implemented | Implemented | Explicit unsupported | Explicit unsupported |
| Tooltips | Implemented | Implemented | Placeholder no-op in `X11Platform.cpp` | Implemented |
| Open URL / message box helpers | Implemented | Implemented | Explicit unsupported | Explicit unsupported |
| System notification | Implemented (tray balloon) | Explicit unsupported, documented in [SystemNotification.md](SystemNotification.md) | Explicit unsupported | Explicit unsupported |
| System light/dark appearance query | Implemented | Implemented (`NSApplication.effectiveAppearance`) | Returns false (light) | Returns false (light) |
| System appearance change notifications | Not wired to automatic theme switching | Wired in `MessageLoop_MacOS.cpp`; syncs only when the active theme follows the system light/dark path | Not wired | Not wired |
| Monitor scale / per-monitor DPI | Implemented DPI modes | Implemented scale query | Partial (1.0 fallback in X11 stubs) | Implemented via native backend |
| Drag and drop | Implemented (native) | Explicit unsupported (todo stubs) | Explicit unsupported | Implemented (native) |
| Native child windows | Native system child window | Popup fallback | Popup fallback | Popup fallback |
| IME and text input | Native IME paths exist, verification pending | Native marked-text input exists | Backend-specific, verification pending | Backend-specific, verification pending |

## Notes

- **X11 placeholders:** `src/Core/X11Platform.cpp` implements clipboard, file
  dialogs, tooltips and system utility methods as explicit failure/no-op stubs.
  Linux X11 builds must treat those capabilities as unavailable until real
  implementations replace them.
- **Wayland placeholders:** clipboard, file dialogs and system utilities return
  explicit failure; tooltips and native drag-and-drop have implementations.
- **macOS drag and drop:** `ControlDropTargetImpl_MacOS.cpp`,
  `WindowDropTarget_MacOS.cpp` and `DragWindowFilter_MacOS.cpp` contain
  documented TODO stubs.
- **macOS appearance:** `SystemUtil::IsSystemThemeDarkMode()` queries the
  current effective appearance. When the active color theme is `color_light` or
  `color_dark`, `ThemeManager::SyncWithSystemColorTheme()` switches it when the
  system appearance changes through `AppleInterfaceThemeChangedNotification`.
  Explicitly selected custom themes are left untouched.
- **Verification:** macOS builds and tests are run locally in this tree; the
  other columns reflect implementation review and remain to be verified on
  their platforms with the manual checklist in the roadmap.

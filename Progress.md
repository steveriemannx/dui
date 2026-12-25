# dui Development Progress

## Current Scope

- native backend implementation and native backend-specific logic are intentionally not being fixed.
- macOS is the current verification platform.
- Windows code paths were reviewed but have not been built on a Windows host.
- No git commit has been created.

## Completed

### Core API and Lifetime

- Replaced `volatile` thread state with atomic state where needed.
- Fixed `FrameworkThread` stop and destruction ordering.
- Prevented a worker thread from detaching and outliving its owner.
- Fixed timer ID allocation synchronization.
- Fixed weak callback initialization synchronization.
- Fixed `SharePtr` self-reset and self-move cases.
- Added safe failure behavior for invalid `ControlPtrT` dereference.
- Made `ThreadManager::Clear()` stop registered worker threads.
- Fixed `ImageDecoderFactory::AddImageDecoder()` success return value.
- Fixed DPI scale comparison when pixel density is enabled.
- Fixed SVG constrained-size scale calculation.
- Added `GlobalManager::Startup()` failure rollback.
- Allowed macOS and Windows `ThreadMessage` objects to be initialized again after cleanup.

### CMake

- Converted the main native paths from directory-wide include/definition/link configuration to target-level configuration.
- Added a target-based Skia link target for native builds.
- Fixed macOS CEF bundle selection so ordinary examples do not enter the CEF bundle path.
- Added include paths to macOS CEF main and Helper targets.
- Fixed duplicate zlib linkage in native executable link lists.
- Moved generated XML code into the build tree.
- Added non-native backend multi-config output handling.
- Disabled vendored third-party default install rules that conflicted with renamed dui archives.
- Fixed zlib build/install interface include paths.
- Replaced remaining non-native backend `aux_source_directory()` source discovery with `file(GLOB CONFIGURE_DEPENDS)`.

### Tests

Added `tests/core_tests.cpp` and `tests/CMakeLists.txt`.

The current default tests cover:

- `SharePtr`
- `WeakCallback`
- `ImageDecoderFactory`
- `StringUtil`
- `StringConvert`
- `FilePath`
- `AttributeUtil`
- `UiRect`, `UiSize`, and `UiMargin`
- DPI scaling and `MulDiv`
- `FrameworkThread` task submission, cancellation, and restart behavior
- `TimerManager` registration, cancellation, and cleanup
- XML attribute parsing
- SVG decoding and invalid image data
- `GlobalManager` startup, shutdown, and failure rollback

CTest currently registers:

- `dui_core_tests`
- `dui_global_startup`
- `dui_global_failure_rollback`

### Install Package

Added:

- `cmake/dui_install.cmake`
- `cmake/DuiConfig.cmake.in`

The install package currently installs:

- `libdui.a`
- `libdui_entry.a`
- dui public headers
- zlib public headers
- dui resources
- `DuiTargets.cmake`
- `DuiConfig.cmake`
- `DuiConfigVersion.cmake`

Consumers can use:

```cmake
find_package(Dui CONFIG REQUIRED)
target_link_libraries(app PRIVATE Dui::Dui)
```

## macOS Verification

### Native Build

Configuration directory: `build-macos-verify`

Verified successfully:

```text
dui target
hello.app
```

### CEF Build

Configuration directory: `build-macos-cef`

Verified successfully:

```text
dui target with CEF sources
cef.app
CefBrowser.app
all macOS CEF Helper targets
```

### Tests and Install

Verified successfully:

```text
3/3 CTest tests passed
cmake --install completed successfully
```

Example commands:

```bash
cmake -S . -B build-macos-cef \
  -DCMAKE_BUILD_TYPE=Release \
  -DDUI_ENABLE_CEF=ON \
  -DDUI_BUILD_CEF_EXAMPLES=ON \
  -DDUI_EXAMPLES_MODE=XML \
  -DDUI_BUILD_Native_FROM_SOURCE=OFF \
  -DDUI_BUILD_TESTS=ON

cmake --build build-macos-cef --target cef CefBrowser dui_core_tests --parallel 8
ctest --test-dir build-macos-cef --output-on-failure
cmake --build build-macos-cef --target dui_entry
cmake --install build-macos-cef --prefix build-macos-cef/install
```

## Remaining Work

- Add actual PNG, JPEG, and WebP pixel decode tests in a render-aware test process.
- Add more resource loading and Box layout tests.
- Add real timer callback execution tests without relying on a running GUI loop.
- Add optional macOS GUI lifecycle tests, disabled by default in headless CI.
- Add an external consumer configure/link test for the installed package.
- Decide whether CEF framework/runtime files should be included in the install package.
- Build and test the native Windows configuration on the remote Windows host.
- Remove remaining macOS deprecation warnings.

## Remote Host

The remote host is expected at:

```text
steve@192.168.137.1
D:\projects-main\dui
```

The first SSH attempt was blocked by host-key verification. Remote testing has
not started yet.

### Upstream sync: nim_duilib 6f9fb44 -> 9363b00e

The upstream project advanced by 244 commits between the fork point and commit
`9363b00e` (2026-10-19); that update has been ported into dui on top of the local work:
- new controls: Panel/PanelHBox/PanelVBox, RangeSlider, Switch, Badge, Mask, TagInput,
  AutoComplete, SearchBox, SpinBox, Flyout, Calendar, CalendarFlyout, NavigationView,
  Chart, Marquee, Timeline, Stepper, StatusBar, ToolBar
- new windows/utilities: MessageBoxWnd, ToastWnd, and a single cross-platform DateTimeWnd
- ListCtrl: cell editors (text/number/date/combo), cell selection, frozen columns, per-cell
  refresh, column events, progress/rich-text cells, skeleton loading, rewritten data storage
- Progress/Slider: value animation + easing, percent text with format callback, buffer value,
  progress radius, `SetValueNoEvent`, runtime clamping, slider ticks and thumb state images
- TabCtrl: vertical tabs, pinned tabs, overflow scrolling, tab badges
- Control: `AttachPopupMenu`/`DetachPopupMenu` context-menu API, `EventArgs::pExtraData`
- layouts: `HLayout`/`VLayout` padding-aware `EstimateLayoutSize`; VirtualListBox fixes
- Windows backend: Enter-key passthrough to owner-drawn dialogs, non-activating topmost toggles
- resources: new SVG assets and control style classes in every theme, the upstream semantic
  color palette and 13px/15px font families, message box / toast skins, `Include` support in
  `global.xml`
- English documentation updated for all of the above (docs/Control.md, Box.md, Events.md,
  XmlNode.md, Global.md, MessageBox.md, Toast.md, History.md), README upstream baseline moved
  to `9363b00e`
- licenses: the project LICENSE now carries the steveriemannx MIT notice; the upstream
  nim_duilib license is kept verbatim in `licenses/nim_duilib.LICENSE.txt`

Deliberately not ported (dui does not have the upstream subsystem): the color-theme engine
(ThemeManager/ThemeGenerator, `ThemeColor`/`Var` nodes, `themes/color_light|color_dark`), the
`WindowRoot` refactor and the SDL backend (dui uses native X11/Wayland/macOS backends).

### Upstream sync: nim_duilib 9363b00e -> d93c1a97

nim_duilib's main branch advanced by 848 commits to `d93c1a972ec9e840135734934c5ff4d98c201321`
(2026-12-13). The port is tracked in main-branch increments so every step stays buildable:

- safe three-way merge subset: 91 files (`9babd653`)
- Animation module (`f6d3cd94`)
- Layout module (`536c2fd3`)
- WebView2 module (`52bf70a7`)
- Utils subset plus DUI compatibility helpers (`1e1e63ca`)
- Box subset plus Core clip/PlaceHolder compatibility (`7f31cc1b`)
- Image module plus IBitmap/async-decode compatibility (`a4c663e1`)
- CEF subset (`eec4cfc2`)


Post-restart safe increments: Core drop-target charset/storage fixes (`18ed5fa8`),
Control Button/HyperLink updates (`b2a84238`), and Render AutoClip copy-deletion fix
(`f0bd09c3`).


Render/RenderSkia: the full-module branch now carries the new Render API and compatibility
adapters through DrawImage/matrix/clip/text-parameter changes; it stops at the RichText API
boundary (RichTextRowInfo by value, removed MeasureRichText2/3), which needs the RichText
module ported next.

The README Upstream Baseline now names `d93c1a97`. Remaining conflicted Core/Control files
are reconciled in main-branch increments without changing that baseline.
Full Render, RenderSkia and RichText modules are now ported (commit 924b3c31): new IRender
API and IRenderWindow split, RichTextDataList attr tables, text glyph-run pipeline, DUI
native macOS render backend compatibility, RichText host callbacks/events and the DUI
Mac/Native RichEdit adaptation.
CEFControl is now fully up to date as well (commit 5d7e5aa0): the remaining conflicted
CEF files were merged with DUI-side conflict resolution and the new Control::IsNativeChildWindow
hook was added; CEF popup scaling and offscreen render creation follow the new Render API.
Additional increments: Utils TrayIcon::IsMessageSupported (`d86f1e77`), XmlBox preview error
support + GlobalManager hook (`c7295765`), and the overflow-safe IconManager size computation
(`71155758`). TabBox remains blocked on the larger TabCtrl rewrite.
New Control ports completed: Flyout/Popover/Popconfirm (8a5c8f12), UrlBar with focus-cue
compatibility (6f4e934c), and the full TabCtrl rewrite + TabBox (00a4a127). New controls are
registered in WindowBuilder.

Later main-branch increments completed the Label/LabelImpl and SpinBox families (plus the
DateTime update), the full FontManager pair with PropertyGrid adaptation, AddressBar,
the Window/WindowBase/WindowAttributes/WindowRoot family, the upstream Shadow model, and
the full ColorPicker family renamed to Standard/StandardGray. Safe-set passes and 1-hunk
through 13-hunk conflict retries followed; every committed step builds and passes the
11 CTest tests. Remaining conflicted Core/Control files are tracked in the sync branches.

### Upstream sync: final d93c1a97 cleanup pass

The remaining one-hunk Core/Control updates and the six clean upstream merges were
applied (`dde0210e`). The complete DirectoryTree family now follows upstream
d93c1a97, including its unified Unix backend in place of the separate DUI Linux/macOS
implementations (`587804b9`). Split.h was migrated with keyboard resizing, drag hints,
drag lifecycle events and double-click reset animation (`a5e6047d`), and LangManager
uses the upstream single-pass escape decoder (`3383099e`).

GlobalManager now provides the upstream image-decode-thread configuration, global
render-backend defaults, resource-root/zip path helpers and XML-preview error results,
with WindowBuilder's GetLastError accessor (`10f8378c`). WindowBuilder itself was
migrated to the d93c1a97 implementation with the DUI resource lookup, preview and
window-attribute compatibility adjustments (`d6afdbfa`).

Build and tests remain green on macOS: `dui`, `dui_core_tests` and `dui_behaviour_tests`
build successfully and CTest reports 11/11 passing.

### Upstream gap audit and follow-up

The audit after the cleanup pass found two real feature gaps that had been hidden by
compatibility stubs:

- Global variable and alias support was re-enabled (`ac5569bd`). GlobalManager now
  implements `AddVar`/`RemoveVar`/`GetVarValue`/`ClearVars`, `AddAlias`/`RemoveAlias`/
  `HasAliasValue`/`GetAliasValue`/`ClearAlias`, and the bounded `${name}` expansion
  (including replacement-order handling and the 100-expansion cycle guard). Resource
  reload/shutdown clear the new state, WindowBuilder parses `<Var>` and `<Alias>` again,
  and the core tests cover expansion, unknown placeholders and self-references.
- The upstream `RichEdit2` family was missing. It is now ported (`30348963`) together
  with its Windows drag/drop helpers, registered as `RichEdit2` in WindowBuilder and
  covered by a construction/text smoke test. DUI's existing native `RichEdit`
  implementations remain, but now share `RichEditDefs.h` instead of defining duplicate
  `TextCharRange`/`FindTextParam` types. RichEdit2 uses the same native text-input
  event shape as DUI's native RichEdit; Windows drop-target integration still needs a
  Windows build to verify.

Known remaining upstream capabilities not present in DUI:

- the ZIP resource subsystem (`ZipManager`, `ZipStreamIO`, ZIP resource params); DUI
  supports local files and embedded memory resources only;
- the SDL backend and all `_SDL` source files, including `RichEditDropTarget_SDL`;
  DUI intentionally uses its native X11/Wayland/macOS backends instead (RichEdit2 text
  drag/drop is therefore Windows-only on DUI);
- `ListCtrlColumn` does not yet have the upstream `textId`/`text_id` column-header
  localization field, so WindowBuilder currently ignores `text_id` on
  `ListCtrlHeaderItem` nodes.


### Color theme engine port

The upstream d93c1a97 color-theme engine is now ported and integrated in three steps:

- `47d823e5` adds `ColorConverter` and `ThemeGenerator`, the upstream `color_light` and
  `color_dark` theme resources, and unit coverage for color conversion, contrast, OKLCH
  round-trips and theme generation. DUI already had `ColorMap` inside `ColorManager.h`,
  so no duplicate `ColorMap` class was introduced.
- `7e01da14` replaces the ThemeManager stub with the upstream implementation and wires
  it into GlobalManager::ReloadResource. Startup initializes the default theme information
  without changing the existing platform default theme; `ClearThemeCache` was added and
  the ZipManager compatibility shim gained `GetZipFileList`. The core tests now verify
  `Theme().GetAllThemes`, `SwitchColorTheme("color_dark"/"color_light")`, the dark-mode
  flag and per-window `Window::OpenColorTheme`.
- `2987a0ec` makes ThemeManager and WindowBuilder resolve theme paths in DUI's embedded
  memory resources as well as local files. A test builds a minimal memory-resource blob
  and verifies Startup, theme switching and per-window color themes in that mode.

Theme selection via the old DUI `ResourceParam.themePath` remains compatible. System
color-theme detection follows the upstream Windows/SDL branches; native macOS continues
to start with the platform default theme, and callers can switch to `color_light` or
`color_dark` explicitly.

# Changelog

All notable changes to dui are recorded in this file. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/). Versioning, compatibility and release
acceptance rules are defined in [docs/Versioning.md](docs/Versioning.md).

No tagged public release has been published yet. Release entries are added when a
version tag is created, using the version declared in `CMakeLists.txt`.

## [Unreleased]

### Added

- File-by-file ownership audit ledger (`docs/ownership-audit.json`,
  `docs/OwnershipAudit.md`, `scripts/ci/ownership_audit.py`) classifying all
  current baseline candidates; after the ownership cleanup pass the baseline is
  532 findings across 194 files as 0 `owner`, 215 `safe-borrow`,
  317 `boundary-adapter` and 0 `unresolved`. The hygiene job validates that
  every baseline finding stays classified and the generated report stays in
  sync.
- RAII migration of Windows COM/drag-drop and CEF resources (`FORMATETC`/`STGMEDIUM`
  arrays, `ITextServices`, `RichEditHost`, `IDataObject` drop targets,
  `WindowDropTarget`) and Wayland protocol objects (`wl_surface`, `xdg_surface`,
  `xdg_toplevel`, `xdg_popup`, `zxdg_toplevel_decoration_v1`).
- TreeView/TreeGrid management and memory benchmarks in `dui_benchmarks`
  (deep/wide add/remove/reorder, subtree removal, reparenting and initialized
  grid rows plus guarded resident-memory deltas), and a benchmark-backed
  decision to retain the current Box ownership storage.
- Linux X11/Wayland sanitizer jobs (Clang/libc++, ASan/UBSan/LSan) alongside
  macOS ASan/UBSan in the CI matrix.
- Explicit owned window/builder handoff via `WindowBuilder::CreateControlsOwned`,
  `WindowBuilder::ToBoxOwned`, and owned `Window`/`WindowRoot`/`ShadowWnd`
  root transfer paths; legacy raw builder and `AttachBox`/`AttachShadow`
  entry points remain compatibility adapters.
- RAII ownership for remaining platform resources: GIF frame-sequence buffers,
  lazy `Font_Skia` handles, Wayland SHM buffer pools, macOS Objective-C
  `NSWindow`/delegate/`NSTimer` wrappers and OpenGL context/pixel-format
  wrappers; pre-init `Combo`/`ListCtrl`/`DateTime`/`DirectoryTree` and
  `ControlDragable` controls also use explicit `unique_ptr` owners.
- Regression coverage for borrowed-child invalidation and reentrant Box
  removal, explicit auto-destroy isolation, control pre-init ownership, owned
  window root handoff, GIF frame-sequence ownership and deep/wide TreeView/
  TreeGrid validation and stress paths.
- Paired owning access/transfer APIs for `Box`: public
  `Box(Window*, std::unique_ptr<Layout>)`, `ResetLayoutOwned` returning the
  previous layout owner, and `DetachOwnedItem` returning the detached child
  owner; legacy raw `ResetLayout`/`FreeLayout`/`ReleaseItem` and raw
  constructors remain compatibility adapters over the same storage.
- `dui_image_cache` regression coverage for `ImageManager` weak-cache eviction:
  retained owners survive `RemoveAllImages`, fresh lookups report absence, and
  destroying a stale evicted owner no longer clears a newer cache entry for the
  same load key.
- Repository governance framework: contributor workflow, security policy,
  code ownership, engineering standards, testing, performance, CI/CD planning,
  versioning and documentation governance documents.
- Consolidated roadmap and archived historical assessments.
- CI automation: automatic PR/push/merge-group/manual triggers, repository
  hygiene job, install-and-consume verification on every build leg, and Linux
  line-coverage report artifact.
- Repository automation scripts under `scripts/ci/` and optional self-contained
  `.githooks/` for commit-message and documentation checks.
- Catch2 v3.9.1 (BSL-1.0) test framework for the C++ test targets, pinned by
  archive SHA256 and registered in `licenses/Catch2.LICENSE.txt`,
  `docs/ThirdParty.md` and `third_party/README.md`.
- Resource, image-format/corruption, parser-robustness, stress and optional GUI
  lifecycle/clipboard tests, plus the `dui_benchmarks` JSON benchmark harness
  with a committed macOS arm64 Release baseline and the opt-in
  `dui_fuzz_parsers` mutation driver.
- macOS automatic system light/dark appearance detection and change
  synchronization for system color themes, with a published
  `docs/PlatformSupport.md` capability matrix.
- Platform-neutral accessible-object model (`dui/Core/Accessibility.h`) with
  tree snapshots, role/name/value/state/action/bounds coverage and
  `docs/Accessibility.md`.
- Offscreen golden-rendering tests (`dui_golden_tests`) with a macOS arm64
  raster baseline under `tests/golden/`, and further GUI focus/keyboard
  navigation tests.
- SDK staging/packaging (`scripts/ci/package_sdk.py`) with installed licenses,
  `manifest.json`, `SHA256SUMS`, archive generation and guards against Debug,
  sanitizer and local-path leaks; high-confidence secret scanning
  (`scripts/ci/check_secrets.py`) and signing/notarization guidance.
- CI hygiene checks for CMake conventions/documented options, dependency pins
  and license references, release metadata consistency, and launch smoke for
  reference examples, plus relocatable install-consumer verification.
- Incremental ownership baseline gate (`scripts/ci/check_ownership_gate.py`,
  `docs/ownership-baseline.json`, `docs/OwnershipBaseline.md`), repository
  `.clang-tidy` configuration and `scripts/ci/run_clang_tidy.py` runner.
- Bulk-removal and teardown benchmarks at 100/1000 owned children, with raw
  before/after JSON reports and a comparison record.

### Fixed

- `PropertyGrid::SortProperties` no longer toggles `TreeView` auto-destroy
  ownership flags; it reorders existing nodes through the new
  `TreeNode::ReorderChildNodes`, preserving ownership, parent links and
  descendant order while rejecting invalid permutations or interleaved controls.
- `TreeView::RemoveControl` now removes the ordinary control through the
  `ListBox` implementation instead of hitting the forbidden raw-removal
  override, fixing removal returning false without removing the control.
- Installed `DuiConfig.cmake` now resolves `Dui::DuiPng`'s `ZLIB::ZLIB`
  reference from the bundled `Dui::DuiZlib` target when no external zlib target
  exists, keeping the installed package self-contained.
- FontManager loads font files from embedded memory resources, and the memory
  theme startup test includes the referenced fonts.
- WindowBuilder skips window attribute parsing when `CreateBox` receives a not-yet
  created host window instead of asserting in Debug builds.
- Removed duplicated Windows declarations/definitions from the native-window
  merge, restored the shadow state members, fixed the RichEdit library name type,
  and removed the obsolete drop-target override from the Windows RichEdit.
- WindowImplBase focus handlers are compiled on all platforms so Linux and
  Windows links resolve the virtual overrides.
- AddressBar autocomplete prefix matching uses the project's string helper
  instead of `_tcsnicmp`, fixing the Windows UTF-8 `std::string` type mismatch.
- Windows window-text conversion now follows the active `UNICODE` build mode,
  converting UTF-8 `std::string` to UTF-16 for W APIs and back; fixed the
  corresponding ToolTip, Keyboard, and Windows `TCHAR` literal mismatches.

### Changed

- Removed the legacy SDL backend and `_SDL` sources/headers, `DUI_BUILD_FOR_SDL`
  branches, SDL-specific video driver/render/window-context code, drop-target
  data types and diagnostic UI panel; native Windows/macOS/Linux/FreeBSD
  backends are now the only desktop backends. Renamed the native backend helper
  to `dui/Core/VideoDriverUtil.h`.
- Broad RAII ownership cleanup across 98 files: replaced manual `new`/`delete`
  with `std::make_unique`/`std::make_shared`/owned container transfers and
  scoped guards in controls, image decoders, GIF buffers, CEF helpers, Skia
  render contexts and platform helpers; converted `FastVector`, `InlineHook`
  trampolines, Skia/Wayland texture/buffer owners and RichEdit drop-target COM
  data to RAII wrappers; fixed `VirtualListBox` observer unregister on either
  side's destruction and stopped `ToolBar::RemoveToolAt` from deleting borrowed
  controls; removed unused legacy native renderer fields from macOS, X11 and
  Wayland headers. Ownership findings dropped from 771 to 532, with zero
  remaining `owner` or `unresolved` audit findings.
- `Box` now self-invalidates borrowed children destroyed before their borrower
  through a `Control::~Control` notification, and isolates
  `SetAutoDestroyChild` so it only selects legacy raw `AddItem` adoption versus
  borrowing. `TreeView`/`TreeGrid` reject invalid, cyclic, cross-tree and
  detached operations, preserve caller ownership on rejected insertion and
  keep row/selection bookkeeping consistent across reentrant callbacks.
- CEF/WebView2 asynchronous callbacks and event subscriptions are now guarded
  against owner destruction: CEF JS bridge tasks, macOS IME caret updates,
  devtools/image-download callbacks, native window subscriptions and WebView2
  COM/event/script/favicon handlers use weak flags or alive checks.
- Debug and sanitizer failure paths were hardened: Box rejection/`ResetLayout`
  paths, `WindowBuilder` empty XML and non-Box conversion, missing render
  targets in label/rich-edit measurement, image manager operation without a UI
  thread, truncated ICO directory validation, and missing default TreeGrid skin
  classes no longer abort or mis-handle malformed inputs.
- Added `TreeNode::ReorderChildNodes` for ownership-preserving in-place child
  reordering with documented refusal semantics and regression coverage in
  `dui_borrowed_children`.
- `ListCtrlIconView`/`ListCtrlListView`/`TabCtrl` layout swaps now use
  `Box::ResetLayoutOwned`, and `ComboButton::DestroyControl` plus
  `FullscreenBox` fullscreen control transfers use `Box::DetachOwnedItem` /
  `AddOwnedItem`, removing internal `release()` re-wrapping paths and rejecting
  borrowed controls instead of adopting them. `ImageManager` keeps a reviewed
  non-owning identity token beside its weak `ImageInfo` observer for
  cleanup-safe cache eviction.
- Native wrapper/pImpl ownership was modernized to `std::unique_ptr` in
  `ThreadMessage`, `CursorManager`, `ToolTip`, `FontMgr_Skia`,
  `RenderFactory_Skia`, `DirectoryTree`/`DirectoryTreeImpl`, and
  `WindowBase::m_pNativeWindow`. `StateImage`, `Progress`, `CircleProgress`,
  `ListCtrlHeaderItem`, `RichEdit2`/`RichEdit_Windows` focused images,
  `HotKey`'s edit control, `TreeView` node rectangles, `RichEdit2` drag target
  and `UiString` storage now use RAII ownership. `ChatMessageList` queued
  deferred tasks use `ToWeakCallback` so tasks scheduled before destruction are
  skipped safely. `dui_native_wrapper_ownership` covers repeated wrapper
  teardown, StateImage/resource clears and control image lifetimes.
- `Box` parallel owned/borrowed storage keeps a documented rationale, a lazy
  flat pointer index and reusable owner slots; explicit bulk/repeated removal
  and container destruction are benchmarked separately at 100/1000 children.
  The new benchmark caught and resolved a 9.4× repeated-removal regression;
  results are in `performance/comparisons/2026-12-30-box-bulk-removal.md`.
- Further ownership migrations replaced raw owners in `Control` XML event maps,
  `TreeGrid` root nodes, `ListCtrlData`, `FontManager` font/fallback caches and
  `CefMemoryBlock` pixel storage with RAII; added checked borrowed-control views
  for `AddressBar`, `UrlBar`, `TabCtrl`, `ToastWnd`, `MessageBoxWnd`,
  `ChatMessageList`, `TreeGrid`, `WindowImplBase` and rich-edit spin boxes; and
  corrected macOS native-window `NSWindow`/view/delegate/timer retain/release
  ownership with ARC-compatible helpers. Hidden-overload warnings on
  `OnLanguageChanged` and deleted-move warnings were also fixed.
- Legacy macro-based HSV gradient generation in `ColorConvert` was replaced
  with typed helpers (identical sample output tests), the screen color-picker
  controls were split into `src/Control/ScreenColorPicker.{h,cpp}`, and unused
  helpers/macros in string, PNG/GIF and APNG image code were removed. UTF-8
  validation and XML attribute tests were expanded.
- `ComboButton` ownership was modernized: the drop-down container is now an
  owning `std::unique_ptr`; button/label controls are owned pending
  `unique_ptr`s before `OnInit`, transferred into the internal tree, and tracked
  through checked `ControlPtrT` views afterwards. Post-init clear/recreate paths
  use `Box::AddOwnedItem`/`ReleaseItem` instead of manual `delete` or
  auto-destroy flag toggles. `dui_combo_button_ownership` covers pre-init
  creation, transfer, clearing labels/buttons, recreation and orphan cleanup.
- `Box` child ownership was split into explicit owned storage and checked
  borrowed-child observers with new `AddOwnedItem`/`AddOwnedItemAt`,
  `AddBorrowedItem`/`AddBorrowedItemAt`, `IsItemOwned` and reworked
  `ReleaseItem`; `ListBox` maintains bookkeeping for explicit borrowed items.
  Popup, Shadow, CheckBox, ComboBox, ComboButton, ToolBar and browser example
  detach paths were migrated to borrowed/detach APIs instead of temporary
  auto-destroy flag toggles. `dui_borrowed_children` covers transfer, rejection,
  duplicate prevention, borrowed survival, checked teardown and reattachment;
  Release comparisons are recorded in
  `performance/comparisons/2026-12-30-control-ownership.md`.
- Control factories and XML creation now use owning `std::unique_ptr` paths:
  `GlobalManager::CreateControlOwned`/`AddOwnedCreateControlCallback`,
  `WindowBuilder` internal factory tables and guarded root transfers preserve
  legacy raw-pointer APIs as compatibility adapters. Calendar/WebView2/CEF
  internal factories were migrated to owned callbacks; a new
  `dui_control_factory_ownership` test covers success, legacy adoption,
  rejection, unattached siblings and teardown counts.
- C++ tests migrated from `assert`/custom `main` dispatch to Catch2
  `TEST_CASE`/`CHECK`/`REQUIRE` while keeping the existing CTest entries and
  group coverage.
- FreeBSD CI job using a QEMU FreeBSD 15.2 VM (`vmactions/freebsd-vm`) covering
  Wayland configure/build, CTest and the independent install-consumer check;
  PolluxOS remains manual/local until a released VM image is available.

- Repository documentation is English-only and organized around single
  authoritative sources.
- Legacy `nim_dui` documentation is retained under `docs/archive/` as
  non-authoritative history.

### Removed

- Obsolete Claude Code skill documentation and duplicate AI rule files; root
  `AGENTS.md` is the single AI-agent guide.

# Ownership Baseline and Incremental Gate

This document records the reviewed ownership baseline required by the
[ownership rules](standards/Cpp.md#ownership-and-incremental-migration) and the
planned [ownership gate](CiCd.md#ownership-gate-planned). It is a review record,
not a claim that the migration is complete. The baseline still contains many
unsafe or unresolved candidates; P0.5 stays open until that material is
classified, migrated or accepted as a documented boundary adapter.

## Gate mechanics

- `scripts/ci/check_ownership_gate.py` scans `src/` and `include/dui/` (tests,
  examples, generated files and third-party code are excluded) for conservative
  ownership review candidates:
  - `raw-pointer-member`: raw pointer data members in headers;
  - `manual-new`: explicit `new` allocations in library source or headers;
  - `manual-delete`: explicit `delete`/`delete[]` statements;
  - `release-call`: smart-pointer `release()` transfer or observation boundaries;
  - `deferred-this-capture`: raw `this`/`pThis` captures on deferred task/timer
    lines without a weak wrapper.
- Findings are keyed by rule, file, normalized snippet and occurrence, so line
  movement does not invalidate the baseline while a new duplicated finding still
  fails. Removed findings elsewhere do not offset a new finding.
- The reviewed baseline lives in `docs/ownership-baseline.json`. The hygiene job
  runs the gate. Changing the baseline requires reviewing each added or removed
  entry by ownership class (owner, safe borrow, boundary adapter or unresolved)
  and updating this document before regenerating the baseline.
- `.clang-tidy` is checked into the repository with selected bug-prone,
  modernization and ownership checks. `scripts/ci/run_clang_tidy.py` runs the
  configuration through the build's `compile_commands.json` for affected
  translation units. The CI build matrix does not yet enforce clang-tidy; a
  reviewed static-analysis run and per-rule baseline are still required.
- A text match is not an ownership verdict. In particular, raw observers and
  documented compatibility adapters are valid end states.

## Baseline snapshot

The baseline records 771 findings at this revision:

| Rule | Findings |
| --- | ---: |
| `raw-pointer-member` | 259 |
| `manual-new` | 380 |
| `manual-delete` | 104 |
| `release-call` | 24 |
| `deferred-this-capture` | 4 |

By module:

| Module | Findings | Notes |
| --- | ---: | --- |
| `include/dui` | 331 | Public headers: many observers/borrows, legacy raw contracts and checked cache identity tokens |
| `src/Control` | 266 | Large control surface, still mostly manual control/image ownership |
| `src/Core` | 42 | Includes legacy raw compatibility adapters, factory and layout boundaries |
| `src/CEFControl` | 31 | Optional CEF integration and weak-flag guarded deferred captures |
| `src/RenderSkia` | 32 | Skia/DirectWrite/render factory boundaries |
| `src/Image` | 30 | Decoder bitmap factories and image caches |
| `src/Utils` | 27 | Window/notification helpers and Windows handle ownership |
| `src/Box` | 4 | Layout constructor allocation sites |
| `src/Binding` | 4 | Binding helper allocations |
| `src/Animation` | 2 | Animation allocations |
| `src/WebView2` | 2 | Optional Windows WebView2 integration |

## Module classification and migrated paths

### Control creation and ownership

- **Owners migrated:** `GlobalManager` owning control factories
  (`CreateControlOwned`, owned callbacks), `WindowBuilder` factory table and XML
  child transfer, `Box` owned child pool with checked borrowed observers,
  `Box` layout ownership via the public `std::unique_ptr<Layout>` constructor and
  `ResetLayoutOwned`, `Box::DetachOwnedItem` returning `std::unique_ptr<Control>`,
  popup/Shadow/CheckBox/ComboBox explicit detach/borrow paths,
  `ComboButton` pending controls/drop-down container, `Control` XML/bubbled
  event maps, `TreeGrid` virtual root node, `ListCtrlData`, and
  `CefMemoryBlock` pixel storage. Internal layout swaps in `ListCtrlIconView`,
  `ListCtrlListView` and `TabCtrl`, `ComboButton::DestroyControl`, and
  `FullscreenBox` control fullscreen enter/switch/restore transfers now use the
  owning interfaces instead of `release()`/raw re-wrapping. `PropertyGrid`
  sorting reorders existing tree nodes in place through
  `TreeNode::ReorderChildNodes` without changing ownership or toggling the
  container auto-destroy flag; invalid permutations and interleaved ordinary
  controls are rejected without modifying order. `TreeView::RemoveControl` now
  removes through its `ListBox` implementation instead of dispatching into the
  forbidden raw-removal override.
- **Safe borrows:** `Box::m_items` is a non-owning ordered view; borrowed
  children use `ControlPtrT<Control>` observers and never extend lifetime.
  `Box` parallel storage (`m_items`, owner pool, checked observers) is
  justified in `include/dui/Core/Box.h`; insertion/removal/teardown are kept
  linear with a lazily built flat pointer index and swap-free owner slots.
  Checked views were added for `ChatMessageList` placeholder, `TreeGrid`
  header, `AddressBar`/`UrlBar` internal controls, `TabCtrlItem` controls,
  `ToastWnd`/`MessageBoxWnd` labels/icons and `WindowImplBase` caption buttons.
- **Compatibility adapters retained:** legacy raw `AddItem(Control*)`, raw
  `Box` layout construction/`ResetLayout`/`FreeLayout`, `ReleaseItem` and
  `WindowBuilder` raw factory callbacks, and `Box::SetAutoDestroyChild` preserve
  public behavior; new internals use `AddOwnedItem`/`AddBorrowedItem`/
  `DetachOwnedItem`/`ResetLayoutOwned`. `ReleaseItem` is a boundary adapter that
  forwards owned children to `DetachOwnedItem` and keeps its documented borrow
  contract for borrowed children.
- **Evidence:** `dui_control_factory_ownership`, `dui_borrowed_children`,
  `dui_combo_button_ownership`, and
  [control ownership comparison](../performance/comparisons/2026-12-30-control-ownership.md).

### Deferred callbacks

- **Migrated:** `ChatMessageList` queued insert/drag-scroll tasks use
  `ToWeakCallback`; repeated teardown after owner destruction is covered by the
  weak-reference regression test. `DirectoryTree`, `SearchBox`, `Flyout`,
  `Popover`, `ToastWnd`, `CalendarFlyout` and checked CEF paths already use
  weak wrappers or cancellation.
- **Safe borrows reviewed:** `ColorPicker` deferred task captures a
  `ControlPtrT<ColorPicker>` checked before use; two CEF fullscreen task captures
  check `GetWeakFlag().expired()` before dereferencing.
- **Unresolved:** CEF/WebView2 callback registration and native message/event
  subscriptions outside the checked paths still require review (baseline keeps
  them visible).

### Images, rendering and resource caches

- **Owners migrated:** `StateImage` per-state `Image` map; `Progress`
  progress image; `CircleProgress` indicator image; `ListCtrlHeaderItem` sort
  images; `RichEdit2` focused image, `RichEditData` and drag-drop target;
  `RichEdit_Windows` focused image/drag target; `HotKey` internal edit control;
  `TreeView` node expand/collapse rectangles; `UiString` storage; `FontManager`
  font/fallback caches; `FontMgr_Skia`, `RenderFactory_Skia`, `DirectoryTree` /
  `DirectoryTreeImpl` pImpl handles. `ImageManager`'s image-info cache now keeps
  a non-owning identity token beside its weak observer so destroying a retained
  owner after eviction cannot erase a newer entry for the same load key.
- **File seam split:** screen color-picker preview/picker/fullscreen-window
  controls moved out of `ColorPicker.cpp` into
  `src/Control/ScreenColorPicker.{h,cpp}`; the window's picker control pointer
  is documented as a borrowed tree-owned control.
- **Macro cleanup:** `ColorConvert` HSV gradient macros were replaced with
  typed helpers and exact-output regression tests; unused macro/helper cleanup
  covered `StringUtil`, APNG/GIF decoding and UTF-8/XML validation tests.
- **Safe borrows reviewed:** `ImagePlayer::m_pImage` observes the owning
  control's image; image decode factories return `std::unique_ptr`/`shared_ptr`
  owners; `ImageManager::TImageInfoCacheEntry::m_pImageInfoRaw` is a non-owning
  identity token only compared during cleanup (never dereferenced) while the
  weak observer owns validity; Skia objects use Skia ref-counted handles inside
  RAII wrappers.
- **Unresolved:** remaining `Image*`/bitmap/render-resource owners in
  `RenderSkia`, `Image` caches and large controls; Skia and platform handle
  wrappers need per-resource deleter review.

### Native and platform handles

- **Owners migrated:** `ThreadMessage`, `CursorManager`, `ToolTip`,
  `WindowBase::m_pNativeWindow`, and platform-specific pImpl owners to
  `std::unique_ptr`; repeated wrapper teardown is covered by
  `dui_native_wrapper_ownership`. macOS native window ownership explicitly
  adopts/releases the `NSWindow`, content view, delegate, timer and composed
  text storage with retain-count helpers that work with and without ARC;
  ObjC bridge-cast warnings were removed. Checked borrows also cover the rich
  edit spin-box controls.
- **Boundary adapters retained:** public raw `NativeWnd()` accessors, Win32
  `HWND`/`HBRUSH`/`HFONT`-style handles and platform message hooks remain
  RAII or documented non-owning handles at the platform boundary; remaining raw
  Win32/macOS/X11 handle cleanup is not yet fully classified.
- **Unresolved:** platform window/input/IME callbacks and native drop targets
  still contain manual lifetime management in `NativeWindow_*`, `RichEdit*`,
  `ListCtrl` and related controls.

### Strings and text boundaries

- UTF-8 `std::string` is the repository string model and the UTF-8/UTF-16
  conversion path has a benchmark and tests, including malformed UTF-8/UTF-16/
  UTF-32 validation, XML UTF-8 attributes and `UiString` copy/move ownership.
  Native APIs that require UTF-16
  (`wchar_t` on Windows/macOS platform calls) remain explicit adapters in
  `StringConvert` and platform input/composition code; a full public-API and
  adapter audit remains open under P0.5.

## Retained manual ownership and follow-up

- Legacy raw control APIs and container auto-destroy flags remain for public
  compatibility; callers should migrate to owning/borrowing APIs.
- `PropertyGrid` sorting no longer toggles container ownership flags; its
  in-place reorder path and refusal semantics are covered by
  `dui_borrowed_children` (see the ownership evidence above).
- Raw pointer members in headers are not automatically owners: many are
  optional observers (`Window*`, parent/owner back-pointers, image borrows) that
  need comments and lifetime checks at their declarations.
- Sanitizer evidence is only partially available locally; ASan/UBSan, leak
  checks and non-macOS platform verification remain required before closing
  the ownership audit. Do not treat this baseline or a normal test pass as
  sanitizer evidence.

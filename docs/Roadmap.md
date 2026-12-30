# dui Roadmap

Status: planning document  
Last reviewed: 2026-12-30

This is the single prioritized roadmap for dui. It consolidates the historical
modernization, production-readiness, string-model and progress assessments that
are retained under [docs/archive/](archive/README.md). Those archived documents
record past evidence; this file records current priorities and acceptance
criteria. Completed work is tracked in git history and
[CHANGELOG.md](../CHANGELOG.md) rather than removed silently.

## Current baseline

- Core framework exists: C++20/CMake 4.0 build with Skia rendering, XML,
  generated-code and pure-C++ UI modes, broad control/container/layout families,
  themes, DPI handling, XML-to-code/resource tools, CEF/WebView2 integration and
  an install package exporting `Dui::Dui`/`Dui::DuiEntry`/`Dui::Skia` and
  `Dui::App`.
- Tests exist for core, resource, behaviour, stress, optional GUI, golden
  rendering and fuzz paths (CTest entries in `tests/CMakeLists.txt`; see
  [docs/Testing.md](Testing.md)). CI runs on tag pushes,
  published GitHub releases and manual dispatch: hygiene checks,
  macOS/Linux/Windows Release build/test matrix, install-package consumer
  verification, macOS and Linux sanitizer jobs and an optional manual Linux line-coverage
  report. It disables CEF/WebView2 and does not build/launch examples.
  FreeBSD X11 and Wayland use QEMU VMs on GitHub Actions; PolluxOS has no released
  VM image yet and remains manual/local verification. Visual/performance
  automation and coverage thresholds do not exist, and the Windows job has never
  been executed on a Windows host.
- Governance is established: [AGENTS.md](../AGENTS.md),
  [CONTRIBUTING.md](../CONTRIBUTING.md), [SECURITY.md](../SECURITY.md),
  [CHANGELOG.md](../CHANGELOG.md), `.github/CODEOWNERS`, engineering standards
  and test/performance/CI/versioning/documentation policies. Automation scripts
  under `scripts/ci/` and optional `.githooks/` implement fast hygiene, install
  consumer and coverage-reporting checks; release publication automation remains
  deferred.
- Known gaps: accessibility is not implemented as a platform-neutral layer; some
  platform APIs remain placeholders or unsupported (X11 clipboard/file dialogs/
  tooltips/system helpers, Wayland clipboard/file dialogs/system helpers,
  non-Windows notifications, macOS drag and drop); text shaping, bidi/RTL and IME
  coverage are not fully validated; GPU rendering is not the general production
  path; no release tag or stable API/ABI commitment exists.

## Scope decision

Out of scope for the current desktop roadmap unless a new decision changes it:

- the ZIP resource subsystem (`ZipManager`, `ZipStreamIO`, ZIP resource types).

dui uses native platform backends and local-file or embedded-memory resources.

## Priority definitions

| Priority | Meaning | Gate for starting/finishing |
| --- | --- | --- |
| **P0** | Correctness and production prerequisites: without these, features cannot be trusted or shipped safely | Must be addressed before claiming production readiness; each item has verifiable acceptance criteria |
| **P1** | Release readiness and maintainability: stable compatibility, performance, security and distribution | Required for a 1.0-quality release; can follow P0 foundations |
| **P2** | Product capabilities that broaden desktop use | Planned after P0/P1 foundations; acceptance depends on platform support |
| **P3** | Long-term ecosystem/exploratory work | Not committed; requires a design/ownership decision before implementation |

## P0 — Correctness and production prerequisites

### P0.1 Engineering governance and contributor workflow (framework delivered)

Status: governance framework delivered in this phase; enforcement through CI,
hooks and branch protection is planned.

- [x] Single AI-agent guide (`AGENTS.md`), contribution process, security policy,
      changelog, code owners, C++/CMake standards, test/performance/CI/versioning/
      documentation governance.
- [ ] Keep the authoritative documents linked rather than duplicated; review
      every PR for English-only content, accurate claims and updated evidence.
- [x] Add self-contained repository hooks/local checks in `.githooks/` and
      `scripts/ci/`, documented in `CONTRIBUTING.md`, without private machine
      configuration or global skills.

Acceptance: a new contributor can find the workflow, standards, security channel
and roadmap from `README.md`/`AGENTS.md`; no duplicate AI rule files exist; every
governance claim distinguishes current, required and planned capabilities.

### P0.2 Testing completeness and regression safety

Status: core and behaviour tests cover resources, embedded archives, image
formats and corruption, parser robustness, theme switching, repeated teardown and
stress cases; optional GUI tests cover smoke, lifecycle/multi-window and
clipboard; CI runs automatically but is CEF-free and does not launch examples.

- [ ] Execute a documented test plan by layer from [docs/Testing.md](Testing.md):
      unit, resource, layout/widget interaction, window lifecycle, rendering,
      platform integration and performance/stress (unit, resource, behaviour,
      lifecycle and stress coverage exist; rendering/golden-image and full
      platform integration layers remain planned).
- [x] Add resource tests for local and embedded-memory archives, theme lookup,
      missing/corrupt files and image formats (PNG/JPEG/WebP/SVG/ICO/APNG/GIF).
- [x] Add regression tests for the known defect classes: embedded-resource image
      loading, native renderer branch selection (macOS/X11/Wayland), layout
      sizing, theme switching, event dispatch lifetime and repeated teardown.
- [x] Verify the installed package with an independent CMake consumer in every
      CI build leg (`scripts/ci/check_install_consumer.py`).
- [ ] Add launch/first-frame smoke tests for reference applications in all three
      modes (`hello`, `hello_gen`, `hello_code`, `controls`) on each supported
      platform.
- [ ] Add window lifecycle, modal/multi-window, focus, keyboard navigation,
      timers, input dispatch, drag/drop, clipboard and IME paths where automation
      is practical (multi-window lifecycle, focus/Tab/Enter/Space activation,
      clipboard, timers and input dispatch have coverage; modal, drag/drop and
      IME automation remain).
- [ ] Add robustness tests: large virtual lists, many controls, long text, image
      decode limits, repeated create/destroy, leak checks and fuzzing for XML,
      image and resource parsers.
- [ ] Add golden-image/visual regression for representative layouts, control
      states, themes, DPI scales and backends once the harness exists.
- [ ] Measure overall and changed-line coverage, commit a baseline, then ratchet
      thresholds. Require tests for new code and a regression test for every bug
      fix.

Acceptance: every supported backend has an automated window smoke test (or an
explicit documented hardware/display exception); resource/layout/input/lifecycle
regressions are caught before merge; coverage and flaky-test status are tracked;
a failed CTest run means a real defect rather than a missing platform path.

### P0.3 CI quality gates and cross-platform validation

Status: automatic macOS/Linux/Windows build matrix, hygiene, install-consumer,
macOS/Linux sanitizer and Linux coverage-report jobs exist; planned gates in
[docs/CiCd.md](CiCd.md) are partially implemented.

- [x] Run CI on tag pushes and published releases, keep manual dispatch
      available and fail on an empty test set.
- [x] Add documentation link/English-only checks, install-package consumer
      verification and informational Linux coverage-report collection.
- [ ] Cover Windows (MSVC, and evaluate MinGW), Linux X11 and Wayland, macOS and
      FreeBSD (VM); Debug and Release; CMake 4.0 floor; optional-module off
      configurations (CEF/WebView2/binding) and example modes. PolluxOS remains
      manual/local until a released VM image exists.
- [ ] Add formatting/static-analysis checks, sanitizer coverage on more platforms,
      and reviewed coverage baseline/thresholds including changed-line coverage.
- [ ] Compile-check CEFControl and WebView2 where practical, and launch examples
      in smoke tests; document what remains hardware-dependent/manual.
- [ ] Verify caches never mix pinned dependency versions; keep dui objects
      uncached for correctness runs; record cold-run cost.
- [ ] Add release workflow gates per [docs/CiCd.md](CiCd.md) only after the
      required checks are stable.

Acceptance: required PR checks reflect the affected platform matrix and actually
run; a green run implies the tested configurations passed with real tests; missing
platforms or optional features are reported as unverified, never silently passed.

### P0.4 CMake and build-system modernization (remaining)

Status: directory-scope settings are gone, every project option is documented
and checked by `scripts/ci/check_cmake.py`, and the install consumer check now
relocates the installed tree; preset/generator verification across hosts and
full dependency checksum pinning remain.

- [x] Remove remaining directory-scope settings (`include_directories`,
      `add_definitions`, global flags) in favor of target usage requirements.
- [x] Document the option surface in one place (build/backend/examples/CEF/
      WebView2/install/sanitizer/PolluxOS/benchmark/test options) and keep
      presets aligned.
- [ ] Expand/verify presets for Debug/Release, Windows MSVC, macOS/Linux/FreeBSD,
      CEF on/off and all example modes; verify Makefiles/bmake, Ninja (single and
      multi-config), Xcode and Visual Studio generators where supported.
- [ ] Make dependency acquisition explicitly pinned, integrity-checked, cacheable
      and reproducible offline where possible; verify generated files are refreshed
      when inputs change.
- [x] Add CMake linting and automated installed-package consumer tests (including
      relocatable paths and exported targets/dependencies).

Acceptance: all supported platforms configure through a small documented preset
set; new code uses target-based properties; builds are reproducible/cache-safe;
installed consumers build/run through the public `Dui` package without internal
source paths.

### P0.5 C++ modernization foundation

Status: C++20 is enabled and the UTF-8 `std::string` migration is complete.
Control factories, builder creation paths and XML root transfers use
`std::unique_ptr` ownership with narrow raw-pointer compatibility adapters.
`Box` now stores owned children in a dedicated owning container and borrowed
children through checked observers (add/remove/release APIs), exposes paired
owning layout (`std::unique_ptr` constructor/`ResetLayoutOwned`) and child
detachment (`DetachOwnedItem`) interfaces over the same legacy storage, and
popup/Shadow/CheckBox/ComboBox call sites were migrated from the legacy
auto-destroy flag to explicit borrowed/detach operations. `ComboButton` now
owns its pending controls and drop-down container through `std::unique_ptr`,
transfers children on init and observes tree-owned controls through checked
views. `ImageManager`'s weak image-info cache carries an identity token so stale
evicted owners cannot clear newer cache entries. Native/pImpl
wrappers (`ThreadMessage`, `CursorManager`, `ToolTip`, `FontMgr_Skia`,
`RenderFactory_Skia`, `DirectoryTreeImpl`, `WindowBase::m_pNativeWindow`) and
`StateImage` resources now use `std::unique_ptr`; `ChatMessageList` deferred
tasks use checked weak callbacks. Additional migrations cover `UiString`
storage, progress/circle/header/rich-edit image resources, `RichEdit2` data and
drag target, `HotKey` edit ownership, `TreeView` node rectangles, `Control`
event maps, `TreeGrid` root nodes, `ListCtrlData`, `FontManager` caches,
`CefMemoryBlock` storage, `WindowImplBase` caption buttons, and macOS native
window ObjC retain/release ownership. Checked borrows now cover
`AddressBar`/`UrlBar`/`TabCtrl`/`ToastWnd`/`MessageBoxWnd` internal controls. Macro-based
HSV gradient loops in `ColorConvert` were replaced with typed helpers with
identical sample regression tests, the screen color-picker controls were split
out of `ColorPicker.cpp` into a separate internal seam, and UTF-8
validation/XML tests were expanded. `Box` parallel storage now has a documented rationale and a lazy flat
pointer index; increasing-child-count bulk-removal and destruction benchmarks
resolved a 9.4× regression and are recorded in
[performance/comparisons/2026-12-30-box-bulk-removal.md](../performance/comparisons/2026-12-30-box-bulk-removal.md).
`PropertyGrid` sorting now reorders existing `TreeNode` children in place via
`TreeNode::ReorderChildNodes` without toggling container ownership flags, with
refusal and ownership-preservation regression coverage.
An incremental ownership baseline gate (`docs/ownership-baseline.json`,
`docs/OwnershipBaseline.md`, `docs/ownership-audit.json`,
`docs/OwnershipAudit.md`) and `.clang-tidy` configuration are checked in. All
554 current candidates have a recorded per-file classification (19 `owner`,
215 `safe-borrow`, 320 `boundary-adapter`, 0 `unresolved`). Legacy raw parent
contracts, the remaining platform-specific owner candidates, macro/global-state
cleanup, oversized-file splits and the full static-analysis blocking gate
remain. Policies are in
[docs/standards/Cpp.md](standards/Cpp.md).

- [ ] Enforce the modern C++ standard on new/modified code through review and
      eventually static analysis: RAII, explicit ownership, `enum class`,
      `override`/`final`, `const`/`noexcept`, spans/views with valid lifetimes.
- [ ] Audit ownership and lifetime: replace owning raw pointers with RAII/smart
      pointers; document non-owning pointers, callbacks and weak references.
      Review [ownership and access interfaces](standards/Cpp.md#ownership-and-access-interfaces)
      for shared implementation, explicit invalidation rules and safe direct
      access to shared resources. Record where a guard is required instead.
      Start with control factories, owned and borrowed children, and popup
      reparenting. Then cover deferred callbacks, image decoders, rendering
      resources and native handles. Classify legacy findings by module as
      owners, safe borrows, boundary adapters or unresolved lifetimes. Close
      the audit only when no unsafe or unresolved lifetimes remain. For each
      migrated path, record compatibility constraints, [lifetime evidence](Testing.md#ownership-regression-evidence)
      and applicable [performance comparisons](Performance.md#ownership-migrations).
- [ ] Complete/verify the UTF-8 model across public APIs, XML, paths, logs and
      native boundaries; remove remaining platform-string adapters where safe.
- [ ] Reduce macro-based control flow and global state; split oversized files
      along testable seams; remove dead code/stubs once replacements are verified.
- [ ] Enable stricter warnings and `clang-tidy` rules checked into the repository;
      make selected warnings blocking in CI incrementally.
      Establish the [ownership baseline and incremental gate](CiCd.md#ownership-gate-planned)
      before enforcing it; raw-pointer counts are not an acceptance metric.
- [ ] Modernize incrementally, test-first, with no big-bang rewrite, keeping the
      public API/build stable where compatibility requires it. Prioritize
      demonstrated lifetime defects and measured bottlenecks. Record the
      benefit of each migration and apply the
      [performance decision criteria](Performance.md#modernization-decisions).

Acceptance: new/modified code satisfies the standard; ownership and string
ownership are coherent; a strict build is clean for the current scope; large
modules have clear testable boundaries; compatibility and migration notes exist
for behavior changes.

### P0.6 Native platform parity

Status: feature availability differs by platform; macOS system appearance
detection/change notification is wired and the current matrix is published in
[PlatformSupport.md](PlatformSupport.md); X11/Wayland placeholders and
macOS drag-and-drop stubs remain explicit limits.

- [ ] **Windows:** execute a complete build, example launch and interaction smoke
      test on a real Windows host; verify RichEdit2 drag/drop, DPI, IME and native
      window behavior; fix CI job issues found on first real run.
- [ ] **X11:** replace placeholder implementations in `src/Core/X11Platform.cpp`
      (clipboard, file dialogs, tooltips, system utilities, DPI-related behavior)
      with real implementations or explicit unsupported results.
- [ ] **Wayland/macOS/FreeBSD:** verify clipboard, file dialogs, drag/drop,
      tooltips, monitor/DPI handling and window positioning on each backend.
- [x] **macOS:** connect automatic system light/dark appearance detection and
      change notifications; custom themes remain untouched while the light/dark
      system paths follow `AppleInterfaceThemeChangedNotification`.
- [x] **macOS/Linux/FreeBSD:** document the [system notification limitation](SystemNotification.md)
      and expose explicit unsupported results on non-native-Windows backends.
- [ ] Publish a verified supported feature matrix in user documentation, marking
      platform limits next to each capability.

Acceptance: documented feature matrix is verified by tests or manual checklists
on every supported platform; "not implemented" is explicit rather than silently
returning failure/false.

### P0.7 Text, IME and rich-text quality

Status: basic multilingual strings and IME paths exist; the full stack is not
validated to mature-toolkit expectations.

- [ ] Integrate and verify full text shaping (HarfBuzz/SkShaper or equivalent):
      complex scripts, ligatures, combining marks and font fallback.
- [ ] Add bidirectional text/RTL layout with selection and cursor tests.
- [ ] Verify IME composition, candidate windows, dead keys and Unicode input on
      Windows, macOS, Wayland and X11.
- [ ] Define a RichEdit/RichEdit2 feature matrix: undo/redo, selection, clipboard,
      drag/drop, IME, tables, images, links, search and accessibility.
- [ ] Add text-layout/editing regression tests with non-Latin, combining and RTL
      samples.

Acceptance: common Latin, CJK, Arabic/Hebrew, combining-character and IME samples
render and edit correctly on supported backends.

### P0.8 Accessibility foundation

Status: a platform-neutral accessible-object model and tree snapshot exist
(`Accessibility.h`, [Accessibility.md](Accessibility.md)); native platform
bridges, event delivery and screen-reader verification are not implemented.

- [x] Design a platform-neutral accessible-object model (role, name, description,
      value, states, actions, parent/children, bounds), implemented in
      `include/dui/Core/Accessibility.h` and tested by `[accessibility-model]`.
- [ ] Implement Windows (UI Automation/MSAA), macOS (`NSAccessibility`) and
      Linux/FreeBSD (AT-SPI) bridges.
- [ ] Expose focus, selection, value-change and window-activation events to
      assistive technology.
- [ ] Audit keyboard navigation: focus order, arrow keys, shortcuts, visible focus
      indicators and activation without a mouse.
- [ ] Test with real screen readers/inspectors, not only mocks; add high-contrast
      theme support and verify font scaling and reduced-motion behavior.

Acceptance: a screen reader can identify every standard control by role and name,
move focus through a window, read its state and activate its primary action.

## P1 — Release readiness and ecosystem

### P1.1 API/ABI lifecycle and releases

- [ ] Publish release process/tags/changelog using
      [docs/Versioning.md](Versioning.md) (checklist, compatibility policy,
      supported toolchains/OS/CMake versions).
- [x] Add release-version metadata validation
      (`scripts/ci/check_release_version.py --tag vX.Y.Z`); publishing tags,
      artifacts and release notes remains a manual release step.
- [ ] Add deprecation annotations and migration notes for renamed targets/APIs;
      document ABI expectations for static/shared and C++20 builds.
- [ ] Maintain versioned documentation/upgrade guides.

Acceptance: downstream users can choose a version, know what will not break and
follow a documented migration path.

### P1.2 Performance baselines and stress gates

Status: `dui_benchmarks` and one committed macOS Release baseline exist, with an
opt-in comparison script (`scripts/ci/compare_benchmarks.py`); stress/soak,
rendering/event/memory coverage and a required CI performance gate do not exist
yet. Policy is in [docs/Performance.md](Performance.md).

- [x] Add a reproducible Release benchmark harness for startup/parsing, layout,
      resource open, image decode and text conversion, emitting structured JSON
      (`tests/benchmarks.cpp`).
- [x] Commit at least one versioned baseline with metadata
      (`performance/baselines/macos-arm64-release.json`); blocking thresholds per
      scenario/platform remain to be set after broader variance collection.
- [ ] Add stress/soak, repeated teardown/leak and UI-responsiveness scenarios.
- [ ] Integrate stable performance gates into scheduled/required CI and require
      before/after evidence for performance-sensitive changes.

Acceptance: measured, documented baselines exist per scenario/platform; stable
regressions fail with actionable evidence; missing measurements never pass as
zero.

### P1.3 Cross-platform GPU rendering

Status: the non-Windows window path uses CPU/raster as the general path; native
macOS renderer/GL/Metal contexts exist but are not a fully validated production
GPU path.

- [ ] Make GL/Metal a supported, tested selectable backend per platform with
      automatic fallback to raster.
- [ ] Verify animation smoothness, large-window redraw and high-refresh displays.
- [ ] Benchmark CPU/GPU paths and document memory usage.
- [ ] Add backend tests for resize, DPI change and shadow composition.

Acceptance: GPU rendering is selectable and verified on at least Windows and
macOS, with reliable raster fallback and documented limits.

### P1.4 Tooling and distribution

- [x] Verify and automate the install package as a supported SDK artifact (headers,
      libraries, resources, CMake targets, licenses, checksums, manifest), and
      document that optional CEF/WebView2 runtimes are supplied by consumers
      rather than bundled by default.
- [ ] Decide/document vcpkg/Conan/system-package integration points; publish
      example programs and install package as release artifacts.
- [ ] Provide a visual UI inspector/designer with property editing and theme
      preview, building on the existing XML preview and XML-to-code tools; improve
      theme/resource authoring validation errors.

Acceptance: a new user can build a small app, iterate on its UI, package it and
distribute it without reading library internals; SDK artifacts pass independent
consumer tests.

### P1.5 Security and supply-chain hardening

Policy is in [SECURITY.md](../SECURITY.md).

- [ ] Add automated checksum/integrity verification, SBOM/provenance generation
      and dependency/license scanning to release automation (static pin/license
      checks, secret scanning and package checksum/manifest generation exist;
      SBOM/provenance and release workflow integration remain).
- [x] Add fuzzing for XML, image and resource parsers where practical
      (`tests/fuzz_parsers.cpp` with the deterministic mutation driver
      `tests/fuzz_driver.cpp`, built with `-DDUI_BUILD_FUZZERS=ON`).
- [x] Evaluate and document signing/notarization for platform artifacts; add
      automated secret scanning (`scripts/ci/check_secrets.py`) and least-privilege
      workflow enforcement.
- [x] Verify release artifacts contain no Debug/sanitized/internal paths
      (`scripts/ci/package_sdk.py` refuses Debug/sanitizer builds and local path
      leaks) and document manual signing/notarization steps until automated.

Acceptance: release provenance, dependency integrity, licenses and artifacts are
verifiable; security boundaries have tests/fuzzing and documented limits.

## P2 — Product capabilities

These extend desktop usefulness after P0/P1 foundations. Each requires a feature
matrix by platform and acceptance tests before being documented as supported.

- [ ] Touch, trackpad gestures, pinch zoom and inertial scrolling across
      platforms.
- [ ] Consistent system notifications, tray icons and global-shortcut behavior
      (coordinating with the P0 platform-parity notification work).
- [ ] Printing and PDF/image export.
- [ ] Multi-monitor placement and per-monitor DPI verification.
- [ ] Native text-to-speech and accessibility tooling hooks after the P0
      accessibility foundation.
- [ ] Additional native platform integrations and optional platform-specific
      controls, with clear optional-dependency and licensing review.

Acceptance: each capability has documented platform support, tests (automated or
explicitly listed hardware-dependent checks), accessibility/keyboard behavior
where applicable and no regression to base bundle size/dependencies for users who
do not enable it.

## P3 — Long-term and exploratory

Not committed until designed and prioritized. Record a decision in the relevant
issue/ADR-style design note before implementation.

- [ ] Advanced visual designer/inspector workflows beyond the P1 tooling
      foundation (if user demand justifies maintenance).
- [ ] Additional packaging ecosystems/installers beyond the verified SDK
      archives, with distribution and maintenance cost assessed.
- [ ] Further rendering/backend exploration (beyond the validated GL/Metal
      production path) driven by measured user needs.
- [ ] Plugin/extension mechanisms or additional language bindings, only with a
      stable core contract and maintained compatibility policy.

Acceptance: a written design/ownership/cost decision exists; the work has a
measurable user outcome, maintenance owner, test strategy and compatibility
impact before implementation starts.

## Suggested execution order

1. Finish P0.2/P0.3 foundations first: regression/resource tests, GUI smoke,
   install-consumer checks, real CI gates and coverage baseline.
2. Continue P0.4/P0.5 modernization in parallel with tests as the safety net.
3. Close P0.6/P0.7/P0.8 platform, text/IME and accessibility gaps using the
   verified platform matrix.
4. Establish P1.1 release discipline, P1.2 performance baselines and P1.5
   supply-chain checks before the first stable release.
5. Deliver P1.3 GPU rendering and P1.4 tooling/distribution as release-quality
   capabilities.
6. Prioritize P2 product capabilities and P3 exploratory work only after the
   foundations are measured, tested and documented.

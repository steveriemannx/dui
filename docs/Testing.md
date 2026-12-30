# Testing Governance

This document defines the test architecture, required evidence and coverage
policy. Current capabilities are separated from required and planned work so a
green local run is not mistaken for complete verification.

## Current state

- Tests use Catch2 v3.9.1 (BSL-1.0) as a test-only dependency, fetched by
  `tests/CMakeLists.txt` from a pinned archive with SHA256 verification. The
  installed dui package does not depend on Catch2. Test sources use
  `TEST_CASE`, `CHECK` and `REQUIRE`; Catch2 assertions stay active in Release
  builds without relying on `#undef NDEBUG`.
- CTest targets in `tests/CMakeLists.txt`:
  - `dui_core_tests` (`core_tests.cpp`): core utilities, threading, timers, XML
    attributes, SVG/image failure handling and global startup/rollback.
    Additional CTest entries cover resource archives, embedded-resource images,
    image formats and corruption, GIF frame-sequence ownership, image-manager
    cache eviction/ownership, theme switching, repeated teardown, parser
    robustness (truncated/corrupted XML, archives and images), and the
    sandboxed global startup/rollback cases.
  - `dui_behaviour_tests` (`behaviour_tests.cpp`): event dispatch, weak
    references, control tree, layout and hit testing, stress/robustness cases
    (large virtual lists, many controls and long text, deep/wide trees), the
    platform-neutral accessible-object model, control-factory ownership,
    borrowed-child invalidation and reentrancy, explicit auto-destroy isolation,
    control pre-init ownership, window/root owned handoff, ComboButton
    ownership, FullscreenBox ownership transfer, TreeView/TreeGrid hardening
    and PropertyGrid sorting ownership, and native-wrapper/StateImage/resource
    ownership cases (including `TreeGrid` and `ListCtrl` teardown), selected by
    Catch2 tags in separate CTest entries.
  - `dui_gui_tests` (`gui_tests.cpp`): optional window/GUI smoke,
    lifecycle/multi-window, clipboard and focus/keyboard-navigation tests, built
    only with `-DDUI_RUN_GUI_TESTS=ON` (default `OFF`).
  - `dui_golden_tests` (`golden_tests.cpp`): optional offscreen golden-image
    regression tests with per-environment bitmap digests, built only with
    `-DDUI_RUN_GOLDEN_TESTS=ON` (default `OFF`); set `DUI_UPDATE_GOLDEN=1` only
    when intentionally regenerating a reviewed baseline.
- macOS registers 28 regular CTest entries, Linux/FreeBSD register 27 and
  Windows register 26 (the timer message-loop entry is macOS-only and the
  notification entry is non-Windows). Optional GUI tests add four entries and
  the `gui` label; `DUI_RUN_GOLDEN_TESTS=ON` adds the `golden` labeled entry.
  Groups remain independently selectable by Catch2 tag / CTest entry.
- `.github/workflows/ci.yml` runs on tag pushes, published GitHub releases
  and manual dispatch. It builds the library plus
  discovered test targets with CEF/WebView2 disabled on macOS, Linux (X11 on
  CMake 4.0.0 and Wayland on a current CMake) and Windows, runs sanitizer
  jobs on macOS (ASan/UBSan) and Linux X11/Wayland (Clang/libc++, ASan/UBSan
  with LeakSanitizer enabled by default), checks the installed package with an
  independent CMake consumer, and offers manual lcov coverage on Linux.
  Examples are configured but not built. FreeBSD runs in QEMU VMs on GitHub
  Actions (X11 and Wayland); PolluxOS has no released VM image yet and remains
  manual/local verification. The Windows job has never been executed on a
  Windows host, and coverage thresholds/changed-line reporting are not yet
  enforced. Example launch smoke is available through
  `scripts/ci/smoke_examples.py` on a desktop session but is not yet wired into
  the CI matrix.
- **Sanitizer coverage is implemented for macOS and Linux X11/Wayland only.**
  Windows sanitizer coverage is not enabled because the existing MSVC toolchain
  provides only `/fsanitize=address` (no UBSan), the Windows build leg has never
  been verified on a real Windows host, and paired Skia sanitizer builds through
  GN with MSVC are unverified; FreeBSD sanitizer runs and targeted
  threading/TSan runs remain planned/manual. LeakSanitizer does not exist in the
  macOS ASan runtime, so automated leak checking runs on Linux; macOS sanitizer
  runs detect memory/UB errors but not leaks.
- **Not yet implemented:** coverage baseline/threshold enforcement, GUI
  automation driver, E2E replay and CI-integrated golden/performance gates.
  Offscreen golden tests with a macOS arm64 raster baseline exist under
  `tests/golden/` (`-DDUI_RUN_GOLDEN_TESTS=ON`). XML, archive and image parser
  fuzz targets exist in `tests/fuzz_parsers.cpp` with the standalone
  deterministic mutation driver `tests/fuzz_driver.cpp`
  (`-DDUI_BUILD_FUZZERS=ON`) and are not yet part of a scheduled CI run. See
  [docs/CiCd.md](CiCd.md) and [docs/Performance.md](Performance.md) for the
  planned automation.

## Test layers and required coverage

| Layer | Purpose | Examples of required cases |
| --- | --- | --- |
| Unit | Isolated, deterministic framework logic | Core types, strings/encoding, geometry, parsing, layout, event dispatch, weak references, timers, managers |
| Integration/resource | Real resource and dependency paths without a display | Local and embedded-memory resources, theme lookup, missing/corrupt files, XML parsing, image decoding (PNG/JPEG/WebP/SVG/ICO/APNG/GIF) |
| GUI/window smoke | Native window creation, message loop and first frame | Window create/show/close, renderer branch selection, focus/input dispatch, DPI changes, repeated create/destroy |
| GUI interaction/automation | Scripted input and observable state without flaky screenshots alone | Pointer/keyboard/focus/IME/scroll events, menus, drag-and-drop, clipboard where testable, virtual lists |
| Visual regression | Detect unintended rendering/layout changes | Representative layouts, control states (normal/hover/pressed/disabled), light/dark themes, DPI scales, renderer backends |
| End-to-end | Real reference applications and installed package | Launch and first-frame smoke for `hello`, `hello_gen`, `hello_code`, `controls`; independent `find_package(Dui)` consumer |
| Robustness/stress | Failure handling, limits and long-running stability | Large virtual lists, many controls, repeated create/destroy, decode limits, malformed XML/image/resource input, fuzzing parsers, sanitizer runs |

Rules:

- Every bug fix includes a focused regression test that fails on the old
  behavior and passes on the fix, unless the maintainer records why automation is
  not practical; use the format from the existing test suite or justify a new
  lightweight test executable.
- Tests must be deterministic: no network dependency, no wall-clock races, no
  hidden reliance on the developer's desktop or theme. GUI tests must be opt-in
  or clearly labeled and skipped/reported explicitly where a display is
  unavailable, not silently treated as passing.
- Tests cover failure and recovery paths, repeated teardown and cancellation, not
  only successful calls. Ownership/threading changes require sanitizer evidence
  where available.
- Compile optional-module configurations (for example binding disabled, CEF
  disabled) and ensure tests that reference optional symbols are guarded by the
  build definition.
- Keep test assertions live in Release; Catch2 assertions are not compiled out
  by `NDEBUG`. Do not rely on one monolithic test process that hides later
  failures; use Catch2 tags/CTest entries or isolated subprocesses for
  independently failable contracts.
- Never weaken, skip or delete a failing check to obtain a green run. Mark
  hardware-, display- or platform-dependent checks explicitly as unverified when
  they cannot run.

### Ownership regression evidence

For changes covered by the [ownership rules](standards/Cpp.md#ownership-and-incremental-migration),
exercise the affected cases below. Assert observable lifetime outcomes rather
than the smart-pointer type used.

- For performance-sensitive paths, pair lifetime checks with separate
  [Release measurements](Performance.md#ownership-migrations). Do not use
  instrumented sanitizer timings as the Release baseline.
- When changing [paired interfaces](standards/Cpp.md#ownership-and-access-interfaces),
  exercise raw and smart pointer callers against the same operation. Check
  equivalent observable results and each entry point's documented rejection
  semantics. Cover expired observers and resource eviction where applicable;
  verify a retained owner survives eviction and a fresh lookup reports absence.
- Verify successful transfer, rejected insertion, replacement, detach and
  reattachment. Count destruction exactly once for owned objects and verify
  borrowed objects survive removal and destruction of the borrower.
- Exercise partial initialization failure, repeated teardown, cancellation,
  queued work after owner destruction and removal during callback dispatch.
  Check that invalidated observers cannot access the former owner.
- Record the configuration, commands and results for applicable ASan/UBSan
  runs and leak checks where supported. Identify unavailable checks and the
  platform still needed; a normal test pass is not sanitizer evidence.
- Keep new ownership candidates visible to the incremental
  [ownership gate](CiCd.md#ownership-gate-planned) (`scripts/ci/check_ownership_gate.py`)
  and classify them in [OwnershipBaseline.md](OwnershipBaseline.md); the text
  scan is review input, not an ownership verdict.

## Coverage policy

- Track both **overall** and **changed-line** coverage. Overall coverage shows
  long-term trend and debt; changed-line coverage protects new/modified code.
- Establish a baseline before setting numeric gates, then ratchet gradually.
  Do not invent thresholds before measurements exist; when automated coverage is
  enabled, record the tool, build configuration, platform and excluded
  third-party/generated paths with the baseline.
- New behavior needs tests; a bug fix needs a regression test. Generated code,
  vendored third-party code and platform-only glue may be excluded explicitly
  with a documented reason, not by broad path exclusion.
- Coverage is evidence, not a substitute for behavior, visual, sanitizer or
  performance checks. A coverage number with missing categories must not be
  reported as full verification.

## Visual and GUI evidence

Visual checks use deterministic fixtures once a golden-image system exists. Until
then, a visual or layout change must include the observable state (screenshot or
before/after description), platform/backend/theme/DPI conditions and manual
verification notes in the pull request. Screenshots alone do not replace
measured state checks. Store durable golden baselines with their generating
platform, renderer, theme and DPI metadata; do not overwrite baselines to hide an
unexpected diff.

## Local execution

Use the presets in `CMakePresets.json` and build only the needed targets. Typical
current checks on macOS/Linux:

```bash
cmake --preset debug -DDUI_ENABLE_CEF=OFF -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF
cmake --build --preset debug --target dui dui_core_tests dui_behaviour_tests
ctest --test-dir build-presets/debug --output-on-failure --no-tests=error
```

Use `cmake --preset sanitize` for the ASan/UBSan configuration and see
[docs/Build.md](Build.md) for platform prerequisites and build options. On Linux,
Skia's GN ASan configuration adds Clang-specific flags and `-stdlib=libc++`, so
configure the sanitizer preset with Clang and libc++ (and install the Clang
sanitizer runtime) so dui and Skia use the same C++ runtime. LeakSanitizer runs
by default with the Linux ASan runtime; macOS has no LeakSanitizer in its ASan
runtime, and Windows MSVC provides only address sanitization and is unverified.
For a coverage-instrumented build, configure with `--coverage` and run
`bash scripts/ci/collect_coverage.sh <build-dir> <output-dir>` (requires lcov).

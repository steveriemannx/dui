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
  - `dui_behaviour_tests` (`behaviour_tests.cpp`): event dispatch, weak
    references, control tree, layout and hit testing, selected by Catch2 tags in
    separate CTest entries.
  - `dui_gui_tests` (`gui_tests.cpp`): optional window/GUI smoke tests, built
    only with `-DDUI_RUN_GUI_TESTS=ON` (default `OFF`).
- macOS registers 11 CTest entries (10 on other platforms); the optional GUI
  target adds one more. Groups remain independently selectable by Catch2 tag /
  CTest entry.
- `.github/workflows/ci.yml` runs automatically on pull requests, pushes to
  `main`, merge groups and manual dispatch. It builds the library plus
  discovered test targets with CEF/WebView2 disabled on macOS, Linux (X11 on
  CMake 4.0.0 and Wayland on a current CMake) and Windows, runs a macOS
  ASan/UBSan job, checks the installed package with an independent CMake
  consumer, and collects an informational lcov coverage report on Linux.
  Examples are configured but not built. FreeBSD runs in a QEMU VM job on GitHub
  Actions (Wayland); PolluxOS has no released VM image yet and remains
  manual/local verification. The Windows job has never been executed on a
  Windows host, and coverage thresholds/changed-line reporting are not yet
  enforced.
- **Not yet implemented:** coverage baseline/threshold enforcement, GUI
  automation driver, E2E replay, golden-image comparison, fuzzing harness and
  automated performance gates. See [docs/CiCd.md](CiCd.md) and
  [docs/Performance.md](Performance.md) for the planned automation.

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
[docs/Build.md](Build.md) for platform prerequisites and build options. For a
coverage-instrumented build, configure with `--coverage` and run
`bash scripts/ci/collect_coverage.sh <build-dir> <output-dir>` (requires lcov).

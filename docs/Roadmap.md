# Dui Maturity Roadmap

Status: planning document  
Last reviewed: 2026-12-25

Dui already has a broad control set, three UI development modes, Skia rendering, a
color-theme engine, CEF/WebView2 integration, and a working CMake install package.
The remaining work is less about adding more controls and more about reaching the
platform and engineering maturity of libraries such as Qt, GTK, and wxWidgets.

This document records the known work in priority order. It is a roadmap, not a
commitment to a specific release date. Completed work can be removed from this file
and summarized in `Progress.md`.

The two most important cross-cutting priorities are **code modernization** (including
the CMake build system) and **testing completeness**. They are prerequisites for
safely delivering the rest of this roadmap.

## Scope decision

These are intentionally **not** part of the roadmap:

- the SDL backend and the `_SDL` platform source files;
- the ZIP resource subsystem (`ZipManager`, `ZipStreamIO`, ZIP resource types).

Dui uses native platform backends and supports local-file and embedded-memory
resources.

## Already in place

- broad control family, containers, virtual lists, tables, tabs, menus, dialogs, and
  animations;
- XML, XML-to-code, and pure C++ UI development modes;
- CMake package with `find_package(Dui CONFIG REQUIRED)` and `Dui::Dui` targets;
- color themes, runtime language switching, DPI handling, and theme switching;
- CEF and WebView2 controls, with the usual platform-specific differences.

## Priority summary

| Priority | Area | Why it matters |
| --- | --- | --- |
| P0 | Code modernization | Legacy structure and ownership make every new feature harder and riskier |
| P0 | CMake and build-system modernization | Build, packaging, and platform configuration must be target-based and reproducible |
| P0 | Testing completeness | Green tests must catch real window, render, input, and resource regressions |
| P0 | Accessibility | Required for screen readers, keyboard-only use, and regulated products |
| P0 | Native platform parity | Features that exist on one OS must work or fail clearly on the others |
| P0 | Text, IME, and rich text | Correct input and display for all languages, not just translated strings |
| P1 | Cross-platform GPU rendering | Performance and animation parity with modern toolkits |
| P1 | API/ABI lifecycle and releases | Safe adoption, upgrades, and long-term maintenance |
| P1 | Tooling and distribution | Do not require users to edit XML and CMake by hand |
| P2 | Additional desktop capabilities | Touch, printing, notifications, and other product features |

## P0 — Code modernization

Current state: the project builds as C++20, but much of the code carries legacy
patterns from the original codebase: macros and global state, manual `new`/`delete`
ownership, several string and character types (`std::string`, `std::wstring`,
`DString`), large composable platform `#if` blocks, and large monolithic control and
window files. This makes changes slower and increases the risk of lifetime, encoding,
and platform regressions.

- [ ] Write a short modern-C++ style guide for new and modified code (RAII, smart
      pointers, `enum class`, `override`/`final`, `const`, `noexcept`, `std::span`,
      `std::string_view` where lifetime permits).
- [ ] Audit ownership and lifetime: replace owning raw pointers with RAII/smart
      pointers, and document intentionally non-owning pointers, callbacks, and weak
      references.
- [ ] Unify the string/encoding model across public APIs, XML, file paths, logs, and
      platform bridges (UTF-8 plus explicit conversion at platform boundaries).
      Retire legacy `DString`/TCHAR adapters where practical.
- [ ] Reduce macro-based control flow and global state in favour of typed functions,
      constants, and explicit state objects.
- [ ] Split oversized files/classes and widen the narrow platform interfaces so that
      platform code does not leak into common logic.
- [ ] Enable stricter compiler warnings, add `clang-tidy`/static analysis, and make
      warnings blocking in CI.
- [ ] Remove dead code, compatibility stubs, and obsolete branches once their
      replacements are tested.
- [ ] Modernize incrementally, test-first, with no big-bang rewrite; measure the
      change and keep the public API/build stable while doing it.

Definition of done: the style rules are documented and enforced, new code has no raw
owning pointers, string ownership is coherent, warnings are clean under a strict
build, and large files/modules have clear seams that can be tested and changed
independently.

### CMake and build-system modernization

Current state: the CMake layer is functional and already exposes a `Dui` package and
`Dui::Dui` targets, but it still carries directory-scope settings, global variables,
large platform-specific functions, and custom dependency/download logic. These are
harder to reuse, test, and reason about than modern CMake target interfaces.

- [ ] Convert remaining directory-scope settings (`include_directories`,
      `add_definitions`, global flags) to target-based usage requirements
      (`target_*`, INTERFACE targets, generator expressions).
- [ ] Make the option surface explicit and documented: backend, examples mode,
      CEF/WebView2, install layout, sanitizers, and platform options.
- [ ] Expand and standardize `CMakePresets.json`: Debug/Release, Windows MSVC,
      macOS/Linux/FreeBSD, CEF on/off, and the three example modes. CI should use
      the same presets.
- [ ] Audit the declared CMake minimum and compatibility branches; verify Makefiles,
      Ninja (single- and multi-config), Xcode, and Visual Studio generators.
- [ ] Move cross-platform compile definitions, include roots, libraries, and warning
      flags behind targets instead of repeated platform conditionals.
- [ ] Make dependency acquisition (Skia, CEF, WebView2, and other vendored packages)
      explicit, pinned, cacheable, and reproducible offline where possible.
- [ ] Verify the installed package with automated consumers: `find_package(Dui)`,
      `Dui::Dui`/`Dui::App`/`Dui::Skia`, relocatable paths, and component/export
      correctness.
- [ ] Add CMake linting/formatting and tests for generated/configure-time
      dependencies so a stale generated file cannot be silently reused.

Definition of done: all supported platforms configure through a small documented
preset set; options are target properties instead of global state; the build is
reproducible/cacheable; and installed consumers build through the public `Dui`
package without internal paths.

## P0 — Accessibility

Current state: there is no general accessibility layer. Keyboard focus support exists
for some controls, and CEF has its own browser accessibility handler, but Dui does not
expose its controls as accessible objects to the OS.

- [ ] Design a platform-neutral accessible-object model (role, name, description,
      value, states, actions, parent/children, bounds).
- [ ] Implement a Windows bridge (UI Automation or MSAA/IAccessible2).
- [ ] Implement a macOS `NSAccessibility` bridge.
- [ ] Implement an AT-SPI bridge for Linux/FreeBSD.
- [ ] Expose focus changes, selection changes, value changes, and window activation
      events to assistive technology.
- [ ] Audit keyboard navigation: focus order, arrow-key behavior, shortcuts, visible
      focus indicators, and activation without a mouse.
- [ ] Test with real screen readers and accessibility inspectors, not only with
      hand-written mocks.
- [ ] Add high-contrast theme support and verify font scaling and reduced-motion
      behavior.

Definition of done: a screen reader can identify every standard control by role and
name, move focus through a window, read its state, and activate its primary action.

## P0 — Native platform parity

Current state: the feature matrix depends on the platform and the backend.

- [ ] **Windows**: run a complete build, example launch, and interaction smoke test
      after the latest port; verify RichEdit2 drag/drop, DPI, IME, and native window
      behavior.
- [ ] **X11**: replace placeholder implementations in `src/Core/X11Platform.cpp`
      (clipboard, file dialogs, tooltips, system utilities, DPI-related behavior) with
      real implementations or clearly report unsupported operations.
- [ ] **Wayland/macOS/FreeBSD**: verify clipboard, file dialogs, drag and drop, tooltips,
      monitor/DPI handling, and window positioning on each backend.
- [ ] **macOS**: connect automatic system light/dark appearance detection and change
      notifications; currently the light and dark color themes must be selected
      explicitly.
- [ ] **macOS/Linux/FreeBSD**: provide system notification implementations. Only the
      Windows implementation exists today.
- [ ] Add a supported feature matrix to the docs and mark platform-specific limits
      next to each capability.

Definition of done: a documented feature matrix is verified by tests or manual
checklists on every supported platform; "not implemented" is explicit rather than
silently returning false.

## P0 — Text, IME, and rich-text quality

Current state: basic multilingual strings and IME paths exist, but the full text stack
has not been validated to the level expected from a mature UI toolkit.

- [ ] Integrate and verify full text shaping (HarfBuzz/SkShaper or equivalent):
      complex scripts, ligatures, combining marks, and font fallback.
- [ ] Add bidirectional text and RTL layout support with selection and cursor tests.
- [ ] Verify IME composition, candidate windows, dead keys, and Unicode input on
      Windows, macOS, Wayland, and X11.
- [ ] Define a RichEdit/RichEdit2 feature matrix: undo/redo, selection, clipboard,
      drag/drop, IME, tables, images, links, search, and accessibility.
- [ ] Add text-layout and editing regression tests with non-Latin and RTL samples.

Definition of done: common Latin, CJK, Arabic/Hebrew, combining-character, and IME
samples render and edit correctly on the supported backends.

## P0 — Testing completeness

Current state: CTest has 11 tests, mostly core and behaviour tests. CI exists for
macOS, Linux (X11 and Wayland), Windows, and a macOS ASan/UBSan job, but it builds the
library and tests with CEF disabled; it does not build or launch examples and does not
cover FreeBSD. Recent manual testing found a missing macOS renderer branch and a
lost memory-resource image branch even while CTest passed.

- [ ] Define a test plan by layer: unit, resource, layout, widget interaction, window
      lifecycle, rendering, platform integration, and performance.
- [ ] Add resource tests for local and embedded-memory archives, theme lookup,
      missing/corrupt files, and image decoding (PNG/JPEG/WebP/SVG in particular).
- [ ] Add regression tests for every recently found class of bug: memory-resource
      image loading, native window-renderer creation, layout sizing, and theme
      switching.
- [ ] Add launch-and-first-frame smoke tests for `hello`, `hello_gen`, `hello_code`,
      and `controls` on each platform.
- [ ] Add screenshot/golden-image tests for representative layouts, control states
      (normal/hover/pressed/disabled), themes, DPI scales, and light/dark colors.
- [ ] Add tests for window lifecycle, modal/multi-window behavior, focus, keyboard
      navigation, timers, event dispatch, drag/drop, clipboard, and IME paths.
- [ ] Add stress and robustness tests: large virtual lists, many controls, long text,
      image decode limits, repeated create/destroy, leak checks, and fuzzing for XML,
      image, and resource-archive parsers.
- [ ] Measure coverage and set a baseline that does not regress; require tests for
      new code and a regression test for every bug fix.
- [ ] Expand CI: add FreeBSD/PolluxOS, build and launch examples, add golden-image
      checks, compile-check CEFControl where practical, and add sanitizers on more
      platforms.
- [ ] Add automated install-package consumer tests and a policy for explicitly
      listing hardware-dependent checks that remain manual.

Definition of done: every supported backend has an automated window smoke test;
rendering, input, resource, and lifecycle regressions are caught before a merge;
coverage and flaky-test status are tracked; and a failed CTest run means a real
user-visible problem, not just a missing platform path.

## P1 — Cross-platform GPU rendering

Current state: the non-Windows window path forces CPU/raster rendering. The native
macOS renderer and its GL/Metal contexts exist, but are not the general production
path.

- [ ] Make GL/Metal a supported, tested backend per platform, with automatic fallback
      to raster.
- [ ] Verify animation smoothness, large-window redraw, and high-refresh displays.
- [ ] Benchmark CPU and GPU paths and document memory usage.
- [ ] Add rendering-backend tests for resize, DPI change, and shadow composition.

Definition of done: GPU rendering is selectable and verified on at least Windows and
macOS, with a reliable raster fallback and documented performance limits.

## P1 — API/ABI lifecycle and releases

- [ ] Publish a stable release process with semantic versions, tags, and changelogs.
- [ ] Define the supported compiler/OS/CMake versions and the compatibility policy.
- [ ] Introduce deprecation annotations and migration notes for renamed targets/APIs.
- [ ] Document ABI expectations for the shared/static library and for C++20 builds.
- [ ] Maintain versioned documentation and upgrade guides.

Definition of done: downstream users can pick a version, know what will not break,
and follow a documented migration path to the next one.

## P1 — Tooling and distribution

- [ ] Provide a visual UI inspector/designer with property editing and theme preview;
      the existing XML preview and XML-to-code tools are the foundation.
- [ ] Add theme/resource authoring tools and clearer validation errors.
- [ ] Add vcpkg/Conan/system-package recipes or document the supported integration
      points.
- [ ] Decide how CEF runtime/framework files are installed and packaged.
- [ ] Publish examples and the install package as part of a release artifact.

Definition of done: a new user can build a small app, iterate on its UI, package it, and
distribute it without reading library internals.

## P2 — Additional desktop capabilities

- [ ] Touch, trackpad gestures, pinch zoom, and inertial scrolling across platforms.
- [ ] Consistent system notifications, tray icons, and global-shortcut behavior.
- [ ] Printing and PDF/image export.
- [ ] Multi-monitor placement and per-monitor DPI verification.
- [ ] Native text-to-speech and accessibility tooling hooks (after the accessibility
      foundation).
- [ ] More native platform integration and optional platform-specific controls.

## Suggested execution order

1. Establish testing completeness first: resource/image regressions, GUI smoke and
   golden images, full CI coverage (including FreeBSD and examples), and a coverage
   baseline.
2. Start code and CMake modernization in parallel: style guide, strict warnings,
   ownership and string/encoding rules, target-based build configuration, smaller
   modules, and removal of dead stubs. Every step is protected by the tests from
   step 1.
3. Build the accessibility foundation and start with the current primary platform.
4. Close the X11 stubs, macOS appearance detection, and cross-platform notification
   gaps.
5. Validate and extend the text/IME stack.
6. Make a GPU backend a supported per-platform option.
7. Add release discipline, designer tooling, and package distribution.

Keep `Progress.md` for completed work and this file for prioritised, still-open work.

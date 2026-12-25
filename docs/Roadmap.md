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
| P0 | Accessibility | Required for screen readers, keyboard-only use, and regulated products |
| P0 | Native platform parity | Features that exist on one OS must work or fail clearly on the others |
| P0 | Text, IME, and rich text | Correct input and display for all languages, not just translated strings |
| P0 | GUI verification and CI coverage | Library unit tests alone do not catch rendering and window regressions |
| P1 | Cross-platform GPU rendering | Performance and animation parity with modern toolkits |
| P1 | API/ABI lifecycle and releases | Safe adoption, upgrades, and long-term maintenance |
| P1 | Tooling and distribution | Do not require users to edit XML and CMake by hand |
| P2 | Additional desktop capabilities | Touch, printing, notifications, and other product features |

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

## P0 — GUI verification and CI coverage

Current state: CTest has 11 tests, mostly core and behaviour tests. CI exists for
macOS, Linux (X11 and Wayland), Windows, and a macOS ASan/UBSan job, but it builds the
library and tests with CEF disabled; it does not build or launch examples and does not
cover FreeBSD. Recent manual testing found a missing macOS renderer branch and a
lost memory-resource image branch even while CTest passed.

- [ ] Add a launch-and-first-frame smoke test for `hello`, `hello_gen`, `hello_code`,
      and `controls` on each platform.
- [ ] Add screenshot/golden-image regression tests for representative layouts,
      themes, DPI scales, and light/dark colors.
- [ ] Add memory-resource image-loading tests (including button styles) and native
      window-renderer creation tests.
- [ ] Add more interaction, layout, timer, focus, and input tests.
- [ ] Add FreeBSD/PolluxOS to CI.
- [ ] Compile-check CEFControl in CI without requiring a full CEF runtime download
      where possible.
- [ ] Add install-package consumer tests and automated package smoke tests.
- [ ] Add sanitizers for more platforms/backends (at least Windows/Linux where
      practical).

Definition of done: a clean checkout can be built and a small set of real windows
launched, rendered, and inspected automatically before a change is accepted.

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

1. Add GUI smoke/golden tests and FreeBSD/CEF CI coverage so regressions become visible.
2. Build the accessibility foundation and start with the current primary platform.
3. Close the X11 stubs, macOS appearance detection, and cross-platform notification
   gaps.
4. Validate and extend the text/IME stack.
5. Make a GPU backend a supported per-platform option.
6. Add release discipline, designer tooling, and package distribution.

Keep `Progress.md` for completed work and this file for prioritised, still-open work.

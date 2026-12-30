# CMake and Build Standard

Normative rules for the CMake build, presets, options, dependencies and install
package. The build requirements and option declarations in `CMakeLists.txt`,
`cmake/` and `CMakePresets.json` remain the implementation source of truth; this
document defines how changes to them are designed and reviewed.

## Current build contract

- **CMake floor:** 4.0 (`cmake_minimum_required(VERSION 4.0)` in the top-level,
  library and test CMake files). CI pins one Linux leg to CMake 4.0.0 to exercise
  the declared floor; do not introduce APIs newer than the floor.
- **Language:** C++20 with compiler extensions disabled by default
  (`CMAKE_CXX_EXTENSIONS OFF` in `cmake/dui_common.cmake`). Targets export
  `cxx_std_20` to consumers.
- **Presets:** `CMakePresets.json` (schema 6) defines Debug, Release, sanitizer,
  CEF, MVVM and example-mode presets under `build-presets/<preset>`. CI uses the
  same presets. Use targeted builds rather than the default `all` target for
  routine work.
- **Entry points:** top-level builds include the library (`src/`), tests
  (`tests/`), install package rules (`cmake/dui_install.cmake`), third-party
  targets and examples (`examples/`). Examples also support standalone
  configuration where documented.
- **Public targets:** `Dui::Dui`, `Dui::DuiEntry`, `Dui::Skia` and `Dui::App`
  (`dui_finalize_app(<target>)` for per-target application wiring). The install
  package must support `find_package(Dui CONFIG REQUIRED)` for an independent
  consumer.
- **Dependencies:** Skia is fetched from a pinned upstream commit plus the patch
  set in `third_party/skia-patches/` and built with gn/ninja; CEF is fetched from
  a pinned distribution when enabled. Pins live in `cmake/dui_deps.cmake`.
  Run-on-Linux/FreeBSD native windowing is selected by `DUI_ENABLE_WAYLAND`
  (X11 otherwise); FreeBSD/PolluxOS have explicit options in
  `cmake/dui_common.cmake`.
- **Install surface:** public headers under `include/dui/`, libraries, vendored
  headers, resources and CMake package files are installed by
  `dui_install_package()`. Consumers must not need internal source paths.
- **Current gaps:** legacy directory-scope usage has been removed and every project
  `option()` is checked against `docs/Build.md` by `scripts/ci/check_cmake.py`;
  clang-tidy/formatting enforcement, fuller preset/generator verification and
  release automation are still roadmap items, not capabilities to assume.

The maintainer-oriented `cmake/README.md` describes module implementation details
and includes historical snippets; if it disagrees with the CMake files, the CMake
files and this standard win.

## Rules for changes

- **Target-based configuration:** place compile definitions, include roots,
  libraries, compile/link options and usage requirements on the target that owns
  them (`target_compile_definitions`, `target_include_directories`,
  `target_link_libraries`, `target_compile_options`, `target_link_options`).
  Prefer `PRIVATE`/`PUBLIC`/`INTERFACE` precision over directory-scope commands
  such as `include_directories`, `add_definitions`, `link_directories` and global
  flag variables. Do not add new directory-scope settings.
- **Interface targets for contracts:** when usage requirements are shared by
  applications or consumers, express them with an `INTERFACE` target (for example
  `Dui::App`), and keep parts that cannot travel in an interface (output
  directory, post-build staging, macOS bundle assembly) in a documented function.
- **Explicit sources:** list source and header files explicitly. Do not add new
  directory globs; `file(GLOB ... CONFIGURE_DEPENDS)` is only used where a
  non-native compatibility path already requires it and must be called out in
  review. Generated files belong in the build tree, never the source tree.
- **Options:** every option has a clear name, default, description and documented
  effect. Keep defaults suitable for the base library; optional integrations
  (CEF, WebView2, binding, examples) must be possible to disable. Document new or
  changed options in the relevant user/developer documentation and, when the
  option affects the install/package contract, in [docs/Versioning.md](../Versioning.md).
- **Platform and configuration logic:** use generator expressions and existing
  platform detection variables instead of repeating `if(WIN32)` blocks across
  targets. Keep platform choices in the platform-specific `cmake/dui_*_<platform>.cmake`
  files. Do not hardcode machine paths, absolute toolchain paths or private
  developer configuration.
- **Build types:** support single-config and multi-config generators. Preserve
  Debug assertions, Release optimization and MSVC runtime matching between dui and
  Skia. Never ship sanitized or Debug artifacts as release packages.
- **Dependencies:** update pinned versions in one place, with source, exact
  revision, integrity evidence, license, patch set and rationale. Keep
  `third_party/downloads/` as the download cache and preserve offline/reproducible
  builds where supported. Follow [SECURITY.md](../../SECURITY.md).
- **Presets and CI alignment:** CI jobs should invoke project presets rather than
  reimplementing command lines. Keep CI's CMake floor leg, platform/backend matrix,
  sanitizer configuration and cache keys derived from the pinned dependency values.
  Changes to cache keys must not restore incompatible Skia/CEF artifacts.
- **Install-package verification:** a change to targets, headers, resources,
  exported dependencies or CMake package files requires verifying the installed
  package with an independent consumer project, including `Dui::Dui` and, where
  applicable, `Dui::DuiEntry`, `Dui::Skia` and `Dui::App`.
- **Documentation:** changes to options, presets, dependency requirements or
  install layout must update the authoritative docs in the same change. Follow
  [docs/Documentation.md](../Documentation.md).

## Formatting and review

- Use four-space indentation and lowercase CMake command names consistently with
  the surrounding files; follow `.editorconfig`.
- Keep comments focused on why a configuration exists and what constraint it
  protects. Do not leave commented-out build logic as documentation.
- Avoid `message(WARNING)` for expected user choices; fail early with
  `message(FATAL_ERROR)` for invalid combinations (for example mutually exclusive
  options) and include the offending value.
- Review build changes for: CMake 4.0 compatibility, all supported generators and
  platforms, Debug/Release/sanitizer configurations, optional-module off builds,
  install-package consumer behavior and cache correctness.

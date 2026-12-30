# Build and Quick Start

dui builds with **CMake 4.0 or newer** and requires a **C++20** compiler. The
top-level build manages the library, tests, install package and examples; Skia is
downloaded from a pinned upstream commit and built with gn/ninja at build time.
CEF is downloaded on first configure only when enabled; WebView2 support is
Windows-only.

Build rules and option conventions are defined in
[docs/standards/CMake.md](standards/CMake.md). This page covers prerequisites and
the current commands. CI status and the planned matrix are in
[docs/CiCd.md](CiCd.md).

## Prerequisites

Common:

- CMake 4.0+ (the runners ship older CMake; install a current one from Kitware)
- C++20 compiler: Visual Studio 2022/2026, LLVM/Clang, GCC or MinGW-w64 as
  supported on the host
- Python 3 (used by configure/build tooling), Ninja, `git` or `patch` (Skia
  patches are applied with one of them), `unzip`/`bzip2` as needed for archives
- A host with a supported desktop/graphics stack for GUI examples and tests

Platform notes:

- **Windows:** MSVC with the Windows 11 SDK is recommended for CEF builds; the
  Windows 10 SDK is acceptable without CEF. MinGW-w64 is also supported (CEF is
  disabled for MinGW). The MSVC
  runtime is static (`/MT`/`/MTd`) by default; `-DDUI_MD=ON` selects dynamic
  `/MD`/`/MDd`, and Skia must use the matching runtime.
- **Linux:** install on Debian/Ubuntu-derived distributions:

  ```bash
  sudo apt-get install -y ninja-build unzip bzip2 pkg-config \
    libfontconfig-dev libfreetype-dev libgl1-mesa-dev \
    libx11-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev \
    libwayland-dev wayland-protocols libxkbcommon-dev \
    libegl1-mesa-dev libgles2-mesa-dev libdbus-1-dev libibus-1.0-dev
  ```

  Other distributions use their equivalent X11/Wayland/Fontconfig/Freetype/GL/DBus
  packages. The desktop session normally selects Wayland or X11; override with
  `-DDUI_ENABLE_WAYLAND=ON|OFF`. When no session is available, Linux falls back
  to X11 and FreeBSD falls back to Wayland.
- **macOS:** install the Xcode command-line tools, Homebrew `cmake`, `ninja` and
  `bmake`. The Makefile generators require bmake via
  `cmake/dui_build_program.cmake`. The CEF examples default to OFF on macOS
  because bmake cannot handle the space in CEF helper bundle names; build them
  explicitly with `-DDUI_BUILD_CEF_EXAMPLES=ON` and `-G Ninja` (recommended) or
  `-DCMAKE_MAKE_PROGRAM=/usr/bin/make`.
- **FreeBSD/PolluxOS:** bmake is part of the base system; use the native X11 or
  Wayland dependencies. PolluxOS targets opt in with `-DDUI_OS_POLLUXOS=ON`
  (see the option description in `cmake/dui_common.cmake`).
- **Skia tooling:** CMake uses a system `gn` when available; otherwise it fetches
  a pinned `gn` or falls back to building it. Keep `third_party/skia/bin` on
  `PATH` if the build needs the gn binary during generation (the CI workflow
  documents its own setup).

## Configure and build

Use presets from `CMakePresets.json`; outputs go under `build-presets/<preset>`.
In-source builds are rejected.

```bash
# Debug library and tests without optional browser downloads
cmake --preset debug \
  -DDUI_ENABLE_CEF=OFF \
  -DDUI_BUILD_CEF_EXAMPLES=OFF \
  -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF
cmake --build --preset debug --target dui dui_core_tests dui_behaviour_tests
ctest --test-dir build-presets/debug --output-on-failure --no-tests=error
```

Available configure presets: `release`, `debug`, `sanitize` (Debug + ASan/UBSan),
`cef` (Release + CEF), `mvvm` (Release + data binding), `xml`, `gen`, `code`
(example-mode subsets). The default `base` sets `DUI_BUILD_TESTS=ON`,
`DUI_EXAMPLES_MODE=ALL` and `DUI_ENABLE_MVVM=OFF`.

For a manual configure outside presets:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
  -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF
cmake --build build          # build everything
cmake --build build --target dui   # or a specific target
```

Multi-config generators (Visual Studio, Xcode, Ninja Multi-Config) select the
configuration at build time with `--config Release|Debug`.

## Main options

| Option | Default | Purpose |
| --- | --- | --- |
| `DUI_BUILD_TESTS` | `ON` | Build `tests/` and register CTest entries |
| `DUI_BUILD_EXAMPLES` | `ON` | Configure and build example programs |
| `DUI_EXAMPLES_MODE` | `ALL` | Examples to configure: `ALL`, `XML`, `GEN` or `CODE` |
| `DUI_ENABLE_CEF` | `OFF` | Enable CEF browser integration (downloads pinned CEF when missing) |
| `DUI_CEF_109` | `OFF` | Use the CEF 109 Windows 7-compatible branch where applicable |
| `DUI_BUILD_CEF_EXAMPLES` | `ON` (`OFF` on macOS) | Build the CEF examples (large download when CEF is enabled) |
| `DUI_BUILD_WEBVIEW2_EXAMPLES` | `ON` | Build Windows WebView2 examples |
| `DUI_ENABLE_WAYLAND` | session-dependent | Select Wayland instead of X11 on Linux/FreeBSD |
| `DUI_OS_POLLUXOS` | `OFF` | Target the PolluxOS FreeBSD desktop conventions |
| `DUI_POLLUXOS_SELF_DRAWN_CAPTION` | `OFF` | Draw the compositor-style caption inside the window on PolluxOS |
| `DUI_ENABLE_MVVM` | `OFF` | Compile the optional data-binding module (`docs/Binding.md`) |
| `DUI_BUILD_MVVM_EXAMPLES` | `ON` | Build MVVM examples when the module is enabled |
| `DUI_ENABLE_SANITIZERS` | `OFF` | Instrument `dui` and consumers with ASan/UBSan (development/CI only) |
| `DUI_RUN_GUI_TESTS` | `OFF` | Build optional native GUI window tests |
| `DUI_BUILD_BENCHMARKS` | `OFF` | Build the `dui_benchmarks` JSON benchmark executable |
| `DUI_BUILD_FUZZERS` | `OFF` | Build the deterministic parser mutation driver `dui_fuzz_parsers` |
| `DUI_RUN_GOLDEN_TESTS` | `OFF` | Build offscreen golden-image regression tests (`dui_golden_tests`) |
| `DUI_LOG` | `OFF` | Enable verbose debug logging |
| `DUI_MD` | `OFF` | Select MSVC dynamic runtime (`/MD`/`/MDd`) instead of `/MT`/`/MTd` |
| `DUI_MINGW_STATIC` | `ON` | Static linking for MinGW builds |
| `DUI_BUILD_SKIA_FROM_SOURCE` | `ON` | Build Skia with gn/ninja instead of using a prebuilt tree |
| `DUI_SKIA_LIB_SUBPATH` | `OFF` | Accepted for backward compatibility; Skia library paths follow the build type |
| `DUI_WEBVIEW2_EXE` | `OFF` | Windows-only marker for the WebView2 executable variant |
| `OPTION_USE_ARC` | `ON` | Build the macOS CEF helper with Objective-C ARC |

Option declarations and platform-specific behavior live in `cmake/dui_common.cmake`
and `cmake/dui_cef_macos.cmake`; if this summary disagrees, the CMake files win.
`scripts/ci/check_cmake.py` enforces that project CMake files avoid
directory-scope commands and that every `option()` is documented in this table.

## Sanitizers and debug checks

`DUI_ENABLE_SANITIZERS=ON` adds AddressSanitizer and UndefinedBehaviorSanitizer
to the `dui` target as PUBLIC compile/link options so tests and examples inherit
them. On MSVC only address sanitization is available (`/fsanitize=address`); use
clang-cl for both. On Linux, Skia's GN sanitizer configuration adds
Clang-specific flags and `-stdlib=libc++`, so use Clang and libc++ for the
sanitizer build and install the matching Clang sanitizer runtime. Skia is built
with matching sanitization by the `sanitize` preset. Never install or ship a
sanitized or Debug package. See [CMakePresets.json](../CMakePresets.json) for the
matching test preset and environment variables (macOS has no LeakSanitizer in
the ASan runtime; Linux enables leak detection by default).

## Tests and examples

Build and run only the targets needed for the change:

```bash
cmake --build --preset debug --target dui dui_core_tests dui_behaviour_tests
ctest --test-dir build-presets/debug --output-on-failure --no-tests=error
```

`dui_gui_tests` is built only with `-DDUI_RUN_GUI_TESTS=ON` and requires a desktop
session. Tests, coverage expectations and evidence rules are defined in
[docs/Testing.md](Testing.md).

Examples are in `examples/`; each example has XML, generated-code and pure-code
variants where documented in [docs/ThreeModes.md](ThreeModes.md). Compiled
example programs and the staged resource copy are written under the build tree
(`bin/`); always edit source resources under `resources/`, never staged copies.

## Install package

```bash
cmake --build build --target dui_entry
cmake --install build --prefix /path/to/dui-install
```

Consumers use `find_package(Dui CONFIG REQUIRED)` and link `Dui::Dui` (or
`Dui::DuiEntry`, `Dui::Skia`, `Dui::App` with `dui_finalize_app`). The installed
package carries public headers, libraries, resources, vendored headers, licenses
under `share/dui/licenses` and CMake configuration;
`scripts/ci/package_sdk.py` adds `manifest.json`, `SHA256SUMS` and an optional
`.tar.gz` release archive. Release/package rules are in
[docs/Versioning.md](Versioning.md).

## Continuous integration

`.github/workflows/ci.yml` runs on tag pushes, published GitHub releases
and manual dispatch. It runs repository hygiene checks, builds
the library, `dui_entry` and tests on macOS, Linux (X11 with CMake 4.0.0 and
Wayland with a current CMake), Windows and FreeBSD 15.2 QEMU VMs (X11 and Wayland),
verifies the installed package with an independent consumer, runs sanitizer
jobs on macOS (ASan/UBSan) and Linux X11/Wayland (ASan/UBSan/LSan) and offers
manual line coverage on Linux.
CEF/WebView2 are off and examples are configured but not built. PolluxOS is not
executed in CI until a released VM image exists. See [docs/CiCd.md](CiCd.md) for
current limitations and the planned gate matrix.

# Dui

**Dui** is a cross-platform C++ UI library (Windows/Linux/macOS/FreeBSD), rendered with **Skia**, supporting three UI development modes — pure C++ code, XML, and XML-to-code generation. It supports CPU/GPU rendering, DPI awareness, window shadows, multi-language, CEF/WebView2 integration, and more.

Compared with upstream, the project structure has been reorganized:

- **Source layout**: library sources in `src/`, public headers in `include/dui/`
- **Vendored dependencies**: Skia is built automatically and the CEF binary distribution is downloaded automatically
- **CMake-based builds**: top-level CMake management (`cmake -S . -B build`), one-click scripts for each platform, and the Windows Visual Studio solutions
- **Three development modes**: every example is available in three variants — pure C++ code, XML layout, and XML-to-code generation

![GitHub](https://img.shields.io/badge/license-MIT-green.svg)

## Three UI Development Modes

Dui supports three ways to build a UI; every example provides all three variants (`examples/<name>_code`, `examples/<name>`, `examples/<name>_gen`):

1. **Pure code mode** (`*_code`) — the UI is built entirely in C++ (`new ui::Xxx` + `SetAttribute` + `AddItem`), with no XML involved.
2. **XML mode** — the UI is edited in source XML (`resources/themes/<theme>/<skin>/<file>.xml`), synchronized to `bin/resources/` at configure time, and parsed at runtime; the classic workflow.
3. **XML-to-code generation mode** (`*_gen`) — the XML is converted into pure C++ code at build time (`generated_ui.inc`), so the final program has no layout-XML parsing while the XML remains the design-time format.

See [docs/ThreeModes.md](docs/ThreeModes.md) for details.

## Features

 - **XML-driven layout**: UI structure is defined in XML, fully separating layout from business logic; no C++ changes needed to adjust control position, size, or style.
 - **Rich control system**: buttons, labels, list views (including virtual lists), tree controls, sliders, range sliders, progress bars, switches, badges, menus, color pickers, property grids, tabs, rich text, tag input, auto-complete and search boxes, spin boxes, calendars, charts, marquees, timelines, steppers, status bars, tool bars, navigation views, and more; custom controls are supported.
- **Layout containers**: Box/VBox/HBox, flow and tile layouts, scroll containers, list containers, virtual lists, grid layouts, and the collapsible `Panel` container with accordion groups.
- **List control upgrades**: report-view cell editing (text, number, date, drop-down candidate editors), cell selection, frozen columns, per-cell refresh, sortable columns, progress/rich-text cells, and skeleton loading placeholders.
- **Styled dialogs**: a custom-drawn message box (`ui::MessageBoxWnd`) and toast notifications (`ui::ToastWnd`), both skinnable through theme XML.
- **Context menus in one call**: `Control::AttachPopupMenu` binds a right-click menu (with dynamic adjustment) to any control.
 - **Efficient rendering**: Skia rendering engine, windowless control drawing, CPU or GPU backends.
 - **Event-driven**: message-mechanism-based event handling; event responses can also be configured directly in XML.
 - **Multiple image formats**: SVG/PNG/GIF/JPG/BMP/APNG/WEBP/ICO, plus GIF/APNG/WEBP/Lottie/PAG animations.
 - **Multi-language & dynamic skinning**: runtime language switching; XML-defined skins.
 - **Window shadows**: selectable self-drawn shadows, or the **OS-provided shadow** (Windows DWM / macOS NSWindow) with Win11-style rounded corners (Windows).
 - **DPI awareness**: four modes (Unaware / SystemAware / PerMonitorAware / PerMonitorAware_V2), independent DPI settings (Windows only).
 - **CEF control**: libcef 109 (Windows 7), libcef 142 (Windows 10+/Linux/macOS), and the system `www/cef` port on FreeBSD.
 - **WebView2 control** (Windows only); native X11/Wayland window and input backends on Linux/FreeBSD.

## Directory Structure
| Directory     | Description |
| :---          | :--- |
| src / include | Library source code / public header files |
| examples      | Example programs (each with `_code` / `_gen` variants; see the three development modes) |
| bin           | Build output: example programs |
| resources     | Theme resources: `fonts/`, `lang/`, `themes/` |
| cmake         | Common CMake configuration |
| msvc          | Windows VC project property sheets |
| scripts       | Build scripts and Visual Studio solutions |
| third_party   | Vendored third-party libraries (built/downloaded automatically) |
| docs          | Project documentation |
| licenses      | License files of the project and its dependencies |

* **Resources editing**: `bin/resources/` is a generated copy — always edit resource files (XML layouts, images, fonts) in the repo-root `resources/` directory. Changes take effect after reconfiguring (or re-copying); anything edited directly under `bin/` is overwritten at the next configure.

## Quick Start

The Skia sources are downloaded and extracted automatically at configure time, so no manual fetching is needed. The `cef`/`CefBrowser`/`WebView2`/`WebView2Browser` examples are included by default in the `ALL`/`XML` example modes (except on macOS, where the CEF examples default to OFF) and download large binary distributions at configure time (CEF ≈ 200 MB). To build without them (no CEF/WebView2 download):

```
# Build everything except the CEF and WebView2 examples
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF
cmake --build build
```

(The `GEN`/`CODE` example modes, `-DDUI_EXAMPLES_MODE=GEN|CODE`, never include the CEF/WebView2 examples.)

On macOS and FreeBSD the make generators run on **bmake**. On macOS the CEF examples default to OFF because bmake cannot handle the space in CEF helper bundle names; enable them with `-DDUI_BUILD_CEF_EXAMPLES=ON` and configure with `-G Ninja` (recommended) or `-DCMAKE_MAKE_PROGRAM=/usr/bin/make`. On FreeBSD the CEF examples build with bmake as well; CEF comes from the `www/cef` package there. Ninja is supported on all platforms and is used internally to build Skia. Details: [docs/Build.md](docs/Build.md).

```
# Release build (single-config generators: Makefiles/Ninja on Linux/macOS/FreeBSD)
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

# Debug build
cmake -S . -B build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build_debug
```

On multi-config generators the build type is selected at build time with `--config` instead:

```
# macOS / Linux / FreeBSD (Ninja Multi-Config generator)
cmake -S . -B build -G "Ninja Multi-Config"
cmake --build build --config Release
cmake --build build --config Debug
```

```
# Windows (Visual Studio generator)
cmake -S . -B build
cmake --build build --config Release
cmake --build build --config Debug
```

Run the project tests and install the library for use by another CMake project:

```
ctest --test-dir build --output-on-failure
cmake --build build --target dui_entry
cmake --install build --prefix /path/to/dui-install
```

Installed consumers can use `find_package(Dui CONFIG REQUIRED)` and link against
`Dui::Dui` or `Dui::DuiEntry`.

The repository name remains lowercase `dui`; the CMake package is `Dui` and imported
CMake targets use the capitalized `Dui::` namespace.

The compiled example programs are written to the build tree's `bin/` directory. Platform prerequisites and detailed build steps: [docs/Build.md](docs/Build.md).

## Documentation
- [Build and Quick Start](docs/Build.md) · [Example Programs](docs/Examples.md)
- [Maturity roadmap](docs/Roadmap.md) · [Platform support matrix](docs/PlatformSupport.md)
- [Global styles](docs/Global.md) · [Window](docs/Window.md) · [Box](docs/Box.md) · [Control](docs/Control.md) · [Menu](docs/Menu.md)
- [Events](docs/Events.md) · [XML node names](docs/XmlNode.md) · [XML inline events](docs/XmlEvents.md)
- [Data binding](docs/Binding.md) — optional module; makes MVVM possible, works with a plain MVC-style model too
- [CEF control](docs/CEF.md)
- [Third-party libraries & licenses](docs/ThirdParty.md)
- [History: modifications vs. NIM_Duilib_Framework](docs/History.md)
- [Class reference](docs/Summary.md)

## Contributing and governance
- [Contributing guide](CONTRIBUTING.md) · [Security policy](SECURITY.md) · [Changelog](CHANGELOG.md)
- [AI-agent guide](AGENTS.md) · [C++ standard](docs/standards/Cpp.md) · [CMake standard](docs/standards/CMake.md)
- [Testing](docs/Testing.md) · [Performance](docs/Performance.md) · [CI/CD](docs/CiCd.md) · [Versioning and releases](docs/Versioning.md) · [Documentation governance](docs/Documentation.md)

## Requirements
- **C++20**: Visual Studio 2022/2026, LLVM, MinGW-w64, gcc/g++, clang/clang++
- **Platforms**: Windows 7+, Linux (OpenEuler, OpenKylin, UbuntuKylin, UOS, Ubuntu, Debian, Fedora, OpenSuse, ...), macOS 12+, FreeBSD

## Related Links
1. Upstream project: [nim_duilib](https://github.com/rhett-lee/nim_duilib) — the project Dui is forked from and periodically synchronized with
2. NIM_Duilib_Framework: [NIM_Duilib_Framework](https://github.com/netease-im/NIM_Duilib_Framework/)
3. Original project: [duilib](https://github.com/duilib/duilib)

## Upstream Baseline
The current upstream baseline is
[d93c1a97](https://github.com/rhett-lee/nim_duilib/commit/d93c1a972ec9e840135734934c5ff4d98c201321)
(2026-12-13) of [nim_duilib](https://github.com/rhett-lee/nim_duilib). This is a
synchronization reference, not a description of the current tree: Dui has been
substantially reworked and no longer uses the upstream source layout. The source tree,
CMake build, platform backends, controls, theme support, and implementation have all
diverged. See [docs/Roadmap.md](docs/Roadmap.md) for current work and
[docs/archive/Progress.md](docs/archive/Progress.md) for the historical porting record.

## License

Dui is licensed under the MIT License. The full license text is in [LICENSE](LICENSE).

Third-party components are covered by their own license files in the `licenses/`
directory; see [docs/ThirdParty.md](docs/ThirdParty.md) for details.

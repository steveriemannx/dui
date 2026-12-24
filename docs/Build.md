# Build Process

For the list of build scripts, solution files and their usage, see [scripts/build.md](../scripts/build.md).
The CEF module setup is documented separately in [docs/CEF.md](CEF.md).

## A. Build Process (Windows platform)
### I. Prerequisites: Install the required software
1. Install python3 (the Python major version must be 3; it needs to be added to the Path environment variable)    
(1) First install python3    
(2) In the directory where `python.exe` is located, copy `python.exe` and rename the copy to `python3.exe`: so that `python3.exe` is accessible from the command line   
(3) Verify from the command line: `> python3.exe --version` displays the Python version number     
2. Install Git For Windows: version 2.44 (other versions work too); git needs to be added to the Path environment variable so that `git.exe` is accessible from the command line. (The build also uses git or `patch` — both ship with Git for Windows — to apply dui's Skia patches, `third_party/skia-patches/`, so git has to be on Path even if you never invoke it yourself.)    
3. Install Visual Studio; during installation, be sure to also select the correct Windows SDK version   
   It is recommended to install the Windows 11 SDK, because the CEF module depends on the Windows 11 SDK; the Windows 10 SDK will cause CEF-related modules to fail to compile;    
   If you don't use CEF, the Windows 10 SDK is fine
4. Install LLVM: 21.1.4 Win64 version (other versions work too)    
(1) Install directory: `C:\LLVM`    
(2) Note: if installed in another directory, the install directory must not contain spaces, or the build will hit problems.

### II. Automated build with a script (recommended)
The script automatically handles downloading and building the relevant source code.    
Choose a working directory (note: the path must not contain spaces, or the build script will fail), create a script `build.bat`, copy the script below into it, and save the file.    
* For Visual Studio 2022/2026, the script content is as follows:    
```
REM For Visual Studio 2022/2026
echo OFF
set retry_delay=10

:retry_clone_dui
if not exist ".\dui\.git" (
    git clone https://github.com/steveriemannx/dui dui
) else (  
    git -C ./dui pull
)
if %errorlevel% neq 0 (
    timeout /t %retry_delay% >nul
    goto retry_clone_dui
)
if not exist ".\dui\.git" (
    echo clone dui failed!
    exit /b 1
)
.\dui\scripts\build_dui_all_in_one.bat
```
The script above builds with static runtime libraries (MT and MTd) by default. To use dynamic runtime libraries (MD and MDd), append the `/MD` parameter to the last line, changing it to:    
`.\dui\scripts\build_dui_all_in_one.bat /MD`    
Note 1: if dui is ultimately built as a DLL, the dynamic runtime libraries must be used.    
Note 2: if dui uses dynamic runtime libraries, the Skia library must also use dynamic runtime libraries; see the skia_compile library documentation for the build method.    
    
* Once the script file is ready, open a command prompt and run the script: 
```
.\build.bat
```
The compiled example programs are in the bin directory.

### IV. Top-level CMake examples, tests, and installation

The repository's top-level CMake build supports all three example development
modes. Use `DUI_EXAMPLES_MODE=ALL|XML|GEN|CODE`; `ALL` is the default. To avoid
large optional downloads while validating the native examples:

```bat
cmake -S . -B build -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF -DDUI_EXAMPLES_MODE=ALL
cmake --build build --target hello hello_gen hello_code --config Release
```

The default tests are enabled with `DUI_BUILD_TESTS=ON` and run through CTest:

```bat
cmake -S . -B build -DDUI_BUILD_TESTS=ON
cmake --build build --target dui_core_tests --config Release
ctest --test-dir build -C Release --output-on-failure
```

`DUI_ENABLE_SANITIZERS=ON` builds the library with AddressSanitizer and
UndefinedBehaviorSanitizer (development and CI only, never for release):

```bat
cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug -DDUI_ENABLE_SANITIZERS=ON
cmake --build build-asan --target dui_core_tests
ctest --test-dir build-asan --output-on-failure
```

The flags are added to the `dui` target as PUBLIC compile and link options, so
the tests and the examples are instrumented along with the library. On MSVC only
the address half exists (`/fsanitize=address`); the undefined-behavior half needs
clang-cl. Skia is built by its own gn/ninja rules and is not instrumented, so a
report that ends inside Skia means the bug is in the interaction rather than in
Skia itself. Do not install or ship a sanitized build: the flags are part of the
exported interface, and a sanitized `libdui.a` can only be linked by a sanitized
binary. `CMakePresets.json` ships matching `sanitize` configure/test presets.

The library install package exports `dui::dui` and `dui::dui_entry`:

```bat
cmake --install build --prefix D:/dui-install
```

Consumers use `find_package(dui CONFIG REQUIRED)` and link `dui::dui`.

### III. Notes for Visual Studio (sln) builds
1. CEF module notes:    
(1) The CEF module depends on the Windows 11 SDK; a lower SDK version will cause build errors.    
(2) The CEF module can be disabled if not needed: edit the `msvc\PropertySheets\CEFSettings.props` file and change the value of `LibCefEnabled` to `0`.    
(3) After disabling the CEF module, use the `dui_no_cef.sln` or `examples_no_cef.sln` projects to build, reducing the compilation of libCEF code.    
2. WebView2 module notes:    
(1) The WebView2 module can be disabled if not needed: edit the `msvc\PropertySheets\WebView2Settings.props` file and change the value of `WebView2Enabled` to `0`.    
For CMake builds, the CEF and WebView2 examples are included by default in the `ALL`/`XML` example modes and download large binary distributions at configure time (CEF ≈ 200 MB). To skip them (no CEF/WebView2 download):    
    `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF`    
The `GEN`/`CODE` example modes (`-DDUI_EXAMPLES_MODE=GEN|CODE`) never include the CEF/WebView2 examples.    
3. The dui library uses static runtime libraries by default (/MT and /MTd), and also supports dynamic runtime libraries (/MD and /MDd); to switch:    
(1) The runtime library used when building the Skia library must be the same as the one used by the dui library. See the skia_compile library documentation for how to build Skia.    
(2) To switch the dui library to dynamic runtime libraries, run the following script:    
    `.\dui\msvc\PropertySheets\DuiUseDynamicRuntime.bat`    
(3) To switch the dui library to static runtime libraries, run the following script:    
    `.\dui\msvc\PropertySheets\DuiUseStaticRuntime.bat`    

## B. Build Process (Linux platform)
### I. Prerequisites: Install the required software
On different operating systems, install the required software following the list below.
| Operating system platform            |Desktop type        |Modules and install commands required (required) | 
| :---                    | :---           | :---                    |
|OpenEuler                |UKUI/DDE (X11) |`sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel`| 
|OpenKylin    | Wayland        |`sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev`| 
|UbuntuKylin    | X11            |`sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-devlibxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev`| 
|Zhongke Fangde                 | X11            |`sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev`| 
|UnionTech UOS                  | X11            |`sudo apt install -y gcc g++ gdb make git cmake python3 ninja-build wget unzip libfontconfig1-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev`| 
|Ubuntu                   |GNOME (Wayland)|`sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip bzip2 libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev`| 
|Debian                   |GNOME (Wayland)|`sudo apt install -y gcc g++ gdb make git ninja-build generate-ninja python3 cmake llvm clang unzip libfontconfig-dev libgl1-mesa-dev libgles2-mesa-dev libegl1-mesa-dev libvulkan-dev libxext-dev libxcursor-dev libxi-dev libxrandr-dev libdbus-1-dev libibus-1.0-dev libwayland-dev libxkbcommon-dev`| 
|Fedora                   |GNOME (Wayland)|`sudo dnf install -y gcc g++ gdb make git ninja-build gn python cmake llvm clang unzip fontconfig-devel mesa-libGL-devel mesa-libGLU-devel mesa-libGLES-devel mesa-libEGL-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-devel ibus-devel wayland-devel libxkbcommon-devel`|
|OpenSuse                 |KDE (X11)      |`sudo zypper install -y gcc gcc-c++ gdb make git ninja gn python cmake llvm clang unzip fontconfig-devel Mesa-libGL-devel Mesa-libEGL-devel Mesa-libGLESv3-devel glu-devel vulkan-devel libXext-devel libXcursor-devel libXi-devel libXrandr-devel dbus-1-devel ibus-devel`|

dui uses native Linux window backends. The desktop session decides which: a Wayland session selects Wayland, an X11 session selects X11. With no session to ask — ssh, CI, a bare tty — each platform falls back to the desktop stack it actually ships, so **FreeBSD gets Wayland and Linux gets X11**. (Wayland is tested first, because a Wayland session that runs XWayland exports `DISPLAY` too.) Override the selection explicitly during configuration:

    cmake -S . -B build-x11 -DDUI_ENABLE_WAYLAND=OFF
    cmake -S . -B build-wayland -DDUI_ENABLE_WAYLAND=ON

The X11 backend requires X11, Freetype, Fontconfig, pthread, and libdl development packages. The Wayland backend additionally requires wayland-client, wayland-egl, wayland-cursor, wayland-protocols, and xkbcommon development packages. FreeBSD uses the same native X11/Wayland backends and the resources/themes/freebsd theme tree is kept in sync with the GNOME theme resources.

**PolluxOS** is a FreeBSD distribution, so `CMAKE_SYSTEM_NAME` and `/etc/os-release` report FreeBSD there too and nothing in the toolchain can tell the two apart. A build that targets the PolluxOS desktop opts in explicitly:

    cmake -S . -B build -DDUI_OS_POLLUXOS=ON

That makes new windows default to the **system (compositor-drawn) caption bar**: the PolluxDesk compositor owns the titlebar and the traffic lights, so a dui-drawn caption bar would sit under a second titlebar. The window XML `use_system_caption` attribute still wins in both directions, and `DUI_OS_POLLUXOS=ON` is rejected on any platform other than FreeBSD.

A build that wants dui to draw the title bar itself instead (for a compositor that hands window decoration to the client) flips the default with a second option:

    cmake -S . -B build -DDUI_OS_POLLUXOS=ON -DDUI_POLLUXOS_SELF_DRAWN_CAPTION=ON

The self-drawn bar uses the native macOS design — macOS traffic-light colors and inactive grey, a centered window title, the frosted light background and the 1px separator; the shadow is left to the compositor, as for any client-decorated window. The PolluxDesk compositor draws its own title bar with the same design and metrics, so self-drawn and compositor-drawn windows line up. Sizes: macOS uses the native measurements (32pt bar, 14pt lights at 16 / 39 / 62); the PolluxOS desktop is a 1x (non-HiDPI) screen, where those numbers look noticeably smaller than macOS, so the same design is drawn 1.2x larger there (38px bar, 16px lights at 11 + i*28) — the compositor's title bar, its 36px menu bar and its 76px dock all use that scale. Individual windows can still choose with `use_system_caption`.

The window asks the compositor through `zxdg_decoration_manager_v1`: `use_system_caption="true"` (the
PolluxOS default) requests the compositor titlebar, `false` requests client-side decoration, and the window
follows whichever mode the compositor actually grants — a compositor that insists on server-side decoration
simply keeps its titlebar and dui hides the self-drawn one. Compositors without the protocol cannot be asked;
there the requested mode stands. PolluxDesk honours the requested mode since its compositor change (log out and
back in to pick up a new compositor binary).

**CMake 4.0 or newer is required** (`cmake_minimum_required(VERSION 4.0)` in `CMakeLists.txt`), and the `cmake` packages in the lists above are usually older than that — Ubuntu 24.04 ships 3.28, for example. Install a current one from Kitware (`https://apt.kitware.com`, the `cmake` tarballs on the Kitware GitHub releases page, or `pip install cmake`), then check with `cmake --version` before configuring.

Skia is fetched automatically as upstream `google/skia` at a pinned commit plus the patch set in `third_party/skia-patches/`, so applying it needs **`patch` or `git`** on PATH. `patch` ships with most distributions but is not in every list above; if configure stops with "needs either 'patch' or 'git' on PATH", install `patch` and re-run it.

### II. Automated build with a script (recommended)
The script automatically handles downloading and building the relevant source code.    
Choose a working directory (note: the path must not contain spaces, or the build script will fail), create a script `build.sh`, copy the script below into it, and save the file.    
Then in the console, add execute permission to the script file, and finally run the script: 
```
chmod +x build.sh
./build.sh
```

The script content is as follows:    
```
#!/bin/bash

# Retry clone dui
while true; do
    if [ ! -d "./dui/.git" ]; then
        git clone https://github.com/steveriemannx/dui dui
    else
        git -C ./dui pull
    fi
    if [ $? -ne 0 ]; then
        sleep 10
        continue
    fi
    break
done

chmod +x ./dui/scripts/build_dui_all_in_one.sh
./dui/scripts/build_dui_all_in_one.sh
```
The compiled example programs are in the bin directory.    
Note: on UOS systems, install the required development environment first, then install; see the document: [Compiling skia on UnionTech UOS](https://github.com/rhett-lee/skia_compile/blob/main/%E7%BB%9F%E4%BF%A1UOS%E4%B8%8B%E7%BC%96%E8%AF%91skia.md).

## C. Build Process (macOS platform)
### I. Prerequisites: Install the required software
After installing the system, the following needs to be done:    
#### Install the Xcode command-line tools
```
xcode-select --install
```
Verify the installation:
```
clang++ --version
```
#### Install Homebrew
```
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```
If it fails, look for other sources to install from.    
Update Homebrew:    
```
brew update
```
#### Software already included with the system (no installation needed)
`git make unzip python3 patch`

(`make` here is the GNU make that ships as `/usr/bin/make`. The build is driven by bmake
instead — see the bmake section below — but GNU make remains useful, because it is one of the
two ways to build the CEF examples.)

#### Install cmake
```
brew install cmake
```
The project requires **CMake 4.0 or newer**; check with `cmake --version` before configuring.
#### Install ninja
```
brew install ninja
```
#### Install bmake
```
brew install bmake
```
With the make generators CMake drives the build with **bmake**, not the GNU make that ships as `/usr/bin/make`; `cmake/dui_build_program.cmake` selects it at configure time and stops with an install hint when it is missing. Naming another program with `-DCMAKE_MAKE_PROGRAM=<program>` overrides the choice. On FreeBSD there is nothing to install here — bmake is part of the base system.

**On macOS the CEF examples are the one thing bmake cannot build**, and the failure names neither cause. A CEF helper app bundle is named `<name> Helper` — CEF's own build files write that space in, so the name is not ours to change — and CMake's makefile generator can only write a space in a path the GNU make way, which bmake does not read. The build stops at `don't know how to make <dir>/bin_helper/cef`. Use a generator that handles spaces for those:

```
# Ninja (recommended; already installed for the Skia build)
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release

# or the GNU make that ships with macOS
cmake -S . -B build -DCMAKE_MAKE_PROGRAM=/usr/bin/make -DCMAKE_BUILD_TYPE=Release
```

The library, the tests and every other example build with bmake, and the CEF examples on FreeBSD build with bmake too (CEF comes from the `www/cef` package there). Leaving the CEF examples out entirely is also an option: `-DDUI_BUILD_CEF_EXAMPLES=OFF`.

#### gn (no installation needed)
CMake prefers a system gn if one is installed; otherwise it builds gn from source automatically at configure time (git clone + `build/gen.py` + `ninja -C out`, following the official gn README). The clone tries the Google source (2 attempts) and falls back to a GitHub mirror; slow or hung clones are aborted automatically (10s connect timeout, and under 200 KB/s for 30s triggers a source switch). If gn still cannot be obtained, the build prints a short manual-install hint listing the known package names (Debian/Ubuntu: `apt install generate-ninja` — the name `gn` is taken there; Fedora: `dnf install gn`; Arch: `pacman -S gn`; FreeBSD: `pkg install gn`; MSYS2: `pacman -S mingw-w64-x86_64-gn`; macOS: no package — build from source). Alternatives: download a prebuilt gn binary from CIPD (a zip; the version is pinned in `skia/bin/fetch-gn`, e.g. `https://chrome-infra-packages.appspot.com/dl/gn/gn/windows-amd64/+/git_revision:b2afae122eeb6ce09c52d63f67dc53fc517dbdc8` for Windows x64, with `linux-amd64` / `mac-amd64` / `mac-arm64` / `linux-arm64` for other platforms) and unzip it into `third_party/skia/bin/gn` (`gn.exe` on Windows) — it is used directly; or clone the gn source yourself into `third_party/gn` (full history; `git clone https://gn.googlesource.com/gn third_party/gn`, or the GitHub mirror `https://github.com/ArthurSonzogni/gn`) — the build then compiles it automatically.

### II. Automated build with a script (recommended)
The script automatically handles downloading and building the relevant source code.    
Choose a working directory (note: the path must not contain spaces, or the build script will fail), create a script `build.sh`, copy the script below into it, and save the file.    
Then in the console, add execute permission to the script file, and finally run the script: 
```
chmod +x build.sh
./build.sh
```

The script content is as follows:    
```
#!/bin/bash

# Retry clone dui
while true; do
    if [ ! -d "./dui/.git" ]; then
        git clone https://github.com/steveriemannx/dui dui
    else
        git -C ./dui pull
    fi
    if [ $? -ne 0 ]; then
        sleep 10
        continue
    fi
    break
done

chmod +x ./dui/scripts/build_dui_all_in_one.sh
./dui/scripts/build_dui_all_in_one.sh
```
The compiled example programs are in the bin directory.    

## D. Continuous integration

`.github/workflows/ci.yml` is **manual**: a dispatch from the Actions tab picks the jobs
with checkboxes, and pushes and pull requests start nothing. It configures, builds and
tests the library on macOS (Debug), Linux (Debug, twice — one leg pinned to CMake 4.0.0,
the floor `CMakeLists.txt` declares, so that a 4.1+ API cannot creep into the CMake files)
and Windows (Debug, MSVC), plus a macOS job that builds with
`-DDUI_ENABLE_SANITIZERS=ON` (ASan + UBSan). Each job builds the `dui` target and whatever
test binaries it finds — `dui_core_tests` and `dui_behaviour_tests` — and then runs
`ctest --no-tests=error`; the examples are configured but not built, to keep the run short.

CEF and WebView2 are off (`-DDUI_ENABLE_CEF=OFF -DDUI_BUILD_CEF_EXAMPLES=OFF
-DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF`): the library compiles without them, so nothing downloads
the CEF or WebView2 archives.

Reproducing a job locally, on macOS or Linux (the presets in `CMakePresets.json` are what
the workflow uses):

```
cmake --preset debug -DDUI_ENABLE_CEF=OFF -DDUI_BUILD_CEF_EXAMPLES=OFF -DDUI_BUILD_WEBVIEW2_EXAMPLES=OFF
cmake --build --preset debug --target dui dui_core_tests dui_behaviour_tests
ctest --test-dir build-presets/debug --output-on-failure --no-tests=error
```

and for the sanitizer job, `cmake --preset sanitize` instead of `debug`.

Three things dominate the first run, and CI caches the downloads and the Skia build
output, keyed on the Skia and CEF versions `cmake/dui_deps.cmake` pins:

* the downloads — a 70 MB Skia zip, kept in `third_party/downloads/`, which is what the
  cache stores along with the extracted Skia source. (The CEF and WebView2 archives are no
  longer fetched at all: nothing in the job needs them);
* the Skia build — `gn gen` plus `ninja` over the whole Skia `all` target, roughly 900
  compile steps, run by the `dui_skia` custom target in `<build>/lib/<config>/`, whose
  output is cached in its own entry (keyed additionally on the build type and on the hash
  of the dependency cmake files, since those produce Skia's `args.gn`).

`dui`'s own sources are deliberately not cached: compiling them is the point of the job,
and a caching mistake there would hide exactly the breakage CI exists to find.

The Windows job has never been executed — the project had no reachable Windows machine
when it was written (see `production.md` §P1). It uses the Visual Studio generator, not
Ninja, because Debug on MSVC is `/MTd` and Skia is only built as `/MTd` by
`cmake/dui_deps.cmake`'s `DUI_MULTI_CONFIG` branch, which a single-config generator does
not take; expect the first run to need fixes.

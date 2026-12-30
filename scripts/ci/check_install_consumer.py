#!/usr/bin/env python3
"""Install a configured dui build and build/run an independent CMake consumer.

The consumer uses only the installed package (find_package(Dui CONFIG REQUIRED))
and must link against Dui::Dui and execute a real symbol from the library.
"""

from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

CONSUMER_CMAKE = """\
cmake_minimum_required(VERSION 4.0)
project(dui_install_consumer LANGUAGES CXX)

find_package(Dui CONFIG REQUIRED)

foreach(required_target IN ITEMS Dui::Dui Dui::DuiEntry Dui::Skia Dui::App)
    if(NOT TARGET ${required_target})
        message(FATAL_ERROR "installed Dui package is missing ${required_target}")
    endif()
endforeach()

add_executable(dui_install_consumer main.cpp)
target_compile_features(dui_install_consumer PRIVATE cxx_std_20)
target_link_libraries(dui_install_consumer PRIVATE Dui::Dui Dui::DuiEntry)
"""

CONSUMER_MAIN = """\
#include "dui/dui.h"

#include <string>

int main()
{
    const std::string trimmed = ui::StringUtil::Trim("  dui consumer  ");
    return trimmed == "dui consumer" ? 0 : 1;
}
"""


def run(command: list[str], *, cwd: Path | None = None, quiet: bool = False) -> subprocess.CompletedProcess[str]:
    print("+", " ".join(command))
    result = subprocess.run(command, cwd=cwd, text=True, capture_output=True)
    if result.returncode != 0:
        if result.stdout:
            print(result.stdout, end="")
        if result.stderr:
            print(result.stderr, end="", file=sys.stderr)
        raise SystemExit(result.returncode)
    if not quiet and result.stdout:
        print(result.stdout, end="")
    if not quiet and result.stderr:
        print(result.stderr, end="", file=sys.stderr)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--config", default="")
    parser.add_argument("--prefix", type=Path, default=None)
    args = parser.parse_args()

    build_dir = args.build_dir.resolve()
    if not build_dir.is_dir():
        print(f"error: build directory does not exist: {build_dir}", file=sys.stderr)
        return 1

    with tempfile.TemporaryDirectory(prefix="dui-install-consumer-") as temp:
        temp_path = Path(temp)
        prefix = args.prefix.resolve() if args.prefix else temp_path / "install"
        source = temp_path / "consumer"
        consumer_build = temp_path / "consumer-build"
        source.mkdir(parents=True)
        (source / "CMakeLists.txt").write_text(CONSUMER_CMAKE, encoding="utf-8")
        (source / "main.cpp").write_text(CONSUMER_MAIN, encoding="utf-8")

        install_cmd = ["cmake", "--install", str(build_dir), "--prefix", str(prefix)]
        if args.config:
            install_cmd += ["--config", args.config]
        run(install_cmd, quiet=True)

        # Relocate the installed tree before consuming it so hard-coded install
        # paths or source/build paths in the package are caught.
        redirected_prefix = prefix.with_name(prefix.name + "-relocated")
        if redirected_prefix.exists():
            raise SystemExit(f"relocation target already exists: {redirected_prefix}")
        prefix.rename(redirected_prefix)
        prefix = redirected_prefix
        for cmake_file in sorted(prefix.rglob("*.cmake")):
            text = cmake_file.read_text(encoding="utf-8", errors="replace")
            if str(build_dir) in text:
                print(
                    f"error: installed package file references build directory: {cmake_file}",
                    file=sys.stderr,
                )
                return 1

        build_type = args.config or "Release"
        configure_cmd = [
            "cmake",
            "-S",
            str(source),
            "-B",
            str(consumer_build),
            f"-DCMAKE_PREFIX_PATH={prefix}",
            f"-DCMAKE_BUILD_TYPE={build_type}",
        ]
        run(configure_cmd, quiet=True)

        build_cmd = ["cmake", "--build", str(consumer_build)]
        if args.config:
            build_cmd += ["--config", args.config]
        run(build_cmd, quiet=True)

        exe_name = "dui_install_consumer.exe" if os.name == "nt" else "dui_install_consumer"
        candidates = sorted(consumer_build.rglob(exe_name))
        if not candidates:
            print(f"error: consumer executable not found under {consumer_build}", file=sys.stderr)
            return 1
        run([str(candidates[0])])

    print("install consumer check passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())

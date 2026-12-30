#!/usr/bin/env python3
"""Run the repository-configured clang-tidy checks on selected translation units.

This helper is the local/incremental companion to .clang-tidy and the ownership
baseline. It uses compile_commands.json from a configured build directory and
does not silently replace missing findings with a pass: if clang-tidy or the
compilation database is unavailable it exits non-zero with a clear diagnostic.
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def resolve_clang_tidy(explicit: str | None) -> str | None:
    candidates = []
    if explicit:
        candidates.append(explicit)
    if os.environ.get("CLANG_TIDY"):
        candidates.append(os.environ["CLANG_TIDY"])
    found = shutil.which("clang-tidy")
    if found:
        candidates.append(found)
    # Keep a few common versioned Homebrew/LLVM paths discoverable without
    # requiring a project-specific local configuration.
    for base in (Path("/opt/homebrew/opt/llvm/bin"), Path("/usr/local/opt/llvm/bin"),
                 Path("/usr/lib/llvm/bin")):
        candidates.append(str(base / "clang-tidy"))
    for candidate in candidates:
        if candidate and Path(candidate).is_file():
            return candidate
    return None


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("files", nargs="+", help="translation units to analyze")
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build")
    parser.add_argument("--clang-tidy", default=None)
    parser.add_argument("--extra-arg", action="append", default=[])
    args = parser.parse_args(argv)

    tool = resolve_clang_tidy(args.clang_tidy)
    if tool is None:
        print("clang-tidy was not found; install LLVM or pass --clang-tidy",
              file=sys.stderr)
        return 2
    compile_commands = args.build_dir / "compile_commands.json"
    if not compile_commands.is_file():
        print(f"compile_commands.json not found in {args.build_dir}; configure "
              "with CMAKE_EXPORT_COMPILE_COMMANDS=ON", file=sys.stderr)
        return 2

    files = [str(Path(f).resolve()) for f in args.files]
    command = [tool, "-p", str(args.build_dir), "--config-file",
               str(ROOT / ".clang-tidy")]
    extra_args = list(args.extra_arg)
    if sys.platform == "darwin" and not any("isysroot" in arg for arg in extra_args):
        try:
            sdk = subprocess.check_output(
                ["xcrun", "--show-sdk-path"], text=True, stderr=subprocess.DEVNULL
            ).strip()
        except (OSError, subprocess.CalledProcessError):
            sdk = ""
        if sdk:
            extra_args.extend(["-isysroot", sdk])
    for extra in extra_args:
        command.extend(["--extra-arg", extra])
    command.extend(files)
    return subprocess.run(command, check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())

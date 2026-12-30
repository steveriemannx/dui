#!/usr/bin/env python3
"""Check CMake conventions: target-based settings and documented options."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# Directory-scope commands which leak usage requirements across sibling targets.
FORBIDDEN_COMMAND_RE = re.compile(
    r"^\s*(include_directories|add_definitions|link_directories|"
    r"add_compile_options|add_compile_definitions|add_link_options)\s*\("
)
OPTION_RE = re.compile(
    r'option\(\s*([A-Za-z0-9_]+)\s+"([^"]*)"\s+([^)\s]+)'
)


def project_cmake_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for name in (
        "CMakeLists.txt",
        "src/CMakeLists.txt",
        "tests/CMakeLists.txt",
        "examples/CMakeLists.txt",
    ):
        path = root / name
        if path.is_file():
            files.append(path)
    cmake_dir = root / "cmake"
    if cmake_dir.is_dir():
        files.extend(sorted(cmake_dir.glob("*.cmake")))
    return files


def check_directory_scope(files: list[Path], root: Path) -> list[str]:
    errors: list[str] = []
    for path in files:
        for number, line in enumerate(
            path.read_text(encoding="utf-8").splitlines(), start=1
        ):
            if FORBIDDEN_COMMAND_RE.match(line):
                errors.append(
                    f"{path.relative_to(root)}:{number}: directory-scope CMake "
                    f"command; use target_* usage requirements instead"
                )
    return errors


def declared_options(files: list[Path]) -> dict[str, tuple[str, str, str]]:
    options: dict[str, tuple[str, str, str]] = {}
    for path in files:
        text = path.read_text(encoding="utf-8")
        for match in OPTION_RE.finditer(text):
            options[match.group(1)] = (
                str(path.name),
                match.group(2),
                match.group(3),
            )
    return options


def check_options_documented(
    files: list[Path], root: Path, build_doc: Path | None = None
) -> list[str]:
    doc = build_doc if build_doc is not None else root / "docs" / "Build.md"
    if not doc.exists():
        return [f"missing option documentation: {doc}"]
    text = doc.read_text(encoding="utf-8")
    errors: list[str] = []
    for name, (source, _description, _default) in sorted(
        declared_options(files).items()
    ):
        if name not in text:
            errors.append(
                f"{source}: CMake option {name} is not documented in {doc.name}"
            )
    return errors


def check(root: Path, build_doc: Path | None = None) -> list[str]:
    files = project_cmake_files(root)
    return check_directory_scope(files, root) + check_options_documented(
        files, root, build_doc
    )


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--root", type=Path, default=Path(__file__).resolve().parents[2]
    )
    args = parser.parse_args()
    root = args.root.resolve()
    errors = check(root)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print("CMake conventions and documented options are valid")
    return 0


if __name__ == "__main__":
    sys.exit(main())

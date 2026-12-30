#!/usr/bin/env python3
"""Check that active repository documentation, tooling and C++ sources are
English-only.

Localized product resources under resources/, translation helper data under
tools/, and tests (which may contain multilingual test data) are intentionally
excluded.
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# CJK ideographs, kana, hangul and Cyrillic letters.
NON_ENGLISH_RE = re.compile(
    "[\u0400-\u04ff\u3040-\u30ff\u3400-\u4dbf\u4e00-\u9fff\uac00-\ud7af\uf900-\ufaff]"
)

ROOT_TEXT_SUFFIXES = {".md"}
TOOLING_SUFFIXES = {".md", ".py", ".sh", ".yml", ".yaml", ".cmake", ".in"}
SOURCE_SUFFIXES = {".h", ".hpp", ".c", ".cpp", ".cc", ".cxx", ".mm", ".inl"}
ROOT_FILES = ["CMakeLists.txt", "CMakePresets.json"]


def candidate_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for name in (
        "README.md",
        "AGENTS.md",
        "CONTRIBUTING.md",
        "SECURITY.md",
        "CHANGELOG.md",
        "CMakeLists.txt",
        "CMakePresets.json",
    ):
        path = root / name
        if path.is_file():
            files.append(path)

    for directory, suffixes in (
        ("docs", ROOT_TEXT_SUFFIXES),
        (".github", TOOLING_SUFFIXES),
        (".githooks", {""}),
        ("scripts", TOOLING_SUFFIXES),
        ("cmake", TOOLING_SUFFIXES),
        ("include", SOURCE_SUFFIXES),
        ("src", SOURCE_SUFFIXES),
        ("examples", SOURCE_SUFFIXES),
    ):
        base = root / directory
        if not base.is_dir():
            continue
        for path in sorted(base.rglob("*")):
            if path.is_file() and path.suffix in suffixes:
                files.append(path)
    return files


def check_files(files: list[Path], root: Path) -> list[str]:
    errors: list[str] = []
    for path in files:
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            continue
        for lineno, line in enumerate(text.splitlines(), 1):
            if NON_ENGLISH_RE.search(line):
                errors.append(f"{path.relative_to(root)}:{lineno}: non-English text")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    root = args.root.resolve()
    files = candidate_files(root)
    errors = check_files(files, root)

    # Filenames in the checked trees must be ASCII/English-compatible too.
    for directory in ("docs", ".github", "scripts", "cmake"):
        base = root / directory
        if not base.is_dir():
            continue
        for path in base.rglob("*"):
            if any(ord(ch) > 127 for ch in path.name):
                errors.append(f"{path.relative_to(root)}: non-ASCII filename")

    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print(f"checked {len(files)} repository files: English-only policy satisfied")
    return 0


if __name__ == "__main__":
    sys.exit(main())

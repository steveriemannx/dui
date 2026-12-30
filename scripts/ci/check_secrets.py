#!/usr/bin/env python3
"""High-confidence secret scan for tracked repository files."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

PATTERNS = [
    ("private key block", re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----")),
    ("GitHub personal access token", re.compile(r"\bghp_[A-Za-z0-9]{36}\b")),
    ("GitHub fine-grained token", re.compile(r"\bgithub_pat_[A-Za-z0-9_]{20,}\b")),
    ("AWS access key id", re.compile(r"\bAKIA[0-9A-Z]{16}\b")),
    ("OpenAI-style secret key", re.compile(r"\bsk-[A-Za-z0-9]{20,}\b")),
]

TEXT_SUFFIXES = {
    ".md", ".txt", ".cmake", ".py", ".sh", ".yml", ".yaml", ".json",
    ".cpp", ".cc", ".h", ".hpp", ".mm", ".xml", ".in", ".editorconfig",
}
SKIP_DIRS = {".git", "build", "build-presets", "third_party", "bin", "dist"}


def iter_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for path in sorted(root.rglob("*")):
        if not path.is_file():
            continue
        relative_parts = path.relative_to(root).parts
        if any(part in SKIP_DIRS for part in relative_parts[:-1]):
            continue
        if path.name in ("CMakeLists.txt", "LICENSE") or path.suffix.lower() in TEXT_SUFFIXES:
            files.append(path)
    return files


def check_files(files: list[Path], root: Path) -> list[str]:
    errors: list[str] = []
    for path in files:
        try:
            text = path.read_text(encoding="utf-8")
        except (UnicodeDecodeError, OSError):
            continue
        for name, pattern in PATTERNS:
            for match in pattern.finditer(text):
                line = text.count("\n", 0, match.start()) + 1
                errors.append(
                    f"{path.relative_to(root)}:{line}: possible {name} detected"
                )
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    root = args.root.resolve()
    errors = check_files(iter_files(root), root)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print("no high-confidence secrets detected in repository text files")
    return 0


if __name__ == "__main__":
    sys.exit(main())

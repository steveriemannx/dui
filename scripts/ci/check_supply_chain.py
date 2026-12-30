#!/usr/bin/env python3
"""Static supply-chain checks for dependency pins and documented licenses."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

SKIA_COMMIT_RE = re.compile(
    r'set\(\s*_skia_upstream_commit\s+"([0-9a-f]{40})"\s*\)'
)
SKIA_URL_RE = re.compile(r'github\.com/google/skia/archive/([0-9a-f]{40})\.zip')
PATCH_REVISION_RE = re.compile(
    r'set\(\s*_skia_patch_revision\s+"([^"]+)"\s*\)'
)
FETCH_HASH_RE = re.compile(r"URL_HASH\s+SHA256=([0-9a-fA-F]{64})")
MARKDOWN_LINK_RE = re.compile(r"\[[^\]]*\]\(([^)]+)\)")


def check_dependency_pins(root: Path) -> list[str]:
    errors: list[str] = []
    deps_path = root / "cmake" / "dui_deps.cmake"
    if not deps_path.is_file():
        return ["missing cmake/dui_deps.cmake"]
    deps = deps_path.read_text(encoding="utf-8")
    commit_match = SKIA_COMMIT_RE.search(deps)
    if not commit_match:
        errors.append("cmake/dui_deps.cmake has no 40-hex Skia upstream commit pin")
    else:
        commit = commit_match.group(1)
        url_match = SKIA_URL_RE.search(deps)
        if not url_match or url_match.group(1) != commit:
            errors.append("Skia download URL is not pinned to _skia_upstream_commit")
    if not PATCH_REVISION_RE.search(deps):
        errors.append("cmake/dui_deps.cmake has no _skia_patch_revision marker")

    for cmake_file in (
        root / "tests" / "CMakeLists.txt",
        root / "cmake" / "dui_common.cmake",
    ):
        if not cmake_file.is_file():
            continue
        text = cmake_file.read_text(encoding="utf-8")
        if "FetchContent_Declare" in text and "URL_HASH" in text:
            hashes = FETCH_HASH_RE.findall(text)
            if not hashes:
                errors.append(f"{cmake_file.name}: FetchContent missing SHA256 URL_HASH")
    return errors


def check_license_links(root: Path) -> list[str]:
    errors: list[str] = []
    third_party_doc = root / "docs" / "ThirdParty.md"
    if not third_party_doc.is_file():
        return ["missing docs/ThirdParty.md"]
    text = third_party_doc.read_text(encoding="utf-8")
    seen: set[str] = set()
    for match in MARKDOWN_LINK_RE.finditer(text):
        target = match.group(1).strip()
        if not target.startswith("../licenses/"):
            continue
        if target in seen:
            continue
        seen.add(target)
        resolved = (third_party_doc.parent / target).resolve()
        if not resolved.is_file():
            errors.append(f"docs/ThirdParty.md references missing license file: {target}")
    if not seen:
        errors.append("docs/ThirdParty.md has no license file links")
    licenses_dir = root / "licenses"
    if not licenses_dir.is_dir() or not any(licenses_dir.glob("*")):
        errors.append("licenses directory is missing or empty")
    return errors


def check(root: Path) -> list[str]:
    return check_dependency_pins(root) + check_license_links(root)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    root = args.root.resolve()
    errors = check(root)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print("dependency pins and documented license files are valid")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Check release metadata consistency across CMakeLists.txt, CHANGELOG.md and a tag."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

PROJECT_VERSION_RE = re.compile(
    r"project\(\s*dui\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)[^)]*\)"
)
TAG_RE = re.compile(r"^v([0-9]+\.[0-9]+\.[0-9]+)$")
RELEASE_HEADING_RE = re.compile(
    r"^##\s+\[([0-9]+\.[0-9]+\.[0-9]+)\]\s+-\s+(\d{4}-\d{2}-\d{2})\s*$",
    re.MULTILINE,
)


def read_project_version(root: Path) -> str:
    text = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    match = PROJECT_VERSION_RE.search(text)
    if not match:
        raise ValueError("CMakeLists.txt has no project(dui VERSION x.y.z) declaration")
    return match.group(1)


def check_release(root: Path, tag: str | None) -> list[str]:
    errors: list[str] = []
    try:
        version = read_project_version(root)
    except ValueError as exc:
        return [str(exc)]

    changelog = root / "CHANGELOG.md"
    if not changelog.is_file():
        return ["missing CHANGELOG.md"]
    changelog_text = changelog.read_text(encoding="utf-8")
    if "[Unreleased]" not in changelog_text:
        errors.append("CHANGELOG.md has no [Unreleased] section")

    if tag is None:
        return errors

    tag_match = TAG_RE.match(tag)
    if not tag_match:
        errors.append(f"tag {tag!r} must have the form vX.Y.Z")
        return errors
    tag_version = tag_match.group(1)
    if tag_version != version:
        errors.append(
            f"tag {tag} does not match CMakeLists.txt project version {version}"
        )

    release_headings = {
        (match.group(1), match.group(2))
        for match in RELEASE_HEADING_RE.finditer(changelog_text)
    }
    if not any(found_version == tag_version for found_version, _date in release_headings):
        errors.append(
            f"CHANGELOG.md has no dated '## [{tag_version}] - YYYY-MM-DD' release section"
        )
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--tag", help="release tag to verify, for example v0.1.0")
    args = parser.parse_args()
    root = args.root.resolve()
    errors = check_release(root, args.tag)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print("release version metadata is internally consistent")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Check Markdown links and required governance files for dui."""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path
from urllib.parse import unquote

REQUIRED_FILES = [
    "AGENTS.md",
    "CONTRIBUTING.md",
    "SECURITY.md",
    "CHANGELOG.md",
    ".github/CODEOWNERS",
    "docs/Roadmap.md",
    "docs/Testing.md",
    "docs/Performance.md",
    "docs/CiCd.md",
    "docs/Versioning.md",
    "docs/Documentation.md",
    "docs/standards/Cpp.md",
    "docs/standards/CMake.md",
]

FENCE_RE = re.compile(r"^(```|~~~).*?^\1[ \t]*$", re.MULTILINE | re.DOTALL)
COMMENT_RE = re.compile(r"<!--.*?-->", re.DOTALL)
INLINE_CODE_RE = re.compile(r"`[^`\n]*`")
LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
PROTOCOL_RE = re.compile(r"^[a-zA-Z][a-zA-Z0-9+.-]*:")


def markdown_files(root: Path) -> list[Path]:
    files: list[Path] = []
    for name in ("README.md", "AGENTS.md", "CONTRIBUTING.md", "SECURITY.md", "CHANGELOG.md"):
        path = root / name
        if path.is_file():
            files.append(path)
    docs = root / "docs"
    if docs.is_dir():
        for path in sorted(docs.rglob("*.md")):
            if "archive" not in path.relative_to(root).parts:
                files.append(path)
    github = root / ".github"
    if github.is_dir():
        files.extend(sorted(github.rglob("*.md")))
    return files


def clean_markdown(text: str) -> str:
    text = FENCE_RE.sub("", text)
    text = COMMENT_RE.sub("", text)
    text = INLINE_CODE_RE.sub("", text)
    return text


def check_links(root: Path, files: list[Path]) -> list[str]:
    errors: list[str] = []
    for path in files:
        text = clean_markdown(path.read_text(encoding="utf-8"))
        for match in LINK_RE.finditer(text):
            raw = match.group(1).strip()
            if not raw or "{{" in raw or "${" in raw:
                continue
            target = raw.split()[0].strip("<>")
            if not target or target.startswith(("http://", "https://", "mailto:", "tel:", "data:")):
                continue
            if PROTOCOL_RE.match(target):
                continue
            target = target.split("#", 1)[0]
            if not target:
                continue
            target = unquote(target)
            resolved = (path.parent / target).resolve()
            if not resolved.exists():
                errors.append(f"{path.relative_to(root)}: broken link: {raw}")
    return errors


def check_required(root: Path) -> list[str]:
    errors: list[str] = []
    for rel in REQUIRED_FILES:
        if not (root / rel).is_file():
            errors.append(f"missing required governance file: {rel}")
    if (root / "CLAUDE.md").exists():
        errors.append("CLAUDE.md must not exist; AGENTS.md is the single AI-agent guide")
    return errors


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=Path(__file__).resolve().parents[2])
    args = parser.parse_args()
    root = args.root.resolve()
    files = markdown_files(root)
    errors = check_required(root) + check_links(root, files)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print(f"checked {len(files)} documentation files: links and governance files are valid")
    return 0


if __name__ == "__main__":
    sys.exit(main())

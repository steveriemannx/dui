#!/usr/bin/env python3
"""Incremental ownership-baseline gate.

The gate records reviewed ownership findings by rule, source location and
normalized source snippet. It blocks newly introduced findings without allowing
removed or refactored findings elsewhere to offset them. Findings are review
candidates, not automatic ownership classifications: a reviewer must confirm
whether each match is an owner, a safe borrow, a boundary adapter or unresolved.
"""

from __future__ import annotations

import argparse
import json
import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_BASELINE = ROOT / "docs" / "ownership-baseline.json"
SCOPE_DIRS = ("src", "include/dui")
SOURCE_SUFFIXES = {".cpp", ".cc", ".cxx", ".h", ".hpp", ".mm"}
TEXT_SUFFIXES = {".cpp", ".cc", ".cxx", ".h", ".hpp", ".mm"}

RULES = {
    "raw-pointer-member": "Raw pointer data member in a public or internal header",
    "manual-new": "Explicit heap allocation with new in library source or headers",
    "manual-delete": "Explicit deletion in library source or headers",
    "release-call": "Smart-pointer release() transfer or observation boundary",
    "deferred-this-capture": "Raw this capture in a deferred task/timer line",
}

RAW_MEMBER_RE = re.compile(
    r"^\s*(?:mutable\s+|static\s+|const\s+)*[A-Za-z_][\w:<>,\s]*\*\s*"
    r"(?:const\s+)?m_[A-Za-z0-9_]+\s*(?:=\s*[^;]+)?;\s*$"
)
MANUAL_NEW_RE = re.compile(
    r"(?<![A-Za-z0-9_])(?:\bnew\s+[A-Za-z_][\w:<>]*|\bnew\s*\([^)]*\)\s*[A-Za-z_][\w:<>]*)\b"
)
MANUAL_DELETE_RE = re.compile(
    r"\bdelete(?:\s*\[\])?\s+(?:this|[A-Za-z_][\w:>.\[\]-]*)\s*;"
)
RELEASE_RE = re.compile(r"\.release\s*\(\s*\)")
DEFERRED_CALL_RE = re.compile(r"\b(?:PostTask|PostDelayedTask|AddTimer)\s*\(")
RAW_THIS_RE = re.compile(r"\[(?:[^\]]*,\s*)?(?:this|pThis)\b")


def strip_line_comment(line: str) -> str:
    """Remove // comments while ignoring simple quoted strings."""
    result = []
    quote = ""
    escaped = False
    i = 0
    while i < len(line):
        ch = line[i]
        if quote:
            result.append(ch)
            if escaped:
                escaped = False
            elif ch == "\\":
                escaped = True
            elif ch == quote:
                quote = ""
            i += 1
            continue
        if ch in ('"', "'"):
            quote = ch
            result.append(ch)
            i += 1
            continue
        if ch == "/" and i + 1 < len(line) and line[i + 1] == "/":
            break
        result.append(ch)
        i += 1
    return "".join(result).strip()


def normalize_snippet(text: str) -> str:
    return " ".join(text.split())


def scan_file(path: Path, root: Path) -> list[tuple[str, str, int]]:
    rel = path.relative_to(root).as_posix()
    findings: list[tuple[str, str, int]] = []
    in_block_comment = False
    lines = path.read_text(encoding="utf-8", errors="ignore").splitlines()
    is_header = path.suffix in {".h", ".hpp"}
    is_public_header = rel.startswith("include/dui/")
    for line_number, raw_line in enumerate(lines, 1):
        line = raw_line
        if in_block_comment:
            end = line.find("*/")
            if end == -1:
                continue
            line = line[end + 2:]
            in_block_comment = False
        while "/*" in line:
            start = line.find("/*")
            end = line.find("*/", start + 2)
            if end == -1:
                line = line[:start]
                in_block_comment = True
                break
            line = line[:start] + line[end + 2:]
        code = strip_line_comment(line)
        if not code:
            continue

        rules: list[str] = []
        if is_header and RAW_MEMBER_RE.match(code):
            rules.append("raw-pointer-member")
        if MANUAL_NEW_RE.search(code):
            rules.append("manual-new")
        if MANUAL_DELETE_RE.search(code):
            rules.append("manual-delete")
        if RELEASE_RE.search(code):
            rules.append("release-call")
        if (DEFERRED_CALL_RE.search(code) and RAW_THIS_RE.search(code)
                and "ToWeakCallback" not in code and "UiBind" not in code):
            rules.append("deferred-this-capture")
        snippet = normalize_snippet(code)
        for rule in rules:
            findings.append((rule, snippet, line_number))
    return findings


def collect_findings(root: Path) -> tuple[list[dict[str, object]], Counter]:
    entries: list[dict[str, object]] = []
    counts: Counter = Counter()
    for scope in SCOPE_DIRS:
        base = root / scope
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if not path.is_file() or path.suffix not in SOURCE_SUFFIXES:
                continue
            occurrences: Counter = Counter()
            for rule, snippet, line_number in scan_file(path, root):
                occurrences[(rule, snippet)] += 1
                counts[rule] += 1
                entries.append({
                    "file": path.relative_to(root).as_posix(),
                    "rule": rule,
                    "snippet": snippet,
                    "occurrence": occurrences[(rule, snippet)],
                    "line": line_number,
                })
    entries.sort(key=lambda e: (str(e["file"]), str(e["rule"]),
                                str(e["snippet"]), int(e["occurrence"])))
    return entries, counts


def finding_key(entry: dict[str, object]) -> tuple[str, str, str, int]:
    return (
        str(entry["file"]),
        str(entry["rule"]),
        str(entry["snippet"]),
        int(entry.get("occurrence", 1)),
    )


def load_baseline(path: Path) -> list[dict[str, object]]:
    data = json.loads(path.read_text(encoding="utf-8"))
    return list(data.get("findings", []))


def write_baseline(path: Path, root: Path) -> None:
    entries, counts = collect_findings(root)
    data = {
        "schema_version": 1,
        "scope": list(SCOPE_DIRS),
        "rules": RULES,
        "summary": dict(sorted(counts.items())),
        "findings": entries,
    }
    path.write_text(json.dumps(data, indent=2, sort_keys=True) + "\n", encoding="utf-8")


def check_gate(root: Path, baseline_path: Path) -> list[str]:
    if not baseline_path.exists():
        return [f"ownership baseline missing: {baseline_path}"]
    baseline = load_baseline(baseline_path)
    current, counts = collect_findings(root)
    baseline_keys = Counter(finding_key(entry) for entry in baseline)
    current_keys = Counter(finding_key(entry) for entry in current)
    new_keys = sorted((current_keys - baseline_keys).elements())
    errors: list[str] = []
    for file, rule, snippet, occurrence in new_keys:
        errors.append(
            f"new ownership finding [{rule}] {file} (occurrence {occurrence}): {snippet}"
        )
    if errors:
        errors.append(
            "Review each finding as owner, safe borrow, boundary adapter or unresolved "
            "and update docs/OwnershipBaseline.md; only then regenerate the baseline "
            "with --update-baseline."
        )
    return errors


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--baseline", type=Path, default=DEFAULT_BASELINE)
    parser.add_argument("--update-baseline", action="store_true")
    parser.add_argument("--summary", action="store_true")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    baseline_path = args.baseline if args.baseline.is_absolute() else root / args.baseline
    if args.update_baseline:
        write_baseline(baseline_path, root)
        print(f"updated ownership baseline: {baseline_path}")
        return 0
    entries, counts = collect_findings(root)
    if args.summary:
        print(f"ownership findings: {len(entries)}")
        for rule in sorted(RULES):
            print(f"  {rule}: {counts.get(rule, 0)}")
    errors = check_gate(root, baseline_path)
    if errors:
        for error in errors:
            print(error, file=sys.stderr)
        return 1
    print(f"ownership gate passed ({len(entries)} reviewed findings match baseline)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

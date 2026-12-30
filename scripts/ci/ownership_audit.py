#!/usr/bin/env python3
"""Validate and report the reviewed per-file ownership audit ledger.

The audited classifications live in docs/ownership-audit.json. This helper
checks that every current ownership candidate is classified exactly once and
regenerates docs/OwnershipAudit.md with module/file summaries.
"""

from __future__ import annotations

import argparse
import json
import sys
from collections import Counter, defaultdict
from pathlib import Path

import check_ownership_gate as gate

ROOT = Path(__file__).resolve().parents[2]
DEFAULT_AUDIT = ROOT / "docs" / "ownership-audit.json"
DEFAULT_REPORT = ROOT / "docs" / "OwnershipAudit.md"
CLASSIFICATIONS = ("owner", "safe-borrow", "boundary-adapter", "unresolved")


def finding_key(file: str, rule: str, snippet: str, occurrence: int) -> tuple[str, str, str, int]:
    return (file, rule, snippet, int(occurrence))


def load_audit(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def audit_findings(audit: dict) -> list[tuple[tuple[str, str, str, int], dict, str]]:
    entries: list[tuple[tuple[str, str, str, int], dict, str]] = []
    files = audit.get("files", {})
    if not isinstance(files, dict):
        raise ValueError("audit 'files' must be an object")
    for file, file_data in files.items():
        findings = file_data.get("findings", []) if isinstance(file_data, dict) else None
        if not isinstance(findings, list):
            raise ValueError(f"audit file entry missing findings list: {file}")
        for finding in findings:
            if not isinstance(finding, dict):
                raise ValueError(f"invalid finding entry in {file}")
            rule = str(finding.get("rule", ""))
            snippet = str(finding.get("snippet", ""))
            occurrence = int(finding.get("occurrence", 1))
            classification = str(finding.get("classification", ""))
            note = str(finding.get("note", "")).strip()
            if classification not in CLASSIFICATIONS:
                raise ValueError(f"invalid classification {classification!r} in {file}")
            if not note:
                raise ValueError(f"missing note for finding in {file}: {snippet}")
            entries.append(
                (
                    finding_key(file, rule, snippet, occurrence),
                    finding,
                    classification,
                )
            )
    return entries


def validate(audit: dict, current: list[dict], root: Path) -> list[str]:
    errors: list[str] = []
    try:
        audited = audit_findings(audit)
    except (ValueError, TypeError) as exc:
        return [str(exc)]
    current_keys = Counter(gate.finding_key(entry) for entry in current)
    audited_keys = Counter(key for key, _, _ in audited)
    for key, count in sorted((current_keys - audited_keys).items()):
        errors.append(
            f"unclassified ownership finding [{key[1]}] {key[0]} (occurrence {key[3]}): {key[2]}"
        )
    for key, count in sorted((audited_keys - current_keys).items()):
        errors.append(
            f"stale audit finding [{key[1]}] {key[0]} (occurrence {key[3]}): {key[2]}"
        )
    for key, count in sorted(audited_keys.items()):
        if count > 1:
            errors.append(
                f"duplicate audit finding [{key[1]}] {key[0]} (occurrence {key[3]}): {key[2]}"
            )
    return errors


def module_name(file: str) -> str:
    if file.startswith("include/dui"):
        return "include/dui"
    if file.startswith("src/"):
        return "/".join(file.split("/")[:2])
    return file


def build_report(audit: dict, current: list[dict]) -> str:
    audited = audit_findings(audit)
    by_file: dict[str, list[tuple[tuple[str, str, str, int], str]]] = defaultdict(list)
    for key, _finding, classification in audited:
        by_file[key[0]].append((key, classification))
    overall = Counter(classification for _, _, classification in audited)
    module_totals: dict[str, Counter] = defaultdict(Counter)
    module_files: Counter = Counter()
    for file, items in by_file.items():
        module_files[module_name(file)] += 1
        module_totals[module_name(file)].update(c for _, c in items)

    lines: list[str] = []
    lines.append("# Ownership Audit Ledger")
    lines.append("")
    lines.append("Status: reviewed file-by-file record for the current ownership baseline  ")
    lines.append("Last reviewed: 2026-12-30")
    lines.append("")
    lines.append(
        "This ledger classifies every candidate recorded in "
        "[ownership-baseline.json](ownership-baseline.json). It complements "
        "[OwnershipBaseline.md](OwnershipBaseline.md), which records the reviewed "
        "baseline gate and migration history. Classification does not imply that "
        "an interface is defective; it records the ownership role and whether a "
        "follow-up migration is expected."
    )
    lines.append("")
    lines.append("## Classification definitions")
    lines.append("")
    lines.append("- **owner**: manual or raw ownership that is a concrete migration candidate.")
    lines.append("- **safe-borrow**: validated non-owning observer/borrow or identity token.")
    lines.append(
        "- **boundary-adapter**: intentional public-API compatibility, legacy transfer, "
        "or native/platform interop boundary."
    )
    lines.append("- **unresolved**: ownership/lifetime is unclear or likely unsafe and needs follow-up.")
    lines.append("")
    lines.append("## Summary")
    lines.append("")
    lines.append(
        f"Scanned **{len(by_file)} files / {len(audited)} findings**. "
        "All current baseline candidates are classified in "
        "`docs/ownership-audit.json`; the Markdown summary is generated by "
        "`scripts/ci/ownership_audit.py --write`."
    )
    lines.append("")
    lines.append("| Classification | Findings |")
    lines.append("| --- | ---: |")
    for classification in CLASSIFICATIONS:
        lines.append(f"| `{classification}` | {overall.get(classification, 0)} |")
    lines.append("")
    lines.append("## Module summary")
    lines.append("")
    lines.append("| Module | Files | Findings | owner | safe-borrow | boundary-adapter | unresolved |")
    lines.append("| --- | ---: | ---: | ---: | ---: | ---: | ---: |")
    for module in sorted(module_totals):
        counts = module_totals[module]
        total = sum(counts.values())
        lines.append(
            f"| `{module}` | {module_files[module]} | {total} | "
            f"{counts.get('owner', 0)} | {counts.get('safe-borrow', 0)} | "
            f"{counts.get('boundary-adapter', 0)} | {counts.get('unresolved', 0)} |"
        )
    lines.append("")
    lines.append("## Unresolved follow-up queue")
    lines.append("")
    unresolved_by_file: list[tuple[int, str]] = []
    for file, items in by_file.items():
        count = sum(1 for _, classification in items if classification == "unresolved")
        if count:
            unresolved_by_file.append((count, file))
    if unresolved_by_file:
        lines.append("| File | Unresolved findings |")
        lines.append("| --- | ---: |")
        for count, file in sorted(unresolved_by_file, key=lambda item: (-item[0], item[1])):
            lines.append(f"| [`{file}`](../{file}) | {count} |")
    else:
        lines.append("No unresolved findings remain in the reviewed baseline.")
    lines.append("")
    lines.append("## File ledger")
    lines.append("")
    lines.append(
        "Files are listed in path order. Per-finding notes are recorded in "
        "`docs/ownership-audit.json`."
    )
    lines.append("")
    lines.append("| File | Findings | owner | safe-borrow | boundary-adapter | unresolved |")
    lines.append("| --- | ---: | ---: | ---: | ---: | ---: |")
    for file in sorted(by_file):
        counts = Counter(classification for _, classification in by_file[file])
        lines.append(
            f"| [`{file}`](../{file}) | {sum(counts.values())} | "
            f"{counts.get('owner', 0)} | {counts.get('safe-borrow', 0)} | "
            f"{counts.get('boundary-adapter', 0)} | {counts.get('unresolved', 0)} |"
        )
    lines.append("")
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--audit", type=Path, default=DEFAULT_AUDIT)
    parser.add_argument("--report", type=Path, default=DEFAULT_REPORT)
    parser.add_argument("--write", action="store_true", help="regenerate the Markdown report")
    args = parser.parse_args(argv)
    root = args.root.resolve()
    audit_path = args.audit if args.audit.is_absolute() else root / args.audit
    report_path = args.report if args.report.is_absolute() else root / args.report
    if not audit_path.is_file():
        print(f"ownership audit missing: {audit_path}", file=sys.stderr)
        return 1
    audit = load_audit(audit_path)
    current, _counts = gate.collect_findings(root)
    errors = validate(audit, current, root)
    if errors:
        for error in errors:
            print(error, file=sys.stderr)
        return 1
    report = build_report(audit, current)
    if args.write:
        report_path.write_text(report, encoding="utf-8")
        print(f"wrote ownership audit report: {report_path}")
        return 0
    if not report_path.is_file() or report_path.read_text(encoding="utf-8") != report:
        print("ownership audit report is out of date; run with --write", file=sys.stderr)
        return 1
    print(f"ownership audit passed ({sum(1 for _ in audit_findings(audit))} findings)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

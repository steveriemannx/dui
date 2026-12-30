#!/usr/bin/env python3
"""Compare benchmark JSON output against a committed baseline."""

from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

REQUIRED_METADATA = ("platform", "render_backend", "build_type", "architecture")


def load_report(path: Path) -> dict:
    with path.open(encoding="utf-8") as handle:
        report = json.load(handle)
    if report.get("schema_version") != 1:
        raise ValueError(f"{path}: unsupported benchmark schema_version")
    if "metadata" not in report or "metrics" not in report:
        raise ValueError(f"{path}: missing metadata or metrics")
    return report


def compare(
    baseline: dict,
    current: dict,
    threshold: float = 0.25,
) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    notes: list[str] = []

    baseline_meta = baseline.get("metadata", {})
    current_meta = current.get("metadata", {})
    for key in REQUIRED_METADATA:
        if baseline_meta.get(key) != current_meta.get(key):
            errors.append(
                f"environment mismatch for {key}: baseline={baseline_meta.get(key)!r} "
                f"current={current_meta.get(key)!r}"
            )

    baseline_metrics = baseline.get("metrics", {})
    current_metrics = current.get("metrics", {})
    if not baseline_metrics:
        errors.append("baseline has no metrics")
    for name, baseline_metric in sorted(baseline_metrics.items()):
        if name not in current_metrics:
            errors.append(f"missing metric in current run: {name}")
            continue
        current_metric = current_metrics[name]
        if current_metric.get("unit") != baseline_metric.get("unit"):
            errors.append(
                f"{name}: unit changed from {baseline_metric.get('unit')!r} "
                f"to {current_metric.get('unit')!r}"
            )
            continue
        base_median = float(baseline_metric.get("median_us", 0.0))
        current_median = float(current_metric.get("median_us", 0.0))
        if base_median <= 0.0:
            errors.append(f"{name}: baseline median_us is not positive")
            continue
        if current_median <= 0.0:
            errors.append(f"{name}: current median_us is not positive")
            continue
        ratio = current_median / base_median
        line = (
            f"{name}: baseline={base_median:.3f}us current={current_median:.3f}us "
            f"ratio={ratio:.3f}"
        )
        if ratio > (1.0 + threshold):
            errors.append(
                f"regression: {line} exceeds threshold {threshold:.3f}"
            )
        else:
            notes.append(line)
    for name in sorted(set(current_metrics) - set(baseline_metrics)):
        notes.append(f"new metric (not in baseline): {name}")
    return errors, notes


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", type=Path, required=True)
    parser.add_argument("--current", type=Path, required=True)
    parser.add_argument("--threshold", type=float, default=0.25)
    args = parser.parse_args()
    try:
        baseline = load_report(args.baseline)
        current = load_report(args.current)
    except (OSError, ValueError, json.JSONDecodeError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1
    errors, notes = compare(baseline, current, args.threshold)
    for note in notes:
        print(f"info: {note}")
    for error in errors:
        print(f"error: {error}", file=sys.stderr)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())

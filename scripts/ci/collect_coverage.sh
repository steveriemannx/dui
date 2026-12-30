#!/usr/bin/env bash
# Collect line coverage from a coverage-instrumented dui build.
#
# Usage: scripts/ci/collect_coverage.sh [build-dir] [output-dir]
# The build must have been configured with --coverage (see .github/workflows/ci.yml).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD_DIR="${1:-$ROOT/build-presets/debug}"
OUT_DIR="${2:-$ROOT/coverage}"
mkdir -p "$OUT_DIR"

if ! command -v lcov >/dev/null 2>&1; then
    echo "error: lcov is required to collect coverage" >&2
    exit 1
fi

echo "capturing coverage from $BUILD_DIR"
lcov --capture \
    --directory "$BUILD_DIR" \
    --output-file "$OUT_DIR/coverage.info" \
    --ignore-errors mismatch

lcov --remove "$OUT_DIR/coverage.info" \
    '/usr/*' \
    '*/third_party/*' \
    '*/tests/*' \
    '*/examples/*' \
    '*/build-presets/*/lib/*' \
    --output-file "$OUT_DIR/coverage.filtered.info" \
    --ignore-errors unused

lcov --list "$OUT_DIR/coverage.filtered.info"
echo "coverage report: $OUT_DIR/coverage.filtered.info"

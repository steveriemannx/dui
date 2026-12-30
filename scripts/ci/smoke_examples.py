#!/usr/bin/env python3
"""Launch reference example applications and verify they stay alive for a
short first-frame window before terminating them.

This is a display-dependent smoke check. It does not prove that pixels were
rendered or that interactions work; it detects startup crashes and immediate
failures while loading resources. The script returns non-zero if any example
exits before the settle time or exits with a failure status during shutdown.
"""

from __future__ import annotations

import argparse
import os
import signal
import subprocess
import sys
import time
from pathlib import Path

DEFAULT_EXAMPLES = ("hello", "hello_gen", "hello_code", "controls")


def find_example(build_dir: Path, name: str) -> Path | None:
    bin_dir = build_dir / "bin"
    if not bin_dir.is_dir():
        return None
    suffix = ".exe" if os.name == "nt" else ""
    candidates = [
        bin_dir / f"{name}{suffix}",
        bin_dir / ".bin" / f"{name}{suffix}",
        bin_dir / f"{name}.app" / "Contents" / "MacOS" / name,
    ]
    for candidate in candidates:
        if candidate.is_file() and os.access(candidate, os.X_OK):
            return candidate
    for pattern in (f"{name}{suffix}", f"{name}.app/Contents/MacOS/{name}"):
        matches = sorted(build_dir.glob(f"**/{pattern}"))
        for candidate in matches:
            if candidate.is_file() and os.access(candidate, os.X_OK):
                return candidate
    return None


def smoke_one(
    name: str,
    executable: Path,
    settle_seconds: float,
    timeout_seconds: float,
) -> tuple[bool, str]:
    process = subprocess.Popen(
        [str(executable)],
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
    )
    try:
        time.sleep(settle_seconds)
        early_rc = process.poll()
        if early_rc is not None:
            output = process.stdout.read() if process.stdout is not None else ""
            return False, f"exited during startup with code {early_rc}\n{output}"
        process.terminate()
        try:
            rc = process.wait(timeout=timeout_seconds)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=timeout_seconds)
            return False, "did not terminate after SIGTERM"
        # SIGTERM / normal window shutdown are both acceptable; a crash signal
        # (SIGSEGV, SIGABRT) or non-zero exit is not.
        if rc not in (0, 143, -signal.SIGTERM):
            output = process.stdout.read() if process.stdout is not None else ""
            return False, f"terminated with unexpected status {rc}\n{output}"
        return True, "started and stayed alive"
    finally:
        if process.poll() is None:
            process.kill()
            process.wait(timeout=timeout_seconds)
        if process.stdout is not None:
            process.stdout.close()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument(
        "--examples",
        nargs="+",
        default=list(DEFAULT_EXAMPLES),
        help="example executable names to launch",
    )
    parser.add_argument(
        "--settle-seconds",
        type=float,
        default=float(os.environ.get("DUI_SMOKE_SETTLE_SECONDS", "1.5")),
    )
    parser.add_argument("--timeout-seconds", type=float, default=5.0)
    args = parser.parse_args()

    build_dir = args.build_dir.resolve()
    failures = 0
    for name in args.examples:
        executable = find_example(build_dir, name)
        if executable is None:
            print(f"error: {name}: executable not found under {build_dir}", file=sys.stderr)
            failures += 1
            continue
        ok, detail = smoke_one(
            name, executable, args.settle_seconds, args.timeout_seconds
        )
        status = "ok" if ok else "failed"
        print(f"{status}: {name} ({executable}): {detail}")
        if not ok:
            failures += 1
    if failures:
        print(f"{failures} example smoke check(s) failed", file=sys.stderr)
        return 1
    print(f"smoke checked {len(args.examples)} example(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""Install the dui SDK, add a content manifest and checksums, and optionally
create a deterministic-looking release archive.

The script uses the installed package produced by dui_install_package(), adds
the project license files (already installed by the package rules), a JSON
manifest with file sizes and SHA-256 digests, and a SHA256SUMS file that can be
verified independently after unpacking.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import platform
import re
import subprocess
import sys
import tarfile
from pathlib import Path

PROJECT_VERSION_RE = re.compile(
    r"project\(\s*dui\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)[^)]*\)"
)


def read_version(root: Path) -> str:
    text = (root / "CMakeLists.txt").read_text(encoding="utf-8")
    match = PROJECT_VERSION_RE.search(text)
    if not match:
        raise ValueError("CMakeLists.txt has no project(dui VERSION x.y.z)")
    return match.group(1)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def collect_manifest(stage: Path, metadata: dict[str, str]) -> dict:
    files = []
    checksum_lines = []
    for path in sorted(stage.rglob("*")):
        if not path.is_file():
            continue
        relative = path.relative_to(stage).as_posix()
        if relative in ("manifest.json", "SHA256SUMS"):
            continue
        size = path.stat().st_size
        digest = sha256_file(path)
        files.append({"path": relative, "size": size, "sha256": digest})
        checksum_lines.append(f"{digest}  {relative}\n")
    return {
        "schema_version": 1,
        "metadata": metadata,
        "checksums_file": "SHA256SUMS",
        "files": files,
        "_checksum_lines": checksum_lines,
    }


def write_manifest_and_checksums(stage: Path, manifest: dict) -> None:
    checksum_lines = manifest.pop("_checksum_lines")
    (stage / "SHA256SUMS").write_text("".join(checksum_lines), encoding="utf-8")
    (stage / "manifest.json").write_text(
        json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )


def verify_checksums(stage: Path) -> list[str]:
    errors: list[str] = []
    checksum_file = stage / "SHA256SUMS"
    if not checksum_file.is_file():
        return ["missing SHA256SUMS"]
    for line in checksum_file.read_text(encoding="utf-8").splitlines():
        if not line.strip():
            continue
        digest, _, relative = line.partition("  ")
        path = stage / relative
        if not path.is_file():
            errors.append(f"checksum entry references missing file: {relative}")
        elif sha256_file(path) != digest:
            errors.append(f"checksum mismatch: {relative}")
    return errors


def run(command: list[str]) -> None:
    print("+", " ".join(command))
    result = subprocess.run(command, text=True, capture_output=True)
    if result.returncode != 0:
        if result.stdout:
            print(result.stdout, end="")
        if result.stderr:
            print(result.stderr, end="", file=sys.stderr)
        raise SystemExit(result.returncode)


def make_archive(stage: Path, archive: Path) -> None:
    base = stage.parent
    with tarfile.open(archive, "w:gz") as tar:
        for path in sorted(stage.rglob("*")):
            relative = path.relative_to(base).as_posix()
            info = tar.gettarinfo(str(path), arcname=relative)
            # Keep metadata deterministic across repeated packaging runs.
            info.uid = 0
            info.gid = 0
            info.uname = ""
            info.gname = ""
            info.mtime = 0
            if path.is_file():
                with path.open("rb") as handle:
                    tar.addfile(info, handle)
            else:
                tar.addfile(info)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, default=None)
    parser.add_argument("--config", default="")
    parser.add_argument("--skip-archive", action="store_true")
    parser.add_argument(
        "--allow-non-release",
        action="store_true",
        help="allow packaging Debug or sanitizer-instrumented builds",
    )
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[2]
    build_dir = args.build_dir.resolve()
    if not build_dir.is_dir():
        print(f"error: build directory does not exist: {build_dir}", file=sys.stderr)
        return 1
    version = read_version(root)
    output_dir = (args.output_dir or root / "dist").resolve()
    output_dir.mkdir(parents=True, exist_ok=True)
    stage_parent = output_dir / "stage"
    stage_parent.mkdir(parents=True, exist_ok=True)
    package_name = f"dui-{version}"
    stage = stage_parent / package_name
    if stage.exists():
        import shutil

        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    install_cmd = [
        "cmake",
        "--install",
        str(build_dir),
        "--prefix",
        str(stage),
    ]
    if args.config:
        install_cmd += ["--config", args.config]
    run(install_cmd)

    cache_text = (build_dir / "CMakeCache.txt").read_text(encoding="utf-8") if (
        build_dir / "CMakeCache.txt"
    ).is_file() else ""
    cache_values = {}
    for line in cache_text.splitlines():
        if "=" in line and not line.startswith("#"):
            key, _, value = line.partition("=")
            cache_values[key.split(":", 1)[0]] = value.strip()
    effective_build_type = args.config or cache_values.get("CMAKE_BUILD_TYPE", "Release")
    if not args.allow_non_release:
        if effective_build_type.lower() == "debug":
            print("error: refusing to package a Debug build; release artifacts must not be Debug", file=sys.stderr)
            return 1
        if cache_values.get("DUI_ENABLE_SANITIZERS", "OFF").upper() in ("ON", "TRUE", "1"):
            print("error: refusing to package a sanitizer-instrumented build", file=sys.stderr)
            return 1
    metadata = {
        "name": "dui",
        "version": version,
        "build_type": args.config or "Release",
        "platform": {
            "Darwin": "macos",
            "Windows": "windows",
            "Linux": "linux",
            "FreeBSD": "freebsd",
        }.get(platform.system(), platform.system().lower()),
        "architecture": platform.machine().lower(),
    }
    for line in cache_text.splitlines():
        if line.startswith("CMAKE_SYSTEM_NAME:"):
            value = line.partition("=")[2].strip()
            metadata["platform"] = {
                "Darwin": "macos",
                "Windows": "windows",
                "Linux": "linux",
                "FreeBSD": "freebsd",
            }.get(value, value.lower())
        elif line.startswith("CMAKE_SYSTEM_PROCESSOR:"):
            metadata["architecture"] = line.partition("=")[2].strip().lower()
        elif line.startswith("CMAKE_BUILD_TYPE:") and not args.config:
            metadata["build_type"] = line.partition("=")[2].strip()

    manifest = collect_manifest(stage, metadata)
    # Installed CMake package files must not leak the build or source tree paths.
    for path in sorted(stage.rglob("*")):
        if not path.is_file() or path.suffix.lower() not in (".cmake", ".txt", ".md", ".json"):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        for forbidden in (str(build_dir), str(root)):
            if forbidden and forbidden in text:
                print(
                    f"error: staged file {path.relative_to(stage)} contains local path {forbidden}",
                    file=sys.stderr,
                )
                return 1
    write_manifest_and_checksums(stage, manifest)
    errors = verify_checksums(stage)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1

    archive_path = None
    if not args.skip_archive:
        archive_path = output_dir / (
            f"{package_name}-{metadata['platform'].lower()}-"
            f"{metadata['architecture'].lower()}-{metadata['build_type'].lower()}.tar.gz"
        )
        make_archive(stage, archive_path)
    print(f"SDK staged at {stage}")
    if archive_path is not None:
        print(f"archive: {archive_path}")
    print(f"checksums: {stage / 'SHA256SUMS'}")
    print(f"manifest: {stage / 'manifest.json'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

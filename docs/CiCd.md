# CI/CD Governance and Plan

This document records the current CI state and the target quality-gate and
release-automation design. Implemented automation is described as current;
remaining work is explicitly marked required/planned.

## Current state

- `.github/workflows/ci.yml` runs the Release matrix and macOS/Linux sanitizers on pushes to any tag and
  publication of a GitHub release (including prereleases). Tag deletion skips
  all jobs. Publishing after a tag run finishes starts a fresh run; overlapping
  automatic runs for the same tag supersede one another.
- For branch verification, choose **Actions → CI → Run workflow**, select the
  branch, select Release (default), Debug or Both, then check the desired platforms, sanitizers and coverage. Hygiene runs
  even if all boxes are cleared. Manual runs have a separate concurrency group.
- The workflow uses read-only
  repository permissions, concurrency cancellation for superseded refs and
  pinned action major versions.
- Jobs:
  - `hygiene`: checks active Markdown links/required governance files and the
    English-only rule for documentation and repository tooling via
    `scripts/ci/check_docs.py`, `scripts/ci/check_english.py`,
    `scripts/ci/check_cmake.py`, `scripts/ci/check_supply_chain.py` and
    `scripts/ci/check_secrets.py`, plus
    unit tests for the automation scripts (`scripts/ci/test_ci_scripts.py`).
  - `build` matrix: macOS, Linux X11 with CMake 4.0.0 (declared
    minimum), Linux Wayland with a current CMake, Windows MSVC
    (`Visual Studio 17 2022`, x64). Builds `dui`, `dui_entry` and discovered
    test executables, runs `ctest --no-tests=error`, then verifies the installed
    package with an independent CMake consumer
    (`scripts/ci/check_install_consumer.py`).
  - `sanitizers` matrix: Debug with `DUI_ENABLE_SANITIZERS=ON` and the
    `sanitize` preset on macOS (ASan + UBSan) and Linux X11 and Wayland
    (ASan + UBSan + LeakSanitizer via the Linux ASan runtime). Each leg builds
    Skia with matching sanitization. The Linux legs install the same X11/Wayland
    build dependencies as the build matrix plus Clang, libc++, and the Clang
    sanitizer runtime because Skia's GN ASan configuration adds Clang-specific
    flags and `-stdlib=libc++`; dui must use the same C++ runtime. The macOS ASan
    runtime has no LeakSanitizer, so leak checking is active only on the Linux
    legs (it stays enabled by default there). Dependency archives/Skia source and
    built Skia libraries use the existing cache pattern, keyed by OS,
    architecture and preset.
  - `coverage` (manual only): Linux Debug configured with `--coverage`, runs tests and
    generates an lcov report via `scripts/ci/collect_coverage.sh` as a 14-day
    artifact. No numeric threshold is enforced yet; a reviewed baseline must be
    established first.
  - `freebsd` matrix: FreeBSD 15.2 x86_64 VMs on Ubuntu runners via
    `vmactions/freebsd-vm@v1.6.2`; installs FreeBSD packages, builds the pinned
    CMake 4.3.2 from verified source because FreeBSD packages still ship 3.31.x,
    configures X11 and Wayland separately with CMake/Ninja, builds `dui`, `dui_entry`
    and tests, runs CTest and verifies the installed package with the independent
    consumer.
- Build jobs configure with CEF, CEF examples and WebView2 examples off.
  Examples are configured but not built. Both FreeBSD jobs use the same prepared
  VM cache (packages and CMake). Native jobs cache dependency archives/Skia
  source and built Skia libraries, keyed on pinned Skia/CEF versions and
  relevant CMake files; dui's own objects are intentionally not cached.
- Local hooks in `.githooks/` enforce Conventional Commit/English-only commit
  messages and run the documentation/English checks before commits when enabled
  with `git config core.hooksPath .githooks`.
- GitHub-hosted runners do not provide native FreeBSD or PolluxOS images; the
  FreeBSD jobs run in QEMU VMs. PolluxOS has no released VM image yet,
  so it is intentionally not executed in CI and remains local/manual verification.
- Known limitations: sanitizer automation covers macOS and Linux X11/Wayland
  only. Windows sanitizer builds are intentionally not enabled: the existing
  MSVC toolchain offers only `/fsanitize=address` (no UBSan), the Windows build
  job has never been verified on a real Windows host, and matching Skia
  sanitizer builds through GN with MSVC are unverified. FreeBSD sanitizer
  runs and targeted threading/TSan coverage are not implemented. LeakSanitizer
  is unavailable in the macOS ASan runtime, so leak checks run only on Linux;
  no PolluxOS VM/image CI test; no CEFControl/WebView2 compile
  check; no example
  build/launch smoke; no clang-format/clang-tidy/CMake lint
  gate; no GUI/window or visual regression job; no performance/stress gate; no
  coverage threshold enforcement or changed-line coverage; no release/publish
  workflow. The Windows job has never been verified on a real Windows host, and
  the coverage job has not yet produced a reviewed baseline. English checking
  currently covers documentation/tooling, not legacy C++ comments.

## Target workflow model

Workflows use least-privilege `permissions`, explicit timeouts, concurrency
cancellation for superseded refs and pinned action versions/commit SHAs where
required by security review.

| Trigger | Status | Purpose |
| --- | --- | --- |
| Branch push / pull request / merge queue | Disabled | Use manual dispatch to avoid routine cold builds |
| Tag push / release published | Implemented | Release builds and sanitizer verification without publishing artifacts to a release |
| Manual `workflow_dispatch` | Implemented | Focused runs and reproducibility with platform/sanitizer/coverage checkboxes |
| Nightly / scheduled | Planned | Expensive matrix (extra sanitizers, stress/performance, optional CEF builds); PolluxOS stays outside CI until a released VM image exists |
| Release packaging | Planned | Build artifacts, produce checksums/SBOM/notices and publish only after approval |

## Quality gates

| Gate | Status | Requirement |
| --- | --- | --- |
| Repository hygiene | Partial | English-only docs/tooling, valid links, required governance files and incremental ownership-baseline check; formatting of changed files and legacy C++ comment migration still planned |
| Configure and build | Partial | Windows MSVC, Linux X11/Wayland, macOS, FreeBSD VM (X11/Wayland), CMake 4.0 floor, Debug/Release, optional-off configurations; examples-mode coverage planned; PolluxOS remains manual/outside CI until a released VM image exists |
| Static analysis | Planned | Warning-clean changed code; repository-controlled `.clang-tidy` and `scripts/ci/run_clang_tidy.py` are checked in, but per-rule baseline review and blocking CI enforcement are still planned |
| Tests | Partial | Unit/behaviour/CTest with `--no-tests=error`, optional GUI tests; GUI smoke/E2E/visual fixtures planned |
| Sanitizers | Partial | ASan/UBSan on macOS and ASan/UBSan/LSan on Linux X11/Wayland run in CI; Windows and FreeBSD sanitizers, macOS leak checks (no LSan runtime) and targeted ownership/threading coverage planned |
| Coverage | Partial | Linux lcov report artifact now; reviewed baseline, thresholds requiring both overall and changed-line coverage planned |
| Install/consumer validation | Implemented | Clean install plus independent `find_package(Dui CONFIG REQUIRED)` consumer on every build job |
| Performance and visual gates | Planned | Stable baseline comparisons and visual/interaction checks from docs/Performance.md and docs/Testing.md |
| Security/supply chain | Partial | Static checks cover Skia/FetchContent pins and documented license links; SBOM/provenance generation, release artifact scans and signing/notarization remain planned as defined in SECURITY.md |

Missing checks are reported as unverified, never converted into a passing
result. A failed or flaky check must not be bypassed by silently weakening the
test, gate or baseline.

### Ownership gate (planned)

An incremental baseline gate is now checked in: the reviewed findings live in
[docs/ownership-baseline.json](ownership-baseline.json), the module
classification and retained constraints are recorded in
[OwnershipBaseline.md](OwnershipBaseline.md), and the hygiene job runs
`scripts/ci/check_ownership_gate.py`. It blocks new candidate findings without
allowing unrelated removals to offset them. The reviewed per-file classification
of all current candidates is recorded in
[docs/ownership-audit.json](ownership-audit.json) and
[OwnershipAudit.md](OwnershipAudit.md), and validated by
`scripts/ci/ownership_audit.py`. `clang-tidy` configuration and the
affected-translation-unit runner are checked in; the blocking static-analysis
workflow and migration of remaining `owner`/`unresolved` findings are still
planned. Until that lands, reviewers enforce the
[ownership rules](standards/Cpp.md#ownership-and-incremental-migration) and
[lifetime test requirements](Testing.md#ownership-regression-evidence).
The planned gate must:

1. Record a reviewed baseline of existing ownership findings by rule and
   source location. Exclude generated and third-party code.
2. Run repository-configured `clang-tidy` on affected translation units.
   Flag undocumented raw-pointer members and borrows escaping their owner
   for review. Accept documented safe borrows without requiring heap allocation
   or reference counting.
   Review newly introduced owning raw pointers, manual `new`/`delete` and
   `release()` calls against the actual transfer contract. Text matches alone
   cannot distinguish ownership from borrowing.
3. Block new confirmed violations without allowing unrelated removals to
   offset them. Require a scoped rationale for boundary exceptions and review
   baseline changes separately. Publish applicable sanitizer results.

## Caching and cost discipline

- Cache dependency downloads, extracted Skia source and built Skia libraries only
  where the key includes the pinned upstream version/patch revision, platform,
  architecture, build configuration and relevant CMake inputs.
- Do not use broad `restore-keys` that can mix incompatible Skia/CEF versions.
- Do not cache dui's own build objects for correctness-critical CI runs; compiling
  them is evidence.
- Account for cold-run cost (Skia build and optional CEF download dominate) when
  splitting jobs. Avoid downloading optional browser runtimes for jobs that do
  not exercise them.
- Record why a job is manual or omitted (hardware, runner cost, distribution
  availability) in the workflow comments or this document.

## Release automation plan

Release automation is **not yet implemented**. When implemented, a release
workflow will:

1. run on a version tag/branch and verify version consistency
   (`CMakeLists.txt`, `CHANGELOG.md`, tag);
2. run the release gate matrix and sanitizer/consumer checks;
3. build release artifacts from clean builds, verify no Debug/sanitized
   artifacts or internal paths leak;
4. generate checksums, manifest/SBOM and license notices, and verify the
   installed package with an independent consumer;
5. require protected-branch/manual approval and scoped tokens for publishing;
6. publish artifacts and release notes consistently with
   [docs/Versioning.md](Versioning.md).

Signing, notarization, SBOM/provenance generation and automated publishing are
**not yet implemented**; see [SECURITY.md](../SECURITY.md) and
[docs/Versioning.md](Versioning.md) for the acceptance requirements.

## Local automation

- `scripts/ci/check_docs.py` — link and required-governance-file check.
- `scripts/ci/check_ownership_gate.py` — incremental ownership candidate scan
  against `docs/ownership-baseline.json`.
- `scripts/ci/ownership_audit.py` — validates and regenerates the reviewed
  per-file ownership classification ledger.
- `scripts/ci/run_clang_tidy.py` — run the repository `.clang-tidy`
  configuration on selected translation units using `compile_commands.json`.
- `scripts/ci/check_english.py` — English-only check for active docs/tooling.
- `scripts/ci/check_cmake.py` — checks for directory-scope CMake commands and
  verifies every project `option()` is documented in `docs/Build.md`.
- `scripts/ci/compare_benchmarks.py` — compare benchmark JSON reports against a
  baseline with environment and threshold checks.
- `scripts/ci/smoke_examples.py` — display-dependent launch/first-frame smoke
  check for the `hello`, `hello_gen`, `hello_code` and `controls` examples.
- `scripts/ci/check_supply_chain.py` — verifies Skia commit/URL pins,
  FetchContent SHA256 use and license-file links in `docs/ThirdParty.md`.
- `scripts/ci/check_secrets.py` — scans repository text for high-confidence
  secret patterns (private key blocks and common access-token formats).
- `scripts/ci/check_release_version.py` — verifies project version, release tag
  and dated `CHANGELOG.md` section consistency (`--tag vX.Y.Z`).
- `scripts/ci/package_sdk.py` — stages the install package with `manifest.json`
  and `SHA256SUMS`, optionally creating a release `.tar.gz` archive.
- `scripts/ci/check_install_consumer.py` — install a build and compile/run an
  independent `find_package(Dui)` consumer.
- `scripts/ci/collect_coverage.sh` — capture/filter/report lcov coverage from a
  `--coverage` build.
- `scripts/ci/test_ci_scripts.py` — unit tests for the documentation and
  English checks (`python3 -m unittest discover -s scripts/ci -p 'test_*.py'`).
- `.githooks/commit-msg`, `.githooks/pre-commit` — optional self-contained hooks
  enabled with `git config core.hooksPath .githooks`.

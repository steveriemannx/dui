# Changelog

All notable changes to dui are recorded in this file. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/). Versioning, compatibility and release
acceptance rules are defined in [docs/Versioning.md](docs/Versioning.md).

No tagged public release has been published yet. Release entries are added when a
version tag is created, using the version declared in `CMakeLists.txt`.

## [Unreleased]

### Added

- Repository governance framework: contributor workflow, security policy,
  code ownership, engineering standards, testing, performance, CI/CD planning,
  versioning and documentation governance documents.
- Consolidated roadmap and archived historical assessments.
- CI automation: automatic PR/push/merge-group/manual triggers, repository
  hygiene job, install-and-consume verification on every build leg, and Linux
  line-coverage report artifact.
- Repository automation scripts under `scripts/ci/` and optional self-contained
  `.githooks/` for commit-message and documentation checks.
- Catch2 v3.9.1 (BSL-1.0) test framework for the C++ test targets, pinned by
  archive SHA256 and registered in `licenses/Catch2.LICENSE.txt`,
  `docs/ThirdParty.md` and `third_party/README.md`.

### Fixed

- Installed `DuiConfig.cmake` now resolves `Dui::DuiPng`'s `ZLIB::ZLIB`
  reference from the bundled `Dui::DuiZlib` target when no external zlib target
  exists, keeping the installed package self-contained.
- FontManager loads font files from embedded memory resources, and the memory
  theme startup test includes the referenced fonts.
- WindowBuilder skips window attribute parsing when `CreateBox` receives a not-yet
  created host window instead of asserting in Debug builds.
- Removed duplicated Windows declarations/definitions from the native-window
  merge, restored the shadow state members, fixed the RichEdit library name type,
  and removed the obsolete SDL drop-target override from the Windows RichEdit.
- WindowImplBase focus handlers are compiled on all platforms so Linux and
  Windows links resolve the virtual overrides.
- AddressBar autocomplete prefix matching uses the project's string helper
  instead of `_tcsnicmp`, fixing the Windows UTF-8 `std::string` type mismatch.
- Windows window-text conversion now follows the active `UNICODE` build mode,
  converting UTF-8 `std::string` to UTF-16 for W APIs and back; fixed the
  corresponding ToolTip, Keyboard, and Windows `TCHAR` literal mismatches.

### Changed

- C++ tests migrated from `assert`/custom `main` dispatch to Catch2
  `TEST_CASE`/`CHECK`/`REQUIRE` while keeping the existing CTest entries and
  group coverage.
- FreeBSD CI job using a QEMU FreeBSD 15.2 VM (`vmactions/freebsd-vm`) covering
  Wayland configure/build, CTest and the independent install-consumer check;
  PolluxOS remains manual/local until a released VM image is available.

- Repository documentation is English-only and organized around single
  authoritative sources.
- Legacy `nim_dui` documentation is retained under `docs/archive/` as
  non-authoritative history.

### Removed

- Obsolete Claude Code skill documentation and duplicate AI rule files; root
  `AGENTS.md` is the single AI-agent guide.

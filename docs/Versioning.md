# Versioning, Compatibility and Release Policy

This document defines semantic versioning, API/ABI compatibility, deprecation,
SDK distribution and release acceptance for dui. Branch, commit, review and merge
rules are in [CONTRIBUTING.md](../CONTRIBUTING.md); security process is in
[SECURITY.md](../SECURITY.md); CI targets are in [docs/CiCd.md](CiCd.md).

## Version scheme

- dui follows **Semantic Versioning** `MAJOR.MINOR.PATCH`:
  - `MAJOR` for incompatible public API/ABI or contract changes after 1.0;
  - `MINOR` for backward-compatible features and public additions;
  - `PATCH` for backward-compatible fixes and documentation corrections that do
    not change the public contract.
- While `0.y.z` (current source version `0.1.0`), the project is pre-1.0: minor
  versions may contain documented breaking changes, but every breaking change
  must still be recorded in [CHANGELOG.md](../CHANGELOG.md) with migration
  guidance. Patch releases should remain compatible whenever practical.
- The version declared by `project(dui VERSION x.y.z)` in `CMakeLists.txt` is the
  single source of truth for the build and install package. A release tag uses
  `vX.Y.Z` and must match that version. No public version tag has been published
  yet.
- Version bumps are isolated release changes: update the version, changelog,
  documentation references and release notes together; do not mix unrelated
  feature work into a version-bump commit.

## Public contract and compatibility

The public contract includes at least:

- public headers under `include/dui/`, exported targets
  (`Dui::Dui`, `Dui::DuiEntry`, `Dui::Skia`, `Dui::App`), CMake package behavior
  and documented build options;
- documented XML attributes/styles, theme/resource formats, resource lookup
  rules and language files;
- documented behavior of controls, layout, input, rendering interfaces and
  platform feature support;
- minimum CMake/C++ standard requirements and documented platform support.

Compatibility rules:

- **Source compatibility:** avoid removing or changing the meaning of existing
  public declarations; prefer adding an overload, an option or a new type. If a
  breaking change is unavoidable, document the old and new behavior and a
  migration path.
- **ABI:** dui currently produces static libraries by default and has no stable
  C++ ABI guarantee across compilers, toolchains, Skia versions or build options.
  Do not advertise ABI compatibility for shared-library or cross-toolchain
  combinations. If a shared-library product is introduced, define its ABI
  policy, export/visibility rules and symbol/version tests before shipping it.
- **Resource/format compatibility:** XML, theme, language and package layout
  changes must state the compatibility impact and keep old resources working
  where practical, or provide migration notes.
- **Platform parity:** a feature working on one platform and missing on another
  is a documented limitation, not silent success. Update the platform support
  documentation when behavior changes.
- **Build/toolchain compatibility:** changes to the CMake floor, compiler
  requirements, dependency versions or install layout are compatibility-affecting
  and require explicit review and documentation.

## Deprecation policy

- Mark deprecated public APIs with `[[deprecated("use ... instead")]]` where the
  compiler can apply it, and document the replacement in the header and
  CHANGELOG.
- After 1.0, keep a deprecated API for at least one minor release before removal
  unless a security or correctness emergency requires faster removal; document
  the exception.
- Before 1.0, deprecations may be removed sooner, but the change must still be
  listed in CHANGELOG with migration notes.
- Do not silently change a public function, option or resource attribute to a
  different meaning; deprecate or introduce a new name and migrate examples,
  tests and documentation.

## SDK and distribution contract

The install package produced by `dui_install_package()` and
`find_package(Dui CONFIG REQUIRED)` is the current SDK interface. It installs
public headers under `include/dui/`, built libraries, required vendored headers,
resources under the package data directory and CMake configuration/targets.

Release artifacts must:

- match the declared version and target platform/architecture/configuration
  (Debug and Release packages must never mix; sanitized builds must not be
  shipped);
- include the project license and third-party license notices from `licenses/`
  and accurately reflect `docs/ThirdParty.md` and `third_party/README.md`;
- include checksums and a manifest/contents description that can be verified
  independently after unpacking;
- document runtime requirements (resources, optional CEF/WebView2 runtimes,
  system libraries) and known platform limitations;
- pass an independent consumer build/run test using only the installed package
  (CI build jobs now run this check for the current configuration).

Automated packaging, checksums, SBOM/provenance, signing and notarization are
planned, not current. Until implemented, each release record must state which
steps were performed manually and provide the evidence.

## Release acceptance checklist

Complete and record the following before tagging/publishing a release:

1. Version updated in the single source of truth and matches the intended tag;
   [CHANGELOG.md](../CHANGELOG.md) has a dated release section.
2. Public API/resource/build changes reviewed against the compatibility and
   deprecation rules above; migration notes written for breaking changes.
3. Required tests and regression cases pass in Debug and Release; relevant
   sanitizer runs pass; coverage baseline/changed-line expectations are reviewed.
4. Platform matrix results recorded (Windows, macOS, Linux X11/Wayland, FreeBSD/
   PolluxOS as applicable), including optional features and configurations that
   were not exercised.
5. Clean install package built and verified by an independent consumer; no
   Debug/sanitized/internal artifacts, absolute build paths or secrets included.
6. Third-party dependency versions, integrity, licenses and notices reconciled;
   no unrecorded local patches.
7. Release notes describe user-visible changes, known limitations and upgrade
   instructions; documentation links are valid.
8. Tag, artifacts and notices are published only with maintainer approval and
   least-privilege credentials; verification results for the exact revision are
   recorded.

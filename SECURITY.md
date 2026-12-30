# Security Policy

## Reporting a vulnerability

Do not report suspected vulnerabilities in a public issue, discussion or pull
request. Use GitHub's private vulnerability reporting for this repository:

<https://github.com/steveriemannx/dui/security/advisories/new>

If private reporting is unavailable, contact the maintainer
[@steveriemannx](https://github.com/steveriemannx) through a private channel and
provide only the minimum information needed to establish contact. Do not include
exploit details in a public channel.

Please include:

- affected revision, version, platform, backend and configuration;
- a description of the impact and the security boundary involved;
- minimal reproduction steps or a proof of concept in a private attachment;
- any known mitigations.

Remove credentials, personal paths and unrelated sensitive data. Maintainers will
acknowledge the report, investigate it privately, coordinate a fix and disclosure
with the reporter, and credit reporters who request it. Do not disclose the issue
publicly until a fix or coordinated timeline has been agreed. This is a
best-effort open-source policy, not a service-level guarantee.

## Supported versions

dui is currently pre-1.0 (`0.1.0` in `CMakeLists.txt`) and has no published stable
release line yet. Security fixes target `main`, and after releases exist, the latest
supported release line. Older revisions and experimental or maintenance branches
may not receive fixes. See [docs/Versioning.md](docs/Versioning.md) for version and
compatibility commitments.

## Security scope

Security-relevant boundaries include, at minimum:

- XML layout, theme, language and resource parsing;
- embedded-memory and local-file resource loading;
- image and animation decoders (PNG/APNG, WebP, GIF, JPEG, SVG, ICO, Lottie, PAG)
  and archive/resource size limits;
- CEF and WebView2 integration, including untrusted web content;
- file paths, temporary files, permissions and process launch/shell boundaries;
- native platform, windowing, clipboard, drag-and-drop and input-method bridges;
- install/package scripts, dependency acquisition and release artifacts.

When changing a boundary, treat external files, resources, network-sourced content
and browser content as untrusted. Define resource limits, validate lengths and
allocations, check failure paths and cleanup, avoid leaking paths or secrets in
logs/diagnostics, and keep new capabilities optional when they add risk or a runtime
dependency. Report the security impact in the pull request.

## Dependency and supply-chain policy

This policy applies to every vendored, patched, downloaded or system dependency.
It is a requirement for contributors and maintainers; automated enforcement is
planned in [docs/CiCd.md](docs/CiCd.md) and is not yet implemented.

- **Pin versions:** Record the exact upstream version, commit or release identifier
  and the source URL in `third_party/README.md` (and in `cmake/dui_deps.cmake` for
  auto-fetched dependencies such as Skia and CEF). Keep pins in one authoritative
  location per dependency and make CI cache keys derive from those pins.
- **Integrity:** Prefer checksums or Git commit verification for downloaded
  archives and patches. Review extracted archives and patch sets; do not silently
  reuse stale downloads. Existing marker/patch logic must be verified rather than
  assumed. Automated checksum/SBOM/provenance checks are planned, not current.
- **Licenses:** Keep license texts in `licenses/` and update `docs/ThirdParty.md`
  and `third_party/README.md` when adding or updating a dependency. Do not add a
  dependency with an incompatible or unclear license. Keep local patches isolated
  and documented so upstream updates and audits remain possible.
- **Updates:** Update one dependency at a time with its version, source, integrity
  evidence, license, local patches and update rationale. Record user-visible
  changes and compatibility implications in [CHANGELOG.md](CHANGELOG.md).
- **Downloads:** Store downloaded archives under `third_party/downloads/` as
  documented in `third_party/README.md`; never commit downloaded binaries unless
  the repository policy explicitly tracks them (for example the WebView2 SDK
  header). Do not place credentials or private mirror URLs in the repository.
- **Build and release isolation:** Give CI and release automation only the
  permissions they need. Keep untrusted pull requests, forks and contributed
  build scripts away from signing keys, publishing tokens and privileged jobs.
  Never print secrets in logs or artifacts. Planned release signing, checksums,
  SBOM and provenance steps are listed in [docs/Versioning.md](docs/Versioning.md)
  and [docs/CiCd.md](docs/CiCd.md).

## Release security

Release acceptance includes a dependency/license review, verification that no
debug/sanitized or instrumented library is shipped, checksum and content
verification, and a review of GitHub workflow permissions and third-party actions.
The repository does not yet have automated signing, notarization, SBOM generation
or a release workflow; commands and claims in those areas must remain clearly
marked as manual or planned until implemented.

Report a vulnerability in those processes through the private channel above.

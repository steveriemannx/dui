# dui — Engineering standards and AI workflow

This is the single repository-wide guide for coding agents. Keep shared rules in
the authoritative documents linked below, independent of any particular tool or
developer's machine. Do not create `CLAUDE.md` or other duplicate AI rule files;
do not require global skills or private local configuration.

## 1. Project commitments

dui is a C++20 desktop UI framework built with CMake and rendered with Skia.
It targets Windows, macOS, Linux and FreeBSD. Applications can use XML,
generated C++ or handwritten C++.

- **Repository language:** Use English only throughout the repository, including
  file names, identifiers, comments, documentation, UI text, examples, test data,
  diagnostics, commit messages and pull requests.
- Preserve the public contract across platforms and development modes. Distinguish
  intentional native behavior from accidental differences.
- Fix a shared defect in the layer responsible for it. Avoid compensating for it
  separately in controls, themes, examples or platform backends.
- PolluxOS uses dui as its official GUI framework and is a priority integration
  target. Keep dui and the proposed PolluxKit system APIs independent peers.
  Neither depends on the other. Applications own the bindings; do not require
  a PolluxUI layer. Follow the [PolluxOS profile](docs/platforms/PolluxOS.md).
- Keep optional features optional. Assess the cost to users of the base framework
  before adding dependencies, build requirements or runtime services.
- Treat accessibility, input methods, keyboard navigation, high DPI and multilingual
  text as part of normal UI behavior.

## 2. Sources of truth

Use the table below to read only the authoritative documents relevant to the
current task. Consult additional guidance as the scope expands. Do not load
unrelated governance documents by default.

| Area | Authority |
| --- | --- |
| AI-agent workflow and boundaries | This file |
| Contribution, branch, commit, issue, PR, review and merge process | [CONTRIBUTING.md](CONTRIBUTING.md) |
| C++ style, module boundaries, lifetime, threading and compatibility rules | [docs/standards/Cpp.md](docs/standards/Cpp.md) |
| CMake conventions, options and build structure | [docs/standards/CMake.md](docs/standards/CMake.md) |
| Native integration and product boundaries | [Platform integration](docs/PlatformIntegration.md), [PolluxOS profile](docs/platforms/PolluxOS.md) |
| Test layers, evidence and coverage | [docs/Testing.md](docs/Testing.md) |
| Performance baselines, stress tests and non-regression | [docs/Performance.md](docs/Performance.md) |
| CI/CD gates, platform matrix and release automation plan | [docs/CiCd.md](docs/CiCd.md) |
| Security, vulnerability reporting and supply chain | [SECURITY.md](SECURITY.md) |
| Versioning, API/ABI compatibility, deprecation and SDK release | [docs/Versioning.md](docs/Versioning.md) |
| Documentation hierarchy and editorial rules | [docs/Documentation.md](docs/Documentation.md) |
| Prioritized work and acceptance criteria | [docs/Roadmap.md](docs/Roadmap.md) |
| Historical assessments and upstream records | [docs/archive/README.md](docs/archive/README.md) — historical only |
| Public interface and internal implementation | `include/dui/` and `src/`, respectively |
| Build requirements, options and version | `CMakeLists.txt`, `cmake/` and `CMakePresets.json` |
| Themes, layouts and assets | `resources/`; edit originals, never staged or generated copies |
| Expected behavior | Public contracts, regression tests in `tests/` and reference applications in `examples/` |
| User guidance | `README.md` and the [documentation index](docs/Summary.md) |
| Automated checks | Workflows in `.github/workflows/` and their actual run results |

Treat archived assessments and progress notes as historical context. When sources
disagree, verify the behavior against the current revision and flag the discrepancy.
Do not silently redefine a public contract to match a defect. Do not claim an
unimplemented capability; label current, required and planned states explicitly.

## 3. Change workflow

1. **Define the outcome.** Identify the user-visible result, affected areas,
   constraints and evidence that would demonstrate success. For a defect, capture
   the expected and observed behavior before choosing a fix.
2. **Inspect the starting point.** Read the relevant guidance, existing behavior
   and tests. Check the working tree and preserve unrelated work.
3. **Assess impact.** Consider supported platforms, optional features, consumers,
   compatibility, resource ownership and security. For a significant design change,
   record the alternatives, trade-offs and migration path before implementation.
4. **Make one reviewable change.** Follow local conventions. Separate unrelated
   cleanup, broad formatting, dependency upgrades and generated output changes.
5. **Verify and report.** Start with the smallest meaningful check. Expand according
   to risk, then report the evidence and any gaps. For analysis-only requests,
   provide findings without modifying the repository.

Follow [CONTRIBUTING.md](CONTRIBUTING.md) for branches, commits, pull requests and
review. Commit, push, open a pull request, tag or publish only when requested.

## 4. Engineering standards

Follow the linked authorities rather than duplicating them here:

- C++ correctness, style, ownership, callback lifetime, UI-thread affinity,
  platform boundaries and public compatibility: [docs/standards/Cpp.md](docs/standards/Cpp.md).
- When changing a resource's creation, transfer, observation or destruction,
  trace its lifetime through failure and teardown. Apply the
  [ownership and migration rules](docs/standards/Cpp.md#ownership-and-incremental-migration)
  within the affected path. Report any retained manual ownership, its compatibility
  constraint and the evidence for safe cleanup.
- Support raw and smart pointer callers through
  [one ownership implementation](docs/standards/Cpp.md#ownership-and-access-interfaces).
  Keep synchronous access independent of the owner's pointer type. Preserve
  legacy transfer contracts and never expose an unprotected borrow.
- Modernize selectively. State the concrete safety, correctness, performance
  or maintenance benefit. Preserve safe, efficient implementations when the
  only motivation is newer syntax or fewer pointers. Target zero unsafe raw
  pointers; never trade lifetime safety for speed.
- For performance-sensitive refactors, provide [before/after evidence and
  resolve regressions](docs/Performance.md#modernization-decisions). Report
  missing measurements explicitly.
- Target-based CMake, presets, option surface, dependency acquisition and
  install-package checks: [docs/standards/CMake.md](docs/standards/CMake.md).
- Tests, sanitizers, coverage, GUI automation, visual regression and evidence:
  [docs/Testing.md](docs/Testing.md), [docs/CiCd.md](docs/CiCd.md).
- Performance measurements, baselines and non-regression:
  [docs/Performance.md](docs/Performance.md).
- Untrusted input, dependency changes, credentials and vulnerability handling:
  [SECURITY.md](SECURITY.md).

## 5. Verification expectations

Choose checks by impact. These are review expectations, not a claim that every
check is automated or available on every host. CI runs on tag pushes,
published GitHub releases and manual dispatch, with hygiene,
build/test, sanitizer, coverage-report and install-consumer jobs; several items
below remain manual or planned. See [docs/CiCd.md](docs/CiCd.md).

| Change | Evidence expected |
| --- | --- |
| Governance or documentation | Review for consistency, valid links and accurate claims |
| Framework behavior | A focused regression case and the relevant existing tests |
| Ownership, threading or shutdown | Failure, cancellation and repeated teardown checks; applicable sanitizer results |
| UI, layout or input | Observable state and interaction checks; visual comparisons where appearance changes |
| Shared UI behavior | Representative platforms, rendering backends and development modes affected |
| Build, packaging or dependencies | Relevant configurations and an independent consumer of the installed package |
| Performance-sensitive paths | Comparable before/after measurements with the scenario and environment recorded |

- **Local:** Exercise the affected behavior first. For a bug fix, demonstrate that
  the regression case distinguishes the old behavior from the intended result.
- **Before merge:** Review the relevant Debug and Release results and platform
  matrix. Request manual runs where automation does not cover the change.
- **Before release:** Follow [docs/Versioning.md](docs/Versioning.md) and review
  the supported platform matrix, optional integrations, installation, startup,
  upgrade behavior and known limitations.

Protect layout, interaction, visual quality, accessibility, memory safety,
performance and compatibility. Prefer measured behavior to screenshots alone.
Track overall and changed-line coverage separately when available. Establish
baselines before setting numerical gates. Never turn missing measurements into
passing results or weaken a check to obtain a green run.

## 6. Security and dependencies

Treat external files, resources and browser content as untrusted. Keep credentials,
personal paths and sensitive diagnostics out of commits and public reports. Report
suspected vulnerabilities privately as described in [SECURITY.md](SECURITY.md).
Dependency and supply-chain rules live in [SECURITY.md](SECURITY.md) and
[docs/Versioning.md](docs/Versioning.md).

## 7. Documentation and handoff

Follow [docs/Documentation.md](docs/Documentation.md) for document hierarchy,
single-source rules and link checks. Update the authoritative guidance when
behavior, defaults or support commitments change. Link to it instead of copying it
into multiple guides. Keep plans separate from completed work and user
documentation separate from agent instructions.

Close each task with the outcome, checks actually performed and any remaining
limitations that affect the user. Distinguish proposed work from delivered work,
and local verification from CI or release verification.

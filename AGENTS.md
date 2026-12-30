# dui — Engineering standards and workflow

This is the single repository-wide guide for coding agents. Keep shared rules here,
independent of any particular tool or developer's machine. Keep implementation
details, tutorials and command recipes in their respective project documentation.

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
- Keep optional features optional. Assess the cost to users of the base framework
  before adding dependencies, build requirements or runtime services.
- Treat accessibility, input methods, keyboard navigation, high DPI and multilingual
  text as part of normal UI behavior.

## 2. Responsibilities and sources of truth

| Area | Authority |
| --- | --- |
| Public interface and internal implementation | `include/dui/` and `src/`, respectively |
| Build requirements, options and version | `CMakeLists.txt`, `cmake/` and `CMakePresets.json` |
| Themes, layouts and assets | `resources/`; edit originals, never staged or generated copies |
| Expected behavior | Public contracts, regression tests in `tests/` and reference applications in `examples/` |
| User guidance | `README.md` and the [documentation index](docs/Summary.md) |
| Planned work | [Roadmap](docs/Roadmap.md) and tracked issues |
| Automated checks | Workflows in `.github/workflows/` and their actual run results |

Treat progress notes and past assessments as historical context. When sources
disagree, verify the behavior against the current revision and flag the discrepancy.
Do not silently redefine a public contract to match a defect.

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

## 4. Engineering standards

- **Correctness:** Make ownership, teardown, cancellation, callback lifetime and
  UI-thread responsibilities explicit. Check failure and recovery paths as well as
  successful operations.
- **Consistency:** Follow `.editorconfig` and `.clang-format`. Apply formatting to
  the change in scope. Keep text UTF-8 internally and convert at native boundaries.
- **Portability:** Keep platform decisions in platform-specific layers. Consider
  X11 and Wayland separately where their behavior differs.
- **Compatibility:** Call out changes to public APIs, binary compatibility,
  resource formats, package consumption and minimum toolchain requirements.
  Document the migration or fallback for affected users.
- **Build discipline:** Use project presets and targeted builds. Avoid building
  the default `all` target for routine work. Account for the cost of rebuilding
  Skia and downloading optional dependencies.
- **Maintainability:** Prefer existing mechanisms and clear module boundaries.
  Introduce new abstractions only for a demonstrated need.

## 5. Verification and non-regression

Choose checks by impact. These are review expectations, not a claim that every
check is automated or available on every host.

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
- **Before release:** Review the supported platform matrix, optional integrations,
  installation, startup, upgrade behavior and known limitations.

Protect layout, interaction, visual quality, accessibility, memory safety,
performance and compatibility. Prefer measured behavior to screenshots alone.
Track overall and changed-line coverage separately when available. Establish
baselines before setting numerical gates. Never turn missing measurements into
passing results or weaken a check to obtain a green run.

## 6. Security and dependencies

- Treat external files, resources and browser content as untrusted. Consider
  resource limits, permissions, error handling and cleanup when changing boundaries.
- Keep credentials, personal paths and sensitive diagnostics out of commits and
  public reports. Report suspected vulnerabilities privately to maintainers.
- For dependency changes, record the source, exact revision, integrity evidence,
  license, local patches and update rationale. Keep vendor changes isolated.
- Give automation only the permissions it needs. Keep untrusted contributions
  separate from signing credentials and publishing privileges.

## 7. GitHub collaboration and delivery

- Use a focused branch and pull request for each independent change. Confirm the
  intended base branch against the active repository rather than a stale template.
- Commit, push, open a pull request, tag or publish only when requested. Do not
  discard another contributor's changes or rewrite shared history.
- Use a concise commit subject describing the change. End commit messages with
  the repository's required trailer exactly as follows:
  `Co-Authored-By: Claude <noreply@anthropic.com>`
- In the pull request, explain the problem, the decision, user impact and relevant
  issue. List checks run, configurations, results and unverified areas. Include
  visual evidence for visible changes and migration notes for breaking changes.
- Before merging, resolve review findings and confirm required checks against the
  revision under review. Escalate unresolved regressions or missing critical
  evidence to the maintainer; do not infer approval from an absent CI run.
- For releases, reconcile the project version, tag, release notes and artifacts.
  Verify package contents, checksums, license notices and recovery instructions.

## 8. Documentation and handoff

Update the authoritative guidance when behavior, defaults or support commitments
change. Link to it instead of copying it into multiple guides. Keep plans separate
from completed work and user documentation separate from agent instructions.

Close each task with the outcome, checks actually performed and any remaining
limitations that affect the user. Distinguish proposed work from delivered work,
and local verification from CI or release verification.

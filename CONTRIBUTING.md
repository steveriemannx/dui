# Contributing to dui

Thank you for helping improve dui. This document defines the contributor
workflow. Engineering rules live in their authoritative documents and are linked
rather than repeated here.

## Before you start

- Read [AGENTS.md](AGENTS.md) for repository commitments and source-of-truth rules.
- Read the relevant standards: [C++](docs/standards/Cpp.md), [CMake](docs/standards/CMake.md),
  [testing](docs/Testing.md), [performance](docs/Performance.md), [CI/CD](docs/CiCd.md),
  [versioning](docs/Versioning.md), [documentation](docs/Documentation.md) and
  [security](SECURITY.md).
- All repository content is English-only: file names, identifiers, comments,
  documentation, UI text, examples, test data, diagnostics, commit messages and
  pull requests.
- Preserve unrelated work. Do not reformat files outside the change scope.
- Never report a security vulnerability in a public issue; follow
  [SECURITY.md](SECURITY.md) instead.

## Build and test

Use the project presets in `CMakePresets.json`; do not build the default `all`
target for routine work. See [docs/Build.md](docs/Build.md) for prerequisites,
platform notes, options and CMake commands, and [docs/Testing.md](docs/Testing.md)
for test layers and evidence requirements.

CI runs automatically on tag pushes and published GitHub releases. For branch
checks, use **Actions → CI → Run workflow**. CI covers only a subset of the supported
platform/feature matrix. Report the checks you ran locally and the checks you
did not run. See [docs/CiCd.md](docs/CiCd.md) for the current state and planned
gates.

Optional local hooks are committed in `.githooks/`. Enable them with:

```bash
git config core.hooksPath .githooks
```

The hooks validate commit message format/English-only text and run the
documentation/link/English checks. They require no private global skills.

## Branches

- `main` is the default integration branch. Confirm the base branch of an existing
  release or maintenance flow before opening a pull request.
- Use short-lived topic branches with an intention-revealing prefix:
  `feat/<topic>`, `fix/<topic>`, `docs/<topic>`, `refactor/<topic>`,
  `test/<topic>`, `build/<topic>`, `ci/<topic>`, `perf/<topic>` or `chore/<topic>`.
- Rebase onto the current base branch to resolve conflicts. Do not rewrite shared
  branches (`main` or published release branches).
- Delete topic branches after merge.

## Commits

- Write commit messages in English and follow Conventional Commits:
  `<type>(<scope>)?: <summary>`, for example `fix(wayland): declare wl_surface in the global namespace`.
  Allowed types include `feat`, `fix`, `refactor`, `perf`, `docs`, `test`, `build`,
  `ci`, `chore`, `style` and `revert`.
- Keep the subject imperative, lowercase after the colon, at most 72 characters,
  and without a trailing period. Use the body to explain the problem, the decision
  and user impact; explain non-obvious code rather than restating the diff.
- Keep commits focused and reviewable. Separate unrelated cleanup, formatting,
  dependency upgrades, generated output and governance changes.
- Co-author attribution is optional and should reflect actual contributions.

## Issues

Use the templates in `.github/ISSUE_TEMPLATE/`:

- **Bug report:** observed behavior, expected behavior, minimal reproduction steps,
  affected release or commit, platform/backend/compiler, and logs or screenshots
  where useful. Remove credentials and personal paths.
- **Feature request:** the problem or use case, proposed behavior, alternatives
  considered and acceptance criteria. Do not bundle an unrelated code change into
  an issue.

Search existing issues first. Do not include security details in a public issue.
Maintainers may edit titles and labels to keep the issue tracker searchable and
prioritized; see [docs/Roadmap.md](docs/Roadmap.md) for priority definitions.

## Pull requests

Open a focused pull request for each independent change. Fill in
`.github/pull_request_template.md`:

- the problem and linked issue;
- the decision or approach and alternatives where relevant;
- user impact, including compatibility or migration notes for API, ABI, resource
  format, package or toolchain changes;
- checks actually run (commands, configurations, platforms, results) and checks
  not run or not available;
- visual evidence for visible UI or rendering changes;
- documentation updates for behavior, defaults or support commitments.

Keep the description current as the pull request evolves. Mark work in progress as
a draft. Do not include generated build outputs, secrets, personal machine paths or
unrelated changes.

## Review and ownership

- `.github/CODEOWNERS` lists the default reviewers/owners for critical paths.
- Review for correctness, ownership and teardown, UI-thread safety, platform
  parity, accessibility, tests, performance, security and documentation accuracy.
- A reviewer should state whether a finding is blocking (must fix before merge) or a
  suggestion. Authors should respond to every blocking finding or reopen the
  discussion with evidence.
- Resolve review findings and confirm required checks against the revision under
  review before merging. When automation is unavailable, record the manual
  verification in the pull request. Never infer approval from an absent CI run,
  and never weaken a check to obtain a green result.
- Maintainers may request changes for repository governance, licensing, security or
  compatibility reasons. A maintainer may merge their own pull request only after
  the recorded checks and review expectations are satisfied.

## Merge and release

- Merge only when the pull request targets the correct base branch, is up to date
  or safely mergeable, has no unresolved blocking findings, and records the checks
  needed for its risk.
- Prefer squash merging topic branches to keep `main` history linear and
  Conventional-Commit shaped. Do not rewrite shared history or discard another
  contributor's work.
- Releases are prepared separately from ordinary topic branches, follow
  [docs/Versioning.md](docs/Versioning.md), update [CHANGELOG.md](CHANGELOG.md), and
  are merged through the same review and verification expectations.
- Maintainers tag, publish artifacts and announce releases only after the release
  acceptance checklist has been completed.

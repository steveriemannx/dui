# Documentation Governance

This document defines the documentation hierarchy, single-source rules, status
labels and review expectations for dui.

## Hierarchy and authority

| Level | Location | Authority and audience |
| --- | --- | --- |
| Entry point | `README.md` | Project overview, features, quick start, links to authoritative guides |
| Index | `docs/Summary.md` | Map of user guides, reference docs and governance docs |
| AI-agent rules | `AGENTS.md` | The single AI-agent workflow and source-of-truth guide; no `CLAUDE.md` or duplicate rule files |
| Contributor/security/release entry points | `CONTRIBUTING.md`, `SECURITY.md`, `CHANGELOG.md` | Human contribution, security and change history |
| Engineering standards | `docs/standards/Cpp.md`, `docs/standards/CMake.md` | Normative C++ and build rules |
| Quality and process | `docs/Testing.md`, `docs/Performance.md`, `docs/CiCd.md`, `docs/Versioning.md` | Normative test, performance, CI/CD and versioning/release rules |
| Planning | `docs/Roadmap.md` | Prioritized work and acceptance criteria |
| User guides | `docs/Build.md`, `docs/Examples.md`, `docs/ThreeModes.md`, component/XML/theme guides | Usage and behavior guidance; must match the current revision |
| Implementation references | `cmake/README.md`, `third_party/README.md`, `include/dui/` header comments, `docs/ThirdParty.md` | Details owned by the corresponding subsystem; update with the implementation |
| Historical archive | `docs/archive/` | Non-authoritative past assessments and upstream-derived records; do not base current claims on them |

When sources disagree, verify against the current revision and fix the stale
document in the same change. Public behavior contracts are not redefined to match
a defect or an outdated guide.

## Single-source rules

- State each rule in exactly one authoritative document; other documents link to
  it instead of copying it. If a summary is necessary, make clear it is a pointer
  and avoid maintaining divergent details.
- Do not duplicate governance documents, translation pairs, generated copies or
  per-tool rule files. The repository is English-only; do not add self-referential
  self-referential bilingual headers or links to nonexistent alternate-language files.
- Do not commit private paths, credentials, personal machine configuration or
  requirements for global/local skills.
- Do not claim capabilities that are not implemented. Use explicit status words:
  **current** (implemented and verifiable in the tree), **required** (normative
  rule for contributors), **planned** (future work tracked in the roadmap, not
  yet present).
- Keep plans separate from completed work. Completed work is recorded in git
  history, changelog entries or user/developer docs as appropriate; historical
  assessments remain in `docs/archive/` with a note that they are not normative.
- Write concrete, verifiable statements. Prefer file paths, commands and tests
  that exist. Do not write speculative API tutorials or implementation manuals in
  this governance layer.

## Editing and review

- Use English only, valid Markdown, relative repository links and the existing
  heading/table style. Keep headings stable when other documents link to them.
- Update the documentation when behavior, defaults, options, compatibility,
  security expectations or support commitments change. If a guide is legacy or
  partially stale, either fix it or mark/archive it explicitly; do not leave
  contradictory instructions active.
- Link checks: verify that changed internal links resolve to existing files and
  anchors, and that external links are intentional. Do not introduce links to
  nonexistent `*.en.md` variants, removed `build/` scripts or archived docs as if
  they were current.
- Documentation-only changes are verified by consistency review and link checks;
  user-facing behavior claims also need the evidence required by
  [docs/Testing.md](Testing.md) and [docs/Performance.md](Performance.md).
  Local/CI automation is provided by `scripts/ci/check_docs.py` (link and
  required governance files), `scripts/ci/check_english.py` (English-only
  documentation/tooling) and the optional hooks in `.githooks/` (see
  [docs/CiCd.md](CiCd.md)).

## Current documentation audit summary

- Legacy `nim_dui`/upstream documents were moved to `docs/archive/` and are listed
  in [docs/archive/README.md](archive/README.md): old release, deployment,
  getting-started-CMake, differences, XML-tools and packaging notes, plus the
  historical progress/modernization/production/string assessments at repository
  root.
- Obsolete Claude Code skill documentation was removed; `AGENTS.md` is the single
  AI-agent guide.
- Active user guides have their broken links and stale translation headers fixed
  where identified. Some older component guides may still contain historical API
  spelling or examples from earlier porting stages; treat header files and tests
  under `include/dui/` and `tests/` as the public/behavioral source of truth until
  those guides are revised. Record such gaps in the roadmap instead of copying
  code into governance documents.

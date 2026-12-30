# Performance Governance

This document defines how dui measures performance, establishes baselines and
prevents regressions. Its principles follow the reference engineering model of
measuring reproducible scenarios with structured evidence and fail-only
diagnostics, adapted to dui's C++/CMake/Skia architecture.

## Current state

- `tests/benchmarks.cpp` provides an opt-in `dui_benchmarks` executable
  (`-DDUI_BUILD_BENCHMARKS=ON`) that measures XML parsing, control creation and
  teardown, memory archive opening, PNG decoding, layout of 1000 controls,
  owned-child attach/teardown, explicit bulk/repeated removal at 100 and 1000
  children, TreeView and TreeGrid node management (deep/wide add, remove,
  reorder, reparent, subtree removal and headless initialized-grid rows), and
  UTF-8/UTF-16 conversion, emitting structured JSON with samples and
  median/min/max values. When the platform exposes process memory, tree
  scenarios also report resident-byte deltas with `unit: "bytes"` using the
  same metric schema.
- One measured baseline is recorded at
  `performance/baselines/macos-arm64-release.json` (macOS arm64, Release,
  raster renderer, Apple LLVM). It is environment-specific data, not a universal
  constant.
- `scripts/ci/compare_benchmarks.py` compares a current report to a baseline
  (default relative threshold 0.25) and fails on missing metrics, environment
  mismatch or regressions. The gate is not yet wired into required CI.
- Ownership migration comparisons are recorded under `performance/comparisons/`;
  see `2026-12-30-control-ownership.md` for the control factory and
  owned/borrowed-child migration, and
  `2026-12-30-box-bulk-removal.md` (with raw before/after JSON reports) for
  explicit bulk/repeated removal versus container destruction at increasing
  child counts.
- Existing performance knowledge is historical (see `docs/archive/modern.md` and
  `docs/archive/production.md`) and must not be quoted as current measurements.
- `DUI_LOG` and ad-hoc timers are not a performance measurement system.

The remaining requirements below are still the target state: stress/soak
scenarios, rendering/memory/event/virtual-list coverage, multi-platform
baselines and a scheduled/required CI gate. Do not claim a performance capability
exists until its harness, baseline and evidence are present.

## What must be measured

Use representative workloads that exercise real framework paths:

- startup and time to first frame (TTFF) for reference applications;
- layout and style resolution on large/representative control trees;
- CPU raster and, when available, GPU (GL/Metal) rendering frame cost, frame
  pacing/jank and resize/DPI-change cost;
- XML/theme/resource loading and image decode latency/throughput;
- event dispatch, hit testing, scrolling and virtual-list update cost with large
  data sets;
- memory: peak RSS, steady-state allocations/leaks, resource-cache behavior and
  repeated window create/destroy cycles;
- input latency and responsiveness under load, including background image decode
  or file I/O;
- stress/soak scenarios: long-running interaction loops, many windows/controls,
  rapid animation and theme/DPI switches.

## Measurement method

- Measure **Release** builds unless a specific diagnostic compares Debug/ASan.
  Record OS, platform backend (Windows/macOS/Linux X11/Wayland/FreeBSD/PolluxOS),
  architecture, compiler/toolchain, CMake preset, commit SHA, theme/DPI, renderer
  backend and relevant environment flags.
- Warm up before measuring; run enough repetitions to report a distribution
  (for example median plus spread), not a single unverified number. Record raw
  structured results (JSON or equivalent) alongside any human-readable report.
- Keep scenarios deterministic and self-contained: generate or ship fixtures
  locally, avoid network access, pin seeds and animation timing where possible,
  and separate cold-start measurements from warm-state measurements.
- Missing or unobservable measurements must be reported as missing/unsupported,
  never as zero or as a pass. Do not fabricate zeros to satisfy a schema.
- Compare before/after on comparable hardware and configurations. If the
  environment changes, rebaseline explicitly and record why old and new numbers
  are not directly comparable.
- Performance-sensitive changes (parsing, image decode, layout, rendering, event
  dispatch, virtual lists, threading, allocation and resource loading) require
  before/after measurements in the pull request, or a documented reason why the
  change cannot affect the measured path.

### Modernization decisions

Compare the existing implementation with the simplest safe alternative on
the affected workload. Report absolute and relative changes and repeat
comparable runs to distinguish a reproducible cost from measurement noise.
Passing a regression threshold does not establish performance parity.

If a slowdown or memory increase persists, identify the cost and optimize
or redesign the change. Drop an optional refactor if its only benefit is
style. If a necessary change still costs more, document the measured impact,
alternatives tried and concrete benefit for review under the
[non-regression gates](#baselines-and-non-regression-gates). Never restore a
known safety defect to recover benchmark results.

### Ownership migrations

Compare the same Release workload before and after changing ownership in a
performance-sensitive path. Keep control count, tree shape, inputs, backend
and build settings fixed. Measure the affected operation, not just total
application runtime:

- For factories and control trees, measure creation, attachment, transfer
  and teardown separately from steady-state layout and traversal. When bulk
  removal changes, benchmark explicit removal separately from container
  destruction at increasing child counts to expose changes in complexity.
- When adding a borrowed hot path, compare equivalent work with the same
  resource lifetime and cache state. Separate acquisition from repeated
  access. Check for avoidable owner copies, weak locks and allocations in
  the inner loop; include required lifetime guards in end-to-end timings.
- For callbacks and rendering, compare dispatch or frame latency under the
  same load. Check for added per-event or per-frame allocations and reference
  counting. Record allocation counts where available and peak memory for
  changes to object storage or retention.

Apply the non-regression gates below. Investigate reproducible slowdowns or
memory growth before acceptance. If a representative benchmark is missing,
record the gap and add a focused scenario before claiming performance parity.
Neither fewer raw pointers nor a passing sanitizer run proves equal performance.

#### Box ownership storage decision (2026-12-30)

The parallel child containers in `Box` (`m_items`, the `m_ownedItems` owner pool,
the lazy open-addressed `m_ownedIndex`, the `m_ownedFreeSlots` stack, the checked
`m_borrowedObservers` and the public legacy `m_bAutoDestroyChild` flag) were
reviewed for simplification against the existing benchmark scenarios. The
review retained the current layout rather than introducing a risky rewrite.

Baseline on revision `1e565ce7` (macOS arm64, Release, raster renderer, Apple
Clang 21, in-process wall clock, single thread; `build/tests/dui_benchmarks
--output <report.json>` run three times, warm-up excluded by the harness):

| Metric (median us) | Run 1 | Run 2 | Run 3 | Median of medians |
| --- | ---: | ---: | ---: | ---: |
| `box_attach_owned_100` | 3.166 | 2.958 | 2.833 | 2.958 |
| `box_teardown_owned_100` | 2.709 | 2.625 | 2.562 | 2.625 |
| `box_remove_all_owned_100` | 2.916 | 2.625 | 2.625 | 2.625 |
| `box_remove_each_owned_100` | 5.833 | 5.542 | 5.375 | 5.542 |
| `box_remove_all_owned_1000` | 28.958 | 27.104 | 29.604 | 28.958 |
| `box_remove_each_owned_1000` | 118.604 | 99.750 | 100.625 | 100.625 |
| `box_teardown_owned_1000` | 28.687 | 25.791 | 26.646 | 26.646 |

The surrounding scenarios were unchanged within run noise
(`layout_1000_controls` 74.396–79.854 us, `xml_parse_500_labels` 6.208–6.625
us, `xml_create_500_labels` 158.666–164.834 us, `xml_teardown_500_labels`
20.895–22.396 us, `utf8_utf16_roundtrip_4k` 20.292–21.750 us). The existing
before/after comparison in
`performance/comparisons/2026-12-30-box-bulk-removal.md` shows the retained
design is within 1.03–1.25× of the original ordered owner container across
these Box scenarios, with constant (not growing) repeated-removal overhead:
1.248× at 100 children and 1.086× at 1000 children.

Alternatives evaluated and why they were rejected:

- **Single `std::unordered_map<Control*, std::unique_ptr<Control>>` plus
  `m_items`.** This removes the custom index and free-slot bookkeeping, but
  requires one heap node allocation and hash operation per owned child on
  attach and corresponding deallocation/lookup on teardown. At the measured
  ~26–30 ns per child for the common 100-child attach/teardown workload, the
  allocation cost is expected to exceed the 25% comparison gate; it also loses
  the owned-only ordered fast path unless every destruction walks `m_items` and
  hashes each child. This alternative was rejected on that cost analysis rather
  than implemented and retained, because it trades the primary hot paths for a
  small reduction in private bookkeeping.
- **A parallel `std::vector<std::unique_ptr<Control>>` aligned with `m_items`.**
  Ownership lookup would be O(1) without the index, but removing an item shifts
  all following owner slots. Repeated `RemoveItemAt(0)` at 1000 children would
  add about 500,000 `unique_ptr` moves on top of the existing raw-pointer
  shifts, recreating the O(n²) removal cost that produced the documented 9.4×
  `box_remove_each_owned_1000` regression (88.666 us before vs 833.354 us) for
  the earlier shifting/linear-search implementation.
- **Linear ownership lookup instead of `m_ownedIndex`.** Already measured as
  the 9.4× regression above; the lazy index threshold (8 children) avoids its
  setup cost for small and append-only containers while keeping removal O(1)
  on average for larger containers.
- **Swap-and-pop free slots instead of `m_ownedFreeSlots`.** This only removes
  one small bookkeeping vector while still requiring a move and index update
  for the swapped owner, and it breaks stable pool slots and the ordered
  owned-only teardown/bulk-removal fast path. The remaining code is not simpler
  enough to justify the extra hash updates and reordering risk.
- **Removing `m_borrowedObservers` or `m_bAutoDestroyChild`.** The checked
  observers are required so container teardown and removal never dereference a
  borrowed child that was destroyed earlier, and the legacy flag is part of the
  public `IsAutoDestroyChild`/`SetAutoDestroyChild` contract. Neither can be
  removed without changing behavior or safety.

The one-time lazy index build still explains the small constant overhead at
100 children (`box_remove_each_owned_100` 1.248×); it is amortized by larger
containers (1.086× at 1000) and is retained as a documented trade-off. Revisit
the structure only if a simpler representation is measured on the same
scenarios without regressing attach, teardown, bulk removal or repeated
removal.

## Baselines and non-regression gates

- Commit baseline files with full metadata (scenario, metric, unit, platform,
  build type, commit, renderer, hardware class and measurement method). Treat a
  baseline as data tied to an environment, not a universal constant.
- Establish baselines first, review them for sanity, then set regression gates
  (relative or absolute budgets per scenario/platform/backend). A gate must fail
  with the measured value, baseline, threshold, scenario and environment, and
  must not mask failures behind a passing summary.
- Separate **blocking gates** (stable, meaningful regressions such as startup,
  render/layout hot paths, leak growth or stress failure) from **informational**
  metrics (noisy environments or beta metrics). Promote a metric only after its
  variance is understood.
- Required non-regression expectations:
  - no steady-state memory growth or handle/thread leaks in soak and repeated
    create/destroy scenarios;
  - no unbounded UI-thread blocking on I/O or image decoding;
  - no significant regression against the approved baseline on covered hot paths
    without an explicit, reviewed trade-off;
  - resource limits and stress behavior remain within documented bounds.
- When a change intentionally trades performance for correctness, security or a
  feature, record the trade-off, update the baseline through review, and rerun
  the affected scenarios. Never silently loosen a threshold to make a failure
  disappear.

## Automation relationship

The planned automation layer (`automation/` is **not present yet**) should
provide headless or scripted interaction replay, deterministic settling,
structured runtime telemetry, framebuffer/snapshot comparison and anomaly checks
(layout bounds, visibility, contrast/ghost/z-order where applicable). It must
complement—not replace—unit/integration tests. Debug/devtools hooks must stay
opt-in or debug-only so release artifacts do not ship diagnostic code.

The CI integration plan, caching costs and required gates are in
[docs/CiCd.md](CiCd.md). Test layers and evidence rules are in
[docs/Testing.md](Testing.md).

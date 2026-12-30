# Box Bulk Removal and Teardown Comparison (2026-12-30)

- **Environment:** macOS arm64, Release, raster renderer, Apple Clang 21,
  in-process wall clock, single thread; three runs per metric, median of the
  per-run medians (warm-up excluded by the harness).
- **Scope:** `Box` owned-child storage, explicit bulk removal (`RemoveAllItems`),
  repeated explicit removal (`RemoveItemAt(0)`) and container destruction at
  100 and 1000 owned children. This follows the ownership-migration requirement
  to separate explicit removal from container destruction at increasing child
  counts.
- **Before:** revision `4c52b03d` with `tests/benchmarks.cpp` updated only to
  add the new scenarios (no implementation changes).
- **After:** working tree with the owned-child pool, lazy flat pointer index and
  swap-free reusable slots in `Box` (see `include/dui/Core/Box.h` for the
  parallel-container rationale).
- **Commands:**
  - build: `cmake --build build --target dui dui_benchmarks -j4`
  - capture: `build/tests/dui_benchmarks --output <report.json>`
  - compare: `python3 scripts/ci/compare_benchmarks.py --baseline <before.json>
    --current <after.json> --threshold 0.25`
- **Raw structured results:** `2026-12-30-box-bulk-removal-before.json` and
  `2026-12-30-box-bulk-removal-after.json`.

| Metric (median us) | Before | After | Ratio |
| --- | ---: | ---: | ---: |
| `box_attach_owned_100` | 2.542 | 2.834 | 1.115 |
| `box_remove_all_owned_100` | 2.417 | 2.500 | 1.034 |
| `box_remove_all_owned_1000` | 24.666 | 25.958 | 1.052 |
| `box_remove_each_owned_100` | 4.375 | 5.458 | 1.248 |
| `box_remove_each_owned_1000` | 90.000 | 97.729 | 1.086 |
| `box_teardown_owned_100` | 2.375 | 2.541 | 1.070 |
| `box_teardown_owned_1000` | 23.938 | 25.375 | 1.060 |

## Regression found and resolved

The first implementation of the parallel owned-child container performed a
linear ownership search and shifted `unique_ptr` elements on every removal. The
new benchmark exposed a 9.4× regression for `box_remove_each_owned_1000`
(88.666 us before vs 833.354 us after) and a 2–10× class of regressions in
earlier attach/teardown attempts. The implementation was redesigned to use a
lazily built open-addressed pointer index, reusable owner slots (no element
shifting), and owned-only fast paths for bulk removal and destruction. After the
redesign all scenarios are under the 25% comparison threshold, and the repeated
removal ratio drops from 1.25× at 100 children to 1.09× at 1000 children,
showing no growth in complexity.

## Remaining observations

- `box_remove_each_owned_100` still has about 1.1 us absolute overhead per 100
  removals, dominated by the one-time lazy index build on the first removal;
  larger scenarios amortize it. This small constant cost is documented rather
  than hidden by changing the workload.
- The benchmark measures owned children; borrowed-child bulk removal uses a
  checked-observer vector. Borrowed-child churn is covered by behavior tests but
  not separately benchmarked yet.
- Passing the 25% threshold is not proof of performance parity. ASan/UBSan and
  leak checks were not available in the Release-only local configuration, and
  Linux/Windows measurements remain unverified on those platforms.

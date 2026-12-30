# Control Ownership Migration Comparison (2026-12-30)

- **Environment:** macOS arm64, Release, raster renderer, Apple Clang 21,
  single process, 20–30 samples per metric, warm-up excluded from median.
- **Scope:** control factories (`WindowBuilder`/`GlobalManager`) and
  owned/borrowed child storage (`Box`/`ListBox`).
- **Before:** revision `4c52b03d` with the benchmark file updated only to add
  the new scenarios (no implementation changes).
- **After:** working tree with owning factory APIs, checked borrowed-child
  observers and migrated popup/Shadow/CheckBox ownership paths.
- **Commands:**
  - build: `cmake --build build --target dui dui_benchmarks -j4`
  - capture: `build/tests/dui_benchmarks --output <report.json>`
  - compare: `python3 scripts/ci/compare_benchmarks.py --baseline <before.json>
    --current <after.json> --threshold 0.25`

| Metric (median us) | Before | After | Ratio |
| --- | ---: | ---: | ---: |
| `xml_parse_500_labels` | 6.250 | 6.583 | 1.053 |
| `xml_create_500_labels` | 149.812 | 153.062 | 1.022 |
| `xml_teardown_500_labels` | 20.770 | 21.271 | 1.024 |
| `box_attach_owned_100` | 2.584 | 2.792 | 1.080 |
| `box_teardown_owned_100` | 2.416 | 2.583 | 1.069 |
| `layout_1000_controls` | 75.105 | 77.791 | 1.036 |
| `memory_archive_open` | 0.500 | 0.500 | 1.000 |
| `png_decode_autumn` | 596.500 | 599.375 | 1.005 |
| `utf8_utf16_roundtrip_4k` | 20.667 | 20.959 | 1.014 |

All scenarios are within the 25% comparison threshold; no performance
regression was detected. Initial implementation attempts that used linear
ownership searches per insertion/teardown showed 2–10× regressions in the
control-tree scenarios and were optimized before this report was recorded.

**Not measured:** ASan/UBSan runs and leak checks were not available in the
current Release-only local configuration; Linux/Windows performance and
allocator/count evidence remain unverified on those platforms.

# Validation Status

This status is evidence-based and intentionally does not claim
`PROJECT_READY`.

| Requirement | Evidence | Status |
|---|---|---|
| Wear profiling on erase path | `lfs_bd_erase`, `lfs_adaptive_t.wear_slots`, workload CSV | Implemented and exercised |
| Wear-aware allocation | `lfs_alloc`, bounded 8-entry candidate search | Implemented and compiled |
| Write amplification inputs | `lfs_bd_flush`, file-write logical counter | Implemented and exercised |
| Space pressure EWMA | `lfs_adaptive_pressure`, high/low thresholds | Implemented and exercised |
| Safe pressure GC boundary | `lfs_file_sync` pressure branch, `gc_runs` | Implemented and compiled |
| Power-loss recovery | `tests/adaptive_powerloss.c`, 24/24 scenarios | Passed |
| Latency attribution | clock callback, fixed histogram, snapshot percentiles | Passed in sanitizer fixture |
| Bounded diagnostics | 1,344-byte state, fixed ring/sketch | Passed |
| Baseline/OFF equivalence | `run_all_experiments.py` equality gate | Passed for 4 workloads |
| Upstream regression | `make -j2 test` | 11,766/11,766 passed |
| ASan/UBSan | adaptive diagnostic and power-loss binaries | Passed |
| Reproducible raw results | `results/adaptive_experiments.{csv,json}` | Generated |
| Hardware measurements | No hardware in scope | Not available |
| Seven fully independent test suites | Current tests cover integrated diagnostics and recovery, not seven complete suites | Incomplete |

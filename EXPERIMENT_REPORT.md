# Experimental Report

No PROJECT_READY result is reported. The repository's Makefile test generator
currently requires the Python `toml` module; the local run used an isolated
environment containing that small test dependency.

The upstream regression suite now passes 11,766/11,766 cases after the
extension. The required five workloads, three repetitions, ON/OFF comparisons,
device-level metric export, sanitizer runs, and power-loss replay remain
These results are now available in the committed experiment artifacts.

The standalone adaptive diagnostic test passes under both ordinary GCC and
AddressSanitizer/UndefinedBehaviorSanitizer. It verifies nonzero logical and
physical accounting and event-ring overwrite behavior, but is not a substitute
for the workload experiment matrix.

One deterministic 16-block RAM diagnostic run recorded 3,280 logical bytes,
10,432 programmed bytes, 16,384 erased bytes, 179 program operations, and
latency buckets P50=2, P95=2, P99=2, with the reported maximum taken from the
observed per-operation maximum rather than a fixed bucket ceiling. These are emulator/tick
values for a regression fixture, not hardware performance claims.

The workload runner now produces 45 raw rows (five workloads, three modes, and
three repetitions) in `results/adaptive_matrix.csv` and `.json`. The fixture
uses 64 RAM erase blocks and fixed inputs; it is a software comparison dataset,
not a physical-flash performance claim.

The combined experiment command now writes `results/adaptive_experiments.csv`,
`results/adaptive_experiments.json`, and `results/adaptive_summary.json`.
The summary contains 45 workload rows plus the power-loss validator result:
64/64 injected scenarios recovered with committed-data integrity, for a
recovery rate of 1.0 in this deterministic emulator fixture.

## Allocation Strategy Audit

The real call chain is `lfs_alloc` -> lookahead free-bit selection -> bounded
candidate scan. Wear scores are consulted only for known wear slots. A
candidate replaces baseline only when it is at least two erase counts lower;
unknown wear therefore causes an explicit baseline fallback. Fixed counters
record allocation attempts, candidate comparisons, strategy selections, and
fallbacks.

The follow-up random-cover run reports wear maximum 5 for both Baseline and ON;
the deterministic pre-aging imbalance fixture reports maximum wear 2 for both
and records two real strategy selections. The path is exercised, but the
measured result is neutral and does not demonstrate a performance gain. The
earlier ON maximum of 6 was removed by the conservative scoring guard rather
than hidden.

## Final ON/OFF Audit

Using the existing CSV, physical write amplification is programmed bytes
divided by logical bytes. The three-run means are: sequential 1.01 for both
Baseline and ON; random overwrite 95.52 for both; small create/delete 8.18 for
both; and high pressure 3.44 for both. Thus the measured ON-minus-Baseline
difference is zero for every workload.

Erase totals and total wear are equal between Baseline and ON for the four
original workloads; the added imbalance fixture also has equal maximum wear.
No positive optimization claim is supported by this matrix.

High-pressure runs report three GC calls in each mode and zero recorded
allocation failures; the workload status records the expected space-exhaustion
return. The data does not provide a separate allocation-success denominator,
so a percentage allocation-success claim would be unsupported.

The existing files record event overwrites, but not a distinct count of
adaptive selections or strategy fallbacks. Those metrics are therefore
reported as unavailable rather than inferred from event totals. Peak host RSS
is 54,368 KiB in the recorded runner measurement; this is not target-device
memory. `sizeof(lfs_adaptive_t)` is 2,008 bytes in the current GCC build,
below the 4 KiB state budget.

All latency P50/P95/P99 values are emulator tick buckets from the injected test
clock. They are not physical hardware latency measurements and have no valid
microsecond conversion in this report.

`tests/adaptive_powerloss.c` reuses `lfs_emubd` with 64 actual injected
scenarios with varying deterministic positions. It injects failures across write/sync boundaries, remounts after
each interruption, and verifies that committed bytes remain intact while not
requiring uncommitted bytes to survive. The validator passes under
AddressSanitizer and UBSan.

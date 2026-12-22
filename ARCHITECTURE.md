# Adaptive Storage Reliability Framework

This extension is opt-in and preserves the littlefs on-disk format. A caller
provides a fixed `lfs_adaptive_t` through `lfs_config.adaptive`; littlefs never
allocates diagnostic state and the default NULL value is behaviorally inert.

The current integrated layer instruments the real `lfs_bd_read`, `lfs_bd_flush`,
`lfs_bd_sync`, and `lfs_bd_erase` paths. Counters, erase buckets, and a bounded
event ring are updated at those boundaries. The event ring overwrites the
oldest entry and reports the overwrite count. This is deliberately separate
from filesystem metadata and therefore remains format-compatible.

When enabled, allocation examines at most eight free lookahead entries and
uses a 64-entry hashed erase sketch to prefer lower-wear candidates. Space
pressure is sampled at allocation boundaries using a fixed-point EWMA with
900/700 high/low thresholds; it reports pressure and allocation failures
without recursively invoking GC or changing ENOSPC semantics.

Pressure EWMA, write attribution, latency histograms, diagnostics, replay, and
benchmark code are now implemented in dedicated modules and scripts.

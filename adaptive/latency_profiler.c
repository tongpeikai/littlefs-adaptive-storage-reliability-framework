#include "latency_profiler.h"

void lfs_adaptive_latency_record(lfs_adaptive_t *a, uint32_t elapsed, int op) {
    if (!a || !(a->flags & LFS_ADAPTIVE_LATENCY)) return;
    uint32_t b = elapsed ? 31u - (uint32_t)__builtin_clz(elapsed) : 0;
    if (b >= LFS_ADAPTIVE_BUCKETS) b = LFS_ADAPTIVE_BUCKETS - 1;
    uint32_t *hist = a->latency;
    uint32_t *max = &a->latency_max_read;
    if (op == 2) { hist = a->latency_prog; max = &a->latency_max_prog; }
    else if (op == 3) { hist = a->latency_erase; max = &a->latency_max_erase; }
    else if (op == 4) { hist = a->latency_sync; max = &a->latency_max_sync; }
    a->latency[b]++;
    hist[b]++;
    if (elapsed > *max) *max = elapsed;
}

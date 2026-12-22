#ifndef LFS_ADAPTIVE_LATENCY_PROFILER_H
#define LFS_ADAPTIVE_LATENCY_PROFILER_H
#include "../lfs.h"
void lfs_adaptive_latency_record(lfs_adaptive_t *a, uint32_t elapsed, int op);
#endif

#ifndef LFS_ADAPTIVE_WEAR_PROFILER_H
#define LFS_ADAPTIVE_WEAR_PROFILER_H
#include "../lfs.h"
void lfs_adaptive_wear_erase(lfs_adaptive_t *a, lfs_block_t block);
uint16_t lfs_adaptive_wear_score(const lfs_adaptive_t *a, lfs_block_t block,
        bool *known);
#endif

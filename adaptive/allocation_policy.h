#ifndef LFS_ADAPTIVE_ALLOCATION_POLICY_H
#define LFS_ADAPTIVE_ALLOCATION_POLICY_H
#include "../lfs.h"
bool lfs_adaptive_choose_candidate(const lfs_adaptive_t *a,
        lfs_block_t candidate, lfs_block_t current, uint32_t distance,
        uint16_t *best_score, bool *selected);
#endif

#ifndef LFS_ADAPTIVE_RESOURCE_DIAGNOSTICS_H
#define LFS_ADAPTIVE_RESOURCE_DIAGNOSTICS_H
#include "../lfs.h"
void lfs_adaptive_event_record(lfs_adaptive_t *a, uint16_t kind,
        lfs_block_t block, int error, uint32_t bytes);
#endif

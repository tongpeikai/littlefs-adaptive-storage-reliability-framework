#ifndef LFS_ADAPTIVE_WRITE_ATTRIBUTION_H
#define LFS_ADAPTIVE_WRITE_ATTRIBUTION_H
#include "../lfs.h"
void lfs_adaptive_program_record(lfs_adaptive_t *a, uint32_t bytes, int error,
        bool metadata);
#endif

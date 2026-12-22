#ifndef LFS_ADAPTIVE_PRESSURE_CONTROLLER_H
#define LFS_ADAPTIVE_PRESSURE_CONTROLLER_H
#include "../lfs.h"
uint16_t lfs_adaptive_pressure_update(lfs_adaptive_t *a,
        uint32_t used, uint32_t capacity);
#endif

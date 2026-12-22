#include "wear_profiler.h"
#include <stdint.h>

#define WEAR_SLOTS 64u
#define WEAR_UNKNOWN ((lfs_block_t)-1)

void lfs_adaptive_wear_erase(lfs_adaptive_t *a, lfs_block_t block) {
    uint32_t slot = block % WEAR_SLOTS;
    if (a->wear_ids[slot] == WEAR_UNKNOWN) {
        a->wear_saturations++;
        return;
    }
    if (a->wear_valid[slot] && a->wear_ids[slot] != block) {
        a->wear_valid[slot] = 0;
        a->wear_ids[slot] = WEAR_UNKNOWN;
        a->wear_collisions++;
        a->wear_saturations++;
        return;
    }
    a->wear_ids[slot] = block;
    a->wear_valid[slot] = 1;
    if (a->wear_slots[slot] != UINT16_MAX) a->wear_slots[slot]++;
    else a->wear_saturations++;
}

uint16_t lfs_adaptive_wear_score(const lfs_adaptive_t *a, lfs_block_t block,
        bool *known) {
    uint32_t slot = block % WEAR_SLOTS;
    *known = a->wear_valid[slot] && a->wear_ids[slot] == block;
    return *known ? a->wear_slots[slot] : 0;
}

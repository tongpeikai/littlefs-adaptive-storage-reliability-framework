#include "wear_profiler.h"
#include <stdint.h>

#define WEAR_SLOTS 64u
#define WEAR_EMPTY 0u
#define WEAR_VALID 1u
#define WEAR_COLLISION 2u

void lfs_adaptive_wear_erase(lfs_adaptive_t *a, lfs_block_t block) {
    uint32_t slot = block % WEAR_SLOTS;
    /* Accept callers restoring the legacy id/valid fields while keeping the
     * explicit state authoritative after the first observation. */
    if (a->wear_state[slot] == WEAR_EMPTY && a->wear_valid[slot])
        a->wear_state[slot] = WEAR_VALID;
    if (a->wear_state[slot] == WEAR_COLLISION) {
        a->wear_saturations++;
        return;
    }
    if (a->wear_state[slot] == WEAR_EMPTY) {
        a->wear_ids[slot] = block;
        a->wear_valid[slot] = 1;
        a->wear_state[slot] = WEAR_VALID;
        a->wear_slots[slot] = 1;
        return;
    }
    if (a->wear_ids[slot] != block) {
        a->wear_valid[slot] = 0;
        a->wear_state[slot] = WEAR_COLLISION;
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
    *known = (a->wear_state[slot] == WEAR_VALID ||
            (a->wear_state[slot] == WEAR_EMPTY && a->wear_valid[slot]))
            && a->wear_valid[slot] && a->wear_ids[slot] == block;
    return *known ? a->wear_slots[slot] : 0;
}

#include "allocation_policy.h"
#include "wear_profiler.h"

bool lfs_adaptive_choose_candidate(const lfs_adaptive_t *a,
        lfs_block_t candidate, lfs_block_t current, uint32_t distance,
        uint16_t *best_score, bool *selected) {
    bool ck, bk;
    uint16_t cw = lfs_adaptive_wear_score(a, candidate, &ck);
    uint16_t bw = lfs_adaptive_wear_score(a, current, &bk);
    *selected = false;
    if (!ck) return bk;
    /* Wear is primary; distance is a bounded tie-breaker. A one-cycle
     * advantage is required to avoid perturbing equal-cost first-free order. */
    uint32_t score = (uint32_t)cw * 1024u + distance;
    uint32_t best = (uint32_t)bw * 1024u + *best_score;
    if (!bk || score < best) {
        *best_score = (uint16_t)(distance > UINT16_MAX ? UINT16_MAX : distance);
        *selected = true;
        return true;
    }
    return false;
}

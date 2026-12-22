#include "resource_diagnostics.h"

void lfs_adaptive_event_record(lfs_adaptive_t *a, uint16_t kind,
        lfs_block_t block, int error, uint32_t bytes) {
    if (!a || !(a->flags & LFS_ADAPTIVE_DIAGNOSTIC)) return;
    uint32_t n = a->events_written++;
    if (n >= LFS_ADAPTIVE_EVENT_CAP) a->events_overwritten++;
    lfs_adaptive_event_t *e = &a->events[n % LFS_ADAPTIVE_EVENT_CAP];
    e->sequence = n; e->kind = kind; e->block = (uint16_t)block;
    e->result = error; e->value = bytes;
}

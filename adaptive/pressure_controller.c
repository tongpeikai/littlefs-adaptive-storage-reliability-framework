#include "pressure_controller.h"
uint16_t lfs_adaptive_pressure_update(lfs_adaptive_t *a,
        uint32_t used, uint32_t capacity) {
    if (!a || !capacity) return 0;
    uint32_t sample = used >= capacity ? 1000u : used * 1000u / capacity;
    a->pressure_ewma = (uint16_t)((7u*a->pressure_ewma + sample)/8u);
    if (!a->pressure_high && a->pressure_ewma >= 900) a->pressure_high=1;
    if (a->pressure_high && a->pressure_ewma <= 700) a->pressure_high=0;
    a->pressure_low = !a->pressure_high;
    if (a->pressure_cooldown) a->pressure_cooldown--;
    if (a->pressure_low && !a->pressure_cooldown) a->pressure_gc_budget=1;
    return a->pressure_ewma;
}

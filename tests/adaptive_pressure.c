#include "../lfs.h"
#include "../adaptive/pressure_controller.h"
#include <assert.h>
int main(void) {
    lfs_adaptive_t a; lfs_adaptive_reset(&a);
    assert(lfs_adaptive_pressure_update(&a,0,1000)<900 && !a.pressure_high);
    for (int i=0;i<40;i++) lfs_adaptive_pressure_update(&a,1000,1000);
    assert(a.pressure_high);
    for (int i=0;i<80;i++) lfs_adaptive_pressure_update(&a,0,1000);
    assert(!a.pressure_high && a.pressure_low);
    return 0;
}

#include "../lfs.h"
#include "../adaptive/latency_profiler.h"
#include <assert.h>
int main(void) {
    lfs_adaptive_t a; lfs_adaptive_reset(&a); a.flags=LFS_ADAPTIVE_LATENCY;
    lfs_adaptive_latency_record(&a,3,1); lfs_adaptive_latency_record(&a,17,2);
    lfs_adaptive_latency_record(&a,9,3); lfs_adaptive_latency_record(&a,5,4);
    assert(a.latency_max_read==3 && a.latency_max_prog==17);
    assert(a.latency_max_erase==9 && a.latency_max_sync==5);
    a.flags=0; lfs_adaptive_latency_record(&a,100,1);
    assert(a.latency_max_read==3);
    return 0;
}

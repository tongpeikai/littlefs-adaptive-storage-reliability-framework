#include "../lfs.h"
#include "../adaptive/resource_diagnostics.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    lfs_adaptive_t a,b; lfs_adaptive_reset(&a); lfs_adaptive_reset(&b);
    a.flags=LFS_ADAPTIVE_DIAGNOSTIC;
    for (int i=0;i<LFS_ADAPTIVE_EVENT_CAP+3;i++)
        lfs_adaptive_event_record(&a,(uint16_t)i,1,0,4);
    assert(a.events_written==LFS_ADAPTIVE_EVENT_CAP+3 && a.events_overwritten==3);
    assert(b.events_written==0 && b.events_overwritten==0);
    printf("adaptive_state_size=%zu\n", sizeof(lfs_adaptive_t));
    assert(sizeof(lfs_adaptive_t) <= 4096);
    return 0;
}

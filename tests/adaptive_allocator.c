#include "../lfs.h"
#include "../adaptive/wear_profiler.h"
#include "../adaptive/allocation_policy.h"
#include <assert.h>
int main(void) {
    lfs_adaptive_t a; bool selected, known;
    lfs_adaptive_reset(&a); a.flags=LFS_ADAPTIVE_WEAR|LFS_ADAPTIVE_ALLOC;
    a.wear_ids[1]=1; a.wear_valid[1]=1; a.wear_slots[1]=8;
    a.wear_ids[2]=2; a.wear_valid[2]=1; a.wear_slots[2]=1;
    assert(lfs_adaptive_wear_score(&a,1,&known)==8 && known);
    assert(lfs_adaptive_choose_candidate(&a,2,1,2,&a.wear_slots[1],&selected));
    assert(selected);
    a.wear_ids[2]=1; lfs_adaptive_wear_erase(&a,2);
    assert(a.wear_collisions==1 && !a.wear_valid[2]);
    assert(!lfs_adaptive_wear_score(&a,2,&known) || !known);
    return 0;
}

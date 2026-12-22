#include "../lfs.h"
#include "../adaptive/write_attribution.h"
#include <assert.h>
int main(void) {
    lfs_adaptive_t a; lfs_adaptive_reset(&a);
    lfs_adaptive_program_record(&a,64,0,true);
    lfs_adaptive_program_record(&a,32,-5,false);
    assert(a.programmed_bytes==96 && a.successful_programmed_bytes==64);
    assert(a.metadata_programmed_bytes==64 && a.file_programmed_bytes==32);
    assert(a.program_failures==1);
    return 0;
}

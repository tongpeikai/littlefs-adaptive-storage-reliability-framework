#include "write_attribution.h"
void lfs_adaptive_program_record(lfs_adaptive_t *a, uint32_t bytes, int error,
        bool metadata) {
    if (!a) return;
    a->programs++;
    a->programmed_bytes += bytes;
    if (error) a->program_failures++;
    else a->successful_programmed_bytes += bytes;
    if (metadata) a->metadata_programmed_bytes += bytes;
    else a->file_programmed_bytes += bytes;
}

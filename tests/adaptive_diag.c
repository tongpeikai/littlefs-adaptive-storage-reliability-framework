#include "lfs.h"
#include "bd/lfs_rambd.h"
#include <assert.h>
#include <string.h>
#include <stdio.h>

static uint8_t disk[16*4096];
static uint8_t read_cache[256], prog_cache[256], lookahead[32];

static struct lfs_rambd bd;
static uint32_t ticks;
static uint32_t test_clock(void *context) {
    (void)context;
    return ++ticks;
}

static struct lfs_config cfg(lfs_adaptive_t *a) {
    struct lfs_config c = {0};
    c.context = &bd;
    c.read = lfs_rambd_read; c.prog = lfs_rambd_prog;
    c.erase = lfs_rambd_erase; c.sync = lfs_rambd_sync;
    c.read_size = 16; c.prog_size = 16; c.block_size = 4096;
    c.block_count = 16; c.block_cycles = 10; c.cache_size = 256;
    c.lookahead_size = sizeof(lookahead); c.read_buffer = read_cache;
    c.prog_buffer = prog_cache; c.lookahead_buffer = lookahead;
    c.adaptive = a;
    return c;
}

int main(void) {
    lfs_t lfs; lfs_file_t file; lfs_adaptive_t a;
    lfs_adaptive_reset(&a);
    a.flags = LFS_ADAPTIVE_ALL;
    a.clock = test_clock;
    struct lfs_rambd_config bc = {16, 16, 4096, 16, disk};
    struct lfs_config c = cfg(&a);
    assert(lfs_rambd_create(&c, &bc) == 0);
    assert(lfs_format(&lfs, &c) == 0);
    assert(lfs_mount(&lfs, &c) == 0);
    assert(lfs_file_open(&lfs, &file, "a", LFS_O_WRONLY|LFS_O_CREAT) == 0);
    for (int i = 0; i < 100; i++) {
        uint8_t data[32]; memset(data, (uint8_t)i, sizeof(data));
        assert(lfs_file_write(&lfs, &file, data, sizeof(data)) >= 0);
    }
    assert(lfs_file_close(&lfs, &file) == 0);
    for (int i = 0; i < 80; i++) {
        char name[16]; uint8_t byte = (uint8_t)i;
        snprintf(name, sizeof(name), "f%d", i);
        assert(lfs_file_open(&lfs, &file, name, LFS_O_WRONLY|LFS_O_CREAT) == 0);
        assert(lfs_file_write(&lfs, &file, &byte, 1) == 1);
        assert(lfs_file_close(&lfs, &file) == 0);
    }
    assert(a.programs > 0 && a.erases > 0 && a.logical_bytes > 0);
    assert(a.events_written > LFS_ADAPTIVE_EVENT_CAP);
    assert(a.events_overwritten > 0);
    lfs_adaptive_snapshot_t snapshot;
    lfs_adaptive_snapshot(&a, &snapshot);
    assert(snapshot.logical_bytes == a.logical_bytes);
    assert(snapshot.programmed_bytes == a.programmed_bytes);
    assert(snapshot.events_overwritten == a.events_overwritten);
    /* Colliding fixed-capacity slots are intentionally excluded from the
     * trusted total; the collision counter explains the bounded loss. */
    assert(snapshot.wear_total <= a.erases);
    assert(snapshot.latency_p50 > 0);
    assert(snapshot.latency_p95 > 0);
    assert(snapshot.latency_p99 > 0);
    printf("logical=%llu programmed=%llu erased=%llu reads=%u programs=%u erases=%u "
            "p50=%u p95=%u p99=%u max=%u overwrites=%u pressure=%u\n",
            (unsigned long long)snapshot.logical_bytes,
            (unsigned long long)snapshot.programmed_bytes,
            (unsigned long long)snapshot.erased_bytes, snapshot.reads,
            snapshot.programs, snapshot.erases, snapshot.latency_p50,
            snapshot.latency_p95, snapshot.latency_p99, snapshot.latency_max,
            snapshot.events_overwritten, snapshot.pressure_ewma);
    assert(lfs_unmount(&lfs) == 0);
    assert(lfs_rambd_destroy(&c) == 0);
    return 0;
}

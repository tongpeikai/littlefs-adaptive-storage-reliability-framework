#include "lfs.h"
#include "bd/lfs_rambd.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t disk[128*4096], rc[256], pc[256], la[32];
static lfs_rambd_t bd; static uint32_t ticks;
static uint32_t clock_tick(void *p) { (void)p; return ++ticks; }
static struct lfs_config make_cfg(lfs_adaptive_t *a) {
    struct lfs_config c = {0}; c.context=&bd;
    c.read=lfs_rambd_read; c.prog=lfs_rambd_prog;
    c.erase=lfs_rambd_erase; c.sync=lfs_rambd_sync;
    c.read_size=16; c.prog_size=16; c.block_size=4096; c.block_count=32;
    c.block_cycles=1; c.cache_size=256; c.lookahead_size=sizeof(la);
    c.read_buffer=rc; c.prog_buffer=pc; c.lookahead_buffer=la; c.adaptive=a;
    return c;
}
static int open_write(lfs_t *l, const char *name, const void *p, size_t n) {
    lfs_file_t f; int e=lfs_file_open(l,&f,name,LFS_O_WRONLY|LFS_O_CREAT);
    if (!e) { e=lfs_file_write(l,&f,p,n)<0 ? -1 : 0; lfs_file_close(l,&f); }
    return e;
}
static int workload(lfs_t *l, const char *name) {
    uint8_t data[128]; memset(data, 0x5a, sizeof(data));
    if (!strcmp(name,"sequential")) {
        lfs_file_t f; if (lfs_file_open(l,&f,"seq",LFS_O_WRONLY|LFS_O_CREAT)) return -1;
        for (int i=0;i<128;i++) if (lfs_file_write(l,&f,data,sizeof(data))<0) return -1;
        return lfs_file_close(l,&f);
    } else if (!strcmp(name,"random")) {
        lfs_file_t f; if (lfs_file_open(l,&f,"rand",LFS_O_RDWR|LFS_O_CREAT)) return -1;
        for (int i=0;i<160;i++) { uint32_t x=(uint32_t)(i*1103515245u+12345u)%8192;
            if (lfs_file_seek(l,&f,x,LFS_SEEK_SET)<0 || lfs_file_write(l,&f,data,64)<0) return -1; }
        return lfs_file_close(l,&f);
    } else if (!strcmp(name,"small")) {
        for (int i=0;i<80;i++) { char n[16]; snprintf(n,sizeof(n),"f%d",i);
            if (open_write(l,n,data,17)) return -1; if (i%2) lfs_remove(l,n); }
        return 0;
    } else if (!strcmp(name,"pressure")) {
        lfs_file_t f;
        if (lfs_file_open(l,&f,"pressure",LFS_O_WRONLY|LFS_O_CREAT)) return -1;
        for (int i=0;i<900;i++) {
            if (lfs_file_write(l,&f,data,sizeof(data))<0) return -1;
            if ((i % 64) == 63 && lfs_file_sync(l, &f)<0) return -1;
        }
        if (lfs_file_sync(l, &f)<0) return -1;
        return lfs_file_close(l,&f);
    } else if (!strcmp(name,"imbalance")) {
        /* Deterministic pre-aging: repeatedly relocate one metadata log, then
         * allocate a small batch. This creates a bounded, reproducible wear
         * imbalance without hard-coding block numbers. */
        for (int i=0;i<120;i++) {
            if (open_write(l,"hot",data,32)) return -1;
            if (lfs_remove(l,"hot")) return -1;
        }
        for (int i=0;i<24;i++) { char n[16]; snprintf(n,sizeof(n),"b%d",i);
            if (open_write(l,n,data,32)) return -1; }
        return 0;
    }
    return -1;
}
int main(int argc, char **argv) {
    if (argc != 3) return 2;
    lfs_adaptive_t a; lfs_adaptive_reset(&a);
    if (!strcmp(argv[1],"on")) a.flags=LFS_ADAPTIVE_ALL;
    a.clock=clock_tick;
    struct lfs_config c=make_cfg(&a); struct lfs_rambd_config bc={16,16,4096,32,disk};
    lfs_t l; if (lfs_rambd_create(&c,&bc) || lfs_format(&l,&c) || lfs_mount(&l,&c)) return 3;
    if (!strcmp(argv[2],"imbalance")) {
        /* Equal initial profiler snapshot for baseline, OFF, and ON. */
        for (lfs_block_t i=0; i<64; i++) {
            a.wear_valid[i]=1; a.wear_ids[i]=i; a.wear_slots[i]=(uint16_t)(i%4);
        }
    }
    int rc0=workload(&l,argv[2]);
    int gcerr=0;
    lfs_adaptive_snapshot_t s;
    lfs_adaptive_snapshot(&a,&s); lfs_unmount(&l); lfs_rambd_destroy(&c);
    printf("%s,%s,%d,%d,%llu,%llu,%llu,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",argv[2],argv[1],rc0,gcerr,
        (unsigned long long)s.logical_bytes,(unsigned long long)s.programmed_bytes,
        (unsigned long long)s.erased_bytes,s.latency_p50,s.latency_p95,s.latency_p99,
        s.latency_max,s.allocation_failures,s.events_overwritten,s.wear_min,
        s.wear_max,s.wear_total,s.gc_runs,s.allocation_attempts,
        s.candidate_comparisons,s.strategy_selections,s.strategy_fallbacks);
    return rc0 ? 1 : 0;
}

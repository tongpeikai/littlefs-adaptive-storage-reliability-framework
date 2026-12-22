#include "lfs.h"
#include "bd/lfs_emubd.h"
#include <assert.h>
#include <setjmp.h>
#include <string.h>
#include <stdio.h>

static lfs_emubd_t bd; static jmp_buf jump; static volatile int cuts;
static void cut_power(void *p) { cuts++; longjmp(*(jmp_buf*)p, 1); }

int main(void) {
    static uint8_t r[256], p[256], la[32];
    static uint8_t expected[256]; int expected_len=0; lfs_adaptive_t a;
    lfs_adaptive_reset(&a); a.flags=LFS_ADAPTIVE_ALL;
    struct lfs_config c = {0}; c.context=&bd; c.read=lfs_emubd_read;
    c.prog=lfs_emubd_prog; c.erase=lfs_emubd_erase; c.sync=lfs_emubd_sync;
    c.read_size=16; c.prog_size=16; c.block_size=4096; c.block_count=32;
    c.block_cycles=10; c.cache_size=256; c.lookahead_size=sizeof(la);
    c.read_buffer=r; c.prog_buffer=p; c.lookahead_buffer=la; c.adaptive=&a;
    struct lfs_emubd_config b = {16,16,4096,32,0xff,0,
        LFS_EMUBD_BADBLOCK_PROGERROR,0,LFS_EMUBD_POWERLOSS_NOOP,
        cut_power,&jump,false,NULL,0,0,0};
    assert(lfs_emubd_create(&c,&b)==0);
    lfs_t l; assert(lfs_format(&l,&c)==0); assert(lfs_mount(&l,&c)==0);
    assert(lfs_unmount(&l)==0);
    int recoveries=0, scenario=0;
    /* Commit non-empty data before injecting faults; only this prefix is
     * required to survive a power loss. */
    assert(lfs_mount(&l,&c)==0);
    lfs_file_t seed; assert(lfs_file_open(&l,&seed,"data",
            LFS_O_WRONLY|LFS_O_CREAT|LFS_O_TRUNC)==0);
    uint8_t seed_data[16]; memset(seed_data,0xa5,sizeof(seed_data));
    assert(lfs_file_write(&l,&seed,seed_data,sizeof(seed_data))==sizeof(seed_data));
    assert(lfs_file_sync(&l,&seed)==0); assert(lfs_file_close(&l,&seed)==0);
    assert(lfs_unmount(&l)==0);
    memcpy(expected,seed_data,sizeof(seed_data)); expected_len=sizeof(seed_data);
    while (cuts < 64 && scenario < 128) {
        int cycle=++scenario;
        volatile int triggered=0;
        if (!setjmp(jump)) {
            /* Distinct fault positions, with enough committed operations to
             * make every selected position reachable. */
            lfs_emubd_setpowercycles(&c, 1 + ((cycle - 1) % 32));
            assert(lfs_mount(&l,&c)==0);
            lfs_file_t f; assert(lfs_file_open(&l,&f,"data",
                    LFS_O_WRONLY|LFS_O_CREAT|LFS_O_APPEND)==0);
            for (int i=0;i<8;i++) {
                uint8_t block[16]; memset(block,(uint8_t)(cycle+i),16);
                assert(lfs_file_write(&l,&f,block,16)==16);
                assert(lfs_file_sync(&l,&f)==0);
            }
            assert(lfs_file_close(&l,&f)==0); assert(lfs_unmount(&l)==0);
        } else {
            triggered=1;
        }
        lfs_emubd_setpowercycles(&c,0);
        assert(lfs_mount(&l,&c)==0);
        lfs_file_t f; int e=lfs_file_open(&l,&f,"data",LFS_O_RDONLY);
        assert(e==0); uint8_t got[256]; lfs_ssize_t n=lfs_file_read(&l,&f,got,sizeof(got));
        assert(n>=expected_len && n<=sizeof(got));
        assert(memcmp(got,expected,expected_len)==0);
        assert(lfs_file_close(&l,&f)==0);
        assert(lfs_unmount(&l)==0);
        if (triggered) recoveries++;
    }
    assert(cuts >= 64 && recoveries == cuts);
    assert(lfs_emubd_destroy(&c)==0);
    printf("powerloss,adaptive_on,%d,%d,%.3f\n", cuts, recoveries,
            cuts ? (double)recoveries / cuts : 0.0);
    return 0;
}

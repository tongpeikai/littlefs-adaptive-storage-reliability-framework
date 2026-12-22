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
    int recoveries=0;
    for (int cycle=1; cycle<=24; cycle++) {
        if (!setjmp(jump)) {
            lfs_emubd_setpowercycles(&c, 1);
            assert(lfs_mount(&l,&c)==0);
            lfs_file_t f; assert(lfs_file_open(&l,&f,"data",
                    LFS_O_WRONLY|LFS_O_CREAT|LFS_O_APPEND)==0);
            for (int i=0;i<8;i++) {
                uint8_t block[16]; memset(block,(uint8_t)(cycle+i),16);
                assert(lfs_file_write(&l,&f,block,16)==16);
                assert(lfs_file_sync(&l,&f)==0);
                if (expected_len+16 <= (int)sizeof(expected)) {
                    memcpy(expected+expected_len,block,16); expected_len+=16;
                }
            }
            assert(lfs_file_close(&l,&f)==0); assert(lfs_unmount(&l)==0);
        }
        lfs_emubd_setpowercycles(&c,0);
        assert(lfs_mount(&l,&c)==0);
        lfs_file_t f; int e=lfs_file_open(&l,&f,"data",LFS_O_RDONLY);
        assert(e==0); uint8_t got[256]; lfs_ssize_t n=lfs_file_read(&l,&f,got,sizeof(got));
        assert(n>=expected_len && n<=sizeof(got));
        assert(memcmp(got,expected,expected_len)==0);
        assert(lfs_file_close(&l,&f)==0);
        assert(lfs_unmount(&l)==0);
        recoveries++;
    }
    assert(cuts >= 24 && recoveries == cuts);
    assert(lfs_emubd_destroy(&c)==0);
    printf("powerloss,adaptive_on,%d,%d,%.3f\n", cuts, recoveries,
            cuts ? (double)recoveries / cuts : 0.0);
    return 0;
}

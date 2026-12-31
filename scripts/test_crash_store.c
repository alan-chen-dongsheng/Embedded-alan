/* Native mock NOR, linked only with crash_store.c. */
#include <assert.h>
#include <string.h>
#include "crash_store.h"
static unsigned char flash[65536];
static int fail;
int crash_valid(const CrashRecord *r) {
    return r->magic == CRASH_MAGIC && r->length <= sizeof(r->data) && r->crc == r->data[0];
}
int crash_flash_read(uint32_t a, void *p, unsigned n) {
    assert(a >= CRASH_FLASH_BASE && a+n <= 0x1000000);
    memcpy(p, flash+(a-CRASH_FLASH_BASE), n);
    return 1;
}
int crash_flash_program(uint32_t a, const void *p, unsigned n) {
    assert(a >= CRASH_FLASH_BASE && a+n <= 0x1000000 && (a & 255)+n <= 256);
    if (fail && !(a & 16383)) return 0;
    unsigned char *dst = flash+(a-CRASH_FLASH_BASE);
    for (unsigned i=0; i<n; ++i) assert(dst[i] == 255);
    memcpy(dst,p,n);
    return 1;
}
int main(void) {
    static CrashRecord r;
    memset(flash,255,sizeof(flash));
    assert(crash_store(&r) == STORE_EMPTY);
    r.magic=CRASH_MAGIC;
    r.length=sizeof(r.data);
    assert(crash_store(&r) == STORE_SAVED);
    assert(crash_store(&r) == STORE_DUPLICATE);
    r.crc=r.data[0]=1;
    fail=1;
    assert(crash_store(&r) == STORE_IO_ERROR);
    r.magic=0;
    assert(crash_store(&r) == STORE_RESTORED && r.crc == 0);
    fail=0;
    for (int i=2; i<5; ++i) {
        r.crc=r.data[0]=i;
        assert(crash_store(&r) == (i==4 ? STORE_FULL : STORE_SAVED));
    }
    r.magic=0;
    assert(crash_store(&r) == STORE_RESTORED && r.crc == 3);
}

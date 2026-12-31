/* Append-only journal. Program the first page with magic last, after the payload. */
#include "crash_store.h"
#include <string.h>
#include <stddef.h>

_Static_assert(sizeof(CrashRecord) == 16384, "slot size");
static CrashRecord scratch;

static int empty_slot(void)
{
    const unsigned char *p = (const unsigned char *)&scratch;
    for (unsigned i = 0; i < sizeof(scratch); ++i)
        if (p[i] != 0xff) return 0;
    return 1;
}

enum StoreStatus crash_store(CrashRecord *r)
{
    int pending = crash_valid(r);
    int last = -1;
    for (unsigned i = 0; i < CRASH_SLOTS; ++i) {
        if (!crash_flash_read(CRASH_FLASH_BASE+i*sizeof(*r), &scratch, sizeof(scratch)))
            return STORE_IO_ERROR;
        if (empty_slot()) continue;
        last = (int)i; /* Never reuse a partial write. */
        if (!pending && crash_valid(&scratch)) *r = scratch;
    }
    if (!pending) return crash_valid(r) ? STORE_RESTORED : STORE_EMPTY;
    unsigned length = offsetof(CrashRecord, data)+r->length;
    if (last >= 0) {
        if (!crash_flash_read(CRASH_FLASH_BASE+last*sizeof(*r), &scratch, sizeof(scratch)))
            return STORE_IO_ERROR;
        if (!memcmp(r, &scratch, length)) return STORE_DUPLICATE;
    }
    if ((unsigned)(last+1) >= CRASH_SLOTS) return STORE_FULL;
    uint32_t base = CRASH_FLASH_BASE+(last+1)*sizeof(*r);
    const unsigned char *src = (const unsigned char *)r;
    for (unsigned offset = 256; offset < length; offset += 256) {
        unsigned n = length-offset;
        if (!crash_flash_program(base+offset, src+offset, n < 256 ? n : 256))
            return STORE_IO_ERROR;
    }
    if (!crash_flash_program(base, src, length < 256 ? length : 256) ||
        !crash_flash_read(base, &scratch, length) || memcmp(r, &scratch, length))
        return STORE_IO_ERROR;
    return STORE_SAVED;
}

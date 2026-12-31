#include "bsp_coredump.h"
#include "stm32f4xx.h"
#include <CrashCatcher.h>
#include "CrashCatcherPriv.h"
#include <string.h>

_Static_assert(offsetof(CrashRecord, data) == 128, "Host format");
CrashRecord crash_record __attribute__((section(".crash"), aligned(8)));
extern const unsigned char __build_note[];
static CrashCatcherMemoryRegion regions[3];
static int failed;
volatile uint32_t crash_reset_flags;

void crash_boot(void)
{
    crash_reset_flags = RCC->CSR;
    RCC->CSR |= RCC_CSR_RMVF;
}

static uint32_t checksum(const CrashRecord *r)
{
    uint32_t crc = ~0u;
    const unsigned char *p = (const unsigned char *)r + 12;
    for (unsigned i = 0; i < 116 + r->length; ++i) {
        crc ^= *p++;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((0u - (crc & 1)) & 0xedb88320u);
    }
    return ~crc;
}

int crash_valid(const CrashRecord *r)
{
    return r->magic == CRASH_MAGIC && r->version == 1 &&
           r->length <= sizeof(r->data) && checksum(r) == r->crc;
}

static void commit(void)
{
    crash_record.crc = checksum(&crash_record);
    __DMB();
    crash_record.magic = CRASH_MAGIC;
    __DSB();
}

static void begin(const uint32_t *ctx, unsigned why, unsigned line, const char *name)
{
    CrashRecord *r = &crash_record;
    r->magic = 0;
    __DMB();
    memset(r, 0, offsetof(CrashRecord, data));
    r->version = 1;
    memcpy(r->build, __build_note + 16, 20);
    r->reason = why;
    r->line = line;
    r->ipsr = ctx[2] & 511;
    r->reset = crash_reset_flags;
    r->exc_return = ctx[11];
    r->msp = ctx[0];
    r->psp = ctx[1];
    r->cfsr = SCB->CFSR;
    r->hfsr = SCB->HFSR;
    r->mmfar = SCB->MMFAR;
    r->bfar = SCB->BFAR;
    memcpy(r->task, name, 16);
    failed = 0;
}

void crash_invalid(const uint32_t *ctx, unsigned why, unsigned line, const char *name)
{
    begin(ctx, why, line, name);
    commit(); /* Metadata only. Do not dereference a broken exception frame. */
}

static unsigned region(unsigned index, uint32_t sp, uint32_t end, uint32_t max)
{
    if ((sp & 3) || sp < 0x20000000 || sp >= end || end > 0x20030000) return index;
    if (end-sp > max) end = sp+max;
    regions[index] = (CrashCatcherMemoryRegion){sp, end, CRASH_CATCHER_BYTE};
    return index+1;
}

void crash_save(const uint32_t *ctx, unsigned why, unsigned line, const char *name, uint32_t top)
{
    begin(ctx, why, line, name);
    unsigned n = region(0, ctx[0], 0x20030000, 3072);
    if (ctx[11] & 4) n = region(n, ctx[1], top, 12288);
    regions[n].startAddress = UINT32_MAX;
    CrashCatcher_Entry((const CrashCatcherExceptionRegisters *)ctx);
}

void CrashCatcher_DumpStart(const CrashCatcherInfo *info) { (void)info; }
const CrashCatcherMemoryRegion *CrashCatcher_GetMemoryRegions(void) { return regions; }

void CrashCatcher_DumpMemory(const void *src, CrashCatcherElementSizes width, size_t count)
{
    CrashRecord *r = &crash_record;
    size_t n = width * count;
    if (n > sizeof(r->data)-r->length) { failed = 1; return; }
    if (width == CRASH_CATCHER_WORD) {
        const volatile uint32_t *reg = src;
        for (unsigned i = 0; i < count; ++i) {
            uint32_t v = reg[i];
            memcpy(r->data+r->length+4*i, &v, 4);
        }
    } else memcpy(r->data+r->length, src, n);
    r->length += n;
}

CrashCatcherReturnCodes CrashCatcher_DumpEnd(void)
{
    if (!failed) commit();
    return CRASH_CATCHER_EXIT;
}

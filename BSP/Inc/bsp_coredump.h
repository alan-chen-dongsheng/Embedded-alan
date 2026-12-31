#pragma once
#include <stdint.h>
#define CRASH_MAGIC 0x31445243u
typedef struct {
    uint32_t magic, length, crc, version;
    uint8_t build[20];
    uint32_t reason, line, ipsr, reset, exc_return, cfsr, hfsr, mmfar, bfar;
    char task[16];
    uint32_t msp, psp, reserved[8];
    uint8_t data[16384-128];
} CrashRecord;
extern CrashRecord crash_record;
int crash_valid(const CrashRecord *);
void crash_boot(void);
void crash_save(const uint32_t *, unsigned, unsigned, const char *, uint32_t);
void crash_invalid(const uint32_t *, unsigned, unsigned, const char *);

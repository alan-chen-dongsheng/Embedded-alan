#pragma once
#include "bsp_coredump.h"

#define CRASH_FLASH_BASE 0xff0000u
#define CRASH_SLOTS 4u
enum StoreStatus {
    STORE_EMPTY, STORE_SAVED, STORE_DUPLICATE, STORE_RESTORED,
    STORE_FULL, STORE_IO_ERROR, STORE_WRONG_DEVICE
};
int crash_flash_read(uint32_t addr, void *buf, unsigned size);
int crash_flash_program(uint32_t addr, const void *buf, unsigned size);
enum StoreStatus crash_store(CrashRecord *record);
void crash_persist_boot(void);

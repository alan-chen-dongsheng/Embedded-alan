/* Included by FreeRTOS tasks.c. No locks or public API calls on a damaged stack. */
int fault_task_bounds(uint32_t *lo, uint32_t *hi, char *name)
{
    const TCB_t *t = pxCurrentTCB;
    uintptr_t a = (uintptr_t)t;
    if ((a & 3) || a < 0x20000000u || a > 0x20030000u - sizeof(*t)) return 0;
    *lo = (uintptr_t)t->pxStack;
    *hi = (uintptr_t)t->pxEndOfStack + 4;
    for (unsigned i = 0; i < 15 && i < configMAX_TASK_NAME_LEN; ++i)
        if (!(name[i] = t->pcTaskName[i])) break;
    return *lo >= 0x20000000u && *lo < *hi && *hi <= 0x20030000u && !((*lo | *hi) & 3);
}

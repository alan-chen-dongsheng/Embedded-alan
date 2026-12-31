#include "stm32f4xx.h"
#include <stddef.h>

#include "bsp_coredump.h"
volatile uint32_t crash_waiting;
static volatile unsigned reason, source_line;
extern char _sstack, _estack;
extern int fault_task_bounds(uint32_t *, uint32_t *, char *);
extern size_t cm_backtrace_call_stack_any(uint32_t *, size_t, uint32_t, uint32_t, uint32_t);

void fault_raise(unsigned code, unsigned line)
{
    reason = code;
    source_line = line;
    __asm volatile("udf #0");
    for (;;) {}
}
void vApplicationMallocFailedHook(void) { fault_raise(2, 0); }
void vApplicationStackOverflowHook(void *task, char *name) { fault_raise(3, 0); }

/* HAL ticks, locks, malloc and printf are unsafe here. */
static void emit(const char *s)
{
    if (!(RCC->APB2ENR & RCC_APB2ENR_USART1EN) || !(USART1->CR1 & USART_CR1_TE)) return;
    while (*s) {
        unsigned timeout = 100000;
        while (!(USART1->SR & USART_SR_TXE)) if (!--timeout) return;
        USART1->DR = (uint8_t)*s++;
    }
}

static void field(const char *label, uint32_t x)
{
    char digits[9] = {0};
    for (unsigned i = 0; i < 8; ++i) digits[i] = "0123456789abcdef"[(x >> (28-4*i)) & 15];
    emit(label);
    emit(digits);
}

/* Saved layout: MSP, PSP, xPSR, r4-r11, EXC_RETURN. */
void fault_capture(const uint32_t *ctx)
{
    uint32_t lo = 0, hi = 0, calls[24];
    char name[16] = {0};
    int valid_task = fault_task_bounds(&lo, &hi, name);
    int psp = (ctx[11] & 4) != 0;
    uint32_t sp = ctx[psp], bytes = (ctx[11] & 16) ? 32 : 104;
    if (!psp) {
        lo = (uintptr_t)&_sstack;
        hi = (uintptr_t)&_estack;
    } else if (!valid_task) hi = 0;
    int frame_ok = !(sp & 3) && sp >= 0x20000000 && sp <= 0x20030000 - bytes &&
                   !(SCB->CFSR & 0x3838);
    if (frame_ok) {
        crash_save(ctx, reason, source_line, name, hi);
    } else {
        crash_invalid(ctx, reason, source_line, name);
    }
    emit("\r\nFAULT task="); emit(name);
    field(" IPSR=", ctx[2] & 511); field(" reason=", reason); field(" line=", source_line);
    field(" CFSR=", SCB->CFSR); field(" HFSR=", SCB->HFSR);
    field(" BFAR=", SCB->BFAR); field(" MMFAR=", SCB->MMFAR);
    field(" SP=", sp);
    if (frame_ok) {
        const uint32_t *frame = (const uint32_t *)sp;
        field(" PC=", frame[6]); field(" LR=", frame[5]);
        sp += bytes + ((frame[7] & 512) ? 4 : 0);
        if (sp >= lo && sp < hi) {
            size_t n = cm_backtrace_call_stack_any(calls, 24, sp, lo, hi-lo);
            for (unsigned i = 0; i < n; ++i) field(" RET=", calls[i]);
        }
    } else emit(" invalid-frame");
    emit("\r\n");
    crash_waiting = CRASH_MAGIC;
    __DSB();
    for (;;) __WFI();
}

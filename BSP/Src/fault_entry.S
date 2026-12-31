.syntax unified
.thumb
.global fault_entry
.type fault_entry,%function
.thumb_func
fault_entry:
    cpsid i
    mrs r1, msp
    mrs r2, psp
    mrs r3, xpsr
    ldr sp, =g_crashCatcherStack+4096
    push.w {r1-r11,lr}
    mov r0, sp
    b fault_capture

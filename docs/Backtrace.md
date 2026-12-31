# F429 V1 异常日志

USART1 115200 8N1。保存串口文本后运行 `python scripts/decode_backtrace.py crash.log --elf build/Debug/alan-stm32.elf`。使用与实板完全匹配的 Debug ELF。PC 是异常帧地址，异步错误时可能已越过出错指令。LR 可能是异常返回码，RET 是 CmBacktrace 栈扫描候选，不能保证顺序和完整性。

IPSR 3/4/5/6 分别为 HardFault、MemManage、BusFault、UsageFault。reason 0 表示硬件异常，1 为 configASSERT，2 为分配失败，3 为任务栈溢出，4 为 LVGL 断言。软件路径通过 UDF 进入异常，因此会出现 UNDEFINSTR。line 为十六进制行号。只有 CFSR 的 bit 7/15 置位时才采信 MMFAR/BFAR。

向量表直接跳到 fault_entry。重新生成启动代码后检查四个向量。异常栈独立，串口轮询有超时，异常后停留等待导出。严重栈损坏、二次异常和 USART 未就绪时日志可能不完整。

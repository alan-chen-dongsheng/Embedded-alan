# F429 V1 故障现场

异常向量切到独立 4 KiB 栈，使用 CrashCatcher v3 二进制格式。CCM 尾部 16 KiB (0x1000C000) 为 NOLOAD，含 128 字节 CRD1 头、ELF Build ID、任务名、异常状态、上一次启动的 RCC_CSR、栈和浮点上下文。CRC32 覆盖偏移 12 到记录末尾。最后发布 magic。无效帧只保留头信息。复位标志位 29/30 对应独立/窗口看门狗，不能凭此还原复位前的 PC。

记录只保留最近一次故障。掉电、再次异常、启动代码清零 CCM 都可能丢失。保持供电，先导出再重启。内存可能包含隐私或凭据，报告保存在忽略的 build 目录。保留对应 ELF 和 map，发布版如需源码行号须保留调试信息。

## Windows 离线调试

使用 DAPLink.md 中的 pyOCD 虚拟环境和自带 pyelftools。首次安装执行以下 PowerShell 命令。CrashDebug 来自 adamgreen/CrashDebug，安装脚本固定上游提交并核对两个二进制的 SHA-256，工具在仓库外。

~~~powershell
.\scripts\install_crashdebug.ps1
$p = 'C:\STM32\pyocd\Scripts\python.exe'
& $p scripts/dump_coredump.py --full --out build/case1
& $p scripts/analyze_coredump.py build/case1
& $p scripts/analyze_coredump.py build/case1 --interactive
~~~

先释放探针。输出目录必须是新目录。去掉 --full 仅导出 MiniDump，或用 --record 路径导入已保存的 CRD1。--full 先保存 MiniDump，再检查原异常等待标志和板端 Build ID，读取 192 KiB SRAM 与 64 KiB CCM。必要时追加 --sdram 0xd0000000 0xbb800 指定区域。仅在确认 FMC 正常时读取。完整现场中的 RAM 是导出时的状态，外设与 DMA 仍可能变化。交互模式支持 bt full、frame、info locals、p 等只读分析。无法继续执行。只打开可信的归档。

## FreeRTOS

运行 & $p scripts/freertos_dump.py build/case1 解析完整转储。依赖 Debug ELF 的 tasks.c DWARF 和当前 GCC/ARM_CM4F 端口。tasks.json 列出就绪、阻塞、挂起和待删除链表中的任务、TCB、优先级、栈边界、PC/LR 和推测的返回地址。headroom 为当时 SP 距栈底的字节数，不是历史最小剩余量。中断现场、损坏链表和栈异常会标记警告。候选地址可能包含普通数据，不能视作精确展开。

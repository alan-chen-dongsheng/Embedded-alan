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

## VS Code

通过 Tasks: Run Task 选择 Crash: MiniDump report 或 Crash: Full report + LCD。后者仅在现场仍在时使用，若总线或 SDRAM 故障请只读 MiniDump。屏幕为导出时刻的画面，截图失败不影响归档。每次生成独立 build/crashes 子目录。已有目录可用 & $p scripts/crash_report.py --case build/case1 重分析。

报告会把最近一次有效现场复制至 build/offline，来源见 source.txt。在运行和调试中选 alan-stm32 - CoreDump Offline Debug，需要 C/C++ 扩展。此入口仅连接本地 CrashDebug 管道，不能运行、单步或修改目标。切换现场前结束旧会话。若异常帧无效，只生成元数据报告，离线入口仍指向前一个有效现场。

## V1 外部 Flash 持久化（可选）

依据 V1 核心板原理图第 3 页 U1、原厂 V1 SPI5 示例和 W25Q128FV 手册第 8 章，使用 PF6/7/8/9 作 CS/CLK/MISO/MOSI，启动时 GPIO 模拟 SPI 模式 0。仅接受 JEDEC EF4018。默认关闭。**先确认最后 64 KiB（0xFF0000 至 0xFFFFFF）已专门划给故障日志**，即使内容全为 FF 也不代表分区空闲。确认后在 VS Code CMake Configure Args 增加 -DCRASH_W25Q128=ON，重新配置并构建。关闭时显式设置 OFF，CMake 缓存会记住选择。

异常期间只写 CCM。保留供电并复位后，在 App_Init 前将有效 CCM 记录追加到外部 Flash，随后掉电才可恢复。若异常后直接断电或固件没有再次启动，不保证保存。CCM 无记录时从最后一个有效槽恢复，通过 MiniDump 任务读取，仍需原 ELF。使用四个 16 KiB 槽，数据先写、头页最后写、回读核对，重复记录跳过，中断写入的非空槽不重用。满后 STORE_FULL，不自动擦除。可通过 crash_store_status 查看结果。启用增加约 16 KiB 内部 SRAM。板上写入尚未实测。

## 无板回归

以下命令在工程根目录运行，使用 Debug ELF、pyOCD 环境和本机 GCC。Unicorn 只用于仿真，不参与实际下载。输出目录需要未使用过的名称。

~~~powershell
$p = 'C:\STM32\pyocd\Scripts\python.exe'
& $p -m pip install --target build/host-test unicorn
$env:PYTHONPATH = 'build/host-test'
& $p scripts/test_coredump.py
& $p scripts/test_freertos_dump.py
& $p scripts/test_fault_elf.py
& $p scripts/dump_coredump.py --record build/synthetic-crash.bin --out build/test-case
& $p scripts/analyze_coredump.py build/test-case
gcc -Wall -Werror -IBSP/Inc scripts/test_crash_store.c BSP/Src/crash_store.c -o build/test_store.exe
.\build\test_store.exe
~~~

合成异常帧的 PC 指向 main，仅用于验证从向量入口到 GDB 的数据格式。仿真不会验证实板供电、看门狗、FPU 延迟压栈、串口或 NOR 时序。

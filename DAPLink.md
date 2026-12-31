# EEMaker DAPLink 普通款连接野火挑战者 V1

本板使用 STM32F429IGTx。开发板独立 USB 供电，探针通过 USB Type-C 数据线连接电脑。**只接 GND、SDO、SCK 三根线，调试协议选 SWD。** V1 底板 J4 虽标有 20PIN-JTAG，也可以走 SWD。

## 确认探针型号

按 [EEMaker《DAPLINK 使用说明》](https://www.yuque.com/eemaker/wiki/dpik08nghrpopgwg) 的普通款规格，本探针使用全速 USB，支持 SWD 和虚拟串口，调试电平为 3.3 V，无电气隔离。不要套用 HS 高速款的 JTAG 接线或 ISO 隔离款的电平选择说明。

正对探针面板，让 DAPLINK 字样正向、双排插针朝下。按面板丝印从左向右读。

| 排位 | 1 | 2 | 3 | 4 | 5 |
| --- | --- | --- | --- | --- | --- |
| 靠面板内侧 | 5V | 3V3 | GND | RX | TX |
| 靠外缘，本次使用 | 3V3 | SCK | GND | SDO | RST |

厂商通用四线示例包含 3V3 供电线。普通款的两个 3V3 和一个 5V 均为**电源输出**。本板已有独立供电，所以三个电源脚都留空，只共地。5V 标记不代表支持 5 V 调试电平。

## 先认方向，再接线

断开开发板和探针的 USB 电源。正对开发板 J4 的插口看进去，让塑料外壳的定位缺口朝上。**右上角是 1 脚，从右往左数。** 下图是板端视角，从焊接面看会左右颠倒。

~~~text
                    定位缺口
                       ↓
       ┌─────────────     ─────────────┐
上排   │ 19 17 15 13 11  9  7  5  3  1 │
下排   │ 20 18 16 14 12 10  8  6  4  2 │
       └───────────────────────────────┘
                                     ↑
                                  从这列数
~~~

| 本次线色 | DAPLink 丝印 | 板端 J4 | 从右数 | 功能 |
| --- | --- | --- | --- | --- |
| 橙 | GND | 4 | 下排第 2 列 | 共地 |
| 红 | SDO | 7 | 上排第 4 列 | TMS / SWDIO，PA13 |
| 黄 | SCK | 9 | 上排第 5 列 | TCK / SWCLK，PA14 |
| 棕 | RST | 15 | 上排第 8 列 | NRST，可选，首次连接留空 |
| 绿 | 3V3 | 不接 | — | 板端独立供电，线头绝缘 |

探针上选标有 **3V3、SCK、GND、SDO、RST** 的一排。线色只对应这套排线，换探针时按实际丝印和说明书核对。不要把探针的 5V 或 3V3 输出接到已供电的板上。若换用要求 VTref 的探针，按该探针手册连接目标电压检测端。

核对后先给开发板供电，再连接 DAPLink。使用 ST-LINK 排线时先拆掉 DAPLink，避免两个探针同时驱动 SWD。

## 选择连接方式

| 用途 | 操作与限制 |
| --- | --- |
| 本板烧录与识别 | 使用 CMSIS-DAP + SWD。OpenOCD 已实测，建议从 1 MHz 开始。使用 Keil MDK 时，在 Debug 中选择 CMSIS-DAP Debugger，进入 Settings 选择 SWD，检查 SW Device 列表。 |
| 查看串口日志 | 另接探针 RX 到目标板 TX、TX 到目标板 RX，共用 GND。使用 3.3 V 串口，避免多个发送端同时驱动同一 RX。Windows 10/11 通常自动识别虚拟串口，端口号以设备管理器为准。 |
| U 盘拖拽烧录 | 厂商说明拖拽烧录依赖探针固件内置的目标芯片算法。当前未确认该固件支持 STM32F429IGTx，**不要直接把 BIN 或 HEX 拖入 DAPLINK 盘**。本板使用 OpenOCD 烧录成功，不能据此推断拖拽也兼容。 |

本机曾在 DAPLINK 盘的 `DETAILS.TXT` 中读到接口固件版本 0258，列出 MSD、CDC、HID 和 WebUSB。更换探针或更新固件后应重新核对。下方命令只用 HID，无需打开串口或浏览器。

## 用 OpenOCD 检查连接

本机 PowerShell 可直接运行下面的命令。它通过 CMSIS-DAP HID 读取芯片 ID 和 Flash 容量，不执行复位、擦除或烧录。换电脑时修改 OpenOCD 路径，使用同一安装目录内的 scripts。

~~~powershell
$root = 'C:\Espressif\tools\openocd-esp32\v0.12.0-esp32-20260831\openocd-esp32'
& "$root\bin\openocd.exe" -s "$root\share\openocd\scripts" `
  -f interface/cmsis-dap.cfg `
  -c 'cmsis-dap backend hid; transport select swd; adapter speed 1000' `
  -c 'swd newdap chip cpu -expected-id 0x2ba01477; dap create chip.dap -chain-position chip.cpu' `
  -c 'target create chip.mem mem_ap -dap chip.dap -ap-num 0' `
  -c 'gdb port disabled; tcl port disabled; telnet port disabled; init' `
  -c 'echo [read_memory 0xe0042000 32 1]; echo [read_memory 0x1fff7a22 16 1]; shutdown'
~~~

| 本板实测 | 含义 |
| --- | --- |
| SWD DPIDR 0x2BA01477 | 调试端口有响应 |
| 0x20016419 | 芯片标识，低 12 位为 0x419，同系列多个型号共用 |
| 0x400 | 容量寄存器以 KiB 为单位，1024 KiB 即 1 MiB |

## 用 pyOCD 调试和预览实板屏幕

pyOCD 和 OpenOCD 共用同一支 DAPLink，一次只运行一个会话。本机已在独立 Python 环境安装 pyOCD 0.47.0。迁移到其他 Windows 电脑时，可用以下 PowerShell 命令重建环境。

~~~powershell
python -m venv C:\STM32\pyocd
& C:\STM32\pyocd\Scripts\python.exe -m pip install pyocd==0.47.0
~~~

- **烧录调试**：选择 `alan-stm32 - Flash and debug (pyOCD SWD)` 后按 F5。此操作会写入 Debug 固件。使用内置目标 stm32f429xg、1 MHz SWD、软件复位及本机 GDB 端口 3334。
- **截屏预览**：先结束调试并确保板上 LCD 程序正在运行。用 Tasks: Run Task → `pyOCD: Capture and preview LCD`，在 VS Code 中打开单帧 PNG。只保存可选 `pyOCD: Capture LCD (PNG)`。动态画面可能跨帧。

也可以在工程根目录运行 [截屏脚本](scripts/dump_screen_pyocd.py)。默认以 4 MHz 分块读取当前 LTDC 图层，输出到 `build/screenshot_pyocd.png`。可追加 `--speed 1000` 降速或 `-o build/page.png` 改名。

~~~powershell
& C:\STM32\pyocd\Scripts\python.exe scripts/dump_screen_pyocd.py
~~~

## 连接失败时

- 若 F5 报 `doStepStartGdbServer` 和 `spawn ... ENOENT`，检查 launch.json。将 OpenOCD 的 bin 目录填入 `serverCwd`，`serverExe` 只填 `openocd.exe`，用 `${workspaceFolder}/.vscode/daplink.cfg` 定位工程配置。tasks.json 的 process 任务仍使用完整程序路径。

- 只看到 DAPLINK 盘符或 COM 口时，电脑仅确认了探针。SWD 不需要选择串口。
- 出现 cannot read IDR 时，断电复查缺口方向和共地，尤其注意红线接 7、橙线接 4。
- 已读到 DPIDR，但 MEM-AP 报错或容量为零时，先停止烧录。关闭其他调试会话，重新插紧杜邦线，将 adapter speed 降至 500，再重复读取。此前的间歇性错误未确定唯一原因。
- 需要复位下连接时，断电补接棕线至 15 脚，确认工具支持硬件复位。3 脚 NTRST 不能替代 15 脚 NRST。

## 在 Windows 版 VS Code 中使用

直接打开含有本文件的 `alan-stm32` 文件夹。连接普通款 DAPLink 后，按以下用途选择入口。检测、烧录和调试不能同时占用探针。

| 用途 | VS Code 操作 |
| --- | --- |
| 只读识别 | Ctrl+Shift+P → Tasks: Run Task → `DAPLink: Check connection (read only)`。预期输出为 `DBGMCU_IDCODE = 0x20016419, Flash = 1024 KiB`。 |
| 烧录后直接运行 | Tasks: Run Task → `DAPLink: Build, flash and run (Debug)`。构建 Debug 固件，写入、校验并复位运行。 |
| 烧录并调试 | Ctrl+Shift+D → `alan-stm32 - Flash and debug (DAPLink SWD)` → F5。目标停在 main，按 F5 继续，Shift+F5 结束。 |

**后两个入口会覆盖当前板上程序。** 使用本项目的 `build/Debug/alan-stm32.elf`，不要与独立 LED 工程混用。原有 ST-LINK 和模拟器入口仍可选。

[启动配置](.vscode/launch.json) 使用 STM32Cube 的通用 GDB Server 调试适配器、Arm GDB 和 OpenOCD，GDB 端口为 3333。[任务](.vscode/tasks.json) 与启动配置共用 [DAPLink 配置](.vscode/daplink.cfg)。本机使用 Windows 绝对路径，迁移时同步检查两份 JSON 中的 OpenOCD 程序和脚本目录，以及启动配置中的 GDB 和 SVD 路径。

本次 DAPLink 三线连接已在同一块 V1 板上完成 1 MiB 内部 Flash 双读备份，并以 1 MHz 烧录独立的 F429-V1-LED 工程，回读与固件一致。该测试未覆盖 alan-stm32 主工程的下载和断点调试。

接线依据为仓库 [V1 底板原理图第 2 页 J4](../../2-开发板硬件资料_原理图_尺寸图_封装库_规格书/F429_F767_挑战者_V1/原理图/F429_767_挑战者V1底板-原理图.pdf) 和 [ST UM1075 的 20 针接口图](https://www.st.com/resource/en/user_manual/um1075-stsw-link007.pdf#page=14)。

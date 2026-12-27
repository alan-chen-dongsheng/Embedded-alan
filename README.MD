# alan-stm32

野火 STM32F429 挑战者 **V1**（STM32F429IGT6，Cortex-M4F）的 CubeMX CMake 工程，运行 FreeRTOS + LVGL 9.6.1。固件通过 LTDC 驱动 800×480 RGB 屏幕，使用 SDRAM 双帧缓冲，支持 GTxxx 触摸、USART1 日志输出和板载 RED LED 控制。`UI/` 中的界面代码同时供固件与 PC 端 SDL2 模拟器复用。

> 本文档针对 V1 板卡。V1 与 V2 的核心板、底板和外设可能不同，接线和烧录前请核对对应版本原理图。

## 硬件与软件配置

### 板级资源

| 项目 | 配置 |
| --- | --- |
| MCU | STM32F429IGT6，LQFP176，Cortex-M4F，系统主频 168 MHz |
| 显示 | LTDC RGB 屏幕，800×480，RGB565 |
| 帧缓冲 | 外部 SDRAM 双缓冲，LVGL DIRECT 模式，前/后台各 `0xBB800` 字节，起始地址 `0xD0000000` / `0xD00C0000` |
| 触摸 | GTxxx 触摸控制器，I2C2（SCL `PH4`，SDA `PH5`，INT `PD13`，RST `PD11`） |
| 调试串口 | USART1，TX `PA9`，RX `PA10`，115200 bps |
| 按键 | K1，`PA0`，按下为高电平 |
| 指示灯 | RED LED，`PH10`，低电平点亮 |
| RTOS | FreeRTOS Kernel V10.3.1（CMSIS-RTOS2），`appTask` 栈大小 10 KB |
| GUI | LVGL 9.6.1（`Middlewares/Third_Party/lvgl` git submodule），DMA2D 加速，刷新周期 16 ms |
| 工程配置 | STM32CubeMX 6.18.1，`alan-stm32.ioc`，芯片 `STM32F429IGTx` |

### 当前功能

- 上电后初始化时钟、LED、按键、USART1、SDRAM、LCD 和触摸。
- 通过 LVGL 显示 800×480 界面，包含表盘、应用列表和 RGB LED 控制页；板级显示使用整屏双缓冲，flush 时通过 LTDC 垂直消隐重载切换前台显存，避免画面撕裂。LVGL 启用 DMA2D 硬件加速填充和图像绘制，刷新周期 16 ms，应用任务每 2 ms 轮询一次。
- 点击界面按钮或按下板载 K1 可切换 RED LED 状态；串口输出 `[LED] RED LED ON/OFF` 等日志。
- 触摸可用时显示触摸坐标；触摸未检测到时仍会启动显示和按键功能。
- PC 模拟器使用 SDL2 窗口运行同一套 `UI/ui.c`，可用鼠标点击按钮预览界面（不驱动板载外设）。

## 目录结构

```text
.
├── Core/                     CubeMX 生成的启动/主函数/FreeRTOS 接入代码
├── BSP/
│   ├── Inc/
│   └── Src/                  板级驱动：时钟、LED、按键、USART1、SDRAM、LCD、触摸、LVGL 适配
├── UI/
│   ├── ui.c / ui.h           固件与模拟器共用的 LVGL 界面
│   └── lv_conf.h             LVGL 配置
├── Simulator/
│   ├── CMakeLists.txt        PC 模拟器 CMake 工程（SDL2 + LVGL）
│   ├── main.c                模拟器入口
│   └── .clangd               模拟器 clangd 编译数据库配置
├── Middlewares/Third_Party/
│   ├── lvgl/                 LVGL 9.6.1 submodule
│   └── FreeRTOS/             FreeRTOS 源码
├── Drivers/                  STM32F4 HAL / CMSIS
├── cmake/                    ARM GCC 工具链文件和 CubeMX CMake 子目录
├── scripts/
│   ├── build.ps1             手动统一构建脚本（固件 / 模拟器 / 全部）
│   ├── flash.ps1             STM32CubeProgrammer 烧录脚本
│   └── dump_screen.py        开发板 / 模拟器截图转 PNG 脚本
├── .vscode/
│   ├── settings.json         CMake Tools、clangd、工具路径配置
│   ├── tasks.json            CMake 构建任务与手动脚本任务
│   └── launch.json           ST-LINK 与模拟器调试配置
├── .clangd                   固件 clangd 编译数据库配置
├── CMakeLists.txt            根 CMake 工程（含 simulator 目标）
├── CMakePresets.json         Debug / Release 预设
└── alan-stm32.ioc            CubeMX 工程文件
```

构建输出位于 `build/`（已被 `.gitignore` 忽略）：

- `build/Debug/alan-stm32.elf`：固件
- `build/Debug/alan-stm32.map`：链接映射文件
- `build/Debug/compile_commands.json`：固件 clangd 编译数据库
- `build/simulator/lvgl_simulator.exe`：PC 模拟器
- `build/simulator/compile_commands.json`：模拟器 clangd 编译数据库

## 本地工具依赖

当前工程和 VS Code 配置使用以下本机路径；如果更换环境，请同步修改对应配置。

| 用途 | 路径 / 安装方式 |
| --- | --- |
| ARM GCC | `C:\STM32\bundles\gnu-tools-for-stm32\15.3.1+st.1\bin` |
| ARM GDB | `C:\STM32\bundles\gnu-gdb-for-stm32\15.3.1+st.1\bin` |
| Ninja | `C:\Espressif\tools\ninja\1.12.1` |
| CMake（手动脚本） | `C:\Espressif\tools\cmake\4.0.3\bin\cmake.exe` |
| cube-cmake（CMake Tools） | STM32Cube VS Code 扩展自带的 `cube-cmake`，在 `.vscode/settings.json` 的 `cmake.environment.PATH` 中加入 |
| MinGW（模拟器） | WinGet 包 `BrechtSanders.WinLibs.POSIX.UCRT`，自动查找 `%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs.POSIX.UCRT*\mingw64\bin` |
| SDL2（模拟器） | `C:\Tools\SDL2\SDL2-2.32.10\x86_64-w64-mingw32` |
| ST-LINK GDB Server | `C:\STM32\bundles\stlink-gdbserver\7.14.0+st.2\bin\ST-LINK_gdbserver.exe` |
| STM32CubeProgrammer | `C:\STM32\bundles\programmer\2.24.0+st.1\bin` |

VS Code 扩展需要：

- `ms-vscode.cmake-tools`（CMake Tools）
- STM32Cube for VS Code（提供 ST-LINK 调试、`cube-cmake` 等）
- `llvm-vs-code-extensions.vscode-clangd`（代码跳转与诊断）
- `ms-vscode.cpptools`（提供 `cppdbg` 模拟器 GDB 调试）

克隆仓库后首次需要拉取 LVGL 子模块：

```powershell
git submodule update --init --recursive
```

## 构建

### 方式一：VS Code CMake Tools（日常构建）

`.vscode/settings.json` 已配置：

- `cmake.cmakePath = cube-cmake`
- `cmake.configureArgs = ["-DCMAKE_COMMAND=cube-cmake"]`
- `cmake.generator = Ninja`
- `cmake.configureOnOpen = false`

首次打开或删除 `build/` 后，需要先配置一次（在 CMake 面板点击 Configure，或运行任务 `CMake: Configure Debug`）。之后：

| 操作 | 方式 | 产物 |
| --- | --- | --- |
| 构建固件（默认） | 按 `Ctrl+Shift+B`，运行任务 `CMake: Build Firmware (Debug)`；或使用 CMake Tools 的 Build | `build/Debug/alan-stm32.elf` |
| 构建模拟器 | 运行任务 `CMake: Build Simulator (Debug)`（内部构建根工程 `simulator` 目标） | `build/simulator/lvgl_simulator.exe` |
| 配置工程 | 运行任务 `CMake: Configure Debug` | 生成 `build/Debug` 与编译数据库 |

说明：

- `CMake: Build Firmware (Debug)` 和 `CMake: Build Simulator (Debug)` 都会先执行 `CMake: Configure Debug`，使用后端的 `cube-cmake`。
- 模拟器不是独立的 VS Code CMake 工程，而是根工程中的 `simulator` 自定义目标；重新配置后，可在 CMake Tools 的 Project Outline 中看到 `simulator` 目标。
- 工程同时提供 `Release` 预设（`CMakePresets.json`），可在 CMake Tools 中切换预设，或使用手动脚本 `-Config Release`。
- 如果 CMake Tools 报 `spawn cube-cmake ENOENT`，确认 STM32Cube 扩展路径与 `.vscode/settings.json` 中的版本一致，并执行 `Developer: Reload Window`。

### 方式二：手动脚本 `scripts/build.ps1`

所有手动构建集中在一个脚本中，适合离线、命令行或 CMake Tools 不可用时使用：

```powershell
# 只构建固件（默认 Debug）
.\scripts\build.ps1 firmware

# 只构建模拟器
.\scripts\build.ps1 simulator

# 同时构建固件和模拟器
.\scripts\build.ps1 all

# 清理后重新构建模拟器
.\scripts\build.ps1 simulator -Clean

# Release 固件
.\scripts\build.ps1 firmware -Config Release

# 构建并运行模拟器
.\scripts\build.ps1 simulator -Run

# 查看所有选项和示例
.\scripts\build.ps1 -h
```

参数说明：

| 参数 | 可选值 | 默认值 | 说明 |
| --- | --- | --- | --- |
| `Target`（可按位置传参） | `firmware` / `simulator` / `all` | `firmware` | 要构建的内容 |
| `Config` | `Debug` / `Release` | `Debug` | 构建类型 |
| `-Clean` | 开关 | 关闭 | 重新配置并清理后构建 |
| `-Run` | 开关 | 关闭 | 构建后运行模拟器（仅 `simulator` / `all`） |
| `-Jobs` | 整数 | `8` | 并行编译数量 |
| `-h` / `-Help` | 开关 | 关闭 | 打印全部选项、示例并退出 |

脚本会使用本机 ARM GCC、CMake 4.0.3、Ninja、MinGW 和 SDL2；`scripts/build.ps1` 与 CMake Tools 共用 `build/Debug`（或 `build/Release`）和 `build/simulator` 输出目录。两者使用的 CMake 版本不同，切换构建入口时可能触发一次全量重新编译。

### VS Code 手动构建任务

`Terminal > Run Task` 中提供了不经过 CMake Tools、直接调用 `scripts/build.ps1` 的任务：

- `手动构建：固件 (scripts/build.ps1)`
- `手动构建：模拟器 (scripts/build.ps1)`
- `手动构建：全部 (scripts/build.ps1)`

## 烧录与截图

烧录使用 `scripts/flash.ps1`，底层调用 STM32CubeProgrammer CLI：

```powershell
# 烧录 Debug 固件并校验、复位
.\scripts\flash.ps1

# 先构建再烧录
.\scripts\flash.ps1 -Build

# 烧录后等待 2 秒抓取当前屏幕到 build\screenshot.png
.\scripts\flash.ps1 -Screenshot
```

截图脚本 `scripts/dump_screen.py` 只依赖 Python 标准库，输出 PNG：

```powershell
# 开发板：通过 ST-LINK 先读 LTDC 当前前台显存地址，再读取 800x480 RGB565 显存
python scripts/dump_screen.py
python scripts/dump_screen.py -o build\board.png

# 桌面模拟器：先运行 build/simulator/lvgl_simulator.exe，再抓取窗口客户区
python scripts/dump_screen.py --simulator
python scripts/dump_screen.py --simulator -o build\sim.png
```

说明：

- 截图原理：板级两块整屏缓冲位于 FMC SDRAM Bank2 的 `0xD0000000`（FB0）和 `0xD00C0000`（FB1），LVGL 在两块缓冲间轮换绘制，LTDC 在垂直消隐期把扫描地址切到新前台。脚本先通过 HOTPLUG 读取 LTDC Layer1 `CFBAR`（`0x400168AC`）获取当前前台地址，再读取 `0xBB800` 字节；LTDC Layer0 按 800×480 RGB565 线性扫描，每像素 2 字节，行优先、小端存储，`R[15:11] / G[10:5] / B[4:0]`。详细推导见 `scripts/dump_screen.py` 顶部文档字符串。
- 开发板模式使用 `mode=HOTPLUG` 连接，不会复位或暂停固件；普通连接可能触发复位导致 SDRAM 未初始化而读到全 0。读取约 768 KB 需要数秒，动态界面可能采到跨帧数据；双缓冲下读取寄存器与显存之间前台也可能切到另一块缓冲，适合抓静态或变化较少的页面。
- 模拟器模式下窗口由 LVGL SDL2 软件渲染，脚本通过 Win32 GDI 抓取 800×480 客户区并转换为 PNG，不修改模拟器代码。
- 模拟器模式当前通过 Windows GDI 抓取窗口，需要模拟器窗口处于运行且未最小化状态。
- 可用 `--raw <file>` 将已有的 800x480 RGB565 原始二进制转换为 PNG，用 `--address`、`--width`、`--height` 覆盖默认参数；`--address` 可跳过读取 LTDC 寄存器、直接指定帧缓冲地址。

## 调试

### 固件调试（ST-LINK）

1. 连接 ST-LINK 与目标板，确认 SWD 接线。
2. 在 VS Code 的 Run and Debug 中选择 `alan-stm32 - Flash and debug (ST-LINK)`。
3. 按 F5：会先执行 `CMake: Build Firmware (Debug)`（CMake Tools + `cube-cmake`），再启动 ST-LINK GDB Server，加载 `build/Debug/alan-stm32.elf`。

调试配置使用 `STM32F429IG` / `Cortex-M4`、SWD 接口，符号入口为 `main`。

### 模拟器调试（GDB）

1. 在 Run and Debug 中选择 `Simulator - Debug (GDB)`。
2. 按 F5：会先执行 `CMake: Build Simulator (Debug)`，再使用 WinGet MinGW 的 `gdb.exe` 启动 `build/simulator/lvgl_simulator.exe`。
3. 可在 `UI/ui.c`、`Simulator/main.c` 等文件中设置断点，例如在 `UI_Init` 下断点验证。

模拟器的调试入口在 VS Code 左侧 **Run and Debug** 下拉框中，不在 CMake Tools 面板的 Launch 列表里；CMake Tools 的 Launch 列表只显示固件可执行目标 `alan-stm32`。

## 代码跳转与 clangd

工程使用 clangd，禁用 C/C++ 扩展的 IntelliSense：

- 根目录 `.clangd` 指定固件编译数据库为 `build/Debug`。
- `Simulator/.clangd` 指定模拟器编译数据库为 `../build/simulator`，并补充 MinGW 头文件路径。
- 首次打开或清理 `build/` 后，需要先运行一次 CMake 配置/构建，让 `compile_commands.json` 生成。
- 如果跳转失效，检查 `.vscode/settings.json` 中 `clangd.arguments` 的 `--query-driver` 路径是否与当前 ARM GCC / MinGW 安装路径一致。

## 开发注意事项

- 修改 CubeMX 配置时保留 `alan-stm32.ioc`，重新生成前确认用户代码位于 `USER CODE` 区域或 `BSP/`、`UI/` 目录。
- `Middlewares/Third_Party/lvgl` 是 git submodule，升级 LVGL 时在主工程中更新子模块引用。
- 本工程不依赖 Keil MDK；原厂 Keil 例程仅作为板级参考，不作为本工程的构建入口。
- 烧录、擦除和硬件调试前请确认目标板版本和接线，避免对错误的板卡执行操作。

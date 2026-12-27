#!/usr/bin/env python3
"""Capture the STM32F429 board or simulator screen as a PNG image.

原理说明
========

一、开发板模式（默认）
----------------------

1. 帧缓冲地址
   固件使用外部 SDRAM 保存 LCD 帧缓冲：

   - BSP/Inc/bsp_sdram.h:
       SDRAM_BANK_ADDR = 0xD0000000
     （STM32F429 FMC 的 SDRAM Bank2 基地址，容量 8 MB）
   - BSP/Inc/bsp_lcd_display.h:
       LTDC_LAYER0_FRAMEBUFFER = SDRAM_BANK_ADDR
       LTDC_LAYER0_FRAMEBUFFER_BACK = SDRAM_BANK_ADDR + 0xC0000
       USB_PIXEL_FORMAT = LTDC_PIXEL_FORMAT_RGB565
   - BSP/Src/bsp_lcd_display.c:
       pLayerCfg_0.FBStartAdress = LTDC_LAYER0_FRAMEBUFFER
       pLayerCfg_0.ImageWidth / ImageHeight = 800 / 480
       pLayerCfg_0.PixelFormat = USB_PIXEL_FORMAT

   固件启用了整屏双缓冲：两块 800x480 RGB565 帧缓冲分别位于
   0xD0000000（FB0）和 0xD00C0000（FB1），LVGL DIRECT 模式在两块缓冲间
   轮换绘制，LTDC 在垂直消隐期把扫描地址切到新前台缓冲。因此显存内容位置
   会在 FB0 / FB1 之间变化，不能固定读 0xD0000000。

   LTDC Layer1 的 CFBAR 寄存器保存当前扫描地址，绝对地址为：

       LTDC_BASE + 0xAC = 0x40016800 + 0xAC = 0x400168AC

   脚本先用 HOTPLUG 读取该 32 位寄存器，再读取它指向的帧缓冲；也可以用
   --address 手动指定地址。

2. 读取长度
   屏幕分辨率为 800x480，RGB565 每像素占 2 字节：

       800 * 480 * 2 = 768000 字节 = 0xBB800（约 750 KiB）

   每块帧缓冲占用 0xBB800 字节；两块的起始地址间隔 0xC0000（约 768 KiB），
   所以稳定运行时读取当前前台缓冲的前 0xBB800 字节即可。

3. 数据排布
   LTDC 使用线性、行优先、自上而下的帧缓冲布局：

   - 第 y 行、第 x 列像素偏移为 (y * 800 + x) * 2；
   - 每行 800 像素 = 1600 字节，行间没有额外对齐填充；
   - 每像素是 16 位小端 RGB565：
       bits[15:11] = R (5 bit)
       bits[10:5]  = G (6 bit)
       bits[4:0]   = B (5 bit)
   - 例如 0x08A5 在内存中按小端存为字节 A5 08，脚本用 "<H" 还原后
     再扩展到 8 位 RGB。例如背景色 #0F172A 量化为 RGB565 是 0x08A5。

4. 读取方式
   脚本调用 STM32CubeProgrammer CLI 上传内存，再转换为 PNG：

       STM32_Programmer_CLI.exe -c port=SWD mode=HOTPLUG \
           -u 0x400168AC 0x4 <临时寄存器文件>
       STM32_Programmer_CLI.exe -c port=SWD mode=HOTPLUG \
           -u <当前帧缓冲地址> 0xBB800 <临时 raw 文件>

   必须使用 HOTPLUG 连接：普通连接可能触发复位/暂停，此时固件的 SDRAM 尚未
   初始化，读到的内容会全为 0。HOTPLUG 不会复位或暂停正在运行的固件，可以直接
   读取当前页面。读取约需数秒，动态页面可能采到跨帧数据；双缓冲下读取寄存器
   和读取显存之间前台缓冲也可能切换，但 LVGL 会把脏区域同步到后台缓冲。

二、模拟器模式（--simulator）
-----------------------------

模拟器使用 LVGL 的 SDL2 软件窗口，窗口标题为
"STM32F429 V1 - LVGL Simulator"，客户区为 800x480。脚本在 Windows 下通过
Win32 GDI 的 PrintWindow(PW_CLIENTONLY | PW_RENDERFULLCONTENT) 抓取窗口
客户区（失败时回退 BitBlt），再把 BGRA 像素转换为 RGB。该模式不需要修改
模拟器，只需要模拟器窗口正在运行且未最小化；目前仅支持 Windows。

三、PNG 输出
------------

脚本只依赖 Python 标准库：用 struct 解析 RGB565，用 zlib 压缩 PNG 扫描行，
不依赖 Pillow。若以后固件修改了帧缓冲地址、分辨率或像素格式，请同步修改
本文件中的 LTDC_LAYER1_CFBAR_ADDRESS、WIDTH、HEIGHT 和 rgb565_to_rgb()。
"""

import argparse
import ctypes
import shutil
import struct
import subprocess
import sys
import tempfile
import zlib
from ctypes import wintypes
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WIDTH = 800
HEIGHT = 480
LTDC_LAYER1_CFBAR_ADDRESS = 0x400168AC
SDRAM_FRAMEBUFFER_START = 0xD0000000
SDRAM_FRAMEBUFFER_END = 0xD0180000
DEFAULT_PROGRAMMER = r"C:\STM32\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe"
DEFAULT_SIMULATOR_TITLE = "STM32F429 V1 - LVGL Simulator"


def rgb565_to_rgb(raw, width, height):
    needed = width * height * 2
    if len(raw) < needed:
        raise ValueError(f"RGB565 data too short: {len(raw)} bytes, need {needed}")

    rgb = bytearray(width * height * 3)
    pos = 0
    for (value,) in struct.iter_unpack("<H", raw[:needed]):
        red = (value >> 11) & 0x1F
        green = (value >> 5) & 0x3F
        blue = value & 0x1F
        rgb[pos] = (red << 3) | (red >> 2)
        rgb[pos + 1] = (green << 2) | (green >> 4)
        rgb[pos + 2] = (blue << 3) | (blue >> 2)
        pos += 3
    return rgb


def write_png(path, width, height, rgb):
    row_bytes = width * 3
    scanlines = bytearray()
    for y in range(height):
        scanlines.append(0)
        start = y * row_bytes
        scanlines.extend(rgb[start:start + row_bytes])

    def chunk(tag, data):
        checksum = zlib.crc32(tag + data) & 0xFFFFFFFF
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", checksum)

    png = bytearray(b"\x89PNG\r\n\x1a\n")
    png.extend(chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)))
    png.extend(chunk(b"IDAT", zlib.compress(bytes(scanlines), 6)))
    png.extend(chunk(b"IEND", b""))

    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def find_programmer(explicit):
    candidates = [explicit] if explicit else [DEFAULT_PROGRAMMER]
    for candidate in candidates:
        if Path(candidate).is_file():
            return candidate
    found = shutil.which("STM32_Programmer_CLI.exe")
    if found:
        return found
    raise FileNotFoundError(
        "STM32_Programmer_CLI.exe not found; pass --programmer <path>"
    )


def upload_memory(programmer, address, size):
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as tmp:
        raw_path = Path(tmp.name)

    try:
        cmd = [
            programmer,
            "-c", "port=SWD", "mode=HOTPLUG",
            "-u",
            f"0x{address:08X}",
            f"0x{size:X}",
            str(raw_path),
        ]
        result = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        if result.returncode != 0:
            output = (result.stdout + result.stderr).strip()
            raise RuntimeError(f"STM32_Programmer_CLI failed ({result.returncode})\n{output}")
        raw = raw_path.read_bytes()
    finally:
        raw_path.unlink(missing_ok=True)

    if len(raw) < size:
        raise RuntimeError(f"Short upload from 0x{address:08X}: {len(raw)} < {size} bytes")
    return raw[:size]


def current_framebuffer_address(programmer):
    raw = upload_memory(programmer, LTDC_LAYER1_CFBAR_ADDRESS, 4)
    address = struct.unpack("<I", raw)[0]
    if not (SDRAM_FRAMEBUFFER_START <= address < SDRAM_FRAMEBUFFER_END):
        raise RuntimeError(
            f"LTDC CFBAR returned unexpected framebuffer address 0x{address:08X}; "
            "pass --address to override"
        )
    return address


def capture_board(args):
    programmer = find_programmer(args.programmer)
    width = args.width
    height = args.height
    raw_size = width * height * 2
    address = int(args.address, 0) if args.address else current_framebuffer_address(programmer)
    raw = upload_memory(programmer, address, raw_size)

    return width, height, rgb565_to_rgb(raw, width, height)


def capture_simulator(args):
    if sys.platform != "win32":
        raise RuntimeError("--simulator window capture is currently supported on Windows only")

    user32 = ctypes.windll.user32
    gdi32 = ctypes.windll.gdi32

    user32.FindWindowW.argtypes = [wintypes.LPCWSTR, wintypes.LPCWSTR]
    user32.FindWindowW.restype = wintypes.HWND
    user32.GetClientRect.argtypes = [wintypes.HWND, ctypes.POINTER(wintypes.RECT)]
    user32.GetClientRect.restype = wintypes.BOOL
    user32.GetDC.argtypes = [wintypes.HWND]
    user32.GetDC.restype = wintypes.HDC
    user32.ReleaseDC.argtypes = [wintypes.HWND, wintypes.HDC]
    user32.ReleaseDC.restype = ctypes.c_int
    user32.PrintWindow.argtypes = [wintypes.HWND, wintypes.HDC, wintypes.UINT]
    user32.PrintWindow.restype = wintypes.BOOL
    user32.IsIconic.argtypes = [wintypes.HWND]
    user32.IsIconic.restype = wintypes.BOOL

    gdi32.CreateCompatibleDC.argtypes = [wintypes.HDC]
    gdi32.CreateCompatibleDC.restype = wintypes.HDC
    gdi32.CreateCompatibleBitmap.argtypes = [wintypes.HDC, ctypes.c_int, ctypes.c_int]
    gdi32.CreateCompatibleBitmap.restype = wintypes.HANDLE
    gdi32.SelectObject.argtypes = [wintypes.HDC, wintypes.HANDLE]
    gdi32.SelectObject.restype = wintypes.HANDLE
    gdi32.BitBlt.argtypes = [
        wintypes.HDC, ctypes.c_int, ctypes.c_int, ctypes.c_int, ctypes.c_int,
        wintypes.HDC, ctypes.c_int, ctypes.c_int, wintypes.DWORD,
    ]
    gdi32.BitBlt.restype = wintypes.BOOL
    gdi32.GetDIBits.argtypes = [
        wintypes.HDC, wintypes.HANDLE, wintypes.UINT, wintypes.UINT,
        ctypes.c_void_p, ctypes.c_void_p, wintypes.UINT,
    ]
    gdi32.GetDIBits.restype = ctypes.c_int
    gdi32.DeleteObject.argtypes = [wintypes.HANDLE]
    gdi32.DeleteObject.restype = wintypes.BOOL
    gdi32.DeleteDC.argtypes = [wintypes.HDC]
    gdi32.DeleteDC.restype = wintypes.BOOL

    hwnd = user32.FindWindowW(None, args.title)
    if not hwnd:
        raise RuntimeError(
            f"Simulator window not found (title: {args.title!r}); start lvgl_simulator.exe first"
        )
    if user32.IsIconic(hwnd):
        raise RuntimeError("Simulator window is minimized")

    rect = wintypes.RECT()
    if not user32.GetClientRect(hwnd, ctypes.byref(rect)):
        raise RuntimeError("Failed to get simulator window client size")
    width = rect.right - rect.left
    height = rect.bottom - rect.top
    if width <= 0 or height <= 0:
        raise RuntimeError(f"Invalid simulator client size: {width}x{height}")

    class BITMAPINFOHEADER(ctypes.Structure):
        _fields_ = [
            ("biSize", wintypes.DWORD),
            ("biWidth", wintypes.LONG),
            ("biHeight", wintypes.LONG),
            ("biPlanes", wintypes.WORD),
            ("biBitCount", wintypes.WORD),
            ("biCompression", wintypes.DWORD),
            ("biSizeImage", wintypes.DWORD),
            ("biXPelsPerMeter", wintypes.LONG),
            ("biYPelsPerMeter", wintypes.LONG),
            ("biClrUsed", wintypes.DWORD),
            ("biClrImportant", wintypes.DWORD),
        ]

    hdc_win = user32.GetDC(hwnd)
    hdc_mem = gdi32.CreateCompatibleDC(hdc_win)
    hbmp = gdi32.CreateCompatibleBitmap(hdc_win, width, height)
    old_obj = gdi32.SelectObject(hdc_mem, hbmp)
    try:
        # PW_CLIENTONLY | PW_RENDERFULLCONTENT captures the SDL client area.
        captured = bool(user32.PrintWindow(hwnd, hdc_mem, 0x1 | 0x2))
        if not captured:
            captured = bool(gdi32.BitBlt(hdc_mem, 0, 0, width, height, hdc_win, 0, 0, 0x00CC0020))
        if not captured:
            raise RuntimeError("Failed to capture simulator window")
        gdi32.SelectObject(hdc_mem, old_obj)
        old_obj = None

        bmi = BITMAPINFOHEADER()
        bmi.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bmi.biWidth = width
        bmi.biHeight = -height
        bmi.biPlanes = 1
        bmi.biBitCount = 32
        bmi.biCompression = 0

        bgra = (ctypes.c_ubyte * (width * height * 4))()
        lines = gdi32.GetDIBits(hdc_win, hbmp, 0, height, bgra, ctypes.byref(bmi), 0)
        if lines != height:
            raise RuntimeError(f"GetDIBits failed ({lines}/{height} lines)")
        raw = bytes(bgra)
    finally:
        if old_obj:
            gdi32.SelectObject(hdc_mem, old_obj)
        if hbmp:
            gdi32.DeleteObject(hbmp)
        if hdc_mem:
            gdi32.DeleteDC(hdc_mem)
        if hdc_win:
            user32.ReleaseDC(hwnd, hdc_win)

    rgb = bytearray(width * height * 3)
    rgb[0::3] = raw[2::4]
    rgb[1::3] = raw[1::4]
    rgb[2::3] = raw[0::4]
    return width, height, rgb


def parse_args():
    parser = argparse.ArgumentParser(
        description="Capture the STM32F429 board framebuffer or simulator window as PNG."
    )
    parser.add_argument(
        "-o", "--output",
        help="Output PNG path (default: build/screenshot.png, or build/simulator_screenshot.png with --simulator)",
    )
    parser.add_argument(
        "--simulator",
        action="store_true",
        help="Capture the running simulator window instead of reading board SDRAM",
    )
    parser.add_argument(
        "--title",
        default=DEFAULT_SIMULATOR_TITLE,
        help=f"Simulator window title (default: {DEFAULT_SIMULATOR_TITLE!r})",
    )
    parser.add_argument(
        "--raw",
        help="Convert an existing 800x480 RGB565 raw dump instead of reading the board",
    )
    parser.add_argument(
        "--address",
        default=None,
        help="Override framebuffer start address (default: read LTDC Layer 1 CFBAR)",
    )
    parser.add_argument("--width", type=int, default=WIDTH, help=f"Image width (default: {WIDTH})")
    parser.add_argument("--height", type=int, default=HEIGHT, help=f"Image height (default: {HEIGHT})")
    parser.add_argument(
        "--programmer",
        help=f"Path to STM32_Programmer_CLI.exe (default: {DEFAULT_PROGRAMMER})",
    )
    return parser.parse_args()


def main():
    args = parse_args()

    try:
        if args.simulator:
            if args.raw:
                raise ValueError("--simulator cannot be combined with --raw")
            width, height, rgb = capture_simulator(args)
            output = Path(args.output) if args.output else ROOT / "build" / "simulator_screenshot.png"
        elif args.raw:
            raw = Path(args.raw).read_bytes()
            width, height = args.width, args.height
            rgb = rgb565_to_rgb(raw, width, height)
            output = Path(args.output) if args.output else ROOT / "build" / "screenshot.png"
        else:
            width, height, rgb = capture_board(args)
            output = Path(args.output) if args.output else ROOT / "build" / "screenshot.png"

        if output.suffix.lower() != ".png":
            output = output.with_suffix(".png")
        write_png(output, width, height, rgb)
        print(f"Saved {width}x{height} screenshot: {output.resolve()}")
    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

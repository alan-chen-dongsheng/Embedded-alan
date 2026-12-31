#!/usr/bin/env python3
"""野火 F429 V1 实板截屏。先结束占用 DAPLink 的调试会话，保持 LCD 程序运行。

    python scripts/dump_screen_daplink.py
    python scripts/dump_screen_daplink.py -o build/page.png --speed 1000

使用 OpenOCD MEM-AP 直接读取 SDRAM，不复位、不暂停、不写入目标内存。
动态页面可能跨帧，建议停在静态页面。PNG 编码复用同目录的 dump_screen.py。
"""

import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

from dump_screen import (HEIGHT, LTDC_LAYER1_CFBAR_ADDRESS, ROOT, WIDTH,
                         rgb565_to_rgb, write_png)

DEFAULT_OCD = Path("C:/Espressif/tools/openocd-esp32/v0.12.0-esp32-20260831/openocd-esp32/bin/openocd.exe")
SIZE = WIDTH * HEIGHT * 2

# A single session keeps the probe open between reading CFBAR and dumping the frame.
CAPTURE = """
source [find interface/cmsis-dap.cfg]
cmsis-dap backend hid
transport select swd
adapter speed $speed
gdb port disabled
telnet port disabled
tcl port disabled
swd newdap chip cpu -expected-id 0x2ba01477
dap create chip.dap -chain-position chip.cpu
target create chip.mem mem_ap -dap chip.dap -ap-num 0
init
set fb [read_memory $cfbar 32 1]
if {$fb != 0xd0000000 && $fb != 0xd00c0000} {
    error "Unexpected LTDC address $fb. Check that the LCD firmware is running."
}
if {[read_memory 0x40016894 32 1] != 2 ||
    [read_memory 0x400168b0 32 1] != 0x06400643 ||
    [read_memory 0x400168b4 32 1] != 480} {
    error "Expected 800x480 RGB565 with 1600-byte stride"
}
echo [format "LTDC framebuffer: 0x%08X" $fb]
set retries 0
for {set offset 0} {$offset < $size} {incr offset 1024} {
    set length [expr {$size - $offset < 1024 ? $size - $offset : 1024}]
    set addr [expr {$fb + $offset}]
    set tries 0
    while {[catch {dump_image frame-$offset.bin $addr $length} reason]} {
        if {[incr tries] >= 12} {error "Read failed at ${addr}: $reason"}
        incr retries
        sleep 10
    }
}
echo "Recovered block retries: $retries"
if {[read_memory $cfbar 32 1] != $fb} {
    echo "Warning: framebuffer changed during capture"
}
shutdown
"""


def capture(openocd, speed):
    exe = Path(openocd).resolve()
    if not exe.is_file():
        raise FileNotFoundError(f"OpenOCD not found: {exe}. Use --openocd.")
    scripts = exe.parent.parent / "share" / "openocd" / "scripts"
    cmd = [str(exe)]
    if scripts.is_dir():
        cmd.extend(["-s", str(scripts)])
    cmd.extend(["-c", f"set speed {speed}; set cfbar {LTDC_LAYER1_CFBAR_ADDRESS:#x}; set size {SIZE}",
                "-f", "capture.cfg"])
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        (folder / "capture.cfg").write_text(CAPTURE, encoding="ascii")
        subprocess.run(cmd, cwd=folder, check=True, timeout=180)
        data = b"".join((folder / f"frame-{offset}.bin").read_bytes()
                        for offset in range(0, SIZE, 1024))
        if len(data) != SIZE:
            raise ValueError(f"Incomplete framebuffer: {len(data)}/{SIZE} bytes")
        return data


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-o", "--output", type=Path, default=ROOT / "build" / "screenshot_daplink.png")
    parser.add_argument("--openocd", default=os.getenv("OPENOCD") or
                        (DEFAULT_OCD if DEFAULT_OCD.exists() else shutil.which("openocd") or DEFAULT_OCD))
    parser.add_argument("--speed", type=int, choices=(100, 500, 1000, 2000, 4000), default=4000,
                        help="SWD clock in kHz (default: 4000)")
    args = parser.parse_args()
    try:
        output = args.output.with_suffix(".png")
        raw = capture(args.openocd, args.speed)
        write_png(output, WIDTH, HEIGHT, rgb565_to_rgb(raw, WIDTH, HEIGHT))
        print(f"Saved {WIDTH}x{HEIGHT}: {output.resolve()}")
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        print(f"Capture failed: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

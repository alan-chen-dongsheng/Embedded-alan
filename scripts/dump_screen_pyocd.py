"""Capture the running F429 V1 LCD via pyOCD without stopping the CPU.

Windows: C:\\STM32\\pyocd\\Scripts\\python.exe scripts/dump_screen_pyocd.py
Stop other probe sessions first. Moving content may change during the read.
"""
import argparse
from pathlib import Path
import struct
import sys
import time

from pyocd.core.exceptions import Error, TransferError
from pyocd.core.helpers import ConnectHelper

from dump_screen import (HEIGHT, LTDC_LAYER1_CFBAR_ADDRESS as CFBAR, ROOT,
                         SDRAM_FRAMEBUFFER_START, WIDTH, rgb565_to_rgb, write_png)


def capture(args):
    # Generic Cortex-M avoids the F429 flash driver's DBGMCU freeze-register writes.
    session = ConnectHelper.session_with_chosen_probe(
        unique_id=args.uid, blocking=False, target_override="cortex_m",
        connect_mode="attach", auto_unlock=False, resume_on_disconnect=False,
        frequency=args.speed * 1000, no_config=True)
    if session is None:
        raise RuntimeError("No probe available. Stop debugging and check the DAPLink USB cable.")
    raw = bytearray()
    retries = 0
    with session:
        target = session.target
        if target.read32(0xE0042000) & 0xFFF != 0x419:
            raise RuntimeError("Unexpected STM32 device ID")
        fb, lines, height = target.read_memory_block32(CFBAR, 3)
        if fb not in (SDRAM_FRAMEBUFFER_START, SDRAM_FRAMEBUFFER_START + 0xC0000):
            raise RuntimeError(f"Invalid LTDC address {fb:#x}. Is the LCD firmware running?")
        stride = WIDTH * 2
        if (target.read32(0x40016894) & 7, lines & 0x1FFF1FFF, height & 0x7FF) != (
                2, (stride << 16) | (stride + 3), HEIGHT):
            raise RuntimeError("Expected 800x480 RGB565 without row padding")
        print(f"LTDC: {fb:#010x}, SWD: {args.speed} kHz", flush=True)
        size = stride * HEIGHT
        for offset in range(0, size, 1024):
            count = min(1024, size - offset) // 4
            for attempt in range(12):
                try:
                    words = target.read_memory_block32(fb + offset, count)
                    if len(words) != count:
                        raise TransferError("Incomplete SDRAM block")
                    raw.extend(struct.pack(f"<{count}I", *words))
                    break
                except TransferError:
                    if attempt == 11:
                        raise
                    retries += 1
                    time.sleep(0.01)
        if target.read32(CFBAR) != fb:
            print("Warning: LTDC switched buffers during capture", file=sys.stderr)
    print(f"Read {len(raw)} bytes, {retries} retries")
    return raw


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("-o", "--output", type=Path, default=ROOT / "build/screenshot_pyocd.png")
    parser.add_argument("--speed", type=int, choices=(500, 1000, 2000, 4000), default=4000,
                        help="SWD clock in kHz")
    parser.add_argument("--uid", help="Probe unique ID if multiple probes are connected")
    args = parser.parse_args()
    start = time.monotonic()
    try:
        output = args.output.with_suffix(".png")
        rgb = rgb565_to_rgb(capture(args), WIDTH, HEIGHT)
        write_png(output, WIDTH, HEIGHT, rgb)
        print(f"Saved {output.resolve()} in {time.monotonic() - start:.1f}s")
    except (Error, OSError, ValueError, RuntimeError) as exc:
        print(f"Capture failed: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

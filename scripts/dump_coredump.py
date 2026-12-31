"""Export a retained MiniDump, or extend it with RAM while still faulted."""
import argparse
from datetime import datetime
import json
from pathlib import Path
import shutil
import struct
import time
import zlib

from elftools.elf.elffile import ELFFile
from pyocd.core.exceptions import TransferError, Error
from pyocd.core.helpers import ConnectHelper

from decode_backtrace import ELF, ROOT

BASE = 0x1000C000
MAGIC = 0x31445243
REGS = [f"r{i}" for i in range(13)] + ["sp", "lr", "pc", "xpsr", "msp", "psp", "exception_psr"]


def elf_info(path):
    with path.open("rb") as stream:
        elf = ELFFile(stream)
        note = elf.get_section_by_name(".note.gnu.build-id")
        if not note or len(note.data()) != 36:
            raise ValueError("ELF lacks the 20-byte GNU Build ID")
        syms = elf.get_section_by_name(".symtab")
        symbols = {s.name: s["st_value"] for s in syms.iter_symbols()} if syms else {}
        return note.data()[16:], note["sh_addr"] + 16, symbols


def parse_record(buf):
    if len(buf) < 128:
        raise ValueError("Truncated record")
    magic, length, crc, version = struct.unpack_from("<4I", buf)
    if magic != MAGIC or version != 1:
        raise ValueError("No valid CRD1 record")
    if length > 16256 or len(buf) < length+128 or zlib.crc32(buf[12:128+length]) != crc:
        raise ValueError("Invalid record length or CRC")
    keys = "reason line ipsr reset exc_return cfsr hfsr mmfar bfar".split()
    meta = dict(zip(keys, struct.unpack_from("<9I", buf, 36)))
    meta.update(build=buf[16:36].hex(), task=buf[72:88].split(b"\0")[0].decode(errors="replace"),
                msp=struct.unpack_from("<I", buf, 88)[0], psp=struct.unpack_from("<I", buf, 92)[0])
    data = buf[128:128+length]
    if data:
        unpack_dump(data)
        meta["registers"] = dict(zip(REGS, struct.unpack_from("<20I", data, 8)))
    return meta, data


def unpack_dump(data):
    if len(data) < 88 or data[:4] != b"cC\x03\x00":
        raise ValueError("Expected CrashCatcher v3")
    pos = 88 + (132 if data[4] & 1 else 0)
    if pos > len(data):
        raise ValueError("Truncated FP registers")
    header, regions = data[:pos], {}
    while pos < len(data):
        if len(data)-pos < 8:
            raise ValueError("Incomplete dump or CrashCatcher stack overflow")
        start, end = struct.unpack_from("<II", data, pos)
        pos += 8
        if end <= start or end-start > len(data)-pos:
            raise ValueError("Invalid dump region")
        regions[start] = data[pos:pos+end-start]
        pos += end-start
    return header, regions


def pack_dump(header, regions):
    return header + b"".join(struct.pack("<II", a, a+len(b)) + b for a, b in regions.items())


def read(target, addr, length):
    result = bytearray()
    for offset in range(0, length, 1024):
        count = min(1024, length-offset)//4
        for attempt in range(8):
            try:
                words = target.read_memory_block32(addr+offset, count)
                if len(words) != count:
                    raise TransferError("short block")
                result.extend(struct.pack(f"<{count}I", *words))
                break
            except TransferError:
                if attempt == 7:
                    raise
                time.sleep(0.02)
    return bytes(result)


def export(args):
    build, note, syms = elf_info(args.elf)
    if args.record:
        record = args.record.read_bytes()
    else:
        session = ConnectHelper.session_with_chosen_probe(
            blocking=False, unique_id=args.uid, target_override="cortex_m",
            connect_mode="attach", auto_unlock=False, resume_on_disconnect=False,
            no_config=True, frequency=4000000)
        if not session:
            raise RuntimeError("No free probe")
        with session:
            t = session.target
            if t.read32(0xe0042000) & 0xfff != 0x419:
                raise ValueError("Unexpected STM32 device")
            record = read(t, BASE, 16384)
            meta, data = parse_record(record)
            directory = save(args, record, meta, data, build)
            if args.full:
                def live():
                    return (read(t, note, 20) == build and t.read32(syms["crash_waiting"]) == MAGIC
                            and read(t, BASE, 16) == record[:16])
                if not data or not live():
                    raise ValueError("MiniDump saved. Full capture requires the original fault wait loop")
                header, regions = unpack_dump(data)
                # Replace overlapping stack fragments, keep fault-time SCB registers.
                regions = {a: b for a, b in regions.items() if a >= 0xe0000000}
                regions[0x20000000] = read(t, 0x20000000, 192*1024)
                regions[0x10000000] = read(t, 0x10000000, 64*1024)
                if args.sdram:
                    addr, size = args.sdram
                    if addr % 4 or size % 4 or size <= 0 or not 0xd0000000 <= addr < addr+size <= 0xd0800000:
                        raise ValueError("SDRAM range must be word-aligned and within bank 2")
                    regions[addr] = read(t, addr, size)
                if not live():
                    raise ValueError("Target changed during full capture")
                (directory / "full.dump").write_bytes(pack_dump(header, regions))
            return directory
    meta, data = parse_record(record)
    return save(args, record, meta, data, build)


def save(args, record, meta, data, build):
    if meta["build"] != build.hex():
        raise ValueError(f"ELF mismatch. Required Build ID: {meta['build']}")
    path = args.out or ROOT / "build/crashes" / datetime.now().strftime("%Y%m%d-%H%M%S-%f")
    path.mkdir(parents=True, exist_ok=False)
    shutil.copyfile(args.elf, path / "firmware.elf")
    if args.elf.with_suffix(".map").exists():
        shutil.copyfile(args.elf.with_suffix(".map"), path / "firmware.map")
    (path / "record.bin").write_bytes(record[:128+len(data)])
    (path / "registers.json").write_text(json.dumps(meta, indent=2), encoding="utf8")
    if data:
        (path / "mini.dump").write_bytes(data)
    print(path)
    return path


def parser():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--elf", type=Path, default=ELF)
    p.add_argument("--out", type=Path, help="New directory")
    p.add_argument("--uid")
    group = p.add_mutually_exclusive_group()
    group.add_argument("--record", type=Path, help="Import CRD1 instead of connecting")
    group.add_argument("--full", action="store_true")
    p.add_argument("--sdram", nargs=2, type=lambda s: int(s, 0), metavar=("ADDRESS", "BYTES"))
    return p


if __name__ == "__main__":
    args = parser().parse_args()
    if args.sdram and not args.full:
        parser().error("--sdram requires --full")
    try:
        export(args)
    except (Error, OSError, RuntimeError, ValueError) as exc:
        raise SystemExit(str(exc))

"""Run CrashDebug with the archived ELF. Never contacts a physical target."""
import argparse
from pathlib import Path
import subprocess
from dump_coredump import elf_info, parse_record, unpack_dump

GDB = "C:/STM32/bundles/gnu-gdb-for-stm32/15.3.1+st.1/bin/arm-none-eabi-gdb.exe"
SERVER = "C:/STM32/CrashDebug/ae191d7/CrashDebug.exe"


def validate(folder):
    meta, mini = parse_record((folder / "record.bin").read_bytes())
    if elf_info(folder / "firmware.elf")[0].hex() != meta["build"]:
        raise ValueError("Build ID mismatch")
    if not mini:
        raise ValueError("Invalid exception frame: metadata only")
    dump = folder / ("full.dump" if (folder / "full.dump").exists() else "mini.dump")
    data = dump.read_bytes()
    if unpack_dump(data)[0] != unpack_dump(mini)[0] or (dump.name == "mini.dump" and data != mini):
        raise ValueError("Dump does not match retained record")
    return dump


def analyze(folder, interactive=False):
    dump = validate(folder)
    connect = f"target remote | {SERVER} --elf firmware.elf --dump {dump.name}"
    cmd = [GDB, "-nx", "-q", "-iex", "set auto-load off", "firmware.elf",
           "-ex", "set pagination off", "-ex", connect]
    if interactive:
        return subprocess.call(cmd, cwd=folder)
    result = subprocess.run(cmd + ["-batch", "-ex", "info registers", "-ex", "bt full",
                                   "-ex", "disconnect"], cwd=folder, timeout=60,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    text = result.stdout.decode("utf8", "replace")
    (folder / "backtrace.txt").write_text(text, encoding="utf8")
    if result.returncode or "#0 " not in text:
        raise RuntimeError(text)
    return text


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--interactive", action="store_true")
    args = parser.parse_args()
    result = analyze(args.folder, args.interactive)
    if args.interactive:
        raise SystemExit(result)
    print(result)

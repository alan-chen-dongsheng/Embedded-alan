"""Decode a USART1 fault line using the matching unstripped ELF."""
import argparse
from pathlib import Path
import re
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ELF = ROOT / "build/Debug/alan-stm32.elf"
TOOLS = Path("C:/STM32/bundles/gnu-tools-for-stm32/15.3.1+st.1/bin")
FAULTS = {0:"IACCVIOL",1:"DACCVIOL",3:"MUNSTKERR",4:"MSTKERR",5:"MLSPERR",
          8:"IBUSERR",9:"PRECISERR",10:"IMPRECISERR",11:"UNSTKERR",12:"STKERR",
          13:"LSPERR",16:"UNDEFINSTR",17:"INVSTATE",18:"INVPC",19:"NOCP",
          24:"UNALIGNED",25:"DIVBYZERO"}


def tool(name):
    exe = "arm-none-eabi-" + name
    return shutil.which(exe) or str(TOOLS / (exe + ".exe"))


def decode(line, elf):
    pairs = [(k, int(v, 16)) for k, v in re.findall(r"(\w+)=([a-fA-F0-9]{8})\b", line)]
    values = dict(pairs)
    flags = values.get("CFSR", 0)
    yield line.strip()
    yield "CFSR: " + " ".join(name for bit, name in FAULTS.items() if flags & (1 << bit))
    for key, value in pairs:
        if key not in ("PC", "LR", "RET") or not 0x08000000 <= value < 0x08100000:
            continue
        addr = (value & ~1) - (0 if key == "PC" else 2)
        text = subprocess.check_output([tool("addr2line"), "-fCip", "-e", elf, hex(addr)],
                                       encoding="utf8", errors="replace")
        yield f"{key} 0x{value:08x} {text.strip()}"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--elf", type=Path, default=ELF)
    args = parser.parse_args()
    for line in args.log.read_text(errors="replace").splitlines():
        if "FAULT " in line:
            print(*decode(line, args.elf), sep="\n")

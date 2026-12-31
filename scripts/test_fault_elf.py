"""Run the linked Thumb fault entry with synthetic exception frames (Unicorn 2)."""
import struct
import unittest
from unicorn import Uc, UC_ARCH_ARM, UC_MODE_THUMB, UC_MODE_MCLASS
from unicorn.arm_const import (UC_ARM_REG_MSP, UC_ARM_REG_PSP, UC_ARM_REG_LR,
                              UC_ARM_REG_IPSR, UC_CPU_ARM_CORTEX_M4)
from elftools.elf.elffile import ELFFile
from dump_coredump import ELF, BASE, elf_info, parse_record, MAGIC, ROOT


def simulate(broken=False, task=False):
    build, _, syms = elf_info(ELF)
    cpu = Uc(UC_ARCH_ARM, UC_MODE_THUMB | UC_MODE_MCLASS)
    cpu.ctl_set_cpu_model(UC_CPU_ARM_CORTEX_M4)
    for addr, size in [(0x08000000, 0x100000), (0x20000000, 0x30000),
                       (0x10000000, 0x10000), (0x40023000, 4096), (0xe000e000, 4096)]:
        cpu.mem_map(addr, size)
    with ELF.open("rb") as stream:
        for section in ELFFile(stream).iter_sections():
            if section["sh_flags"] & 2 and section["sh_type"] != "SHT_NOBITS":
                cpu.mem_write(section["sh_addr"], section.data())
    vector, = struct.unpack("<I", cpu.mem_read(0x0800000c, 4))
    assert vector == syms["fault_entry"] and vector & 1
    sp = 0x2002ff00
    if task:
        from freertos_dump import layout
        t = layout(ELF)[1]["tskTaskControlBlock"]
        tcb, sp = 0x20028000, 0x20029000
        cpu.mem_write(syms["pxCurrentTCB"], struct.pack("<I", tcb))
        cpu.mem_write(tcb+t["pxStack"], struct.pack("<I", sp-256))
        cpu.mem_write(tcb+t["pxEndOfStack"], struct.pack("<I", sp+252))
        cpu.mem_write(tcb+t["pcTaskName"], b"appTask")
    cpu.mem_write(sp, struct.pack("<8I", 1, 2, 3, 4, 12, 0xffffffff, syms["main"] & ~1, 0x01000000))
    cpu.mem_write(0xe000ed00, struct.pack("<I", 0x410fc241))
    cpu.mem_write(0xe000ed28, struct.pack("<I", 0x10 if broken else 0x200))
    cpu.reg_write(UC_ARM_REG_MSP, 0x20030000 if task else sp)
    cpu.reg_write(UC_ARM_REG_PSP, sp if task else 0)
    cpu.reg_write(UC_ARM_REG_IPSR, 3)
    cpu.reg_write(UC_ARM_REG_LR, 0xfffffffd if task else 0xfffffff9)
    cpu.emu_start(vector, 0, count=2500000)
    assert cpu.mem_read(syms["crash_waiting"], 4) == struct.pack("<I", MAGIC)
    buf = bytes(cpu.mem_read(BASE, 16384))
    meta, data = parse_record(buf)
    assert meta["build"] == build.hex() and meta["ipsr"] == 3
    if broken:
        assert not data
    else:
        regs = meta["registers"]
        assert regs["pc"] == syms["main"] & ~1 and regs["sp"] == sp+32
        assert regs["r0"] == 1 and regs["r12"] == 12
        if task:
            assert meta["task"] == "appTask" and regs["psp"] == sp
        else:
            (ROOT / "build/synthetic-crash.bin").write_bytes(buf)


class FaultEntry(unittest.TestCase):
    def test_msp(self):
        simulate()

    def test_psp(self):
        simulate(task=True)

    def test_stack_fault(self):
        simulate(broken=True)


if __name__ == "__main__":
    unittest.main()

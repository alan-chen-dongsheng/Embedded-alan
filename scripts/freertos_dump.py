"""Enumerate FreeRTOS 10.3.1 tasks in a full snapshot, GCC ARM_CM4F port."""
import argparse
import json
from pathlib import Path
import struct
from elftools.elf.elffile import ELFFile
from analyze_coredump import validate
from dump_coredump import unpack_dump
from decode_backtrace import decode


def layout(path):
    types = {}
    with path.open("rb") as f:
        elf = ELFFile(f)
        symbols = {s.name: (s["st_value"], s["st_size"])
                   for s in elf.get_section_by_name(".symtab").iter_symbols()}
        for cu in elf.get_dwarf_info().iter_CUs():
            if not cu.get_top_DIE().attributes["DW_AT_name"].value.endswith(b"tasks.c"):
                continue
            for die in cu.iter_DIEs():
                a = die.attributes
                if die.tag != "DW_TAG_structure_type" or "DW_AT_byte_size" not in a or "DW_AT_name" not in a:
                    continue
                fields = {m.attributes["DW_AT_name"].value.decode(): m.attributes["DW_AT_data_member_location"].value
                          for m in die.iter_children() if m.tag == "DW_TAG_member" and "DW_AT_name" in m.attributes}
                fields["size"] = a["DW_AT_byte_size"].value
                types[a["DW_AT_name"].value.decode()] = fields
    if not {"xLIST", "xLIST_ITEM", "tskTaskControlBlock"} <= types.keys():
        raise ValueError("Missing FreeRTOS types. Use the matching Debug ELF.")
    return symbols, types


def inspect(ram, symbols, types, regs):
    def word(a):
        if a & 3 or not 0x20000000 <= a <= 0x20000000 + len(ram)-4:
            raise ValueError(f"invalid RAM pointer {a:#x}")
        return struct.unpack_from("<I", ram, a-0x20000000)[0]

    t, l, item = [types[k] for k in ("tskTaskControlBlock", "xLIST", "xLIST_ITEM")]
    current = word(symbols["pxCurrentTCB"][0])
    ready, length = symbols["pxReadyTasksLists"]
    lists = [(ready+i, "ready") for i in range(0, length, l["size"])]
    for key, state in [("xDelayedTaskList1", "blocked"), ("xDelayedTaskList2", "blocked"),
                       ("xSuspendedTaskList", "suspended/indefinite"), ("xTasksWaitingTermination", "deleted")]:
        if key in symbols:
            lists.append((symbols[key][0], state))
    tasks, warnings = {}, []
    for address, state in lists:
        try:
            sentinel = address + l["xListEnd"]
            node = word(sentinel + item["pxNext"])
            seen = set()
            while node != sentinel:
                if node in seen or len(seen) >= 128:
                    raise ValueError("cyclic or oversized task list")
                seen.add(node)
                owner = word(node+item["pvOwner"])
                if owner+t["xStateListItem"] != node:
                    raise ValueError("bad task owner")
                tasks[owner] = state
                node = word(node+item["pxNext"])
        except ValueError as e:
            warnings.append(f"{address:#x}: {e}")
    if current:
        tasks[current] = "current"
    result = []
    for addr, state in tasks.items():
        task = {"tcb": addr, "state": state}
        result.append(task)
        try:
            word(addr+t["size"]-4)
            off = addr-0x20000000+t["pcTaskName"]
            lo, hi = word(addr+t["pxStack"]), word(addr+t["pxEndOfStack"])+4
            if not 0x20000000 <= lo < hi <= 0x20030000 or (lo|hi) & 3:
                raise ValueError("invalid stack bounds")
            task.update(name=ram[off:off+16].split(b"\0")[0].decode(errors="replace"),
                        priority=word(addr+t["uxPriority"]), low=lo, high=hi)
            if addr == current:
                sp = regs["sp"]
                if not lo <= sp <= hi:
                    raise ValueError("fault was on MSP or task SP out of bounds")
                pc, lr = regs["pc"], regs["lr"]
            else:
                # PendSV saves r4-r11, EXC_RETURN, optional s16-s31, then the HW frame.
                saved = word(addr+t["pxTopOfStack"])
                if not lo <= saved <= hi-68:
                    raise ValueError("invalid saved SP")
                exc = word(saved+32)
                if exc not in (0xfffffffd, 0xffffffed):
                    raise ValueError("invalid EXC_RETURN")
                fp = not (exc & 16)
                frame = saved+36+(64 if fp else 0)
                if frame+32 > hi:
                    raise ValueError("truncated hardware frame")
                lr, pc = word(frame+20), word(frame+24)
                sp = frame+32+(72 if fp else 0)+(4 if word(frame+28) & 512 else 0)
                if sp > hi:
                    raise ValueError("bad frame size")
            candidates = [word(a) for a in range(sp, hi, 4)
                          if 0x08000000 < word(a) < 0x08100000 and word(a) & 1]
            task.update(pc=pc, lr=lr, sp=sp, headroom=sp-lo, candidates=candidates[:24])
        except ValueError as exc:
            task["warning"] = str(exc)
    return {"tasks": result, "warnings": warnings}


def analyze_tasks(folder):
    dump = validate(folder)
    if dump.name != "full.dump":
        raise ValueError("Task analysis needs --full")
    header, regions = unpack_dump(dump.read_bytes())
    elf = folder / "firmware.elf"
    sp, lr, pc = struct.unpack_from("<III", header, 8+13*4)
    result = inspect(regions[0x20000000], *layout(elf), dict(sp=sp, lr=lr, pc=pc))
    for t in result["tasks"]:
        if "pc" in t:
            line = f"PC={t['pc']:08x} LR={t['lr']:08x}" + "".join(f" RET={a:08x}" for a in t["candidates"])
            t["symbols"] = list(decode(line, elf))[2:]
    text = json.dumps(result, indent=2)
    (folder / "tasks.json").write_text(text, encoding="utf8")
    return text


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    print(analyze_tasks(parser.parse_args().directory))

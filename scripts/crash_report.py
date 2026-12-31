"""Capture a fault, or analyze an existing case without accessing the board."""
import json
from pathlib import Path
import shutil
import subprocess
import sys
from dump_coredump import export, parser, parse_record, ROOT, Error
from decode_backtrace import FAULTS
from analyze_coredump import analyze, validate
from freertos_dump import analyze_tasks


def report(folder, screenshot=False, uid=None):
    meta, data = parse_record((folder / "record.bin").read_bytes())
    reasons = ["hardware", "assert", "malloc", "stack overflow", "LVGL assert"]
    reason = meta["reason"]
    lines = ["# STM32F429 V1 crash", "", f"Build ID: {meta['build']}",
             f"Task: {json.dumps(meta['task'])}",
             f"Reason: {reasons[reason] if reason < len(reasons) else reason}, line {meta['line']}",
             "Flags: " + " ".join(v for k, v in FAULTS.items() if meta["cfsr"] & (1 << k)),
             "", "~~~json", json.dumps(meta, indent=2), "~~~"]
    warnings = []
    if data:
        dump = validate(folder)
        if screenshot and dump.name == "full.dump":
            command = [sys.executable, "-B", str(ROOT / "scripts/dump_screen_pyocd.py"),
                       "-o", str(folder / "screenshot.png")]
            if uid:
                command.extend(["--uid", uid])
            try:
                subprocess.run(command, check=True, timeout=120)
                lines.append("![LCD at export time](screenshot.png)")
            except (OSError, subprocess.SubprocessError) as exc:
                warnings.append(f"LCD unavailable: {exc}")
        try:
            lines.extend(["## Fault context", "~~~", analyze(folder), "~~~"])
        except (OSError, subprocess.SubprocessError, RuntimeError) as exc:
            warnings.append(f"GDB: {exc}")
        if dump.name == "full.dump":
            try:
                lines.extend(["## FreeRTOS", "~~~json", analyze_tasks(folder), "~~~"])
            except (KeyError, OSError, ValueError, subprocess.SubprocessError) as exc:
                warnings.append(f"Tasks: {exc}")
        # VS Code has a stable path; immutable source cases remain timestamped.
        latest = ROOT / "build/offline"
        latest.mkdir(exist_ok=True)
        for src, name in [(folder/"firmware.elf", "firmware.elf"), (dump, "crash.dump")]:
            shutil.copyfile(src, latest/name)
        (latest/"source.txt").write_text(str(folder.resolve()), encoding="utf8")
    else:
        warnings.append("Missing exception frame. No new offline session created.")
    lines.extend(["", *warnings])
    path = folder / "report.md"
    path.write_text("\n".join(lines)+"\n", encoding="utf8")
    print(*warnings, path, sep="\n")


if __name__ == "__main__":
    cli = parser()
    cli.add_argument("--case", type=Path, help="Re-analyze an archived directory without a probe")
    cli.add_argument("--screenshot", action="store_true")
    args = cli.parse_args()
    if args.case and (args.full or args.record or args.screenshot):
        cli.error("--case is offline only")
    if (args.screenshot or args.sdram) and not args.full:
        cli.error("Live SDRAM reads require --full")
    try:
        report(args.case or export(args), args.screenshot, args.uid)
    except (Error, ValueError, RuntimeError, OSError) as exc:
        raise SystemExit(str(exc))

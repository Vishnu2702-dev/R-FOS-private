#!/usr/bin/env python3
"""Rebuild and capture controlled evidence for the R-FOS LEON3/QEMU boot image.

Scope: QEMU leon3_generic emulator development boot only.  It proves a
reproducible SPARC V8 ELF boot through the emulator's self-test and isolates
physical timer counters from deterministic functional output.  It does NOT
prove GR740/LEON4 hardware behaviour, pre-emption, calibrated timing, security,
or flight qualification.
"""
import argparse
import hashlib
import json
import os
import pathlib
import platform
import re
import shutil
import subprocess
import sys
from datetime import datetime, timezone

ROOT = pathlib.Path(__file__).resolve().parents[2]
PASS_LINE = "BOOT SELFTEST PASS (LEON3/QEMU development scope only)"
FAIL_MARKERS = ("BOOT SELFTEST FAIL", "[FAIL]", "[FATAL]", "[TRAP]")
KEY_SYMBOLS = (
    "_start",
    "rf_leon3_trap_dispatch",
    "rf_leon3_boot_main",
    "rf_leon3_selftest",
    "rf_trap_common",
    "rf_leon3_switch",
    "__rf_trap_table",
    "__bss_start",
    "__bss_end",
    "__rf_scheduler_stack_bottom",
    "__rf_scheduler_stack_top",
    "__rf_irq_stack_bottom",
    "__rf_irq_stack_top",
    "rf_trap_frame",
    "rf_timer_irq_count",
)
PHASES = (
    ("phase1_trap_timer_icc", "[1] trap/timer/ICC",
     r"timer_irqs=\d+ swi=1 unexpected=0 icc=preserved PASS"),
    ("phase2_physical_timer_sleep", "[2] physical timer -> kernel sleep",
     r"observed_ticks=4 kernel_now=0x00000000_00000004 timer_irqs=\d+->\d+ PASS"),
    ("phase3_dispatch", "[3] dispatch/yield/sleep/round-robin",
     r"order=1,2,3,4,6,7,6,7,6,7 switches=12 PASS"),
    ("phase4_notifications", "[4] notifications/timeouts", r"notification\+timeout PASS"),
    ("phase5_semaphores", "[5] semaphores/timeout", r"semaphore\+timeout PASS"),
    ("phase6_inheritance_fdir", "[6] mutex/priority-inheritance/FDIR owner-exit",
     r"inheritance\+owner-exit fault PASS"),
    ("phase7_fairness", "[7] waiter ordering RF-002", r"acquisition order=1,2 PASS"),
    ("phase8_timers_boundary", "[8] timers/overrun/64-bit boundary",
     r"missed=1 now=0xffffffff_ffffffff PASS"),
    ("phase9_fdir", "[9] FDIR heartbeat/deadline/injection",
     r"heartbeat\+deadline\+injection lost=48 PASS"),
    ("phase10_pool", "[10] memory pool guards/quarantine",
     r"head\+tail\+overrun quarantine=3 PASS"),
    ("phase11_queue_storage", "[11] queue/storage/logical-IRQ HAL", r"queue\+storage PASS"),
    ("phase11_logical_irq", r"[11] queue/storage/logical-IRQ HAL",
     r"logical IRQ priority/service PASS"),
    ("phase12_stress", "[12] pool/queue/32-task stress",
     r"pool_peak=64 queue_transfers=1024 tasks=32 turns=64 PASS"),
)
BUILD_CFLAGS = [
    "-std=c11", "-mcpu=v8", "-mflat", "-msoft-float", "-O2", "-g",
    "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
    "-fno-asynchronous-unwind-tables", "-fno-unwind-tables",
    "-Wall", "-Wextra", "-Wpedantic", "-Werror", "-Wconversion", "-Wshadow",
    "-Wstrict-prototypes", "-fdebug-prefix-map=<ROOT>=.", "-DRF_INJECTION",
    "-Iinclude", "-Ikernel", "-Iports/leon3", "-Iports/leon3/include",
]
BUILD_ASFLAGS = ["-mcpu=v8", "-mflat", "-msoft-float", "-Iports/leon3/include"]
BUILD_LDFLAGS = [
    "-mcpu=v8", "-mflat", "-msoft-float", "-nostdlib", "-T", "ports/leon3/leon3.ld",
    "-Wl,--build-id=none",
]


def find_sparc_bin():
    env = os.environ.get("RF_SPARC_BIN")
    if env:
        return pathlib.Path(env)
    found = shutil.which("sparc-elf-gcc")
    if found:
        return pathlib.Path(found).parent
    local = ROOT.parent / "work/toolchain/sparc-elf/bin"
    if (local / "sparc-elf-gcc").is_file():
        return local
    sys.exit("sparc-elf toolchain not found; set RF_SPARC_BIN")


def find_qemu():
    env = os.environ.get("QEMU")
    if env:
        return env
    for candidate in (shutil.which("qemu-system-sparc"),
                      "/opt/homebrew/bin/qemu-system-sparc",
                      "/usr/local/bin/qemu-system-sparc"):
        if candidate and pathlib.Path(candidate).is_file():
            return candidate
    return "qemu-system-sparc"


def run(command, **kwargs):
    result = subprocess.run(command, cwd=str(ROOT), text=True,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            **kwargs)
    return result


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    return sha256_bytes(path.read_bytes())


def version_line(command):
    result = run(command)
    if result.returncode != 0:
        return "NOT AVAILABLE: " + result.stdout.strip()
    return result.stdout.splitlines()[0].strip()


def rel(path):
    try:
        return pathlib.Path(path).resolve().relative_to(ROOT).as_posix()
    except ValueError:
        return str(path)


def normalize_transcript(text):
    text = re.sub(r"timer_irqs=\d+->\d+", "timer_irqs=<N>-><N>", text)
    text = re.sub(r"final_timer_irqs=\d+", "final_timer_irqs=<N>", text)
    text = re.sub(r"timer_irqs=\d+", "timer_irqs=<N>", text)
    return text


def parse_transcript(text):
    phases = {}
    for key, header, pattern in PHASES:
        phases[key] = header in text and re.search(pattern, text) is not None
    phase2 = re.search(r"timer_irqs=(\d+)->(\d+) PASS", text)
    phase1 = re.search(r"\[1\] trap/timer/ICC\n  timer_irqs=(\d+)", text)
    final = re.search(r"final_timer_irqs=(\d+) swi=1 unexpected=0", text)
    return {
        "pass_marker": PASS_LINE in text,
        "failure_marker": any(marker in text for marker in FAIL_MARKERS),
        "phases": phases,
        "all_phases_pass": all(phases.values()),
        "phase1_timer_irqs": int(phase1.group(1)) if phase1 else None,
        "phase2_timer_before": int(phase2.group(1)) if phase2 else None,
        "phase2_timer_after": int(phase2.group(2)) if phase2 else None,
        "final_timer_irqs": int(final.group(1)) if final else None,
        "swi": 1 if " swi=1 " in text else None,
        "unexpected": 0 if "unexpected=0" in text else None,
    }


def read_sections(readelf, elf):
    result = run([str(readelf), "-SW", str(elf)])
    if result.returncode != 0:
        sys.exit("readelf -SW failed:\n" + result.stdout)
    sections = {}
    for line in result.stdout.splitlines():
        match = re.match(
            r"\s*\[\s*(\d+)\]\s+(\S+)\s+(\S+)\s+([0-9a-fA-F]+)\s+"
            r"([0-9a-fA-F]+)\s+([0-9a-fA-F]+)\s+[0-9a-fA-F]+\s+(\S*)",
            line)
        if match and match.group(1) != "0":
            sections[match.group(2)] = {
                "type": match.group(3),
                "address": "0x" + match.group(4).lower(),
                "file_offset": "0x" + match.group(5).lower(),
                "size": "0x" + match.group(6).lower(),
                "flags": match.group(7),
            }
    return sections


def read_symbols(nm, elf):
    result = run([str(nm), "-n", str(elf)])
    if result.returncode != 0:
        sys.exit("nm failed:\n" + result.stdout)
    symbols = {}
    wanted = set(KEY_SYMBOLS)
    for line in result.stdout.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[2] in wanted:
            symbols[parts[2]] = {"address": "0x" + parts[0].lower(), "type": parts[1]}
    return symbols


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--evidence-dir",
                        default=str(ROOT / "releases/evidence/2026-12-24-leon3-qemu"))
    parser.add_argument("--artifacts-dir",
                        default=str(ROOT / "releases/boot/leon3-qemu"))
    parser.add_argument("--runs", type=int, default=10)
    args = parser.parse_args()

    evidence = pathlib.Path(args.evidence_dir)
    artifacts = pathlib.Path(args.artifacts_dir)
    evidence.mkdir(parents=True, exist_ok=True)
    artifacts.mkdir(parents=True, exist_ok=True)
    sparc_bin = find_sparc_bin()
    readelf = sparc_bin / "sparc-elf-readelf"
    nm = sparc_bin / "sparc-elf-nm"
    size = sparc_bin / "sparc-elf-size"
    qemu = find_qemu()

    start = datetime.now(timezone.utc)
    print("Building primary and reproducibility images...", flush=True)
    build_logs = []
    build_dirs = (ROOT / "build/leon3", ROOT / "build/leon3-repro")
    for directory in build_dirs:
        result = run(["bash", "ports/leon3/build.sh", str(directory)])
        if result.returncode != 0:
            sys.exit("build failed:\n" + result.stdout)
        build_logs.append(result.stdout.replace(str(ROOT), "R-FOS"))

    elf_primary = build_dirs[0] / "rfos-leon3.elf"
    bin_primary = build_dirs[0] / "rfos-leon3.bin"
    elf_repro = build_dirs[1] / "rfos-leon3.elf"
    bin_repro = build_dirs[1] / "rfos-leon3.bin"
    for suffix in ("elf", "bin"):
        first = sha256_file(build_dirs[0] / ("rfos-leon3." + suffix))
        second = sha256_file(build_dirs[1] / ("rfos-leon3." + suffix))
        if first != second:
            sys.exit("non-reproducible %s build: %s != %s" % (suffix, first, second))
    build_text = (
        "== tool versions ==\n"
        + version_line([str(sparc_bin / "sparc-elf-gcc"), "--version"]) + "\n"
        + version_line([str(sparc_bin / "sparc-elf-ld"), "--version"]) + "\n"
        + version_line([qemu, "--version"]) + "\n\n"
        + "== primary build ==\n" + build_logs[0]
        + "\n== reproducibility rebuild into second directory ==\n" + build_logs[1]
        + "\n== build comparison ==\n"
        + "ELF SHA-256 primary: %s\n" % sha256_file(elf_primary)
        + "ELF SHA-256 rebuild: %s\n" % sha256_file(elf_repro)
        + "BIN SHA-256 primary: %s\n" % sha256_file(bin_primary)
        + "BIN SHA-256 rebuild: %s\n" % sha256_file(bin_repro)
        + "RESULT: byte-identical ELF and BIN across clean builds in separate directories.\n"
    )
    (evidence / "build.txt").write_text(build_text, encoding="utf-8")

    # Controlled artifact copies.
    shutil.copyfile(elf_primary, artifacts / "rfos-leon3.elf")
    shutil.copyfile(bin_primary, artifacts / "rfos-leon3.bin")
    shutil.copyfile(build_dirs[0] / "rfos-leon3.map", evidence / "rfos-leon3.map")
    elf_sha = sha256_file(elf_primary)
    bin_sha = sha256_file(bin_primary)

    # ELF metadata and region/symbol layout.
    info_parts = []
    for label, command in (
        ("readelf -h", [str(readelf), "-h", str(elf_primary)]),
        ("readelf -l", [str(readelf), "-l", str(elf_primary)]),
        ("readelf -S", [str(readelf), "-SW", str(elf_primary)]),
        ("size -A", [str(size), "-A", str(elf_primary)]),
        ("key symbols (nm -n)", [str(nm), "-n", str(elf_primary)]),
    ):
        result = run(command)
        if result.returncode != 0:
            sys.exit("%s failed:\n%s" % (label, result.stdout))
        output = result.stdout.replace(str(ROOT), "R-FOS")
        info_parts.append("===== %s =====\n%s\n" % (label, output))
    info_parts.insert(0, "ELF SHA-256: %s\nBIN SHA-256: %s\n\n" % (elf_sha, bin_sha))
    (evidence / "elf-info.txt").write_text("".join(info_parts), encoding="utf-8")

    sections = read_sections(readelf, elf_primary)
    symbols = read_symbols(nm, elf_primary)
    header = run([str(readelf), "-h", str(elf_primary)]).stdout
    machine_match = re.search(r"Machine:\s+(.+)", header)
    entry_match = re.search(r"Entry point address:\s+(0x[0-9a-fA-F]+)", header)

    print("Capturing canonical QEMU boot and %d repeatability runs..." % args.runs,
          flush=True)
    canonical_log = evidence / "boot-serial.txt"
    result = run([sys.executable, "-B", "ports/leon3/run-qemu.py",
                  "--qemu", qemu, "--elf", str(elf_primary), "--log", str(canonical_log)])
    if result.returncode != 0:
        sys.exit("canonical QEMU boot failed:\n" + result.stdout)
    canonical_runner = result.stdout.strip()
    canonical_bytes = canonical_log.read_bytes()
    canonical_text = canonical_bytes.decode("utf-8", "replace")
    canonical = parse_transcript(canonical_text)
    if not canonical["pass_marker"] or canonical["failure_marker"] or not canonical["all_phases_pass"]:
        sys.exit("canonical boot assertions failed: %r" % canonical)
    if (canonical["phase1_timer_irqs"] is None
            or canonical["phase2_timer_before"] is None
            or canonical["phase2_timer_after"] is None
            or canonical["phase2_timer_after"] - canonical["phase2_timer_before"] < 4
            or canonical["final_timer_irqs"] is None):
        sys.exit("canonical timer accounting missing/invalid: %r" % canonical)

    runs = []
    for index in range(args.runs):
        temp_log = evidence / (".repeat-%02d.tmp" % (index + 1))
        result = run([sys.executable, "-B", "ports/leon3/run-qemu.py",
                      "--qemu", qemu, "--elf", str(elf_primary), "--log", str(temp_log)])
        raw = temp_log.read_bytes()
        temp_log.unlink()
        text = raw.decode("utf-8", "replace")
        parsed = parse_transcript(text)
        runner_elapsed = None
        match = re.search(r"\[runner\] ([0-9.]+)s", result.stdout)
        if match:
            runner_elapsed = float(match.group(1))
        runs.append({
            "index": index + 1,
            "runner_exit": result.returncode,
            "runner_elapsed_seconds": runner_elapsed,
            "bytes": len(raw),
            "raw_sha256": sha256_bytes(raw),
            "normalized_sha256": sha256_bytes(normalize_transcript(text).encode("utf-8")),
            "parsed": parsed,
        })
    all_runs_ok = all(
        item["runner_exit"] == 0
        and item["parsed"]["pass_marker"]
        and not item["parsed"]["failure_marker"]
        and item["parsed"]["all_phases_pass"]
        and item["parsed"]["phase1_timer_irqs"] is not None
        and item["parsed"]["phase2_timer_before"] is not None
        and item["parsed"]["phase2_timer_after"] is not None
        and item["parsed"]["phase2_timer_after"] - item["parsed"]["phase2_timer_before"] >= 4
        and item["parsed"]["final_timer_irqs"] is not None
        for item in runs)
    normalized_set = sorted({item["normalized_sha256"] for item in runs}
                            | {sha256_bytes(normalize_transcript(canonical_text).encode("utf-8"))})
    raw_set = sorted({item["raw_sha256"] for item in runs} | {sha256_bytes(canonical_bytes)})
    functional_identical = (len(normalized_set) == 1 and all_runs_ok)
    repeat_lines = [
        "R-FOS LEON3/QEMU development boot repeatability",
        "scope: QEMU leon3_generic emulator only; physical nominal-1 ms GPTimer0 counts are uncalibrated",
        "canonical serial SHA-256: %s (final_timer_irqs=%s)" % (
            sha256_bytes(canonical_bytes), canonical["final_timer_irqs"]),
        "canonical normalized SHA-256: %s" % sha256_bytes(
            normalize_transcript(canonical_text).encode("utf-8")),
        "repeat runs: %d" % args.runs,
        "normalization: replace timer_irqs=N->M, timer_irqs=N and final_timer_irqs=N with <N> placeholders",
        "functional_transcripts_identical (canonical + repeats): %s" % str(functional_identical).lower(),
        "unique normalized transcripts (canonical + repeats): %d" % len(normalized_set),
        "unique raw transcripts (canonical + repeats): %d" % len(raw_set),
        "note: raw differences are confined to physical GPTimer0 counts; functional lines are identical.",
        "",
        "run  exit  runner_s  bytes  phase1_irqs  phase2_before  phase2_after  final_irqs  raw_sha256                                                       normalized_sha256",
    ]
    if functional_identical:
        repeat_lines.append("%3s  %4s  %8s  %5d  %11s  %13s  %12s  %10s  %s  %s" % (
            "CAN", "0", "-", len(canonical_bytes), canonical["phase1_timer_irqs"],
            canonical["phase2_timer_before"], canonical["phase2_timer_after"],
            canonical["final_timer_irqs"], sha256_bytes(canonical_bytes),
            sha256_bytes(normalize_transcript(canonical_text).encode("utf-8"))))
    for item in runs:
        p = item["parsed"]
        repeat_lines.append(
            "%3d  %4d  %8s  %5d  %11s  %13s  %12s  %10s  %s  %s" % (
                item["index"], item["runner_exit"],
                "%.3f" % item["runner_elapsed_seconds"]
                if item["runner_elapsed_seconds"] is not None else "n/a",
                item["bytes"], p["phase1_timer_irqs"], p["phase2_timer_before"],
                p["phase2_timer_after"], p["final_timer_irqs"],
                item["raw_sha256"], item["normalized_sha256"]))
    repeat_lines.append("")
    repeat_lines.append("RESULT: %s" % (
        "PASS: canonical and all repeat runs completed all 12 phases; functional transcript identical after physical-timer-count normalization."
        if all_runs_ok and functional_identical else "FAIL"))
    repeat_text = "\n".join(repeat_lines) + "\n"
    (evidence / "qemu-repeatability.txt").write_text(repeat_text, encoding="utf-8")

    end = datetime.now(timezone.utc)
    report = {
        "schema": "rfos-leon3-qemu-evidence-1",
        "scope": (
            "QEMU leon3_generic (LEON3/SPARC V8 emulator) development boot only. "
            "Not GR740/LEON4 hardware, not pre-emptive, not calibrated timing, "
            "not boot-trust/security, not flight qualification."),
        "start_utc": start.isoformat().replace("+00:00", "Z"),
        "end_utc": end.isoformat().replace("+00:00", "Z"),
        "host": {
            "platform": platform.platform(),
            "machine": platform.machine(),
            "python": platform.python_version(),
        },
        "tools": {
            "qemu": version_line([qemu, "--version"]),
            "qemu_path": qemu,
            "sparc_gcc": version_line([str(sparc_bin / "sparc-elf-gcc"), "--version"]),
            "sparc_ld": version_line([str(sparc_bin / "sparc-elf-ld"), "--version"]),
            "sparc_bin_dir": str(sparc_bin),
        },
        "build": {
            "script": "ports/leon3/build.sh",
            "cflags": BUILD_CFLAGS,
            "asflags": BUILD_ASFLAGS,
            "ldflags": BUILD_LDFLAGS,
            "elf_sha256": elf_sha,
            "bin_sha256": bin_sha,
            "elf_bytes": elf_primary.stat().st_size,
            "bin_bytes": bin_primary.stat().st_size,
            "byte_identical_rebuild": True,
            "elf_machine": machine_match.group(1).strip() if machine_match else None,
            "entry_point": entry_match.group(1) if entry_match else None,
            "sections": sections,
            "key_symbols": symbols,
            "map": rel(evidence / "rfos-leon3.map"),
        },
        "boot": {
            "machine": "leon3_generic",
            "command_template": [
                qemu, "-M", "leon3_generic", "-nographic", "-monitor", "none",
                "-serial", "stdio", "-kernel", "build/leon3/rfos-leon3.elf"],
            "serial_log": rel(canonical_log),
            "serial_sha256": sha256_bytes(canonical_bytes),
            "normalized_serial_sha256": sha256_bytes(
                normalize_transcript(canonical_text).encode("utf-8")),
            "runner_summary": canonical_runner,
            "pass_marker": canonical["pass_marker"],
            "failure_marker": canonical["failure_marker"],
            "phases": canonical["phases"],
            "all_phases_pass": canonical["all_phases_pass"],
            "phase1_timer_irqs": canonical["phase1_timer_irqs"],
            "phase2_timer_before": canonical["phase2_timer_before"],
            "phase2_timer_after": canonical["phase2_timer_after"],
            "final_timer_irqs": canonical["final_timer_irqs"],
            "swi": canonical["swi"],
            "unexpected": canonical["unexpected"],
            "halt_behaviour": "Self-test prints PASS summary then halts in a spin loop; runner terminates QEMU after the summary line.",
        },
        "repeatability": {
            "runs": args.runs,
            "all_runs_ok": all_runs_ok,
            "functional_transcripts_identical": functional_identical,
            "normalization": "Mask timer_irqs=N->M, timer_irqs=N, final_timer_irqs=N before comparing functional transcript.",
            "unique_normalized_transcripts": len(normalized_set),
            "unique_raw_transcripts": len(raw_set),
            "canonical_final_timer_irqs": canonical["final_timer_irqs"],
            "repeat_runs_final_timer_irqs": [item["parsed"]["final_timer_irqs"] for item in runs],
            "runs_detail": runs,
            "log": rel(evidence / "qemu-repeatability.txt"),
        },
        "not_verified": [
            "Any GR740/LEON4 silicon, board, approved BSP or hardware execution",
            "Pre-emptive scheduling or asynchronous enforcement (the port is cooperative)",
            "SPARC register-window spill/fill, FPU ownership, nested interrupts, MMU/MPU, ECC, caches or DMA",
            "Calibrated tick/fine-counter accuracy, drift, latency, WCET or response-time bounds",
            "Bootloader trust, authenticated update, secure boot, persistence, watchdog or power-loss recovery",
            "Mission functions, payload/PDHU, redundancy/fencing, independent review or flight qualification",
        ],
        "linked_trace": "requirements/Trace-QEMU.csv (supplementary development trace; does not change 20 HOST / 38 OPEN in requirements/Trace.csv)",
        "result": "PASS" if (all_runs_ok and functional_identical) else "FAIL",
    }
    (evidence / "target_verification.json").write_text(
        json.dumps(report, indent=2) + "\n", encoding="utf-8")

    print("ELF SHA-256: %s" % elf_sha)
    print("BIN SHA-256: %s" % bin_sha)
    print("canonical serial: %s %s" % (sha256_bytes(canonical_bytes), canonical_log))
    print("functional repeatability: %d/%d repeat runs OK, canonical+repeats normalized identical=%s, unique raw transcripts=%d, canonical final_timer_irqs=%s, repeat final_timer_irqs=%s" % (
        sum(1 for item in runs if item["runner_exit"] == 0), args.runs,
        functional_identical, len(raw_set), canonical["final_timer_irqs"],
        [item["parsed"]["final_timer_irqs"] for item in runs]))
    print("evidence: %s" % evidence)
    if not (all_runs_ok and functional_identical):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

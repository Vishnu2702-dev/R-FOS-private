#!/usr/bin/env python3
"""Build, test and bind R-FOS host evidence to the requirements register.

Scope: POSIX host simulation only (macOS/Linux, AppleClang/Clang/GCC).
Nothing here executes on SPARC/LEON4 or measures spacecraft hardware.
"""
import argparse
import csv
import hashlib
import json
import pathlib
import platform
import subprocess
import sys
from datetime import datetime, timezone
from xml.etree import ElementTree

ROOT = pathlib.Path(__file__).resolve().parents[1]
TRACKED = (
    "CMakeLists.txt",
    "requirements/Trace.csv",
)
FOLDERS = ("include", "kernel", "memory", "fdir", "hal", "ports/host",
           "configs", "tests", "simulation", "tools")
SUFFIXES = (".c", ".h", ".S", ".cmake", ".py", ".md", ".csv", ".txt")


def call(*args, env=None):
    result = subprocess.run(args, cwd=str(ROOT), text=True, stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, env=env)
    if result.returncode:
        sys.exit("command failed: %s\n%s" % (" ".join(args), result.stdout))
    return result.stdout


def tool_version(command):
    try:
        out = subprocess.check_output(command, cwd=str(ROOT), text=True,
                                      stderr=subprocess.STDOUT)
        return out.splitlines()[0]
    except (OSError, subprocess.CalledProcessError) as exc:
        return "NOT AVAILABLE (%s)" % exc


def checked_trace(names):
    with (ROOT / "requirements/Trace.csv").open(encoding="utf-8", newline="") as source:
        rows = list(csv.DictReader(source))
    links = {name: [] for name in sorted(names)}
    seen = set()
    host_rows, open_rows = [], []
    for row in rows:
        key = row.get("ID")
        values = [row.get(k) for k in ("ID", "Brief", "Owner", "Shall", "State", "Verification")]
        if None in row or key in seen or not all(values):
            sys.exit("invalid requirement row: %r" % row)
        seen.add(key)
        if not (ROOT / row["Owner"]).is_dir():
            sys.exit("missing requirement owner directory: %s" % row["Owner"])
        if row["State"] not in ("HOST", "OPEN"):
            sys.exit("invalid state for %s: %s" % (key, row["State"]))
        if row["State"] == "HOST":
            host_rows.append(key)
            for name in row["Verification"].split():
                if name not in links:
                    sys.exit("%s references absent CTest case %s" % (key, name))
                links[name].append(key)
        else:
            open_rows.append(key)
    untraced = [name for name, keys in links.items() if not keys]
    if untraced:
        sys.exit("untraced CTest cases: %s" % ", ".join(untraced))
    return links, host_rows, open_rows


def fingerprint():
    paths = [ROOT / name for name in TRACKED]
    for folder in FOLDERS:
        for path in sorted((ROOT / folder).rglob("*")):
            if path.is_file() and path.suffix in SUFFIXES:
                paths.append(path)
    return {p.relative_to(ROOT).as_posix():
            hashlib.sha256(p.read_bytes().replace(b"\r\n", b"\n")).hexdigest()
            for p in sorted(set(paths))}


def run(out):
    out.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).isoformat()
    inputs = fingerprint()
    report = {
        "start_utc": stamp,
        "scope": "POSIX host single-active-task simulation; no target execution",
        "environment": {
            "platform": platform.platform(),
            "machine": platform.machine(),
            "python": platform.python_version(),
        },
        "tools": {
            "clang": tool_version(["clang", "--version"]),
            "cmake": tool_version(["cmake", "--version"]),
            "ninja": tool_version(["ninja", "--version"]),
            "ctest": tool_version(["ctest", "--version"]),
        },
        "not_executed": [
            "SPARC/LEON4 GR740 target C compile, BSP link, boot, simulator and hardware execution (draft assembly syntax check is recorded separately; no SPARC C compiler, emulator or board in this run)",
            "Target timing, interrupt latency, WCET and watchdog measurements",
            "Persistent storage/power-loss tests and hardware fault-injection campaigns",
            "Windows host fiber build/tests (not available on this host)",
            "Independent verification, standards assessment and flight qualification",
        ],
        "normalized_sha256": inputs,
        "runs": {},
    }
    modes = [
        ("Debug", "Debug", []),
        ("Release", "Release", []),
        ("Sanitized", "Debug", ["-O1", "-fsanitize=address,undefined",
                                 "-fno-omit-frame-pointer"]),
    ]
    for label, build_type, extra in modes:
        folder = out / label
        print("Building %s" % label, flush=True)
        cmake_args = ["cmake", "--fresh", "-S", ".", "-B", str(folder), "-G", "Ninja",
                      "-DCMAKE_C_COMPILER=clang", "-DCMAKE_BUILD_TYPE=" + build_type]
        if extra:
            cmake_args.append("-DCMAKE_C_FLAGS=" + " ".join(extra))
        call(*cmake_args)
        call("cmake", "--build", str(folder), "--parallel", "4")
        xml_path = folder / "results.xml"
        call("ctest", "--test-dir", str(folder), "--output-on-failure",
             "--output-junit", str(xml_path), "-j", "2")
        cases = ElementTree.parse(str(xml_path)).findall(".//testcase")
        names = {case.get("name") for case in cases}
        if len(names) != len(cases):
            sys.exit("duplicate test names in %s" % xml_path)
        for case in cases:
            if case.get("status") != "run" or any(
                    case.find(tag) is not None for tag in ("failure", "error", "skipped")):
                sys.exit("failed test in %s: %s" % (xml_path, case.get("name")))
        links, host_rows, open_rows = checked_trace(names)
        previous = report.get("test_links")
        if previous is not None and previous != links:
            sys.exit("test sets differ between configurations")
        report["test_links"] = links
        report["host_requirements"] = host_rows
        report["open_requirements"] = open_rows
        report["runs"][label] = {
            "build_type": build_type,
            "extra_flags": extra,
            "passed": sorted(names),
            "test_count": len(cases),
            "output": {
                case.get("name"): (case.findtext("system-out", "") or
                                   case.findtext("system-err", "")).replace(
                    str(ROOT), "R-FOS").strip()
                for case in cases
            },
        }
        print("%s: %d/%d passed" % (label, len(cases), len(cases)), flush=True)
    report["synthetic_hil_parser"] = call(
        sys.executable, "-B", "tests/hil/test_screen.py", "-v").splitlines()
    report["static_analysis"] = call(
        sys.executable, "-B", "tools/analyze.py", str(out / "Debug")).splitlines()
    if inputs != fingerprint():
        sys.exit("source inputs changed during verification run")
    report["end_utc"] = datetime.now(timezone.utc).isoformat()
    report["host_requirement_count"] = len(report["host_requirements"])
    report["open_requirement_count"] = len(report["open_requirements"])
    (out / "verification.json").write_text(json.dumps(report, indent=2) + "\n",
                                           encoding="utf-8")
    print("Trace links OK: %d HOST requirements, %d OPEN requirements" % (
        report["host_requirement_count"], report["open_requirement_count"]))
    print(out / "verification.json")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=pathlib.Path, default=ROOT / "build/verify")
    arguments = parser.parse_args()
    run(arguments.out.resolve())

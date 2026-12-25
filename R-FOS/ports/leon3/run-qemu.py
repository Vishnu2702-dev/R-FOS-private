#!/usr/bin/env python3
"""Boot the R-FOS LEON3/QEMU development ELF and validate its self-test marker.

Scope: QEMU leon3_generic emulator only.  The program halts after the self-test;
this runner terminates QEMU once the final serial summary line has been seen.
"""
import argparse
import os
import pathlib
import selectors
import shutil
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parents[2]
PASS_LINE = b"BOOT SELFTEST PASS (LEON3/QEMU development scope only)"
FINAL_TOKEN = b"unexpected=0"


def default_qemu():
    env = os.environ.get("QEMU")
    if env:
        return env
    for candidate in (shutil.which("qemu-system-sparc"),
                      "/opt/homebrew/bin/qemu-system-sparc",
                      "/usr/local/bin/qemu-system-sparc"):
        if candidate and pathlib.Path(candidate).is_file():
            return candidate
    return "qemu-system-sparc"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--elf", default=str(ROOT / "build/leon3/rfos-leon3.elf"))
    parser.add_argument("--qemu", default=default_qemu())
    parser.add_argument("--timeout", type=float, default=5.0)
    parser.add_argument("--log", help="optional raw serial transcript output path")
    args = parser.parse_args()

    elf = pathlib.Path(args.elf)
    if not elf.is_file():
        sys.exit("ELF not found: %s (run ports/leon3/build.sh first)" % elf)
    command = [
        args.qemu, "-M", "leon3_generic", "-nographic", "-monitor", "none",
        "-serial", "stdio", "-kernel", str(elf),
    ]
    started = time.monotonic()
    process = subprocess.Popen(command, stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, bufsize=0)
    selector = selectors.DefaultSelector()
    selector.register(process.stdout, selectors.EVENT_READ)
    output = bytearray()
    deadline = started + args.timeout
    seen_pass = False
    done = False
    while not done:
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            break
        events = selector.select(timeout=min(remaining, 0.2))
        if not events:
            if process.poll() is not None:
                break
            continue
        chunk = os.read(process.stdout.fileno(), 4096)
        if not chunk:
            break
        output.extend(chunk)
        sys.stdout.buffer.write(chunk)
        sys.stdout.buffer.flush()
        if PASS_LINE in output:
            seen_pass = True
            tail = output.split(PASS_LINE, 1)[1]
            if FINAL_TOKEN in tail:
                done = True
            elif time.monotonic() >= deadline:
                done = True
        if b"BOOT SELFTEST FAIL" in output or b"[FATAL]" in output:
            # Give the halt/loop a moment, then stop.
            time.sleep(0.05)
            done = True

    selector.close()
    if process.poll() is None:
        process.terminate()
        try:
            process.wait(timeout=1.0)
        except subprocess.TimeoutExpired:
            process.kill()
            process.wait(timeout=1.0)
    elapsed = time.monotonic() - started
    if args.log:
        log_path = pathlib.Path(args.log)
        log_path.parent.mkdir(parents=True, exist_ok=True)
        log_path.write_bytes(bytes(output))

    text = output.decode("utf-8", "replace")
    print("\n[runner] %.3fs %d bytes" % (elapsed, len(output)))
    if not seen_pass:
        print("[runner] FAIL: boot self-test PASS marker not observed", file=sys.stderr)
        return 2
    if "BOOT SELFTEST FAIL" in text or "[FATAL]" in text or "[TRAP]" in text:
        print("[runner] FAIL: failure marker present in transcript", file=sys.stderr)
        return 3
    print("[runner] PASS: self-test marker observed (LEON3/QEMU development scope)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

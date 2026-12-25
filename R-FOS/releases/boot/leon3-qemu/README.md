# R-FOS LEON3/QEMU development boot package (2026-12-24)

**Scope: QEMU `leon3_generic` emulator development boot only. NOT a GR740/LEON4 hardware BSP, NOT pre-emptive, NOT calibrated timing, NOT secure boot and NOT a flight image or final deliverable.**

This package contains a bootable SPARC V8 development image of R-FOS that prints a scope banner, runs a 12-phase cooperative self-test on the R-FOS kernel/FDIR/pool/IPC and the emulated GPTimer0 trap path, and prints:

```text
BOOT SELFTEST PASS (LEON3/QEMU development scope only)
```

## Contents

| File | Description | SHA-256 |
|---|---|---|
| `rfos-leon3.elf` | Primary QEMU boot artifact (`-kernel`), ELF32 big-endian SPARC executable, entry `0x40000000`, 253,936 bytes | `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3` |
| `rfos-leon3.bin` | Raw loadable image at `0x40000000`, 45,056 bytes; **not independently boot-tested** — the ELF is the verified QEMU boot artifact | `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b` |
| `README.md` | This scope and usage note | see `SHA256SUMS` |
| `SHA256SUMS` | Checksums of the package files (relative paths; run `shasum -a 256 -c SHA256SUMS` inside this directory) | not self-hashed |

## Boot it in QEMU

Requires `qemu-system-sparc` (verified with QEMU 11.2.0 on macOS arm64; other versions untested).

```sh
qemu-system-sparc -M leon3_generic -nographic -monitor none -serial stdio \
  -kernel rfos-leon3.elf
```

The boot prints the banner, the 12 phase results and the PASS line, then halts in a spin loop; press Ctrl-C to stop QEMU after the final `final_timer_irqs=... swi=1 unexpected=0` line. The canonical serial transcript, repeatability log and full machine-readable evidence are in the R-FOS repository under `releases/evidence/2026-12-24-leon3-qemu/`; the supplementary trace is `requirements/Trace-QEMU.csv`. The raw serial output is not byte-identical between runs because emulated GPTimer0 counts vary with host/QEMU scheduling (observed final count 16 or 17); the functional transcript after masking timer counts is identical across the canonical boot and ten repeat runs.

## Build from source

In the R-FOS repository (uses locally built `sparc-elf-gcc` 14.2.0 / binutils 2.43, unapproved for flight):

```sh
ports/leon3/build.sh
python3 -B ports/leon3/run-qemu.py --elf build/leon3/rfos-leon3.elf --log build/leon3/boot-serial.txt
```

`ports/leon3/capture_evidence.py --runs 10` rebuilds reproducibly and regenerates the controlled evidence bundle and these images. Two clean builds in separate directories produce byte-identical ELF/BIN files.

## Hard limits (read before use)

- This is a **QEMU `leon3_generic` emulator model** with QEMU-specific addresses (RAM `0x40000000`, UART `0x80000100`, IRQMP `0x80000200`, GPTimer `0x80000300`), not a GR740/LEON4 board memory map.
- Cooperative scheduling only: tasks switch at kernel park/yield/sleep boundaries. An emulated GPTimer interrupt increments a counter and reloads the timer; kernel time is advanced explicitly by the boot loop (`rf_advance(1)` per observed tick), not by pre-emption. Do not use for timing, latency, WCET or interrupt-response claims.
- Flat-register ABI (`-mflat`), no window spill/fill, no FPU state, no nested interrupts, no MMU/MPU, no cache/DMA/ECC programming. Static stacks are fixed-size but unguarded.
- Polled UART console; storage and logical IRQs use the volatile simulated HAL; no bootloader, authentication, secure update, anti-rollback, hardware watchdog, persistent state or mission functions.
- No normative target requirement is closed: K10–K13, J02–J03, H04, B01 and all other OPEN rows in `requirements/Trace.csv` (20 HOST / 38 OPEN) remain OPEN. The `R-FOS-BOOT-LEON4.zip`, `R-FOS-LEON4.zip`, `R-FOS-COMPLETE.zip` and certification-style reports remain withheld until independent target/HIL/mission/security/assurance gates close.
- Architecture decision: `docs/adr/ADR-0008-leon3-qemu-development-boot.md`; detailed port notes: `ports/leon3/README.md`.

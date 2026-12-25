# R-FOS LEON3/QEMU development boot port

Status: **QEMU `leon3_generic` development boot demonstrator only** (verified in emulator, reproduced in the controlled 2026-12-24 evidence bundle). It is **not** a GR740/LEON4 hardware BSP, **not** pre-emptive, **not** calibrated timing evidence, **not** a boot-trust implementation and **not** a flight image.

None of the normative target requirements K10–K13, J02–J03, H04 or B01 is closed by this port. The normative trace `requirements/Trace.csv` remains 20 HOST / 38 OPEN. This increment's emulator evidence is recorded separately in `requirements/Trace-QEMU.csv`, `releases/evidence/2026-12-24-leon3-qemu/` and the scope-honest development package `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`.

## 1. What this is

A freestanding SPARC V8 (LEON3) image built from the unchanged R-FOS C core (`configs/core.cmake` source set plus `hal/host.c`'s simulated storage/logical IRQ HAL) with a small cooperative bare-metal development port under `ports/leon3/`:

- reset entry `_start` at `0x40000000`, flat-register C ABI (`-mflat`), no CWP rotation in task/scheduler code;
- 4 KiB-aligned 256-entry SPARC V8 trap table at `0x4000a000` (linker script enforces layout for the QEMU map only);
- emulated GPTimer0 interrupt via SPARC trap type `0x16` (IRQ6) increments a counter and reloads the timer latch;
- software trap `TA 0` (`TT 0x80`) is handled; all other unexpected traps are reported and halt;
- polled UART console at the QEMU `leon3_generic` UART address;
- static scheduler stack (16 KiB), IRQ/trap stack (8 KiB), trap frame and 32 static task stacks (8 KiB each);
- cooperative context switch in `context.S` saving/restoring callee-saved flat register state, SP and resume PC only;
- no register-window spill/fill, no FPU state, no nested interrupts, no MMU/MPU, no cache/DMA/ECC programming and no bootloader authentication.

The boot entry (`bsp.c`) starts the emulated GPTimer0 (scaler 39, reload 999 — a nominal ~1 ms period, uncalibrated), enables traps and runs a 12-phase self-test (`selftest.c`). The self-test prints a banner that declares the emulator-only scope, exercises kernel/FDIR/pool/IPC semantics and the emulated timer/trap path, and prints:

```text
BOOT SELFTEST PASS (LEON3/QEMU development scope only)
```

The image then halts in a spin loop; `run-qemu.py` terminates QEMU after the final summary line.

## 2. Build

From `R-FOS/`:

```sh
ports/leon3/build.sh                 # output: build/leon3/
# or specify an output directory:
ports/leon3/build.sh build/leon3-repro
```

The script looks for `sparc-elf-gcc` in `RF_SPARC_BIN`, then `PATH`, then the local workspace toolchain `../work/toolchain/sparc-elf/bin`. It requires `sparc-elf-gcc`, `ld`, `objcopy`, `size` and `readelf`. Controlled tool versions:

- `sparc-elf-gcc (GCC) 14.2.0` (locally built, unapproved for flight);
- GNU ld / objcopy (GNU Binutils) 2.43;
- QEMU emulator version 11.2.0 (`/opt/homebrew/bin/qemu-system-sparc`).

Strict flags: `-std=c11 -mcpu=v8 -mflat -msoft-float -O2 -g -ffreestanding -fno-builtin -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes -fdebug-prefix-map=<ROOT>=. -DRF_INJECTION -Iinclude -Ikernel -Iports/leon3 -Iports/leon3/include`, assembler `-mcpu=v8 -mflat -msoft-float -Iports/leon3/include`, link `-mcpu=v8 -mflat -msoft-float -nostdlib -T ports/leon3/leon3.ld -Wl,--build-id=none`. The script clears the output directory before building. Clean builds in two separate directories produce byte-identical `rfos-leon3.elf` and `rfos-leon3.bin`.

Controlled image hashes:

- `rfos-leon3.elf`: SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3`, 253,936 bytes, ELF32 big-endian SPARC executable, entry `0x40000000`;
- `rfos-leon3.bin`: SHA-256 `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b`, 45,056 bytes raw loadable image (not independently boot-tested; the ELF is the verified QEMU `-kernel` artifact).

`sparc-elf-size` reports text 44,361 / data 12 / bss 313,776 bytes for the ELF. Full section layout and key symbols are in `releases/evidence/2026-12-24-leon3-qemu/elf-info.txt` and `target_verification.json`.

## 3. Run in QEMU

```sh
python3 -B ports/leon3/run-qemu.py \
  --elf build/leon3/rfos-leon3.elf \
  --log build/leon3/boot-serial.txt
```

The runner invokes:

```sh
qemu-system-sparc -M leon3_generic -nographic -monitor none -serial stdio \
  -kernel build/leon3/rfos-leon3.elf
```

and expects the PASS marker plus final `unexpected=0` summary within the timeout (default 5 s). Exit 0 means the 12-phase self-test transcript assertions passed; nonzero means missing/invalid PASS marker or failure/trap marker. A direct QEMU invocation also boots; use Ctrl-C after the PASS line because the image halts in a spin loop.

The canonical serial transcript is 1,192 bytes and hashes to `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82`. Repeat runs on the recorded host produced identical functional output after masking physical timer counts (unique normalized transcript SHA-256 `014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`); raw transcripts differed only in final GPTimer interrupt count (observed 16 in canonical and nine of ten repeats, 17 in one repeat). Emulator timer counts are host-scheduling-dependent and are not a timing measurement.

## 4. What the 12 phases exercise (emulator development scope)

| Phase | Subject | Notes |
|---|---|---|
| 1 | Trap table, emulated timer IRQ, `TA 0`, ICC preservation | `timer_irqs=4 swi=1 unexpected=0 icc=preserved PASS` |
| 2 | Emulated GPTimer0 tick observed, cooperative idle loop advances kernel time, sleep wake | `observed_ticks=4 kernel_now=0x4`; advances only via boot-loop `rf_advance(1)` per observed timer IRQ, not autonomous pre-emption |
| 3 | Priority dispatch, yield, sleep, tick accounting, round-robin | order `1,2,3,4,6,7,6,7,6,7`, 12 switches |
| 4 | Notifications and timeouts | host-equivalent kernel behaviour |
| 5 | Semaphores and timeout | host-equivalent kernel behaviour |
| 6 | Mutex priority inheritance, timeout, owner-exit FDIR fault | host-equivalent kernel behaviour |
| 7 | RF-002 equal-priority waiter arrival order | `acquisition order=1,2` |
| 8 | Timers, periodic overrun (`missed=1`), cancellation, `UINT64_MAX` tick boundary | Does **not** close the RF-004 near-`UINT64_MAX` missed-counter saturation test gap |
| 9 | FDIR heartbeat, deadline, injection, record loss | `lost=48` |
| 10 | Pool leading/tail canaries, requested-length overrun, quarantine | `quarantine=3` |
| 11 | Queue, simulated storage bounds, simulated logical-IRQ HAL priority/service | Host-equivalent HAL semantics, not physical device evidence |
| 12 | Pool/queue/32-task/64-turn stress | `pool_peak=64 queue_transfers=1024 tasks=32 turns=64` |

## 5. Build and evidence reproduction

```sh
python3 -B ports/leon3/capture_evidence.py --runs 10
```

This rebuilds `build/leon3` and `build/leon3-repro`, checks byte-identical ELF/BIN across the two clean builds, copies controlled ELF/BIN into `releases/boot/leon3-qemu/`, captures one canonical serial boot and ten repeat runs, and writes the evidence bundle under `releases/evidence/2026-12-24-leon3-qemu/`. It exits nonzero if any phase assertion, timer-accounting check, canonical assertion or repeat run fails. The self-test helper `wait_physical_tick_and_advance()` resynchronizes its accounted count to all observed emulated GPTimer interrupts after a wait (`physical_tick_accounted = rf_timer_irq_count`); defect RF-010 records this self-test-only accounting fix (no kernel change). It overwrites that dated bundle and controlled boot artifacts; only re-run as a controlled re-baseline with a new evidence date and register updates.

## 6. Explicit limitations (do not over-claim)

- Not GR740/LEON4 hardware: QEMU's `leon3_generic` model and its register map, not a GR740 TRM/board memory map. No board, radiated hardware, boot ROM or flight load path exists.
- Not pre-emptive: tasks switch only at kernel park/yield/sleep boundaries. While a task runs, no timer ISR pre-empts it. The emulated GPTimer interrupt handler only increments a counter and reloads the device; kernel time advances cooperatively in the boot loop.
- Not register-window/FPU complete: flat-register C ABI (`-mflat`) avoids SAVE/RESTORE window rotation; window spill/fill and FPU context save are unimplemented and untested.
- Not calibrated timing: nominal ~1 ms timer period is derived from the QEMU model only; no external time reference, drift, latency, WCET or response bound is measured.
- Not persistent or secure: storage remains the volatile 4096-byte `rf_store` HAL model; console is polled UART; there is no bootloader, authentication, anti-rollback, update, watchdog, MMU/MPU, ECC or cache/DMA/coherence configuration.
- No target requirements are closed: K10–K13, J02–J03, H04, B01 and all other OPEN rows remain OPEN.
- No final deliverable is produced: `R-FOS-BOOT-LEON4.zip`, `R-FOS-LEON4.zip`, `R-FOS-COMPLETE.zip` and certification-style PDF/XLSX reports remain withheld per ADR-0006/0007.

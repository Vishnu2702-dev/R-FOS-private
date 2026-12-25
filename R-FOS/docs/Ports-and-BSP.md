# GR740 / LEON4 Port and BSP Plan

Document 11 · R-FOS `0.2.0-host` + `dev-leon3-qemu` development boot increment · Status: **GR740/LEON4 candidate unapproved and unverified; separate LEON3/QEMU cooperative development boot demonstrator verified in QEMU `leon3_generic` only**.

## 1. Status and non-claims

- Target processor candidate: Gaisler GR740 (quad-core LEON4FT, SPARC V8), **not approved**.
- No GR740 board, silicon revision, schematic, clock/reset tree, memory map, interrupt map, boot ROM/load path, approved BSP, approved C compiler runtime or TSL/TSB has been supplied (HW-001–HW-006).
- `ports/gr740/contract.ld` is an inherited linker integration contract requiring BSP-provided symbols; it cannot locate or boot an image by itself.
- `ports/gr740/startup.S` and `trap_table.S` remain **UNVERIFIED DRAFT** assembly (syntax/object-format check only; see §3).
- A **separate** development boot demonstrator exists under `ports/leon3/` for the QEMU `leon3_generic` machine model (ADR-0008). It was built with a locally built GNU GCC 14.2.0 `sparc-elf` toolchain and executed on QEMU 11.2.0. It is a cooperative flat-register development port, **not** a GR740/LEON4 board port, **not** pre-emptive, **not** calibrated timing and **not** a flight or secure-boot image.
- Requirements K10–K13, J02–J03, H04 and B01 remain **OPEN**. The normative trace `requirements/Trace.csv` remains 20 HOST / 38 OPEN; QEMU evidence is recorded separately in `requirements/Trace-QEMU.csv`. No `R-FOS-LEON4.zip` or `R-FOS-BOOT-LEON4.zip` is produced.

## 2. LEON3/QEMU development boot demonstrator (emulator scope only)

### 2.1 What is implemented

Sources under `ports/leon3/` (see `ports/leon3/README.md` for full details):

| File | Role |
|---|---|
| `build.sh` | Reproducible strict-flags build of the unchanged core source set (`configs/core.cmake` sources plus `hal/host.c` simulated storage/logical-IRQ HAL) and `ports/leon3` port; emits ELF32 MSB SPARC executable, raw BIN and linker map |
| `run-qemu.py` | Boots ELF with `qemu-system-sparc -M leon3_generic -nographic -monitor none -serial stdio -kernel <elf>`, captures serial, validates PASS marker/phases/failure markers, terminates QEMU after the final summary |
| `capture_evidence.py` | Rebuilds in two clean directories to prove byte-identical ELF/BIN, copies controlled artifacts, runs canonical boot + repeat runs, writes the dated evidence bundle |
| `startup.S` | `_start` at `0x40000000`: ET=0, CWP=0, WIM=0, installs 4 KiB-aligned trap table, clears BSS, runs `rf_leon3_boot_main` on static scheduler stack |
| `traps.S` | 256-entry trap table + common trap wrapper: saves globals/PSR/Y/TPC/TNPC/TT/incoming window registers, switches to dedicated 8 KiB IRQ stack, calls C dispatcher, restores ICC and register state, returns via `jmp`/`rett` |
| `context.S` | Cooperative flat-register context switch saving/restoring callee-saved state, SP and resume PC only |
| `trap_tests.S` | Emulator-only test support for `TA 0` round-trip and ICC-preserving pending-IRQ return (not kernel primitives) |
| `bsp.c` | QEMU `leon3_generic` register map: starts emulated GPTimer0 (scaler 39, reload 999, nominal ~1 ms uncalibrated; IRQ6), enables traps, runs banner + self-test + halt loop |
| `console.c` | Polled UART console at `0x80000100` |
| `port.c` | Static scheduler/task contexts, 32 × 8 KiB static task stacks, cooperative enter/leave; no pre-emption |
| `runtime.c` | Minimal freestanding `memset`/`memcpy`/`memmove` and 64-bit division helpers compiled under the same `-mflat` ABI |
| `selftest.c` | 12-phase boot self-test (trap/timer/ICC, emulated timer -> cooperative sleep wake, dispatch, notifications, semaphores, inheritance/FDIR, fairness, timers/64-bit boundary, FDIR, pool guards, queue/storage/logical IRQ, 32-task stress) |
| `leon3.ld` / `leon3.h` / `include/stdint.h` | QEMU-machine-specific memory layout/register constants and freestanding integer header |

QEMU `leon3_generic` memory map used (from the QEMU model, **not** a GR740 manual): RAM `0x40000000` (16 MiB in linker script), UART `0x80000100`, IRQMP `0x80000200` (CPU0 mask `0x40` for IRQ6), GPTimer `0x80000300`. Linker layout: `.text` `0x40000000`, `.data` `0x40009d50`, `.trap_table` `0x4000a000` (4 KiB), `.bss` `0x4000b000`..`__bss_end 0x400579b0`; scheduler stack `0x40051950`..`0x40055950` (16 KiB), IRQ stack `0x40055950`..`0x40057950` (8 KiB), trap frame at `0x40057950`.

### 2.2 Verified evidence (emulator only)

Controlled run UTC `2026-12-24T18:54:18.803946Z`–`2026-12-24T18:54:21.284873Z`:

- Build: `sparc-elf-gcc (GCC) 14.2.0`, GNU ld/binutils 2.43, strict flags (`-std=c11 -mcpu=v8 -mflat -msoft-float -O2 -g ... -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes -DRF_INJECTION`), `-nostdlib -T ports/leon3/leon3.ld -Wl,--build-id=none`. Two clean builds in separate directories produced byte-identical `rfos-leon3.elf` (253,936 B, SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3`) and `rfos-leon3.bin` (45,056 B, SHA-256 `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b`). `size`: text 44,361 / data 12 / bss 313,776.
- QEMU 11.2.0 boot: ELF32 MSB SPARC EXEC entry `0x40000000`; all 12 phases passed; serial transcript 1,192 B SHA-256 `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82`; final summary `BOOT SELFTEST PASS (LEON3/QEMU development scope only)` / `final_timer_irqs=16 swi=1 unexpected=0`.
- Repeatability: canonical + 10 repeat runs all exit 0 and pass all phases; after normalizing timer counts, one unique transcript (SHA-256 `014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`). Raw transcripts differed only in final emulated GPTimer count (16 in canonical and 9 of 10 repeats; 17 in 1 repeat), because emulator timer servicing depends on host scheduling.
- Evidence bundle: `releases/evidence/2026-12-24-leon3-qemu/` (`target_verification.json`, `boot-serial.txt`, `qemu-repeatability.txt`, `build.txt`, `elf-info.txt`, `rfos-leon3.map`, `README.md`). Development artifacts/package: `releases/boot/leon3-qemu/` and `rfos-leon3-qemu-dev-boot-2026-12-24.zip` under `releases/`.

### 2.3 Explicit limits (do not confuse with GR740 target credit)

- **Cooperative only.** Context switches occur at kernel park/yield/sleep boundaries. The emulated GPTimer0 ISR increments a counter and reloads the timer; it does not pre-empt a running task. Phase 2 observes emulated timer interrupts and the boot loop advances one logical tick per observed event with `rf_advance(1)`. No scheduler tick ISR, pre-emption latency, nesting or deferred-work queue exists.
- **Flat-register ABI only.** `-mflat` keeps CWP in window 0; no SAVE/RESTORE register-window rotation, window spill/fill, FPU ownership/state, or general nested-trap handling. `traps.S` saves only the overlapped incoming window registers for the single-core cooperative model.
- **No hardware drivers beyond emulator devices.** Polled UART and emulated GPTimer/IRQMP only; storage remains the volatile 4096-byte `rf_store` HAL and logical IRQs remain the `hal/host.c` RAM model. No GR740 peripherals, PLL/clock/reset, watchdog, cache, DMA, ECC, MMU/MPU, NVRAM or board devices.
- **Static stacks are fixed-size but unguarded.** No stack canaries, MPU/MMU guard pages, high-water measurement or exception-stack measurement; K11 remains OPEN.
- **Uncalibrated time.** Nominal ~1 ms period is a QEMU convenience only; no external reference, drift, latency or WCET claim. Raw timer counts are not deterministic across runs.
- **No boot trust.** The image is loaded directly by QEMU `-kernel`; there is no bootloader, image authentication, anti-rollback, recovery, update staging or persistence. B01–B03/S01–S02 remain OPEN.
- **No requirement closure.** K10–K13, J02–J03, H04, B01 and all other OPEN normative rows remain OPEN. The supplementary trace `requirements/Trace-QEMU.csv` documents emulator development checks only.

## 3. GR740 draft files and their assumptions (unchanged from previous increment)

### 3.1 `ports/gr740/startup.S`

Draft reset entry symbol `__rf_reset_entry`:

1. loads `__rf_stack_top` into `%sp` via `sethi`/`or` (assumes absolute 32-bit symbol within HI/LO range as linked by BSP);
2. loads `__rf_stack_limit` into `%l0` and branches to halt if `%sp <= %l0` (unsigned);
3. calls external `rf_gr740_boot_main` with a delay slot `nop`;
4. halts in an infinite branch on return or bad stack.

Assumed but **unreviewed/unspecified**: CWP/S window state valid for C ABI calls at entry, ET=0, stack window available, BSP has configured reset/traps/cache/SDRAM before jumping here, symbol addresses match ABI, `rf_gr740_boot_main` is supplied by future HAL/BSP (currently nonexistent). No FPU, MMU, cache, register-window initialisation, trap base, ECC or watchdog setup is present.

### 3.2 `ports/gr740/trap_table.S`

- 4096-byte aligned 256-entry SPARC V8 trap table; each 4-instruction/16-byte entry has `ba __rf_trap_entry`, `nop`, `nop`, `nop`.
- External symbol `__rf_trap_entry` is not implemented. Branch range and trap-table placement (TBR base) are not validated for a target memory map. No level masking, window spill/fill, FPU ownership, trap frame save/restore, pending IRQ ack/mask or deferred ISR work is implemented.
- Trap table contents are placeholders that would loop/fault through an absent handler; not acceptance evidence.

### 3.3 `ports/gr740/contract.ld`

Asserts BSP supplies `__rf_reset_entry`, `__rf_trap_table`, `__rf_stack_limit`, `__rf_stack_top` and valid stack extent (`limit < top`). It is an OUTPUT_ARCH(sparc) GNU ld contract fragment, not a complete linker script. It was not linked against the draft objects (no BSP script, C runtime, vector base or image layout exists). The QEMU `leon3.ld` script is separate and QEMU-machine-specific; it does not validate or replace this GR740 contract.

## 4. Missing work before a real GR740 target port

| Step | Work | Exit evidence | Requirements |
|---|---|---|---|
| P0 Hardware freeze | Approved board/revision/schematics, BOM, memory map, reset/clock/interrupt/ECC/DMA documentation, errata, debug/load path, HIL bench | Reviewed configuration baseline and drawings | H04, K10–K13, J02–J03 |
| P1 Toolchain | Approved SPARC V8/LEON4 C compiler, binutils, runtime/libgcc/newlib (or freestanding policy), linker script, licence clearance; reproducible build container/host (QEMU dev GCC 14.2.0 is not approved) | Clean compile of all core C and BSP with controlled flags; license/support record | V05, H04 |
| P2 Boot/BSP skeleton | Reset/startup, trap table and common entry, level masking/restore, window spill/fill, FPU ownership, exception stack, idle context, static task stacks/guards, linker map, loader image format; board memory/clock/reset setup | Loadable development image; boot to controlled idle on approved GR740 emulator/board; trap/window/FPU unit tests | B01, K10–K12, J02–J03 |
| P3 Kernel port integration | Pre-emptive context switch preserving window/FPU state, IRQ-driven tick, deterministic timer/notify path, clean teardown; memory partition configuration; cache/DMA policy | Pre-emption, nested/spurious IRQ, context/window stress tests on target; trace-backed latency observations | K10–K13, J02–J03, M03 |
| P4 Drivers and HAL | Board HAL for clocks/timers/watchdog/ECC reporting, storage/NVRAM, fitted buses and pins (only where fitted); explicit unsupported errors | Loopback/error-injection HIL per available device; capability matrix reviewed | H02–H04, M04, F02 |
| P5 HIL and analysis | Calibrated external time reference, trace markers, worst-case and interference measurements under bus/DMA/cache load, fault injection, long-duration runs | Raw traces, uncertainty budgets, WCET/response analysis, independent review | K13, V03–V04, F02–F03 |

No step above is complete. Passing host tests or the QEMU LEON3 development self-test does not reduce these GR740 gates.

## 5. Porting constraints and pitfalls to resolve by review

- **SPARC V8 register windows:** trap entry has limited free window; save/restore must handle window overflow/underflow without unbounded trapping or corruption; context switch must preserve WIM/CWP/TBR/PSR/TPC/TNPC/FPU state with verified save areas. The QEMU dev port avoids this with `-mflat`; that is not a solution for the board port.
- **Interrupt priority and masking:** GR740 interrupt controller/trap levels must map cleanly to kernel priority model; masking/restoration must be race-free and nesting policy explicit.
- **Timers/counters:** independent monotonic fine counter and tick source; compare clock domains, wrap, calibration/drift and interaction with power modes.
- **Caches/ECC/DMA:** write-through/back policies, cacheability attributes, DMA coherency, ECC syndrome handling and scrub interaction must be defined and tested under interference; cannot rely on host simulation or the QEMU `leon3_generic` model.
- **Multicore:** initial design allocates one core; other cores require reviewed hold/partition/startup and no implicit shared-memory use. GR740 quad-core integration is not assumed.
- **Toolchain/ABI:** compile options, structure layout/packing (no native struct wire formats), stack alignment, floating point ABI/ownership, library/runtime licensing and deterministic build flags must be frozen before target code. The QEMU dev port's `-mflat`/`-msoft-float` choice is emulator-scope only.
- **Linker/loader:** memory map, trap table alignment/base, stack regions, image integrity metadata and boot handoff parameters must be fixed by BSP/board docs. QEMU dev addresses `0x40000000` etc. are model-specific and must not be copied to board code.

## 6. Testing progression and status

1. **GR740 draft assembly syntax/object check (done, syntax only):** GNU as 2.43 assembled `startup.S` and `trap_table.S` to ELF32 MSB SPARC relocatable objects (808 and 11,844 bytes; digests in `releases/evidence/2026-12-24-host-macos-arm64/gr740/assembly.txt`). No linker/execution.
2. **Separate LEON3/QEMU development boot (done, emulator only):** freestanding SPARC V8 compile/link with GNU GCC 14.2.0/binutils 2.43; reproducible ELF/BIN; QEMU `leon3_generic` boot and 12-phase self-test; canonical + 10 repeat runs; evidence under `releases/evidence/2026-12-24-leon3-qemu/`. This is recorded only in supplementary `requirements/Trace-QEMU.csv` and closes no normative target requirement.
3. **GR740 approved object compile check (not executed):** compile C core with `RF_OBJECT_ONLY` and approved SPARC flags via `configs/gr740-objects.cmake`; requires approved external compiler (`RF_SPARC_CC`, `RF_SPARC_FLAGS`). Upstream Zig cross-check claims were not reproduced here.
4. **GR740 static link/load map (not executed):** board BSP contract plus image layout; verify stack/trap/table placement, symbols and sections, security image metadata.
5. **Approved GR740 emulator/ISS or board smoke (not executed):** boot to controlled idle, trap entry, window spill/fill, FPU, pre-emptive timer IRQ, nested/spurious IRQ, context switch; QEMU `leon3_generic` is not a GR740 four-core LEON4FT model.
6. **Board bring-up and HIL (not executed):** see [HIL-and-Test-Procedures.md](HIL-and-Test-Procedures.md).

## 7. Current target/development evidence table

| Check | Scope | Status |
|---|---|---|
| GR740 draft `.S` assembled by GNU as 2.43 | Draft syntax/object only | Executed (syntax/object only) |
| LEON3/QEMU development C compile + link | Emulator demonstrator only | **Executed — 12/12 self-test phases passed in QEMU `leon3_generic`** |
| QEMU development boot repeatability | Emulator demonstrator only | **Executed — canonical + 10 runs, normalized functional transcript identical; timer counts 16/17 uncalibrated** |
| Approved GR740 target C compile of core | GR740 target toolchain | NOT EXECUTED (no approved compiler) |
| GR740 link with board BSP script/runtime | GR740 target | NOT EXECUTED |
| Boot in approved GR740 emulator or board | GR740 target | NOT EXECUTED |
| GR740 board boot/IRQ/window/FPU/timing | GR740 target | NOT EXECUTED |
| HIL/witness/calibration | Hardware bench | NOT EXECUTED |

The GR740 target is not ready and no GR740/LEON4, pre-emption, timing, security or flight readiness claim is made. The only executed boot evidence is the emulator-scoped LEON3/QEMU development demonstrator described in §2/§6 and ADR-0008.

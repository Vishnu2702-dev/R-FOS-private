# Verification Report and Test Evidence — R-FOS 0.2.0-host + dev-leon3-qemu

Document 16 · Controlled host verification run: **2026-12-24** · Controlled LEON3/QEMU development boot run: **2026-12-24** · Scope: **POSIX host single-active-task simulation and QEMU `leon3_generic` cooperative development boot only** · Status: host increment and emulator development boot verified as stated; GR740 target and flight NOT VERIFIED.

## 1. Evidence identity

- Evidence bundle: `releases/evidence/2026-12-24-host-macos-arm64/`; canonical machine-readable record `releases/verification.json` (identical copy of `verification.json`).
- Verification run UTC: start `2026-12-24T18:10:14.146429+00:00`, end `2026-12-24T18:10:28.901438+00:00` (about 15 s).
- Host: macOS 27.2.1 arm64 (Apple Silicon), Python 3.9.6.
- Tools: Apple clang 21.0.0 (`clang-2100.4.1.1`), CMake 4.5.2, CTest 4.5.2, Ninja 1.13.2.
- Command: `python3 -B tools/verify.py --out build/verify` from `R-FOS/`; driver exited 0.
- Normalized inputs hashed by the driver: 44 files (SHA-256 over LF-normalized bytes; driver verified inputs unchanged across the run). `verification.json` SHA-256: `f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d`.
- Raw JUnit outputs: `Debug-results.xml`, `Release-results.xml`, `Sanitized-results.xml` (SHA-256 `f36c3343…`, `e1e6b3e1…`, `cec9ee29…` in full files under the evidence directory).
- Fresh clean builds were made into `build/verify/{Debug,Release,Sanitized}` (`cmake --fresh`); source/test/trace changes after this run would invalidate the evidence until rerun.

## 2. Results matrix

| Check | Executed result | What it proves / does not prove |
|---|---|---|
| Debug CTest | **16/16 passed** | Host simulation behaviour under Debug build; `-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes` clean |
| Release CTest | **16/16 passed** | Same checks kept active in Release (explicit CHECK/OK macros, no reliance on `assert`) |
| Sanitized CTest | **16/16 passed** | `-O1 -fsanitize=address,undefined -fno-omit-frame-pointer` clean over executed paths; no proof for unexecuted paths |
| Trace validation | **20 HOST / 38 OPEN** | All HOST rows own existing directories and map to executed CTest names; every CTest case maps back to a HOST requirement; 38 OPEN rows remain uncredited |
| Clang Static Analyzer | **24 TUs, no diagnostics** | Default path-sensitive analysis on host compilation database; not MISRA C, CERT C or full formal proof |
| Synthetic HIL parser tests | **2/2 passed** (`test_exact_margin`, `test_rejections`) | CSV schema/parser rejection logic only; no board data |
| Draft SPARC assembly check | **Assembled to ELF32 relocatable objects** | GNU as 2.43 accepted `startup.S` and `trap_table.S`; **syntax/object-format only**; no C compile, link, load, boot, timing or hardware |
| Baseline defect reproductions | Fairness baseline **FAIL**; pool probe **RF_OK** (defect); REVE-OS A–D reproduced | See [Audit B](audit/R-FOS-Audit.md) and [Audit A](audit/REVE-OS-Audit.md); raw logs in `releases/evidence/2026-12-24-host-macos-arm64/audit/` |

The 16 distinct named CTest cases ran in three configurations = 48 executions, **not 48 independent test cases**. There are 15 test binaries; `loss` is a CTest case running the same `campaign` binary with `--loss`.

### 2.1 CTest case list and coverage intent

All 16 names below appear in Debug, Release and Sanitized runs and in the evidence `test_links`/`passed` arrays:

| CTest case | Requirements (HOST) | Coverage highlights |
|---|---|---|
| `faults` | F01 | Simulated stack/memory/exception injection, fault ring saturation/order/loss, latch, teardown/re-init |
| `boundaries` | K07, K08, I03 | Time/range boundary rejection, timeout/equality, ownership/timeout edge cases |
| `dispatch` | K04, K05, K06 | Priority selection, peer rotation, context retention across park/resume, tick/runtime accounting |
| `fairness` | I07 | Regression: baseline serves later waiter B first (fails); fixed selects earlier waiter A then B (passes) |
| `inheritance` | I03 | Mutex owner/priority inheritance, timeout, handoff, wrong owner, single-held-mutex/blocking restrictions |
| `interrupts` | J01 | Simulated line binding/priority order/pending busy/stale binding/notify wake |
| `stress` | K02, K04, V02 | 32 tasks × 4096 turns, 16 active timers, 32,768 FIFO transfers, 64 blocks, 128 teardown/re-init cycles (bounded run) |
| `channels` | I01 | Mailbox full, short receive preserves head, FIFO wrap, corrupt length, invalid send |
| `lifecycle` | K01, K02, K03 | Init/re-init/shutdown rules, nested dispatch rejection, suspend/resume/priority, stale handles/ID non-reuse |
| `pool` | M01, M02 | Alignment, token freshness, trailing/leading canary corruption, overrun past requested length, quarantine, non-reuse, exhaustion |
| `signals` | I04 | Sticky any/all bits, consumption, timeout, notification wake/preempt, stale handle |
| `storage` | H01 | Bounds and arithmetic-wrap rejection (`SIZE_MAX`), valid endpoint read/write |
| `synchronization` | I02 | Binary/counting semaphore counts, full/empty, finite timeout, multi-task wait |
| `timers` | K07, K08 | One-shot/periodic delivery, late periodic phase/coalescing, overrun count, cancellation, overflow rejection |
| `campaign` | J01 | Simulated full background FIFO + 4096 IRQ/housekeeping releases; host wall-clock observations recorded but **not** target timing evidence |
| `loss` | K09, F01 | Withheld simulated IRQ after 8 completions causes heartbeat expiry and dispatch latch at tick 10; test fails on unexpected outcome |

The `timers` test exercises an overrun count of 1 and `timers`/`boundaries` exercise arithmetic rejection; RF-004's cumulative `missed` saturation near `UINT64_MAX` is **inspection-verified only** and remains an explicit test gap (see Known Issues/RF-004).

### 2.2 Static analysis detail

`tools/analyze.py` ran `clang --analyze -std=c11 -Iinclude -Ikernel -DRF_INJECTION -Wall -Wextra -Werror -Xanalyzer -analyzer-output=text` over 24 host translation units from `compile_commands.json`: kernel (core, time, signal, sync, queue), fdir monitor, memory pool, host HAL, POSIX port, 14 test/scenario sources and campaign. Output: `Apple clang version 21.0.0 (clang-2100.4.1.1)`, 24 × `No diagnostics`, `24 translation units, host configuration`.

## 3. LEON3/QEMU development boot verification (emulator scope only)

### 3.1 Evidence identity and scope

- Evidence bundle: `releases/evidence/2026-12-24-leon3-qemu/`; canonical machine-readable record `target_verification.json` (SHA-256 `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174`; schema `rfos-leon3-qemu-evidence-1`).
- Run UTC: start `2026-12-24T18:54:18.803946Z`, end `2026-12-24T18:54:21.284873Z`.
- Host/tools: macOS 27.2.1 arm64, Python 3.9.6; locally built `sparc-elf-gcc (GCC) 14.2.0`, GNU ld/objcopy (GNU Binutils) 2.43 in `../work/toolchain/sparc-elf/bin`; QEMU emulator 11.2.0 (`/opt/homebrew/bin/qemu-system-sparc`).
- Command: `python3 -B ports/leon3/capture_evidence.py --runs 10` from `R-FOS/`, invoking `ports/leon3/build.sh` into `build/leon3` and `build/leon3-repro` and `ports/leon3/run-qemu.py` for the canonical boot plus ten repeat runs.
- Scope: **QEMU `leon3_generic` (LEON3/SPARC V8 emulator) development boot only.** It is not GR740/LEON4 hardware, not a board BSP claim, not pre-emptive, not register-window/FPU complete, not calibrated timing, not boot-trust/security and not flight qualification. No normative requirement in `requirements/Trace.csv` is closed (20 HOST / 38 OPEN unchanged); the emulator checks are registered separately in `requirements/Trace-QEMU.csv` (QEMU-01..QEMU-16).

### 3.2 Results

| Check | Executed result | What it proves / does not prove |
|---|---|---|
| Reproducible freestanding build | Clean builds in two directories produced byte-identical `rfos-leon3.elf` (253,936 B, SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3`) and `rfos-leon3.bin` (45,056 B, SHA-256 `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b`) | Deterministic compile/link/objcopy on this host/toolchain with strict flags (`-std=c11 -mcpu=v8 -mflat -msoft-float -O2 -g ... -Werror -Wconversion -Wshadow -Wstrict-prototypes -DRF_INJECTION`); no claim of reproducibility across other toolchains |
| ELF identity/layout | ELF32 MSB SPARC EXEC, entry `0x40000000`; `.text` `0x40000000` size `0x9d49`, `.data` `0x40009d50` size `0xc`, `.trap_table` `0x4000a000` size `0x1000`, `.bss` `0x4000b000` size `0x4c9b0`; scheduler stack 16 KiB, IRQ stack 8 KiB, 32 × 8 KiB static task stacks; `size`: text 44,361 / data 12 / bss 313,776 | QEMU `leon3_generic` memory layout only (QEMU-model addresses; not a GR740 memory map). `elf-info.txt`/`rfos-leon3.map` record full sections/symbols |
| QEMU boot self-test | **12/12 phases passed**; banner declares emulator-only scope; canonical serial transcript 1,192 B SHA-256 `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82`; final `BOOT SELFTEST PASS (LEON3/QEMU development scope only)` / `final_timer_irqs=16 swi=1 unexpected=0` | Emulated GPTimer0 IRQ6 trap/ICC path, cooperative flat-register context switching and target-compiled kernel/FDIR/pool/IPC logic on QEMU `leon3_generic`. Not GR740, not pre-emption, not timing/security/flight evidence |
| Repeatability | Canonical + 10 repeat runs (`--runs 10`) all runner exit 0 and all 12 phases pass; unique normalized transcript = 1 (SHA-256 `014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`); unique raw transcripts = 2; final GPTimer IRQ count 16 in canonical and 9 of 10 repeats, 17 in 1 repeat | Functional transcript identical after masking uncalibrated timer counts. Raw outputs are **not** byte-identical; timer counts depend on host/QEMU scheduling and are not a calibrated measurement |
| Supplementary trace | `requirements/Trace-QEMU.csv` QEMU-01..16 with result references; normative `Trace.csv` remains 20 HOST / 38 OPEN | Emulator development trace only; target requirements K10–K13, J02–J03, H04, B01 stay OPEN |

### 3.3 Boot phase results (canonical run)

Transcript content checked by `capture_evidence.py` via exact assertions on each line:

| Phase | Canonical line(s) |
|---|---|
| 1 trap/timer/ICC | `timer_irqs=4 swi=1 unexpected=0 icc=preserved PASS` |
| 2 emulated timer -> kernel sleep | `observed_ticks=4 kernel_now=0x00000000_00000004 timer_irqs=4->8 PASS` |
| 3 dispatch/yield/sleep/round-robin | `order=1,2,3,4,6,7,6,7,6,7 switches=12 PASS` |
| 4 notifications/timeouts | `notification+timeout PASS` |
| 5 semaphores/timeout | `semaphore+timeout PASS` |
| 6 mutex/priority-inheritance/FDIR owner-exit | `inheritance+owner-exit fault PASS` |
| 7 waiter ordering RF-002 | `acquisition order=1,2 PASS` |
| 8 timers/overrun/64-bit boundary | `missed=1 now=0xffffffff_ffffffff PASS` |
| 9 FDIR heartbeat/deadline/injection | `heartbeat+deadline+injection lost=48 PASS` |
| 10 memory pool guards/quarantine | `head+tail+overrun quarantine=3 PASS` |
| 11 queue/storage/logical-IRQ HAL | `queue+storage PASS`; `logical IRQ priority/service PASS` |
| 12 pool/queue/32-task stress | `pool_peak=64 queue_transfers=1024 tasks=32 turns=64 PASS` |

Important interpretation limits:

- The phase labels and code comments use "physical timer" to mean the **emulated GPTimer0 device interrupt** in QEMU. It is not physical hardware or a calibrated tick reference.
- Phase 2 observes emulated timer interrupts, then the cooperative boot loop calls `rf_advance(1)` once per observed event to wake the sleeper. There is no autonomous scheduler tick and no pre-emption; phase 2 does not establish interrupt-to-task delivery latency or timing.
- Phase 8 exercises periodic overrun `missed=1`, cancellation and the `UINT64_MAX` tick boundary; it does **not** close the RF-004 near-`UINT64_MAX` missed-counter saturation test gap.
- The trap/timer/ICC phase tests `TA 0` round-trip and ICC preservation across an emulated pending-IRQ return through the flat-register trap wrapper. It does not test register-window spill/fill, FPU ownership, nested traps or general invalid-restore handling (J03/ K10 OPEN).
- `hal/host.c`'s simulated storage and logical-IRQ model are still used for phases 11 and kernel HAL calls; they are not hardware device evidence.
- Evidence files: `boot-serial.txt` (SHA-256 `9b9850eb…`), `qemu-repeatability.txt` (SHA-256 `cac09eb59744a9a3b496fe7cae95d3a64898a995a96768e7b1962730917220c7`), `build.txt` (`3a333dc7…`), `elf-info.txt` (`cc3b34b1…`), `rfos-leon3.map` (`0b2cffd8…`), machine record (`88424e08…`). Controlled images are in `releases/boot/leon3-qemu/`; the scope-honest development package is `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`.

## 4. Reproduction procedure

Host verification and LEON3/QEMU development boot are separate procedures with separate evidence:

```sh
cd R-FOS
python3 -B tools/verify.py --out build/verify                  # host baseline (unchanged)

ports/leon3/build.sh                                           # QEMU dev image, emulator scope only
python3 -B ports/leon3/run-qemu.py --elf build/leon3/rfos-leon3.elf --log build/leon3/boot-serial.txt
python3 -B ports/leon3/capture_evidence.py --runs 10           # controlled QEMU dev evidence capture
ctest --test-dir build/verify/Debug --output-on-failure        # optional direct CTest
```

Or individual manual host builds (as in [Manual.md](Manual.md)):

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang
cmake --build build/debug --parallel 4
ctest --test-dir build/debug --output-on-failure
./build/debug/fairness
```

Expected host exit: verification driver 0 only if all builds/tests/trace/parser/analysis pass and inputs unchanged. Any failed test, warning (warnings are errors), trace mismatch, duplicate/skipped test or source change exits non-zero.

Expected QEMU dev exit: `run-qemu.py` 0 only if the PASS marker and final summary are observed without failure/trap markers; `capture_evidence.py` 0 only if both clean builds are byte-identical, all 12 phases pass, canonical timer accounting is valid and all repeat runs pass with one normalized functional transcript. Do not overwrite prior controlled bundles without recording a new baseline. QEMU dev boot commands and limits are detailed in [ports/leon3/README.md](../ports/leon3/README.md).

## 5. Baseline defect reproductions (audit evidence)

Captured on the same host using the preserved baseline copy `work/audit-build/R-FOS-chatgpt` (unmodified baseline kernel plus audit-only POSIX adapter) or audit-only REVE-OS shim copy:

| Probe | Observed output | Interpretation |
|---|---|---|
| R-FOS baseline `fairness` | `tests/integration/fairness.c(44) failed acquired_count == 1 && acquired[0] == 1`, exit 1 | Later waiter in lower slot served before earlier waiter (RF-002) |
| R-FOS baseline `pool_probe` | `baseline pool: overrun past requested length, release status=0 (RF_OK=0)`, exit 0 | One-byte overrun escaped detected/release (RF-003) |
| REVE-OS `repro_reve` | Tick UINT64_MAX→0; `delay(5)` at UINT64_MAX-2 → `REVE_WAIT_FOREVER`; recursive tick gives tick 2/callback hits 2; reset alias `old_id=0x101 new_id=0x101` | Reproduced REV-002, REV-003, REV-004; REV-005 by source review |
| REVE-OS shimmed CTest | 8/8 passed | Host research demo works only after audit-only shims; not target/flight evidence |
| Draft GR740 assembly | GNU as 2.43 -> `ELF 32-bit MSB relocatable, SPARC`; startup.o 808 B SHA-256 `3a3eb6db…`, trap_table.o 11,844 B SHA-256 `ed4d8e54…` | Assembler accepts draft syntax only; no link/boot/execution |

Raw logs are preserved in `releases/evidence/2026-12-24-host-macos-arm64/audit/` and `gr740/assembly.txt`.

## 6. Explicitly NOT EXECUTED / not claimed

- **GR740/LEON4 target** C compile, target link with board BSP, boot on approved GR740 emulator/board, hardware boot or actual GR740 execution. (The separate **LEON3/QEMU development boot** in §3 is emulator-scoped, cooperative and non-claiming for GR740; see ADR-0008.)
- GR740 pre-emption, register-window spill/fill, FPU context, nested interrupts, calibration/drift, interrupt latency, context-switch time, scheduler response bound, WCET, watchdog expiry, long-duration soak, radiation/ECC or DMA/cache interference.
- Windows fiber host build/tests (historical upstream Windows evidence is not reproduced or credited).
- Zig/Cortex-M7 cross checks from upstream (Zig absent; not rerun).
- Persistent storage, power-loss/atomic-commit tests, hardware fault injection, HIL bench, trace calibration.
- Mission functions: boot trust/update, command authentication/replay protection, key management, mode supervisor, ADCS/EPS/thermal/comms/payload/PDHU, redundancy fencing.
- Independent verification/accredited assessment, standards compliance (DO-178C/ECSS/MISRA/CERT/NASA), cryptographic certification, flight qualification or readiness.

The campaign reports host wall-clock observations (`clock_gettime(CLOCK_MONOTONIC)` around simulated handoffs) and explicitly warns they include OS scheduling/noise; they are illustrative only and are not used for any timing or real-time guarantee.

## 7. Review disposition

Internal verification review notes and residual gaps are tracked in [Known-Issues.md](Known-Issues.md), `registers/defects.csv`, `registers/risks.csv`, [Increment-Report.md](Increment-Report.md) and [Flight-Readiness-Assessment.md](Flight-Readiness-Assessment.md). The host increment is **accepted as host-simulation evidence only**; the LEON3/QEMU development boot increment is **accepted as emulator development evidence only** (cooperative, flat-register, uncalibrated, not a GR740 BSP). Both leave GR740 target/HIL/security/mission/independent assurance requirements OPEN. No final flight deliverables are produced, and the named `R-FOS-BOOT-LEON4.zip` remains withheld.

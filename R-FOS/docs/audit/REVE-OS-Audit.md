# Independent Engineering Audit A — `REVE-OS Claude.zip`

Audit ID: `AUD-REVE-001` · Date: 2026-12-24 · Status: **research prototype, not selected as foundation**

## 1. Provenance and method

- Archive preserved unchanged: `REVE-OS Claude.zip`, SHA-256 `88af6690ae8c5e5861a96dc65355bc16e8fabf4b447572323963f52ddeecec93`.
- Working extraction used for audit only: `work/REVE-OS/REVE-OS` (Git `HEAD` `a03892c`, 10 commits). The original archive was never modified.
- Source package: multi-language research platform (C11 kernel/flight/HAL, C++ ground decoder, Python ground/simulator, React frontend, Rust frame validator, documentation). 179 files outside `.git` and `build-*`; 826 tracked files under `build-asan/` and `build-analyzer/`.
- Five audit passes were performed: architecture, source, real-time/processor, aerospace reliability, independent verification. Findings below were re-derived from the supplied archive; prior reviews (including the R-FOS archive's own audit of REVE-OS) were **not** trusted without reproduction.
- Reproduction environment: macOS 27.2.1 arm64 (Apple Silicon), AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6. No Rust, GCC 13, Node test execution or target toolchain was used in this audit.

### Build/verification probe

| Probe | Result | Notes |
|---|---|---|
| Clean configure/build of supplied archive on this host | **FAILS** | Linux-specific calls/fields and `-Werror` diagnostics; see REV-06. |
| Audit-only build shim (`sysconf` CPU count fixed to 1; zero-length format warning handled; benchmarks disabled) | Configure + build succeed | Shims were placed only in `work/audit-build/REVE-OS`, never in the supplied archive. |
| `ctest --test-dir build` after shim | **8/8 passed** | kernel.unit, hal.interface, protocol.unit, flight.unit, flight.app_smoke, ground.cpp_decoder_crosscheck, integration.flight_to_cpp_decoder, example.kernel_pingpong. |
| Python pytest, frontend, browser, Rust, static analysis, benchmarks | **NOT EXECUTED here** | Documentation reports prior Linux results; raw `results/` artefacts are absent (REV-07). |
| Kernel defect reproduction harness | Executed | `work/audit-build/repro_reve.c` linked against shim-built `libreve_kernel.a`; outputs quoted below. |

The 8/8 CTest pass demonstrates a useful research host demonstration, not target, timing or flight verification.

## 2. Five-pass summary

1. **Architecture:** cooperative run-to-completion step scheduler with virtual ticks and a host HAL; clear modular boundaries and honest `docs/KNOWN_LIMITATIONS.md`, but no pre-emption, context switching, interrupts, memory protection or target port.
2. **Source:** compact, readable C11 kernel (~1,000 lines across kernel/HAL files inspected), bounded static tables, defensive range checks in host storage HAL, generation-tagged handles. Defects cluster in time/overflow handling, re-entrant tick, reset identity, heap ownership and portability.
3. **Real-time/processor:** deterministic virtual time is a useful test concept, but wall-clock timestamps are read inside dispatch, there is no hard real-time isolation, tick arithmetic wraps, and callbacks can re-enter the kernel tick. ARM/RISC-V backends are explicitly NULL placeholders; x86-64 code is CPUID only.
4. **Aerospace reliability:** no bootloader, secure boot/update, authenticated command path, persistent event/command journal, watchdog independent supervision, fault containment, MPU/ECC, redundancy fencing or hardware HIL evidence. Flight software uses volatile host devices and CRC-only command framing; research-grade only.
5. **Independent verification:** tests are meaningful host checks, but archive hygiene and evidence chain are weak: generated build trees are tracked, raw result artefacts referenced by the verification report are missing, Rust was never compiled and LeakSanitizer/fresh-OS tests were unavailable. Claims were not reproducible as a whole on this host.

## 3. Findings

Each finding records ID, severity, location, technical description, reproduction, impact, correction, verification method and closure status. Severity: P0 blocks any flight/target authority; P1 blocks credible timing/recovery/integration claims; P2 affects repeatability/maintainability.

### REV-01 — Cooperative step model is not a pre-emptive RTOS and has no target execution port
- **Severity:** P0
- **Location:** `kernel/src/scheduler/sched.c:177-223`, `kernel/include/reve_kernel.h:1-11`, `kernel/src/port/host/port_host.c:1-34`, `hardware/arm/hal_arm.c:1-12`, `hardware/riscv/hal_riscv.c:1-12`.
- **Technical description:** A dispatch calls the task's step function and waits for it to return; the task itself must return after calling a blocking API that records state. `reve_port_enter_critical/exit_critical` on host are empty functions, interrupts are absent and ARM/RISC-V backends return `REVE_ERR_NOT_IMPLEMENTED`. A non-yielding step cannot be pre-empted. Dispatch duration is measured with `reve_port_now_ns()` wall clock inside the scheduler (`sched.c:195-204`).
- **Reproduction:** Source inspection plus `kernel.unit` execution; `reve_kernel.h` states "cooperative scheduling. It is NOT a pre-emptive hard real-time RTOS." No test can interrupt a non-returning task.
- **Impact:** Cannot meet pre-emptive spacecraft scheduling, bounded response or target timing requirements without a new port architecture; host wall-clock measurements are not WCET evidence.
- **Correction:** Separate portable kernel core from host adapter; implement a reviewed target context-switch/trap/Interrupt BSP (GR740 candidate) with static stacks and timing analysis; add interrupt/nesting/pre-emption tests.
- **Verification method:** Target HIL trap/interrupt/worst-case tests; source review and pre-emption regression on host model.
- **Closure status:** **OPEN** (REVE-OS research limitation; not remediated upstream).

### REV-02 — Tick wraparound, finite timeout becoming infinite, and timer deadline overflow
- **Severity:** P0
- **Location:** `kernel/src/scheduler/sched.c:149` (`g_reve_k.tick++`), `kernel/src/scheduler/sched.c:455-456` (`timeout > ... -> REVE_WAIT_FOREVER`), `kernel/src/timers/timer.c:49-50` (`t->deadline += t->period`), `kernel/src/timers/timer.c:90`.
- **Technical description:** The 64-bit tick increments without overflow rejection. When `tick` is near `UINT64_MAX`, a finite timeout larger than remaining headroom is silently converted to `REVE_WAIT_FOREVER` instead of being rejected/clamped explicitly. Periodic deadline addition can wrap and then fire incorrectly or never fire.
- **Reproduction:** `work/audit-build/repro_reve.c` (shim-built kernel):
  - Tick set to `UINT64_MAX`, one `reve_kernel_tick()` returned status 0 and `tick_after=0` (wrap).
  - At `tick = UINT64_MAX - 2`, task `delay(5)` produced `wait_deadline = REVE_WAIT_FOREVER (0xffffffffffffffff)`.
- **Impact:** After enough ticks or injected near-terminal time, finite waits become permanent hangs and periodic timers lose phase/delivery; deadlines and FDIR become unreliable.
- **Correction:** Use checked addition helpers for all tick/time arithmetic; reject overflows with explicit status; define wrap/saturation policy; never turn a finite timeout into infinite wait implicitly; add boundary tests.
- **Verification method:** Unit tests at `UINT64_MAX-1`, `UINT64_MAX` for tick, delay, timeout, timer start/fire; target long-run simulation.
- **Closure status:** **OPEN**.

### REV-03 — Timer callbacks can re-enter `reve_kernel_tick()` inside tick processing
- **Severity:** P0
- **Location:** `kernel/src/timers/timer.c:42-56` (callback invoked at line 54 while tick loop is active), `kernel/src/scheduler/sched.c:141-165` (only guard is `current == REVE_NO_INDEX`), `kernel/src/timers/timer.c:49-50` (periodic re-arm before callback).
- **Technical description:** `reve_kernel_tick()` has no "in_tick" state latch. A timer callback executes with `current == NO_INDEX`, so it can call `reve_kernel_tick()` recursively; a periodic timer re-armed before its callback can fire again in the nested tick.
- **Reproduction:** `repro_reve.c`: periodic timer period 1, callback calls `reve_kernel_tick()` once at depth 0. One top-level call returned status 0 with `tick_after=2` and `periodic_callback_hits=2`.
- **Impact:** Nested time advance, duplicate callback delivery and corrupted timeout/timer ordering; re-entrant mutation of kernel tables can break FDIR invariants.
- **Correction:** Add explicit tick-in-progress guard or defer all callbacks outside tick; forbid kernel re-entry from callbacks; bound catch-up and add nested-tick tests.
- **Verification method:** Callback re-entry regression test; race/state checks under sanitizers on host; target timer ISR tests.
- **Closure status:** **OPEN**.

### REV-04 — Task handles alias across `reve_kernel_init()` because generations are reset while other object generations are preserved
- **Severity:** P1
- **Location:** `kernel/src/scheduler/sched.c:107-129` (`memset(&g_reve_k, 0, ...)` line 113 wipes TCB generations), `kernel/src/scheduler/sched.c:275-278` (new task gets generation 1), `kernel/src/timers/timer.c:33-40` (timer generations preserved on reset).
- **Technical description:** Kernel re-initialisation zeroes the entire task table including generation tags, so the first task created after reset reuses e.g. handle `0x101`. Timer and queue/mutex generations are intentionally preserved across reset, creating inconsistent identity semantics.
- **Reproduction:** `repro_reve.c`: create `old` task → re-init → create `new` task; printed `old_id=0x101 new_id=0x101 same=yes old_handle_get=0 name=new`.
- **Impact:** A stale task handle retained across a kernel re-init/reset can address a different live task; potentially wrong priority change, deletion or suspension.
- **Correction:** Keep generation/identity epoch monotonic across re-init (or include a boot epoch in handles); document reset semantics; test stale handles across reset for every object class.
- **Verification method:** Regression test across multiple re-inits and object classes.
- **Closure status:** **OPEN**.

### REV-05 — Heap free trusts caller-supplied pointer header; no double-free detection; limit addition can wrap
- **Severity:** P1
- **Location:** `kernel/src/memory/heap.c:44-74` (free at lines 65-74 subtracts `h->size` without validation; limit check line 48 `s_stats.bytes_in_use + size > s_stats.limit_bytes`).
- **Technical description:** `reve_mem_free()` derives `h = ptr - 1`, subtracts `h->size` and calls the configured free hook with no membership check, poisoning or generation tag. Double free or interior pointer is undefined behaviour and corrupts accounting. The byte-budget check adds two `size_t` values without overflow protection (the earlier `size > SIZE_MAX - sizeof(header)` check does not prevent `bytes_in_use + size` wrapping). The block pool has double-free detection, but the general allocator does not.
- **Reproduction:** Source inspection of `heap.c`; no isolation mechanism found between allocator metadata and caller writes. (No destructive double-free was run against the shared host build.)
- **Impact:** Memory corruption and wrong memory-budget enforcement in any dynamic allocation path; unsuitable for safety-relevant flight allocation.
- **Correction:** Prefer static allocation/pools in flight; if heap retained, use checked ownership records/generations, overflow-safe accounting, poison/canary checks and fault response.
- **Verification method:** Fault-injection tests for double free, invalid pointer, overflow-sized allocation under ASan/UBSan; allocator ownership audit.
- **Closure status:** **OPEN**.

### REV-06 — Host/tooling does not build cleanly on macOS and relies on Linux-specific interfaces
- **Severity:** P2
- **Location:** `hardware/host/hal_host.c:97` (`sysconf(_SC_NPROCESSORS_ONLN)`), `flight/src/events.c:41` (`vsnprintf` with `fmt != NULL ? fmt : ""`), `tools/benchmarks/bench_kernel.c:171` (`rusage.ru_maxrss` field on Darwin).
- **Technical description:** A fresh configure/build of the supplied tree on macOS arm64 failed: `_SC_NPROCESSORS_ONLN` is not defined on Darwin; with `-Werror`, the conditional empty format expression triggers `-Wformat-zero-length`; and `bench_kernel.c` fails because `struct rusage` on this SDK has no `ru_maxrss` member. After audit-only shims (`n=1`, format guarded, benchmarks disabled, `-Wno-format-zero-length` not needed after events fix) the 8 CTest targets built and passed 8/8.
- **Reproduction:** Fresh CMake build log in audit session (`work/audit-build/REVE-OS`); benchmark compile error `bench_kernel.c:171:84: error: no member named 'ru_maxrss' in 'struct rusage'`; shimmed `ctest` output 8/8 pass.
- **Impact:** Claimed verification is not reproducible on the current Darwin host without source edits; portability of host test environment is narrow (Linux x86-64). This weakens independent repeatability but does not invalidate the Linux-hosted results that were reported.
- **Correction:** Use portable CPU-count query with platform guards (or configurable simulation CPU count); avoid zero-length format specifiers; guard `ru_maxrss` units/fields per OS; document supported hosts; run clean CI matrix.
- **Verification method:** Clean configure/build/test on macOS and Linux from a pristine archive with no shims.
- **Closure status:** **OPEN** upstream; audit-only shim passed 8/8 CTest.

### REV-07 — Evidence chain and archive hygiene: missing raw results, tracked build artefacts and commit mismatch
- **Severity:** P2 (P1 for independent verification credibility)
- **Location:** `docs/testing/VERIFICATION_REPORT.md:3-6` ("Raw artefacts are in `results/`"), repository root (`results/` absent), tracked `build-asan/` + `build-analyzer/` (826 files), Git `HEAD` `a03892c` vs report code verified at `ee19f7a`.
- **Technical description:** The verification report references raw artefact directory `results/` that is not present in the supplied archive. 826 generated files under `build-asan/` and `build-analyzer/` are tracked in Git; after extraction many binaries show modified status (mode/timestamp/extraction). Report documents Rust never compiled, LeakSanitizer unchecked, dependency audit unavailable and only one x86-64 Linux host tested.
- **Reproduction:** `ls results` → absent; `git ls-files | grep -c '^build-'` → 826; `git log --oneline | wc -l` → 10 with HEAD `a03892c`; `git status --short` shows modified build artefacts.
- **Impact:** An independent reviewer cannot inspect the original raw logs/JUnit/benchmark records; tracked build outputs inflate and contaminate the source archive; reported claims cannot be fully tied to immutable source/evidence.
- **Correction:** Publish clean source-only tree at a tagged commit with raw verification artefacts in a separate hashed evidence bundle; remove generated binaries from source control; record commands, tool versions and tree digest.
- **Verification method:** Independent clean re-run reproducing the evidence bundle hash and test counts.
- **Closure status:** **OPEN** (new programme evidence in `R-FOS/` does not alter the supplied archive).

### REV-08 — No flight boot/trust/persistence or spacecraft-protection architecture present in the archive
- **Severity:** P1
- **Location:** repository root (no bootloader/secure-update component), `docs/KNOWN_LIMITATIONS.md:3-13`, `flight/telecommand` CRC/addressing/replay only, `hardware/host/hal_host.c` volatile storage model, `hardware/abstraction` host backend only.
- **Technical description:** The archive is an integrated research platform (flight services, simulator, ground tools, dashboard, Rust validator) with useful educational structure, but it has no authenticated boot/update chain, key management, persistent reset/command journal, independent watchdog/recovery, MPU/fault containment, redundant-computer fencing or target BSP. Its own known-limitations document acknowledges no flight qualification, no hard real-time guarantee and CRC-only telecommand integrity.
- **Reproduction:** Source tree inspection; `KNOWN_LIMITATIONS.md` statements; no target or boot code exists.
- **Impact:** Cannot serve as the safety/trust foundation for TN-Scan-1 or any spacecraft; large unverified ground/front-end scope increases programme risk without closing core RTOS gaps.
- **Correction:** Define documented requirements and implement/verify boot trust, persistence, FDIR/recovery, security and target BSP incrementally (R-FOS requirements B01-B03, F02-F03, S01-S02, R01-R02).
- **Verification method:** Requirements trace, independent review, HIL fault-injection and target tests.
- **Closure status:** **OPEN** (out of scope for REVE-OS v1.0 research release).

## 4. Disposition

REVE-OS contains reusable research ideas (strict-priority/round-robin intent, generation-tagged handles, host HAL testability, deterministic virtual time) but its kernel architecture is explicitly cooperative, its real-time and identity defects are substantive, and its proof/evidence chain is incomplete. **No source from REVE-OS is migrated into the R-FOS programme baseline.** It is retained only as an external reference and regression comparison input.

## 5. Independent verification limitations

- This audit is a first-party engineering review with reproduced host probes, not an independent accredited assessment.
- Host CTest execution after shims covers only the 8 C targets; Python/frontend/Rust/benchmarks/static analysis claims from the upstream report were not re-executed and are not credited.
- No hardware, spacecraft, RF link, cryptographic or qualification testing was performed.

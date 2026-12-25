# Independent Engineering Audit B — `Reve Chat GPT.zip` (R-FOS 0.1.0-host)

Audit ID: `AUD-RFOS-001` · Date: 2026-12-24 · Status: **selected as programme foundation; defects fixed or tracked in R-FOS 0.2.0-host**

## 1. Provenance and method

- Archive preserved unchanged: `Reve Chat GPT.zip`, SHA-256 `e6c4c56e906a830ca7c89e95af40489e8be7bfb0cd207438cee760c343311e10`.
- Working extraction used for audit only: `work/Reve-Chat-GPT/R-FOS` (83 files; 82 excluding `build/README.md`; 956 lines in kernel/memory/FDIR/HAL C sources; 82-entry `SHA256SUMS`).
- Contents: 83 extracted files (82 archive files excluding `build/README.md`; 83 files from 117 zip entries); 956 lines in kernel/memory/FDIR/HAL C sources; 82-entry `SHA256SUMS`; 94-row upstream inventory. Compact C11 kernel (`include/rfos.h`, `kernel/core.c`, `time.c`, `sync.c`, `queue.c`, `signal.c`), pool allocator, FDIR monitor, simulated HAL, Windows fiber host port, 13 unit/integration/stress/fault test programs + campaign, requirements trace (57 rows: 19 HOST / 38 OPEN), draft architecture/assurance docs, unexecuted HIL procedure. No target code.
- Five audit passes: architecture, source, real-time/processor, aerospace reliability, independent verification.
- Reproduction environment: macOS 27.2.1 arm64, AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6. No Windows environment, no SPARC compiler/emulator/board available initially.

### Baseline verification probes

| Probe | Result | Notes |
|---|---|---|
| Supplied CMake configure on macOS | **FAILS** at `CMakeLists.txt:7-8` | Compiler ID is `AppleClang`; regex allows only `Clang|GNU`. Then `NOT WIN32` would reject host execution at lines 18-20. No files changed in source archive. |
| Manual compile of unmodified baseline kernel + 13 tests with an audit-only POSIX adapter (`work/audit-build/R-FOS-chatgpt/ports/host/posix.c`, same logic later adopted in 0.2.0) using `-std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes -DRF_INJECTION -pthread` | **13/13 PASS** | channels, lifecycle, pool, signals, storage, synchronization, timers, boundaries, dispatch, inheritance, interrupts, stress, faults. Confirms core portability and baseline behavior on POSIX host. |
| Campaign / loss scenario | Not runnable on baseline here | `simulation/campaign.c` includes `windows.h` and uses `QueryPerformanceCounter`; ported in 0.2.0. |
| Windows historical evidence (`releases/verification.json`, 15 tests × 3 configs) | **Not independently reproduced** | Historical artefact only; not credited as new verification. |
| SPARC/Cortex-M7 object checks (`tools/cross.py` with Zig 0.14.1) | **NOT EXECUTED** | No Zig/SPARC compiler in environment; historical claim remains unconfirmed here. |
| Reproduced defect probes on baseline | Executed | Fairness test fails; pool overrun probe returns `RF_OK`; details below. |

### Reproduced baseline feedback

- Fairness regression (`tests/integration/fairness.c`) compiled against baseline sources and audit POSIX adapter fails at `fairness.c(44) failed acquired_count == 1 && acquired[0] == 1` — the first semaphore give reached the later waiter B in lower slot 1 instead of earlier waiter A in slot 2. Fixed in R-FOS 0.2.0 (verified pass).
- Pool overrun probe: `rf_alloc(1,&id,&p); ((unsigned char*)p)[1]=0x5a; rf_release(id)` returned `RF_OK` on baseline — an in-block write beyond the requested size escaped detection. Fixed in 0.2.0 (verified quarantine/`RF_CORRUPT`).

## 2. Five-pass summary

1. **Architecture:** Very good for a host prototype: small explicit public API with 15 status codes, static capacities (32 tasks, 8 priorities, 16 timers, 16 IRQs), checked 64-bit logical time, deterministic tick injection, priorities + round-robin peers, bounded FIFO queue, explicit ownership/error returns, FDIR monitor with bounded chronological fault log, honest "proposed, not flight" docs. Missing target architecture pieces are clearly declared.
2. **Source:** 956 lines kernel/memory/FDIR/HAL; readable and warning-clean under `-Werror -Wconversion -Wshadow`. Real defects found in waiter ordering, pool guard coverage, missed-beat saturation, and host tooling portability; the core lifecycle/stale-handle/timer-overflow logic survived independent inspection and tests.
3. **Real-time/processor:** Deterministic single-active-task simulation with cooperative park/resume; logical ticks only in kernel (no wall-clock dependency in core); priority selection and round-robin work; timer phase and overflow rejection tested. No physical pre-emption, interrupt/trap stack, context-switch assembly, fine counter, cache/DMA/ECC or target BSP; host contexts are fibers (Windows) / one OS thread per task parked under a condition variable mutex (our POSIX adapter), so a task that executes an unbounded loop cannot be pre-empted.
4. **Aerospace reliability:** Good evidence discipline and explicit FDIR fault-latching design; simulated IRQ order, heartbeat/deadline expiry, owner-exit detection, fault-log saturation and pool quarantine are implemented/tested. No persistent reset/command journal, hardware watchdog, boot trust/update, command authentication, redundancy arbitration, physical output inhibit or memory protection; most mission functions and requirements intentionally OPEN.
5. **Independent verification:** Baseline evidence records 15 tests across Debug/Release/UBSan configurations, static analyzer and cross-object checks, but is Windows-host-specific and not reproducible here without adaptation. Our POSIX host adaptation passes the 13 original tests plus campaign/loss, and new regression tests cover the fixed defects. No target verification exists. Upstream audit `docs/Engineering-Audit.md` A04 (storage offset+length wrap in REVE-OS) was **not confirmed** in the supplied REVE-OS archive, showing historical audit claims require re-checking.

## 3. Findings

### RFB-01 — Host-only execution and CMake/platform lock-in; no target port
- **Severity:** P1 (P0 for any target claim)
- **Location:** `CMakeLists.txt:7-8, 18-22`, `ports/host/windows.c`, `ports/gr740/README.md`, `docs/Known-Issues.md` KI-01/KI-05.
- **Technical description:** CMake rejects non-Clang/GNU compiler IDs (macOS AppleClang rejected) and hard-requires Windows host + Windows fibers; campaign uses Win32 performance counters; no SPARC/LEON4 compiler, assembly, BSP or hardware HAL exists. Windows fiber execution switches only at kernel calls; arbitrary infinite instructions are not pre-empted. Core README accurately states no loadable spacecraft image.
- **Reproduction:** Running CMake on macOS fails with `Use Clang or GCC for this baseline`; source inspection of `CMakeLists.txt:18-22`; upstream `ports/gr740/README.md` says allocated/unimplemented. After local POSIX port, all 13 original tests pass on macOS.
- **Impact:** Baseline cannot be built or verified on the current engineering host; no target timing/interrupt behavior can be demonstrated; no flight image exists.
- **Correction:** Add a portable POSIX host adapter while keeping deterministic single-active-task semantics; retain Windows port unverified; eventually implement and verify GR740 BSP/assembly on approved toolchain and hardware.
- **Verification method:** Clean POSIX CMake build + full CTest + sanitizer; target HIL remains NOT EXECUTED.
- **Closure status:** **PARTIALLY FIXED in R-FOS 0.2.0-host** — POSIX host port, CMake and campaign verified (16/16 Debug/Release/Sanitized); Windows port not re-run; target LEON4 remains **OPEN**.

### RFB-02 — Equal-priority waiters served by task-slot order, not arrival order
- **Severity:** P1
- **Location:** `kernel/sync.c:52-62` (`best_waiter`), `kernel/sync.c` `wait_on` has no arrival sequence.
- **Technical description:** `best_waiter` scans task slots and only replaces the current candidate on strictly higher priority (smaller numeric effective priority). Equal-priority waiters are therefore served in slot-index order, regardless of when they began waiting. A later waiter placed in a lower task slot can overtake an earlier waiter.
- **Reproduction:** Baseline fairness test compiled with audit POSIX adapter: first semaphore give after fixed setup selected waiter B (slot 1, later arrival) instead of waiter A (slot 2, earlier arrival); baseline exited 1 at `fairness.c(44)` (`acquired_count == 1 && acquired[0] == 1`).
- **Impact:** Unfair/wrong FIFO behavior among equal-priority tasks; can starve an earlier waiter under repeated service patterns and makes timing analysis/ordering non-deterministic.
- **Correction:** Add monotonically increasing wait sequence per block and select by `(effective priority, wait sequence)` for mutex/semaphore waiters; add regression.
- **Verification method:** `fairness` CTest passes on Debug/Release/Sanitized; baseline reproduces failure.
- **Closure status:** **FIXED_VERIFIED** in R-FOS 0.2.0 (`kernel/sync.c`, `kernel/private.h`, `tests/integration/fairness.c`).

### RFB-03 — Pool guard checks only trailing canary; overruns past requested size escape
- **Severity:** P1
- **Location:** `memory/pool.c:4-10, 78-100` (old `block` had data + single trailing `guard`; `rf_validate` checked only `b->guard == MARK`).
- **Technical description:** Allocation zeroed all 128 bytes, returned a pointer, and only validated one trailing 32-bit guard on release. Access past the requested length (still inside the 128-byte slot) and underflow into leading metadata were not checked; corrupted blocks were only found if the tail guard was hit.
- **Reproduction:** Baseline probe: allocate 1 byte, write `((unsigned char*)p)[1] = 0x5a`, release returns `RF_OK` (`exit=0`). Fixed build: same write causes `RF_CORRUPT` and quarantine (verified by `pool` test).
- **Impact:** Memory corruption between requested and fixed block size goes undetected; false confidence in "guarded" memory pool. (Even fixed software guards remain diagnostics, not memory protection.)
- **Correction:** Add leading canary, record requested length, poison unused tail bytes, validate all on `rf_validate`/release, quarantine; add fault-injection hooks `rf_damage_head`/`rf_damage_guard`; document residual limitations (interior writes within requested length, concurrent writes, no MPU/ECC).
- **Verification method:** `pool` CTest with head/tail/overrun cases + full block exhaustion; Debug/Release/Sanitized.
- **Closure status:** **FIXED_VERIFIED (software guards only)**; hardware memory protection remains OPEN M03/M04.

### RFB-04 — Periodic overrun counter can overflow silently
- **Severity:** P2
- **Location:** baseline `kernel/time.c:105` (`p->missed += skipped;`).
- **Technical description:** When a periodic timer is late by many periods, `skipped = late / period` is added to `missed` without overflow check; an adversarial/boundary sequence can wrap `missed` to a low value, hiding overruns.
- **Reproduction:** Source inspection of baseline `time.c:97-106`; no saturation guard (unlike state counters using `increment()`).
- **Impact:** Overrun telemetry/FDIR can under-report missed timer periods at extreme values.
- **Correction:** Saturating add to `UINT64_MAX` for missed counter; unit boundary test would require multi-period jump near overflow (not practically reachable in ordinary test time with `advance` max; reviewed code + existing overrun test).
- **Verification method:** Code review and timers overrun regression; dedicated near-`UINT64_MAX` missed-counter test not reachable through the public advance API and remains an OPEN test gap.
- **Closure status:** **IMPLEMENTED / INSPECTION-VERIFIED** in R-FOS 0.2.0 (`kernel/time.c`); dedicated boundary test remains **OPEN**.

### RFB-05 — Single held mutex restriction and no blocking while holding any mutex
- **Severity:** P1
- **Location:** `kernel/sync.c:77-84, 132-136`, `kernel/signal.c:43-45, 60`, `kernel/core.c:179`; docs KI-03.
- **Technical description:** `rf_lock` rejects if `k.current->held` is non-NULL; `wait_on` and `rf_wait` reject blocking (other than immediate match) if any mutex is held; `rf_sleep` rejects while holding (`core.c:179`). Priority inheritance is direct only (no chains). There is no recursive lock, no deadlock detection.
- **Reproduction:** `inheritance` test asserts `rf_lock(lock,1) == RF_STATE` and `rf_sleep(1) == RF_STATE` while holding; source inspection.
- **Impact:** Real flight software often needs nested resource acquisition or blocking while holding locks; restriction forces awkward superloop structures. It also bounds priority-inheritance complexity, so not a correctness bug in current model but a capability limitation.
- **Correction:** Define supported object model (e.g., single mutex + non-blocking operations for flight), or implement multi-mutex ownership, transitive inheritance/ceiling protocol and deadlock policy with tests.
- **Verification method:** Extended inheritance/inversion tests and analysis.
- **Closure status:** **OPEN (design limitation, documented).**

### RFB-06 — HAL is a purely volatile simulation model: no persistence, ECC or hardware IRQ
- **Severity:** P1
- **Location:** `include/rf_hal.h:4-11`, `hal/host.c:6-11, 62-91`, `docs/Known-Issues.md` KI-04/KI-05.
- **Technical description:** `rf_store` is a caller-owned 4096-byte RAM array; `rf_read`/`rf_write` are memcpy-like helpers with no atomic commit, power-loss behaviour, age or ECC. Interrupt lines are in-RAM structures raised by software call `rf_irq_raise`; no hardware interrupt controller/timer/watchdog/clock driver. Fault log is volatile RAM and lost at reset.
- **Reproduction:** Source inspection; `storage` test only checks bounds/memory copy.
- **Impact:** Cannot demonstrate persistence across reset/power loss, reset cause retention, physical interrupt latency or fault containment; mission availability/recovery claims unsupported.
- **Correction:** Target-specific NVRAM/flash driver with erased/write semantics, journaling/CRC/atomic commit and power-loss tests; hardware interrupt controller and watchdog BSP with HIL.
- **Verification method:** HIL power-cut/interrupted-commit and IRQ injection campaigns.
- **Closure status:** **OPEN.**

### RFB-07 — No boot trust, authenticated command path, redundancy fencing or recovery policy
- **Severity:** P1 (P0 for mission authority)
- **Location:** `bootloader/README.md`, `security/README.md`, `flight/*/README.md`, `pdhu/README.md`, `docs/Architecture.md` (proposed design only); requirements B01-B03, S01-S02, R01-R02, F04-F11, P01-P04 all OPEN.
- **Technical description:** Directories are explicit "allocated, unimplemented" placeholders with requirement mappings; no code for secure boot, image verification, signed update, anti-rollback, command authorization/anti-replay, redundant OBC epoch arbitration, mode/FDIR recovery, payload/PDHU services or mission modes. Architecture documents are designs, not implementations.
- **Reproduction:** `find bootloader security flight pdhu -type f` shows README files only; `requirements/Trace.csv` marks those rows OPEN.
- **Impact:** R-FOS kernel is not a spacecraft FSW; these functions are required before TN-Scan-1 mission use and must not be represented as present.
- **Correction:** Implement in controlled increments with hardware/BSP and security decisions supplied; keep trace OPEN until verified.
- **Verification method:** Requirements trace + independent review + HIL; none exists yet.
- **Closure status:** **OPEN.**

### RFB-08 — Baseline verification tooling/evidence is Windows-specific and partly unreproducible on this host
- **Severity:** P2
- **Location:** baseline `tools/verify.py` (hardcodes Windows/LLVM-MinGW expectations, `.exe` paths), `simulation/campaign.c` (Win32), `tools/cross.py` (requires Zig 0.14.1), `releases/verification.json` (Windows 11 environment).
- **Technical description:** The upstream evidence JSON records Windows-only runs; reproduction instructions require Windows LLVM-MinGW / PowerShell; cross checks require Zig 0.14.1, absent here; CMake rejects AppleClang. Therefore the prior 15/15 × 3 claims could not be re-run unmodified on this macOS host; we could reproduce only core logic with a new POSIX adapter.
- **Reproduction:** `python tools/verify.py` on macOS selects Windows commands / fails CMake; CMake compiler-ID check fails; `command -v zig` absent. Note upstream `docs/Verification.md` itself notes Zig/Windows workspaces and lists unsupported tooling.
- **Impact:** Engineering repeatability depends on a specific Windows workstation; evidence cannot be regenerated on macOS/Linux without porting.
- **Correction:** Portable POSIX CMake + verify.py + campaign; record tool versions, normalized hashes, per-test outputs; retain Windows port as unverified secondary target. Done in 0.2.0-host for POSIX host.
- **Verification method:** `python3 -B tools/verify.py` on this macOS host produced Debug/Release/Sanitized 16/16 passes with JUnit and JSON evidence (`build/verify/verification.json`); full verification done on 2026-12-24.
- **Closure status:** **FIXED_VERIFIED for POSIX host tooling**; Windows host and target evidence remain NOT EXECUTED.

### RFB-09 — Upstream audit claim not reproducible against the supplied REVE-OS archive
- **Severity:** P2 (verification reliability)
- **Location:** baseline `docs/Engineering-Audit.md` row A04 vs supplied `work/REVE-OS/REVE-OS/hardware/host/hal_host.c:268-276`.
- **Technical description:** Baseline audit A04 states REVE-OS storage "offset plus length can wrap before bounds check". In the supplied current archive, `storage_check` uses `(size_t)offset > REVE_HOST_STORAGE_BYTES || len > REVE_HOST_STORAGE_BYTES - offset`, which is overflow-safe. Either the finding refers to an earlier revision not present or is inaccurate for this archive.
- **Reproduction:** Direct source inspection of the quoted function; our independent REVE-OS audit does not repeat the storage-wrap claim and instead records confirmed findings.
- **Impact:** Historical audit rows cannot be adopted as-is; programme decisions must rely on re-derived, repro-backed findings.
- **Correction:** Re-baseline audits against the immutable archive digest; mark stale findings superseded; cite line-accurate evidence in this programme.
- **Verification method:** Independent source re-read for each cited finding; programme audit documents record digests.
- **Closure status:** **TRACKED** — superseded by `AUD-REVE-001` and `AUD-RFOS-001`; upstream text unchanged.

## 4. Disposition

R-FOS 0.1.0-host is the stronger foundation: its kernel has a coherent deterministic host abstraction, bounded/checked time design, explicit task identity/lifecycle, priority inheritance and a disciplined requirements/evidence structure. Its serious gaps (target BSP/pre-emption, persistence, trust, mission functions) are explicitly acknowledged rather than hidden, which makes controlled incremental verification feasible.

Selected foundation: **R-FOS kernel/API, POSIX host port (new in programme), tests, documentation structure** with two reproduced defects fixed and host-verified (RFB-02, RFB-03), RFB-04 implemented and inspection-verified with a boundary-test gap open, plus host portability restored (RFB-01, RFB-08). No REVE-OS source migrated.

## 5. Independent verification limitations

- Windows fiber build/tests were not re-executed here; historical release evidence is not credited as current verification.
- POSIX host tests execute with OS threads and a mutex/condition-variable dispatcher; results are host-simulation evidence, not SPARC/LEON4 or hardware timing evidence.
- SPARC draft assembly in `ports/gr740/` was assembled with a locally built GNU binutils 2.43 `sparc-elf` assembler for syntax/object checks only; no compiler, BSP link, emulator boot, hardware test or timing validation was performed. All target requirements remain OPEN/NOT EXECUTED.

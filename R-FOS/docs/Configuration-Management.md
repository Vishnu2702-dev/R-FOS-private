# Configuration Management, SBOM and Release History

Document 21 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: controlled host-simulation baseline and separate QEMU emulator development boot evidence recorded; **no flight release, no final GR740/flight deliverable archive, no independent approval**.

## 1. Configuration identity

| Item | Controlled value |
|---|---|
| Programme repository | `R-FOS/` (not a Git worktree; configuration is controlled by files, change log and SHA-256 manifests) |
| Version | `0.2.0-host` (`project(RFOS VERSION 0.2.0)`) host-simulation baseline plus separate `dev-leon3-qemu` emulator-scoped development boot increment (not a flight/target version) |
| Date | 2026-12-24 |
| Original Archive A | `REVE-OS Claude.zip` SHA-256 `88af6690ae8c5e5861a96dc65355bc16e8fabf4b447572323963f52ddeecec93`, preserved unchanged |
| Original Archive B | `Reve Chat GPT.zip` SHA-256 `e6c4c56e906a830ca7c89e95af40489e8be7bfb0cd207438cee760c343311e10`, preserved unchanged |
| Working audit extractions | Outside programme tree: `work/REVE-OS/REVE-OS/` (upstream HEAD `a03892cd5472a4a8520aa15a73ea5404a94c5f7c`); `work/Reve-Chat-GPT/R-FOS/`; audit-only builds under `work/audit-build/` |
| Controlled source manifest | `releases/SHA256SUMS` (144 entries: every programme file except itself, build outputs and `.DS_Store`; SHA-256 over file bytes) |
| Configuration baseline records | `releases/CONFIG-BASELINE.md` and `registers/config_baseline.csv` (CFG-001..058) |
| Evidence bundles | `releases/evidence/2026-12-24-host-macos-arm64/` + controlled copy `releases/verification.json`; `releases/evidence/2026-12-24-leon3-qemu/`; register `registers/evidence.csv` (EVD-001..021) |
| Draft SPARC assembly tool | Locally built GNU binutils 2.43 `sparc-elf` as/ld from upstream source in `work/toolchain`; not shipped, only as syntax-checked draft objects in `build/gr740` |
| QEMU dev build/boot tools | Locally built GNU GCC 14.2.0 `sparc-elf` + binutils 2.43 and Homebrew QEMU 11.2.0 `qemu-system-sparc` (`leon3_generic`); development only, not shipped or approved for flight/GR740 |
| Supplementary emulator trace | `requirements/Trace-QEMU.csv` (QEMU-01..QEMU-16, all `QEMU-DEV`); normative `requirements/Trace.csv` unchanged at 20 HOST / 38 OPEN |
| Development boot package | `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` (README, SHA256SUMS, ELF, BIN; QEMU `leon3_generic` only; not `R-FOS-BOOT-LEON4.zip` or a final deliverable) |

Note: `releases/SHA256SUMS` is generated after all files are final; if any file is edited later, regenerate it and record the change. Documentation edits are not included in `verification.json`'s normalized source hash set (which covers build/source/test/tool/trace inputs), so factual changes to docs/registers must be reviewed manually and recorded in `registers/changes.csv`.

## 2. Controlled source layout

| Path | Configuration role |
|---|---|
| `include/`, `kernel/`, `memory/`, `fdir/`, `hal/host.c` | Host-verified C11 core/library sources (`configs/core.cmake` lists core objects) |
| `ports/host/posix.c` | Verified POSIX host context adapter (host simulation only) |
| `ports/host/windows.c` | Retained upstream Windows fiber adapter; NOT EXECUTED here |
| `ports/leon3/` | Emulator-scoped LEON3/QEMU development boot port: cooperative flat-register startup/trap/context, GPTimer0 IRQ6, polled UART, 12-phase boot self-test, build/run/capture scripts (not GR740 target code) |
| `ports/gr740/` | Candidate linker contract + UNVERIFIED DRAFT `.S` (syntax/object check only; not linked/booted) |
| `configs/` | Core source list, cross-object-only entry points (samrh71/gr740 not executed) |
| `simulation/campaign.c` | POSIX host scenario (CLOCK_MONOTONIC observational timestamps only) |
| `tests/`, `tests/suites.cmake`, `tests/hil/` | Unit/integration/stress/fault tests, synthetic HIL parser + README procedure |
| `tools/verify.py`, `tools/analyze.py` | Evidence driver and static analyzer runner |
| `requirements/SRS.md`, `requirements/Trace.csv` | Normative requirements and traceability (20 HOST / 38 OPEN); `requirements/Trace-QEMU.csv` is supplementary emulator-development trace only |
| `docs/` | Documents 01–22, ADRs 0001–0008, audit reports, FRA, increment report |
| `registers/` | Defects, risks, hardware/software dependencies, migration, changes, evidence, baseline |
| `releases/` | Host and QEMU development evidence bundles, controlled QEMU boot artifacts/package, SBOM, history, config baseline, verification copy, SHA256SUMS |
| `README.md`, `bootloader/`, `security/`, `flight/*`, `pdhu/`, `drivers/` | Programme overview and allocated placeholders (README only) |

## 3. Baseline records

- **Requirements baseline:** `requirements/Trace.csv` rows K01–K13, M01–M04, I01–I07, J01–J03, H01–H04, F01–F11, P01–P04, B01–B03, S01–S02, R01–R02, V01–V05 (58 rows, 20 HOST / 38 OPEN). Supplementary `requirements/Trace-QEMU.csv` (QEMU-01..16, `QEMU-DEV`) records emulator-scoped evidence without changing the normative trace or closing any target requirement. Any future normative requirement/test change requires trace update and evidence rerun.
- **Change log:** `registers/changes.csv` (CHG-001 to CHG-014; 14 records). Each change records date, version, area, description, tests affected, evidence reference and status.
- **Migration record:** `registers/migration.csv` records every copied/adapted file group from Archive B, programme-authored additions and every rejected Archive A area (MIG-001..011, MIG-X01..X03, MIG-012). No Archive A code migrated.
- **Defect baseline:** `registers/defects.csv` (18 entries: REV-001..008 external; RF-001..010 programme/baseline/dev-boot, including RF-010 QEMU self-test-helper accounting fix).
- **Risk baseline:** `registers/risks.csv` (RSK-001..015; RSK-015 covers misreading QEMU dev-boot evidence as target/flight credit).
- **Dependency baseline:** `registers/hardware_dependencies.csv` (HW-001..016), `registers/software_dependencies.csv` (SD-001..012), `releases/SBOM.md`.
- **Evidence baseline:** `registers/evidence.csv` (EVD-001..021), host evidence bundle + `releases/verification.json`, QEMU evidence bundle and controlled QEMU boot artifacts/package.
- **Configuration baseline register:** `registers/config_baseline.csv` (CFG-001..058) and narrative `releases/CONFIG-BASELINE.md`.

## 4. Evidence preservation and reproducibility

The controlled host verification on 2026-12-24 ran `python3 -B tools/verify.py --out build/verify` (see [Verification.md](Verification.md)). It recorded 44 normalized input hashes, tool versions, UTC times, per-test outputs and trace links; 16 tests passed in each of Debug/Release/Sanitized; Clang Static Analyzer reported 24 TUs no diagnostics; synthetic HIL parser 2/2 passed. The JSON (`SHA-256 f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d`) and raw JUnit XMLs are archived under `releases/evidence/2026-12-24-host-macos-arm64/`.

The separate controlled LEON3/QEMU development boot capture on 2026-12-24 ran `python3 -B ports/leon3/capture_evidence.py --runs 10` on QEMU 11.2.0 `leon3_generic` with locally built GCC 14.2.0/binutils 2.43. Two clean builds in separate directories produced byte-identical ELF/BIN (`rfos-leon3.elf` SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3`, `rfos-leon3.bin` `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b`); canonical + 10 repeat runs exited 0 with 12/12 self-test phases and one normalized functional transcript (`014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`); raw transcripts varied only in uncalibrated final GPTimer counts (16 or 17). Evidence is under `releases/evidence/2026-12-24-leon3-qemu/` (`target_verification.json` SHA-256 `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174`), with controlled artifacts in `releases/boot/leon3-qemu/` and package `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` (SHA-256 `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3`).

Evidence preservation rules: never overwrite prior controlled evidence silently; copy new runs into dated bundles; preserve raw outputs including failures; record any source/test/trace change and rerun; preserve original archives untouched; distinguish host, emulator-development, assembly-syntax and audit-shim evidence in every claim.

## 5. SBOM and dependency summary

Full human-readable SBOM: `releases/SBOM.md`. Key points:

- Project-authored C11 core has **no third-party runtime dependencies** beyond C11 headers and host pthreads/libc for the POSIX simulation adapter; Windows fiber API is an unexecuted host dependency. The LEON3/QEMU development boot is linked freestanding (`-nostdlib`) with minimal programme-authored helpers (`ports/leon3/runtime.c`).
- Build/verification tools: AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, CTest 4.5.2, Python 3.9.6 standard library only, macOS SDK 27.2.1/POSIX threads.
- Draft SPARC assembly check used locally built GNU binutils 2.43 (as/ld); the LEON3/QEMU development boot additionally used locally built GNU GCC 14.2.0 `sparc-elf` with that binutils and Homebrew QEMU 11.2.0 `qemu-system-sparc` (`leon3_generic`). These tools were built/installed outside the deliverable and are not shipped or approved for flight/GR740 (SD-006, SD-010, SD-012); zlib header workaround applied for macOS binutils build.
- Not installed/not executed: Windows fiber/MinGW toolchain, Zig 0.14.1, approved GR740 SPARC C compiler/runtime, approved GR740/LEON4 emulator or board, HIL hardware/fault injection. QEMU 11.2.0 `leon3_generic` is used only for the emulator-scoped LEON3 development boot; it is not a GR740 model.
- REVE-OS Claude archive is external comparison input only; no code linked or copied; original licence/reuse terms not interpreted. R-FOS Archive B reuse/licence/deployment rights remain to be confirmed before any external distribution (KI-13).
- No bundled third-party firmware, HDL, cryptographic library, target compiler runtime or signed image. The QEMU development ELF/BIN contain only R-FOS project code and are not GR740/flight images. No standard/certification compliance is claimed.

## 6. Release history and current status

See `releases/History.md` for the milestone table. The host increment is **`0.2.0-host` — host simulation baseline only**, and the separate emulator increment is **`dev-leon3-qemu` — QEMU `leon3_generic` development boot demonstrator only** (ADR-0008). Neither is a flight release. No `R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, GR740/target/flight bootable image, PDF or XLSX certification report is produced; those names are reserved for genuinely complete/verified deliverables and are explicitly withheld per ADR-0006/0007 and the Flight Readiness Assessment. The QEMU development package `rfos-leon3-qemu-dev-boot-2026-12-24.zip` is development-scope only and confers no target/flight readiness credit.

## 7. Change control procedure

1. Identify requirement/owner; update trace and tests; new CTest name registered in `tests/suites.cmake`.
2. Run `tools/verify.py`; review diffs, warnings, trace, outputs and hashes; archive evidence if accepted.
3. Update registers (`changes`, `defects`, `risks`, dependency/migration/evidence), known issues, history, SBOM, baseline docs and `releases/SHA256SUMS`.
4. For target/mission/security changes, require approved inputs, updated architecture/ADRs, HIL plan and independent review before any requirement moves from OPEN; host tests and QEMU LEON3 development self-tests never close target requirements.
5. Emulator-scoped changes such as `ports/leon3/` require separate QEMU evidence and `Trace-QEMU.csv` updates, must not alter normative host evidence, and must not be relabelled as GR740/target/flight results.
6. Final release packaging, signing, deployment approval and external distribution remain unauthorized at this milestone.

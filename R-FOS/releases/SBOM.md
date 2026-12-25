# Software Bill of Materials — R-FOS 0.2.0-host + dev-leon3-qemu

Date: 2026-12-24 · Baseline: `R-FOS 0.2.0-host` host-simulation baseline plus separate `dev-leon3-qemu` emulator-scoped development boot increment · Status: interim host-simulation baseline; not a flight release.
Machine-readable file hashes for all included files are in `releases/SHA256SUMS` (relative to `R-FOS/`); key artifact hashes are also in `registers/config_baseline.csv`.

## 1. Scope and licence caveat

This SBOM covers the content of the `R-FOS/` programme tree and the tools actually used for the controlled host verification and the separate LEON3/QEMU development boot. No GR740 target binary, flight boot image, firmware, FPGA bitstream, crypto library or third-party source package is included. The QEMU development ELF/BIN and package are development-scope artifacts built from R-FOS project code only; they are not GR740/LEON4 or flight images. The project code is derived from supplied Archive B (`Reve Chat GPT.zip`) plus programme-authored changes/additions. **No licence file or SPDX identifier was present in the supplied archive; reuse/distribution rights are not established (Known Issue KI-13).** No licence claim is made for any component.

## 2. Project components (in tree)

| Component | Version / revision | Location | Origin / licence status | Verification state |
|---|---|---|---|---|
| R-FOS host kernel/API | 0.2.0-host | `include/`, `kernel/`, `memory/`, `fdir/`, `hal/host.c` | Derived from Archive B (kernel/API/tests) + programme fixes; licence TBD (KI-13) | Host verified only (16 CTest × Debug/Release/Sanitized) |
| POSIX host context port | 0.2.0-host | `ports/host/posix.c` | Programme-authored (adopted from audit prototype); licence TBD | Host verified; not target port/pre-emption |
| Windows fiber host port | inherited 0.1.0 | `ports/host/windows.c` | Archive B; licence TBD | NOT EXECUTED here |
| LEON3/QEMU development boot port | dev-leon3-qemu | `ports/leon3/` (`README.md`, `startup.S`, `traps.S`, `context.S`, `trap_tests.S`, `bsp.c`, `console.c`, `port.c`, `runtime.c`, `selftest.c`, `leon3.ld`, `leon3.h`, `include/stdint.h`) | Programme-authored (ADR-0008); licence TBD | Built with local GCC 14.2.0/binutils 2.43; booted in QEMU 11.2.0 `leon3_generic` only (12/12 phases, canonical + 10 repeats); cooperative/flat-register/uncalibrated; not GR740/LEON4/target/flight |
| LEON3/QEMU build/evidence scripts | dev-leon3-qemu | `ports/leon3/build.sh`, `run-qemu.py`, `capture_evidence.py` | Programme-authored; licence TBD | Executed on macOS host with `sparc-elf` dev toolchain and `qemu-system-sparc` only |
| QEMU dev boot artifacts/package | dev-leon3-qemu | `releases/boot/leon3-qemu/` (`rfos-leon3.elf`, `rfos-leon3.bin`, `README.md`, `SHA256SUMS`), `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` | Programme-authored build outputs/docs; licence TBD | ELF verified in QEMU `leon3_generic`; raw BIN not independently boot-tested; explicitly development-scope, not `R-FOS-BOOT-LEON4.zip` or any final deliverable |
| GR740/LEON4 draft files | draft-unverified | `ports/gr740/` (`README.md`, `contract.ld`, `startup.S`, `trap_table.S`) | Archive B contract/README (README rewritten) + programme draft assembly; licence TBD | Syntax-assembled only (GNU as 2.43); not C-compiled, linked, booted or measured |
| Test suite + synthetic HIL parser | 0.2.0-host | `tests/`, `simulation/campaign.c` | Archive B tests/campaign (modified) + fairness test + updated HIL README; licence TBD | 16 CTest cases ×3 host configs passed; parser fixtures only |
| Verification/analysis tools | 0.2.0-host | `tools/verify.py`, `tools/analyze.py` | Programme-authored portable verify + Archive B analyzer; licence TBD | Executed on host |
| Requirements/docs/registers | 0.2.0-host + dev-leon3-qemu | `requirements/`, `docs/`, `registers/`, `releases/` | Programme-authored from audits/evidence; mixes rewritten upstream outline; licence TBD | Reviewed first-party; no independent assurance; includes ADR-0008 and supplementary `Trace-QEMU.csv` (QEMU-DEV) |
| Requirement-owned placeholders | none implemented | `bootloader/`, `security/`, `flight/*`, `pdhu/`, `drivers/` | README placeholders only | NOT IMPLEMENTED (OPEN requirements) |
| No REVE-OS components | — | — | Archive A rejected; no code copied/linked | External audit reference only |

## 3. Runtime and build dependencies

| Dependency | Version used | Kind | Used by | State / notes |
|---|---|---|---|---|
| AppleClang (C11 host compiler) | 21.0.0 (`clang-2100.4.1.1`) | Build tool | Host kernel/tests/campaign; Clang Static Analyzer | USED / VERIFIED HERE; Apple Xcode CLT toolchain |
| C11 standard headers (stdint/stdbool/stddef) | freestanding | Language/runtime headers | Kernel, FDIR, memory, simulated HAL | No third-party runtime library; target libc/runtime policy OPEN. QEMU dev boot supplies a minimal programme-authored `ports/leon3/include/stdint.h` and freestanding helpers. |
| POSIX threads / libSystem (pthreads, condvars) | macOS SDK 27.2.1 | Host runtime library | `ports/host/posix.c` only | Host simulation only; not part of freestanding target core object set or QEMU dev image |
| CMake | 4.5.2 | Build system | Configure/build/CTest | Build tool only |
| Ninja | 1.13.2 | Build executor | All host builds | Build tool only |
| CTest | 4.5.2 | Test runner | Host JUnit output | Build tool only |
| Python | 3.9.6 (standard library only) | Verification scripting | `tools/verify.py`, `tools/analyze.py`, `tests/hil/check_trace.py`, `test_screen.py`, `ports/leon3/run-qemu.py`, `capture_evidence.py` | No pip packages required |
| GNU GCC (sparc-elf target, locally built) | 14.2.0 | Cross compiler | `ports/leon3/build.sh` for QEMU `leon3_generic` development boot port and unchanged R-FOS core | Built locally in `../work/toolchain/sparc-elf`; not shipped, not approved for flight/GR740 target; freestanding `-nostdlib` link |
| GNU Binutils (sparc-elf target build) | 2.43 | Cross assembler/linker/objcopy/size/readelf | Draft `ports/gr740/*.S` syntax check; QEMU LEON3 dev link/objcopy/layout output | Built locally from upstream source in `../work/toolchain` (not shipped); not a target toolchain qualification |
| QEMU (`qemu-system-sparc`) | 11.2.0 (`/opt/homebrew/bin`) | Emulator | `ports/leon3/run-qemu.py`, `capture_evidence.py` (`-M leon3_generic`) | Emulator-development scope only; `leon3_generic` is not a GR740 quad-core LEON4FT model and is not approved for target/flight claims |

## 4. Tools and platforms NOT present / NOT executed

| Item | Status | Consequence |
|---|---|---|
| Windows host + MinGW/LLVM or Windows fiber execution | NOT EXECUTED | `ports/host/windows.c` unverified; no historical Windows evidence credited |
| Zig 0.14.1 and upstream `tools/cross.py` | NOT AVAILABLE / NOT EXECUTED | Upstream cross-object claims not reproduced |
| Approved SPARC V8/LEON4 (GR740) C compiler, target runtime, board BSP/linker script, GR740 boot image | NOT AVAILABLE | No approved target C compile/link/boot; K10–K13, J02–J03, H04, B01 OPEN. Local GCC 14.2.0 and QEMU `leon3_generic` are unapproved emulator-development tools only and confer no GR740 credit |
| Approved GR740/LEON4 emulator or board, debug/trace hardware, calibrated time reference, HIL injectors | NOT AVAILABLE | No target timing, HIL or fault-injection evidence; the QEMU `leon3_generic` development self-test is emulator-scoped and uncalibrated |
| Independent reviewer/assessor, standards tailoring, crypto provider/root of trust | NOT AVAILABLE | No compliance/certification/qualification claim |

## 5. Evidence binding

- Host verification JSON: `releases/verification.json` SHA-256 `f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d`.
- Raw host JUnit XMLs: `Debug-results.xml` `f36c3343f420333280f2eafa766b77e43d0f3ce6c2b3ab4e76b570232580d885`, `Release-results.xml` `e1e6b3e11f2f6a25c2e9388e72bb8a1874055430a1aca2397542f0ebd409fcae`, `Sanitized-results.xml` `cec9ee29eb746e1748051fef35d4e43f73c8d1913b457467a00b0882c4fdcf22` under `releases/evidence/2026-12-24-host-macos-arm64/`.
- Audit reproduction and provenance logs and draft assembly syntax log are listed in `registers/evidence.csv`.
- QEMU development evidence under `releases/evidence/2026-12-24-leon3-qemu/`: `target_verification.json` SHA-256 `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174`; canonical `boot-serial.txt` `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82`; `qemu-repeatability.txt` `cac09eb59744a9a3b496fe7cae95d3a64898a995a96768e7b1962730917220c7`; `build.txt` `3a333dc717f3f2d20364cced2092208683bde739d707159bdbe5feef0ee65005`; `elf-info.txt` `cc3b34b10a95dc1a6e50f3ecfe1aff6439d892acdf7642efc6b8a049f5ef2796`; `rfos-leon3.map` `0b2cffd8e405d9e6be0d16b851f201dd2277ad2c203aa1850c0cb2f81f1076e3`.
- Controlled QEMU development artifacts/package: `rfos-leon3.elf` SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3` (253,936 B); `rfos-leon3.bin` `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b` (45,056 B); `rfos-leon3-qemu-dev-boot-2026-12-24.zip` `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3` (97,287 B). Development-scope only; no normative requirement closed.
- Rebuild provenance and limitations: `docs/Manual.md`, `docs/Verification.md`, `docs/Configuration-Management.md`, `ports/leon3/README.md`, `docs/Ports-and-BSP.md`.

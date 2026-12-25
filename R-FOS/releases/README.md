# Releases and evidence records

Status: **interim host-simulation baseline `R-FOS 0.2.0-host` (2026-12-24) plus separate emulator-scoped development boot increment `dev-leon3-qemu`; no flight release.**

This directory holds release-control records, preserved evidence and the explicitly scoped QEMU development boot package. No final deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, PDF/XLSX reports, GR740/target/flight bootable images) exist because target, HIL, mission, security and independent assurance gates are OPEN. The only boot artifacts are the development-scoped LEON3/QEMU demonstrator described below.

## Contents

| Path | Purpose |
|---|---|
| `verification.json` | Controlled copy of the machine-readable host verification result (`SHA-256 f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d`). |
| `evidence/2026-12-24-host-macos-arm64/` | Dated host evidence bundle: `verification.json`, Debug/Release/Sanitized raw JUnit XML, audit reproduction logs, provenance capture, draft assembly syntax log. |
| `evidence/2026-12-24-leon3-qemu/` | Dated LEON3/QEMU development boot evidence bundle: `target_verification.json`, canonical serial transcript, repeatability log, build log, ELF layout, linker map, README. |
| `boot/leon3-qemu/` | Controlled QEMU development boot artifacts (`rfos-leon3.elf`, `rfos-leon3.bin`), README and `SHA256SUMS`; emulator-scope only. |
| `rfos-leon3-qemu-dev-boot-2026-12-24.zip` | Scope-honest QEMU development boot package (`README.md`, `SHA256SUMS`, ELF, BIN; SHA-256 `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3`); not `R-FOS-BOOT-LEON4.zip` or any final deliverable. |
| `History.md` | Milestone/release history and current withheld-release status. |
| `SBOM.md` | Software bill of materials for source, runtime and tools. |
| `CONFIG-BASELINE.md` | Controlled configuration identity, hashes, scope and limitations. |
| `SHA256SUMS` | Relative-path SHA-256 manifest of programme files (144 entries; excludes `build/` outputs, `.DS_Store` and itself). |

## Verify integrity and evidence

From `R-FOS/`:

```sh
shasum -a 256 -c releases/SHA256SUMS
(cd releases/boot/leon3-qemu && shasum -a 256 -c SHA256SUMS)
python3 -B tools/verify.py --out build/verify                    # host baseline (unchanged)
python3 -B ports/leon3/run-qemu.py --elf releases/boot/leon3-qemu/rfos-leon3.elf \
  --log build/leon3/boot-serial-check.txt                        # QEMU leon3_generic dev boot
```

A fresh `verify.py` run writes new timestamps and a new `verification.json`; archive it in a new dated evidence directory rather than overwriting this controlled bundle. `ports/leon3/capture_evidence.py` rebuilds and overwrites the dated QEMU evidence bundle/controlled boot artifacts; only rerun it as a controlled re-baseline with register updates. Any change to hashed source/test/trace/tool inputs invalidates the archived host verification until rerun. Documentation-only edits outside the hashed inputs require review and updated release records, not a new host test claim.

## Evidence scope statement

The host evidence proves only declared **POSIX host simulation** behaviours on macOS 27.2.1 arm64. The QEMU evidence proves only a **cooperative flat-register development boot self-test in QEMU 11.2.0 `leon3_generic`** (emulator scope, ADR-0008): 12/12 phases pass in canonical + 10 repeat runs with identical normalized functional output, and two clean builds are byte-identical. Neither proves GR740/LEON4 target execution or hardware behaviour, pre-emption, register-window/FPU handling, calibrated timing, interrupt latency, WCET, persistence, boot/update security, redundancy fencing, mission functions, HIL or flight qualification. Raw QEMU transcripts are not byte-identical because uncalibrated emulated GPTimer counts vary (16 or 17). Draft GR740 assembly was syntax-checked only; see `evidence/2026-12-24-host-macos-arm64/gr740/assembly.txt`.

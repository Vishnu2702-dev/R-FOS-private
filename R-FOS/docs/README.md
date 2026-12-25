# R-FOS programme documentation index

Baseline: `0.2.0-host` + `dev-leon3-qemu` development boot increment · Date: 2026-12-24 · Status: host simulation verified; LEON3/QEMU development boot verified in emulator only; GR740 target, HIL and flight scope OPEN.

This index maps the required document set (1–22) to repository files plus the separate Flight Readiness Assessment. Every document states its own evidence limits; where a document describes future work it is design intent, not an implemented capability.

| No. | Document | File | Current status |
|---:|---|---|---|
| 01 | Independent Engineering Audit — Archive A (`REVE-OS Claude.zip`) | [audit/REVE-OS-Audit.md](audit/REVE-OS-Audit.md) | Completed first-party audit; defects reproduced on audit-only shimmed host copy |
| 02 | Independent Engineering Audit — Archive B (`Reve Chat GPT.zip`) | [audit/R-FOS-Audit.md](audit/R-FOS-Audit.md) | Completed first-party audit; foundation selected; fixes tracked |
| 03 | Foundation Comparison and Selection | [audit/Comparison.md](audit/Comparison.md) | Decision recorded; ADR-0001 accepted |
| 04 | Software Requirements Specification | [../requirements/SRS.md](../requirements/SRS.md) | Draft 1; normative register is `Trace.csv` |
| 05 | Requirements Traceability Matrix | [../requirements/Trace.csv](../requirements/Trace.csv) | 20 HOST rows mapped to executed CTest names; 38 OPEN rows (normative); supplementary emulator trace [Trace-QEMU.csv](../requirements/Trace-QEMU.csv) does not alter it |
| 06 | Software and System Architecture Description | [Architecture.md](Architecture.md) | Host-verified kernel subset + QEMU LEON3 development boot demonstrator; GR740/mission architecture proposed/allocated |
| 07 | Kernel, Scheduler and API Design | [Kernel-and-API.md](Kernel-and-API.md) | Matches source at `0.2.0-host`; host-only execution model, plus cooperative QEMU development port notes |
| 08 | HAL and Hardware Interface Control | [Interfaces.md](Interfaces.md) | Host simulated HAL verified; QEMU development BSP for timer/trap/UART; physical GR740 HAL/drivers OPEN |
| 09 | FDIR and Fault Containment Design | [FDIR.md](FDIR.md) | Host fault latch/monitor verified (and exercised in QEMU self-test); hardware watchdog/persistence OPEN |
| 10 | Bootloader, Secure Update and Security Architecture | [Security.md](Security.md) | Architecture only; no secure boot, crypto, key or command code; QEMU dev image is not a secure bootloader |
| 11 | GR740 / LEON4 Port and BSP Plan | [Ports-and-BSP.md](Ports-and-BSP.md) | GR740 draft assembly syntax-only; separate LEON3/QEMU cooperative development boot verified in emulator; GR740 unverified |
| 12 | TN-Scan-1 Mission Flight Software Architecture | [Mission.md](Mission.md) | Allocation/design only; all F04–F11 OPEN |
| 13 | Payload and PDHU Architecture | [Payload-and-PDHU.md](Payload-and-PDHU.md) | Allocation/design only; all P01–P04 OPEN |
| 14 | Redundant OBC and Fencing Architecture | [Redundancy.md](Redundancy.md) | Architecture only; R01–R02 OPEN |
| 15 | Verification and Validation Plan | [Verification-Plan.md](Verification-Plan.md) | Executed for host increment and LEON3/QEMU development boot; GR740/HIL plan OPEN |
| 16 | Verification Report and Test Evidence | [Verification.md](Verification.md) | Host and LEON3/QEMU development boot results recorded from actual runs; scope limits explicit |
| 17 | HIL and Target Test Procedures | [HIL-and-Test-Procedures.md](HIL-and-Test-Procedures.md) | Procedure drafted; HIL execution NOT PERFORMED; parser only synthetically tested |
| 18 | Build, Operator and Developer Manual | [Manual.md](Manual.md) | Host and LEON3/QEMU dev boot commands verified; Windows/GR740/HIL instructions not executed |
| 19 | Assurance, Standards Applicability and Risk | [Assurance.md](Assurance.md) | Preliminary applicability only; no compliance claim |
| 20 | Known Issues and Limitations | [Known-Issues.md](Known-Issues.md) | Open issues tracked; RF-002/RF-003 fixed in host model; QEMU dev port limits explicit |
| 21 | Configuration Management, SBOM and Release History | [Configuration-Management.md](Configuration-Management.md) and [../releases/](../releases/) | Host evidence bundle, QEMU dev evidence/package and baseline recorded; no flight release |
| 22 | Programme Plan and Increment Roadmap | [Plan.md](Plan.md) | Host increment closed; QEMU dev boot demonstrator done; GR740/HIL/mission gates OPEN |
| FRA | Flight Readiness Assessment | [Flight-Readiness-Assessment.md](Flight-Readiness-Assessment.md) | **NOT FLIGHT READY**; gates G1–G9 open |

## Supporting records

- [Architecture Decision Records](adr/README.md): ADR-0001 to ADR-0008 (ADR-0008 defines the LEON3/QEMU development boot scope).
- [Increment Report](Increment-Report.md): Completed / Verified / Not verified / Defects / Dependencies / Next milestone.
- Registers (`../registers/`): `defects.csv`, `risks.csv`, `hardware_dependencies.csv`, `software_dependencies.csv`, `migration.csv`, `changes.csv`, `evidence.csv`, `config_baseline.csv`.
- Evidence bundles (`../releases/evidence/`): `2026-12-24-host-macos-arm64/` (controlled host verification, raw JUnit, audits, draft assembly syntax) and `2026-12-24-leon3-qemu/` (LEON3/QEMU development boot serial, repeatability, build, ELF layout, linker map, target_verification.json).
- Release records (`../releases/`): `README.md`, `History.md`, `SBOM.md`, `CONFIG-BASELINE.md`, `verification.json` (controlled host copy), `SHA256SUMS`, `boot/leon3-qemu/` (controlled dev images) and `rfos-leon3-qemu-dev-boot-2026-12-24.zip` (development boot package).
- HIL parser fixtures: [../tests/hil/README.md](../tests/hil/README.md), `check_trace.py`, `test_screen.py`.

## Reading rules

1. **HOST** in the normative trace means an executable check on host simulation only. It does not close a target requirement.
2. **OPEN** means no verification claim exists. Design text describing it is intent, not evidence. All target requirements K10–K13, J02–J03, H04, B01 and mission/security/assurance rows remain OPEN even though the LEON3/QEMU development self-test exercises related kernel logic in emulation.
3. **QEMU-DEV** in the supplementary `Trace-QEMU.csv` is emulator development evidence on QEMU `leon3_generic` only: cooperative flat-register context switching, emulated GPTimer0 interrupt counting, polled UART, no pre-emption/calibrated timing/FPU/windows/hardware. It is not GR740/LEON4 target or flight evidence.
4. **GR740 draft assembly** was checked only for assembler acceptance and SPARC ELF32 relocatable object format; it was not compiled with C, linked, loaded, simulated, booted or timed.
5. **No standards compliance, certification, cryptographic assurance, WCET bound or flight qualification** is claimed anywhere in this documentation set.

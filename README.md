# R-FOS — Private Engineering Snapshot

**Project:** Rêve Flight Operating System (R-FOS) — TN-Scan-1 programme  
**Baseline:** `0.2.0-host` controlled host-simulation baseline + `dev-leon3-qemu` development boot demonstrator  
**Repository visibility:** Private — invited collaborators only

> ### Scope warning — read before running
> The bootable image in this repository is a **cooperative LEON3/SPARC V8 development self-test that runs only in QEMU's `leon3_generic` machine model**. It is **not** a GR740/LEON4 hardware port, **not** pre-emptive, **not** secure boot, **not** calibrated for timing and **not** flight software. It must not be loaded on spacecraft hardware or used to control payloads, actuators or RF.
>
> The controlling verdict remains **NOT FLIGHT READY**. The normative requirement register `R-FOS/requirements/Trace.csv` is **20 HOST / 38 OPEN**; QEMU development checks are recorded separately in `R-FOS/requirements/Trace-QEMU.csv` and close no normative requirement.

## Run the OS in QEMU

### What you need

| Item | Required | Notes |
|---|---|---|
| `qemu-system-sparc` | **Yes** | Verified with QEMU 11.2.0 on macOS arm64; other versions untested |
| Boot package ZIP | **Yes** | `R-FOS/releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` (97,287 bytes) |
| Compiler / toolchain | No | Not needed to boot the packaged ELF |
| Source tree / Python | No | Only needed for the optional automatic runner or rebuild |

The package contains:

- `rfos-leon3.elf` — boot this with QEMU `-kernel` (verified artifact)
- `rfos-leon3.bin` — convenience raw binary; **not independently boot-tested**, not needed for QEMU
- `README.md` — package scope and usage
- `SHA256SUMS` — checksums of the three files above

### Quick start (macOS / Linux terminal)

```sh
git clone https://github.com/Vishnu2702-dev/R-FOS-private.git
cd R-FOS-private

# Optional: verify the controlled project manifest
(cd R-FOS && shasum -a 256 -c releases/SHA256SUMS)

# Extract the development boot package into a clean scratch directory
rm -rf rfos-boot
mkdir -p rfos-boot
unzip -q R-FOS/releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip -d rfos-boot
cd rfos-boot

# Verify the extracted package files
shasum -a 256 -c SHA256SUMS
```

Expected:

```text
README.md: OK
rfos-leon3.bin: OK
rfos-leon3.elf: OK
```

Boot it:

```sh
qemu-system-sparc -M leon3_generic -nographic -monitor none \
  -serial stdio -kernel rfos-leon3.elf
```

If `qemu-system-sparc` is not on `PATH` on Apple Silicon Homebrew, use `/opt/homebrew/bin/qemu-system-sparc`; on other systems install the QEMU SPARC system emulator package.

### Expected output

All 12 self-test phases should end in `PASS`, followed by:

```text
BOOT SELFTEST PASS (LEON3/QEMU development scope only)
final_timer_irqs=<N> swi=1 unexpected=0
```

`<N>` varies between runs (observed values include 16, 17, 18 and 19) because the emulated GPTimer is uncalibrated and host scheduling affects how many ticks arrive. The PASS result requires all 12 phases to pass and `swi=1 unexpected=0`; it does not require a fixed timer count.

After the summary the image halts in a spin loop, so QEMU stays running. Press **Ctrl-C** to stop it.

### Optional automatic runner

If you cloned the full repository and have Python 3, the runner captures the transcript and exits `0` automatically once the PASS marker and final summary appear:

```sh
cd R-FOS-private
python3 -B R-FOS/ports/leon3/run-qemu.py \
  --elf R-FOS/releases/boot/leon3-qemu/rfos-leon3.elf
```

Optional log file:

```sh
python3 -B R-FOS/ports/leon3/run-qemu.py \
  --elf R-FOS/releases/boot/leon3-qemu/rfos-leon3.elf \
  --log build/leon3/manual-boot.txt
```

### Package hash

```text
rfos-leon3-qemu-dev-boot-2026-12-24.zip
SHA-256: 49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3
```

```text
rfos-leon3.elf
SHA-256: 777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3
```

## Requirements for a deployable or flight-ready RTOS

The full requirements are in:

- **[Deployable or flight-ready RTOS requirements](REQUIREMENTS-DEPLOYABLE-OR-FLIGHT-READY-RTOS.md)** — split into hardware-based and software-based requirements, with ownership and closure rules.
- **[TN-Scan-1 flight readiness requirements](TN-SCAN-1-FLIGHT-READINESS-REQUIREMENTS.md)** — mission-specific flight functions, redundancy/fencing, PDHU and the G1–G9 flight-readiness gates.

Summary of the current gap:

| Area | Current state | Needed to close |
|---|---|---|
| Target platform and toolchain | No approved GR740/LEON4 board, board documents or approved target toolchain | Frozen board revision, TRM/errata/maps/BOM, approved SPARC V8 compiler/linker/runtime, HIL bench |
| Kernel/BSP | Cooperative flat-register QEMU development port only | Real pre-emptive target BSP, physical interrupts, register-window/FPU context, guarded stacks, nested IRQ/exception handling |
| Memory/ECC/DMA | Diagnostic software guards only | MPU/MMU partitions, executable permissions, stack guards, DMA containment, ECC reporting/quarantine |
| HAL/drivers/time | Emulated GPTimer0, polled UART, volatile RAM storage | Reviewed drivers for fitted hardware, calibrated fine counter/tick, real persistence, watchdog and output inhibits |
| Boot/update/security | Not implemented | Authenticated boot, recovery, signed updates, anti-rollback, command authentication/replay defence and key handling |
| Kernel services | Single-mutex and cooperative limitations remain | Blocking queue waits with cancellation, event groups, interprocessor messaging/backpressure |
| Mission functions | Requirements/design only | Mode supervisor, ADCS/EPS/thermal/comms/payload functions, PDHU handling, redundant OBC fencing |
| Verification/assurance | First-party host and QEMU tests only | Approved hardware/HIL, calibrated timing/WCET, fault injection, soak, independent verification and release approval |

Normative requirement IDs that remain **OPEN** (all target, mission, security, redundancy and qualification work): K10–K13, M03–M04, I05–I06, J02–J03, H02–H04, F02–F11, P01–P04, B01–B03, S01–S02, R01–R02, V01 and V03–V05.

## Repository layout

```text
.
├── README.md                                             ← this guide
├── REQUIREMENTS-DEPLOYABLE-OR-FLIGHT-READY-RTOS.md       ← general production/flight requirements
├── TN-SCAN-1-FLIGHT-READINESS-REQUIREMENTS.md            ← TN-Scan-1 flight gates G1–G9 and mission requirements
└── R-FOS/                                                ← controlled programme tree (unmodified)
    ├── docs/                                              ← 22 programme documents, ADRs, audits, FRA
    ├── registers/                                         ← defects, risks, evidence, dependencies, baseline
    ├── requirements/                                      ← SRS, Trace.csv, Trace-QEMU.csv
    ├── ports/leon3/                                       ← QEMU leon3_generic development port and scripts
    ├── releases/
    │   ├── rfos-leon3-qemu-dev-boot-2026-12-24.zip        ← boot package to download
    │   ├── boot/leon3-qemu/                               ← extracted ELF, BIN, README, SHA256SUMS
    │   ├── evidence/2026-12-24-leon3-qemu/                ← frozen QEMU boot evidence
    │   ├── evidence/2026-12-24-host-macos-arm64/          ← host verification evidence
    │   └── SHA256SUMS                                     ← 144-entry controlled manifest
    ├── kernel/, memory/, fdir/, hal/, flight/, pdhu/, ...  ← source and requirement-owned placeholders
    └── tests/, tools/                                     ← host tests and verification scripts
```

`R-FOS/` is kept as the controlled tree, byte-for-byte, so its manifest still verifies. The two top-level requirements documents and this README are repository-facing summaries outside the controlled manifest.

## Integrity checks

```sh
# Controlled project files (144 entries)
cd R-FOS
shasum -a 256 -c releases/SHA256SUMS

# Boot package files
cd releases/boot/leon3-qemu
shasum -a 256 -c SHA256SUMS
```

## Important limitations

- The QEMU image demonstrates build/boot, trap/timer handling, cooperative context switching and kernel logic in an emulator.
- It does **not** verify GR740/LEON4 hardware, pre-emption, calibrated timing/WCET, register-window or FPU context, memory protection, ECC/DMA, persistence, secure boot, authentication or flight qualification.
- No final flight deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, etc.) exist in this repository.
- Reuse and distribution rights for the underlying supplied code are not yet cleared; keep this repository private and do not redistribute until licence status is confirmed.

For programme context, read `R-FOS/docs/Flight-Readiness-Assessment.md`, `R-FOS/docs/Known-Issues.md` and `R-FOS/docs/Manual.md`.

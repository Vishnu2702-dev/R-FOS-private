# ADR-0008 — LEON3/QEMU cooperative development boot scope

- Status: Accepted (2026-12-24)
- Related: `ports/leon3/`, `requirements/Trace-QEMU.csv`, `docs/Ports-and-BSP.md`, `docs/Verification.md`, ADR-0006, ADR-0007, OPEN requirements K10–K13, J02–J03, H04, B01

## Context
The host-simulation baseline is verified, but there was no executable target-architecture image and the user requested a bootable R-FOS development artifact. The approved GR740/LEON4 board, TRM, schematic, memory map, approved toolchain and HIL bench remain unavailable. The engineering host does have a locally built GNU GCC 14.2.0 `sparc-elf` cross-toolchain and QEMU 11.2.0 `leon3_generic` emulator, which can execute a freestanding SPARC V8 image without establishing hardware correctness. Shipping a GR740-labeled or flight-labeled boot image would violate ADR-0006/0007.

## Decision
- Add a separate, clearly scoped **LEON3/QEMU development boot demonstrator** under `ports/leon3/`, compiled from the unchanged R-FOS core and HAL simulation sources.
- Target only QEMU's `leon3_generic` machine model (`RAM 0x40000000`, UART `0x80000100`, IRQMP `0x80000200`, GPTimer `0x80000300`); use a dedicated linker script and polled UART console.
- Use a cooperative flat-register SPARC V8 context port (`-mflat`), static scheduler/IRQ/trap stacks plus 32 static 8 KiB task stacks, and a single-core trap table. Do not implement or imply register-window spill/fill, FPU ownership, nested interrupts, MMU/MPU, cache/DMA, ECC, persistence, watchdog, boot authentication or calibrated timing.
- Count emulated GPTimer0 interrupts in the trap handler and advance logical kernel time explicitly via `rf_advance(1)` in the cooperative idle loop; do not claim pre-emption or timer-to-task autonomous delivery.
- Verify through a 12-phase boot self-test and an independent runner/capture script, with reproducible ELF/BIN hashes, canonical serial transcript, repeatability runs, and explicit timer-count normalization (raw interrupt counts vary with emulator/host scheduling).
- Record evidence in `requirements/Trace-QEMU.csv` as a **supplementary emulator-development trace**, leaving normative `requirements/Trace.csv` unchanged at 20 HOST / 38 OPEN. No GR740/LEON4 requirement moves from OPEN.
- Produce only a scope-honest development boot package and controlled artifacts (`releases/boot/leon3-qemu/`, `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`). Do not produce `R-FOS-BOOT-LEON4.zip`, `R-FOS-LEON4.zip`, `R-FOS-COMPLETE.zip` or flight/certification artifacts.

## Consequences
- There is a reproducible, bootable SPARC V8 R-FOS development self-test image on QEMU with recorded raw evidence, without misrepresenting it as GR740 hardware verification.
- The host baseline's hashed inputs, evidence hashes and 44-input fingerprint remain unchanged; the new port is outside the host verification input set.
- The GR740 port and hardware/HIL/security/mission gates remain OPEN; a future approved board BSP must not assume this flat-register cooperative model is sufficient, and must implement pre-emption, windows/FPU, calibrated timers and board-defined memory/reset/IRQ interfaces.
- QEMU timer counts are explicitly uncalibrated and not byte-deterministic across runs; only the normalized functional transcript is claimed identical.

## Alternatives rejected
- Label the emulator image as LEON4/GR740 boot or `R-FOS-BOOT-LEON4.zip`: rejected; it uses QEMU model addresses, cooperative switching and no hardware validation.
- Wait for unavailable approved GR740 hardware before producing any bootable development evidence: rejected; an honest emulator-scoped increment provides reproducible value without changing flight readiness.
- Implement a pre-emptive port by guessing GR740 interrupt/window details or adding unvalidated timer/preemption semantics: rejected as unsafe and outside approved inputs.

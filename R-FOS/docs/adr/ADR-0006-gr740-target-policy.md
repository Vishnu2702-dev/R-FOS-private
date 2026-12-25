# ADR-0006 — GR740/LEON4 target policy and draft-only assembly

- Status: Accepted (2026-12-24)
- Related: `ports/gr740/`, `registers/hardware_dependencies.csv`, requirements K10-K13, J02-J03, H04
- Amended in part by ADR-0008 (separate LEON3/QEMU development boot scope; this GR740 decision and all target requirements are unchanged)

## Context
GR740 is mentioned only as a candidate (quad-core LEON4FT SPARC V8) in the upstream documentation. No board, revision, schematic, memory map, clock/reset tree, interrupt map, toolchain licence or HIL bench exists. At audit time the host had no SPARC C compiler or board; subsequently ADR-0008 records a separate unapproved local GCC 14.2.0/QEMU `leon3_generic` emulator-scoped development demonstrator, not a GR740 target toolchain or board. Draft target files can clarify the integration contract but must not be mistaken for a port.

## Decision
- Target architecture remains **candidate GR740/LEON4FT only; unapproved**.
- Keep `ports/gr740/contract.ld` as a linker integration contract that cannot locate/boot an image alone.
- Add only clearly marked **UNVERIFIED DRAFT** assembly (`startup.S`, `trap_table.S`) defining reset entry/stack-bound check and a 256-entry trap vector table branching to an external `__rf_trap_entry`; no complete context switch, trap handler, HAL, BSP or image is provided.
- Use a locally built GNU binutils 2.43 `sparc-elf` assembler for syntax/relocatable-object checks only; record any such evidence as assembly syntax, never as target compile/link/boot/HIL verification.
- Every target requirement stays OPEN; no target binary, boot image or final LEON4 deliverable is produced in this milestone.

## Consequences
- Integration expectations are documented early without false claims.
- Real target work requires approved hardware data, an approved SPARC C compiler/runtime, BSP/HAL implementation, context-switch/trap design review, approved GR740 emulator/board bring-up and HIL measurements (the local GCC/QEMU LEON3 development tools of ADR-0008 are not a substitute).
- `startup.S` assumes BSP reset/cache/trap-base setup and C ABI state that are not yet specified by an approved board document.

## Alternatives rejected
- Ship placeholder boot/kernel ELF images: forbidden; would be non-functional and misleading.
- Omit target directory entirely: less clear about required contract; existing contract retained.
- Guess GR740 memory map/register addresses from public summaries: unsafe and unapproved.

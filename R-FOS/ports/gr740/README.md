# ports/gr740 - candidate SPARC V8 port (UNVERIFIED, NOT IMPLEMENTED)

Candidate target only: Gaisler GR740 (quad-core LEON4FT). No board, revision,
clock tree, memory map, interrupt map or approved toolchain has been supplied.
Nothing in this directory is linked into a host binary, booted, simulated or
measured. Keep every requirement K10-K13, J02-J03 and H04 open until target
toolchain, BSP and HIL evidence exist.

## Files

| File | State | Notes |
|---|---|---|
| `contract.ld` | inherited linker contract, reviewed as text only | Requires BSP symbols `__rf_reset_entry`, `__rf_trap_table`, `__rf_stack_limit`, `__rf_stack_top`; cannot locate or boot an image by itself. |
| `startup.S` | draft assembly, assembled only if a SPARC assembler is available | Sets the C stack from BSP symbols, bounds-checks it and calls external `rf_gr740_boot_main`. No MMU, cache, trap-base, register-window or FPU setup. |
| `trap_table.S` | draft assembly, assembled only if a SPARC assembler is available | 256-entry, 4-instruction trap table branching to external `__rf_trap_entry`; handler not implemented. |

## Missing before target bring-up

- Approved board and revision, schematic-level memory map, reset and clock tree.
- LEON4FT register-window trap handling, interrupt masking/restoration, ECC and
  cache/DMA coherency policy, FPU ownership and context-switch implementation.
- `rf_gr740_boot_main`, physical HAL (timer, IRQ controller, UART/SpaceWire/CAN
  as fitted), linker script and loadable image layout.
- A free or licensed SPARC V8 compiler/linker, emulator or board, plus HIL test
  plan and independent review.

The draft `.S` files are not acceptance evidence for any requirement.

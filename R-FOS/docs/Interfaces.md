# HAL and Hardware Interface Control

Document 08 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: simulated host HAL verified; QEMU `leon3_generic` development boot adds emulator-model timer/IRQ/UART interfaces only; physical HAL, GR740 board support, drivers and target interfaces are OPEN.

## 1. Boundary principle

The kernel and applications depend only on public C interfaces (`include/rf_hal.h`, plus kernel APIs) and never on board register addresses or host OS calls. Host simulation adapters live under `ports/host/`; the simulated HAL is `hal/host.c`. The separate `ports/leon3/` development boot port (ADR-0008) uses QEMU `leon3_generic` model registers for an emulated GPTimer/IRQ controller and polled UART while still calling the simulated HAL for storage/logical IRQ tests; it is not a physical HAL or target BSP. Target BSP/HAL code must implement the same contracts without changing kernel semantics, and must be reviewed against controlled board documents before any target claim. The current repository has **no physical HAL** and **no GR740 target board support package**.

## 2. Implemented host HAL (simulated, host-verified)

### 2.1 Volatile byte store

```c
#define RF_STORE_SIZE 4096u
typedef struct { uint8_t bytes[RF_STORE_SIZE]; } rf_store;
rf_status rf_read(const rf_store *store, size_t pos, void *dst, size_t count);
rf_status rf_write(rf_store *store, size_t pos, const void *src, size_t count);
```

- `store` is caller-owned RAM; contents are initialised by the caller. Bounds are checked as `pos <= 4096 && count <= 4096 - pos`, which is overflow-safe for arbitrary `size_t` values.
- Null pointers return `RF_INVALID`; range or wrap returns `RF_RANGE` without copying.
- No persistence across reset/power loss, no atomic commit, no erase/write semantics, no CRC/ECC, no age or DMA ownership. The `storage` test checks boundary rejection (including `SIZE_MAX`) and a one-byte write/read; it does not test endurance or interruption.

### 2.2 Simulated interrupt lines

- 16 line slots (`RF_IRQS`), each bound via `rf_irq_bind(source, priority, task_id, mask)` from dispatcher context to a live task and 32-bit notification mask.
- `rf_irq_raise(source)` from task or dispatcher/software context marks a line pending; repeated raise while pending returns `RF_BUSY`; unbound/out-of-range source returns `RF_INVALID`. This call does **not** pre-empt the caller.
- `rf_irq_service(&source)` chooses the pending line with lowest numeric priority (tie lowest source index), clears pending, and calls `rf_notify` on the bound task/mask. Returns `RF_EMPTY` if none pending; stale destination returns `RF_STALE` through notification.
- No interrupt nesting, physical ISR stack, level masking/restoration, vector table, latency measurement or deferred bottom-half queue exists. These are requirements J01–J03/K10 (J01 host-verified model; J02–J03, K10 OPEN).

### 2.3 LEON3/QEMU development machine interface (emulator scope only; not a HAL contract)

| Element | QEMU `leon3_generic` model value | Scope / limit |
|---|---|---|
| RAM / entry | `0x40000000` (16 MiB in `ports/leon3/leon3.ld`) | QEMU model layout only; not a GR740 memory map |
| Console | UART at `0x80000100`, polled TX | No interrupt-driven UART, RX protocol, flow control or error handling |
| Interrupt controller | IRQMP at `0x80000200`; CPU0 mask `0x40` for IRQ6 | Single-core emulated pending IRQ return for GPTimer0 only; no GR740 IRQ map or nesting |
| Timer | GPTimer at `0x80000300`; scaler 39, timer0 reload 999 (nominal ~1 ms uncalibrated), IRQ6, ISR writes `0x1F` | Emulated tick counting only; no calibration, drift, watchdog or fine-counter claim |
| Storage / logical IRQs | Still `hal/host.c` volatile 4096-byte RAM store and RAM IRQ model | Not hardware devices; phases 11 and kernel HAL calls use simulated semantics |
| Stack/context contract | Static unguarded stacks; flat-register (`-mflat`) cooperative switch; trap table at `0x4000a000` | No window spill/fill, FPU, pre-emption, MMU/MPU or ECC |

This table documents the emulator demonstrator's model interface (`docs/Ports-and-BSP.md` §2, `ports/leon3/README.md`). These addresses and constants must not be used as GR740 hardware definitions.

## 3. Board and processor candidate evidence (not a selection)

The programme candidate is **Gaisler GR740** (quad-core LEON4FT SPARC V8), explicitly **unapproved**. No controlled board schematic, board revision, memory map, clock/reset tree, interrupt map, fitted transceiver list, errata sheet or licensing approval has been supplied. Public chip capability summaries cannot establish a board design or software compatibility.

The upstream design considered Microchip SAMRH71 (Arm Cortex-M7) only for independently specified control functions; it is not part of this increment. `configs/samrh71-objects.cmake` and `configs/gr740-objects.cmake` are compile-only entry points requiring an external compiler and reviewed flags; neither was exercised here (`ports/leon3/build.sh` is a separate emulator-scoped build and does not use them). The QEMU `leon3_generic` register map in §2.3 comes from the emulator model only and provides no GR740 evidence. No shared C interface across architectures implies binary compatibility.

## 4. Target HAL/BSP contract (proposed, unimplemented)

| Producer → consumer | Proposed content | Rejection / loss behaviour |
|---|---|---|
| BSP → kernel | Monotonic elapsed ticks / fine counter, interrupt source and priority, reset class/cause, ECC class/location, clock calibration | Reject unregistered sources; record overrun; isolate uncorrectable region; no nested handling until reviewed |
| BSP → kernel | Trap entry, register-window/spill/fill handling, FPU ownership, interrupt mask/restore, context switch | Invalid frame/restore → logged exception and safe reset/isolate per approved policy (J03) |
| BSP → kernel | Static task/exception stacks with bounds, idle context, MPU/MMU partition configuration | Violation traps; guard/high-water measurement during HIL (K11, M03) |
| BSP → kernel | Storage device read/write/erase/commit with power-fail semantics and CRC/journal support | Reject invalid ranges; quarantine corrupt region; preserve last verified image or remain inhibited (B03, F03) |
| Kernel/HAL → supervisor | Time-stamped health, reset reason, latched faults, mode events | Unknown/stale data treated invalid; no actuation |
| Supervisor → ADCS | Sensor ID, sequence, acquisition time, validity, calibration ID, attitude/rate in approved units | Discard stale/invalid/inconsistent inputs; no direct wheel drive by OBC (F05–F06) |
| EPS/thermal → supervisor | Channel, sample time, validity, mV/mA/charge/temperature, hardware trip bits | Unknown value never enables load/heater; independent cutouts override (F07–F08) |
| Supervisor → payload | Request ID, mode, band set, exposure units/time window, power/storage permits | Reject without all permits; duplicate IDs reconciled (F11) |
| PDHU ↔ OBC | Descriptor ID, ownership, sequence, capture time, CRC result, byte count, credits | Drop invalid descriptor; withhold credit when full; suspend capture before control service degrades (P01–P03) |
| FPGA → PDHU | Owned DMA span, sequence, completion, length, data check | Validate region/length before access; quarantine on timeout/mismatch; no OBC image copy (P02) |
| Ground ↔ communications | Versioned canonical bytes, identity, epoch, sequence, type, bounded length, payload, authenticator | No actuation until encoding, algorithm, replay persistence, authorization reviewed (F09–F10, S01) |

These are logical fields only. Endianness, exact lengths, validity encodings, rates, units, timeouts and transaction semantics require approved ICDs. No C struct is a wire format. Transport adapters must report capability, completion status and actual byte count with caller-owned buffers valid until completion or confirmed cancellation; unsupported functions fail explicitly.

### 4.1 Candidate device capability matrix (requires board confirmation)

| Interface | Chip-level candidate support to confirm | Required evidence before implementation |
|---|---|---|
| UART, GPIO, SPI, I2C | GR740 candidate peripherals (public summaries only) | Board schematic, pin mux, fitted devices, loopback HIL, error paths (H02) |
| CAN / CAN FD | CAN 2.0 candidate; CAN FD NOT assumed | Transceiver BOM/revision, bit timing, bus fault tests (H02–H03) |
| SpaceWire, Ethernet | Candidate interfaces | Network topology, routing, packet formats, throughput/error tests (H03) |
| ADC, PWM, RTC, timers, watchdog | Candidate timers/watchdog; exact fitted set TBD | Clock tree, watchdog wiring, calibration, independent expiry test (F02, K12, H03) |
| Memory ECC/error reporting | Candidate memory error correction | Error class/location registers, scrub policy, injected error HIL (M04) |
| Cache/DMA coherence | Candidate cache and DMA mechanisms | Coherency policy, ownership/partitioning, interference measurements (K13, M03) |

## 5. Current host-to-target gap summary

1. Host storage is volatile RAM; target needs non-volatile storage with certified power-loss behaviour and journaling.
2. Host IRQs are software flags; target needs reviewed trap table, window/FPU handling, interrupt masking and a bounded deferred-work mechanism.
3. Host tasks use OS threads with 1 MiB stacks; target needs statically allocated guarded stacks, exception stack, MPU/MMU partitions and measured high-water marks.
4. Host has no tick device or fine counter; target needs independent monotonic counters, calibration, drift and wrap handling.
5. No physical driver or board ABI is implemented. The separate QEMU LEON3 development port has emulated GPTimer0/IRQMP trap handling and polled UART only; it does not close these gaps. Draft `ports/gr740/startup.S`, `trap_table.S` and `contract.ld` are integration sketches assembled for syntax only (see [Ports-and-BSP.md](Ports-and-BSP.md)).
6. No hardware fault-injection path exists; HIL procedure is drafted but NOT EXECUTED (see [HIL-and-Test-Procedures.md](HIL-and-Test-Procedures.md)).

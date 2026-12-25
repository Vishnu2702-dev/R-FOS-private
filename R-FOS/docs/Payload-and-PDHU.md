# Payload and PDHU Architecture

Document 13 · R-FOS 0.2.0-host · Status: **architecture/requirements only**; no payload, FPGA, DMA, compression, storage or downlink code implemented. Requirements F11 and P01–P04 are OPEN.

## 1. Domain separation principle

TN-Scan-1 image data is high-volume and timing-critical. Image bytes must not traverse or reside in the OBC flight loop. The payload data handling unit (PDHU) is a separated domain:

```text
Detector / imager (PAN, multispectral, NIR)
        |
        v   controlled interface (mode, timing, exposure, readout)
Payload controller / FPGA ------------> PDHU acquisition & DMA
        ^                                     |
        | control/health                      | owned image buffers
        |                                     v
   OBC payload service <---- descriptors, credits, health, metadata
        |                                     |
        | (bounded commands/permits)          +--> optional compression/integrity
        v                                     +--> persistent storage (power-safe)
   Supervisor / comms scheduler <----- product priority <---- downlink scheduler
```

Only descriptor IDs, ownership state, sequence, capture time, CRC/integrity result, byte count, credits, health and bounded control cross between OBC and PDHU. No image payload bytes are copied into kernel memory, queues or OBC task buffers. Host queue/pool APIs are not a PDHU implementation.

## 2. Requirements and missing interfaces

- **P01 — isolation:** descriptor-only control, separate buffer ownership, reviewed memory/DMA containment. Evidence needs path review, saturation test showing control service unaffected, and absence of image-byte path in OBC.
- **P02 — acquisition integrity:** reviewed FPGA/DMA interface; owned DMA spans; verify region/length/sequence/completion and CRC/integrity metadata before accepting a product; quarantine on upset/truncation/timeout.
- **P03 — compression and persistence:** optional compression with integrity and explicit policy; persistent storage with power-loss-safe commit/recovery; interrupted commit leaves valid previous state or quarantines incomplete product without corrupting metadata.
- **P04 — scheduling/retry:** prioritise products (e.g., command/housekeeping priority first at OBC layer; within payload, critical/low-latency products vs bulk), retry within allocated downlink windows, bounded backlog accounting and link-loss policy.

Unknown and required from payload/PDHU authority (HW-012): detector/FPGA/PDHU part numbers and revisions, bus widths/clock, DMA architecture and IOMMU/containment, image dimensions/bit depth/bands, frame rates/data volumes, compression algorithm and integrity method, storage device geometry/endurance/power-fail behaviour, downlink windows and rates, product priority policy, metadata schema and time correlation.

## 3. Descriptor and ownership model (design intent)

### 3.1 Descriptor fields (logical, exact encoding TBD)

| Field | Purpose |
|---|---|
| `descriptor_id` | Handle for product/transaction; unique within generation/epoch |
| `owner` / `state` | Ownership and lifecycle: FREE, ACQUIRING, FILLED, VERIFIED, COMPRESSING, STORED, QUEUED_DOWNLINK, DOWNLINKED, FAILED/QUARANTINED |
| `sequence` | Monotonic per source/stream to detect loss/duplication/reorder |
| `capture_time` / `duration` | Time correlation and mode/exposure metadata |
| `mode` / `bands` / `exposure` | PAN / multispectral / NIR and acquisition parameters |
| `length_bytes` | Bounds for DMA/read/write; validated against buffer capacity |
| `integrity` | CRC/hash status, sequence/validation result, metadata version |
| `credits` / priority | Backpressure and scheduling class; no accept when insufficient storage/credits |
| `health` / error | Peripheral/FPGA/ADC/readout faults and quarantine state |

No native C struct is a wire/DMA format. Exact field layout, checksum polynomial/crypto hash, endianness and validity encoding require approved interface control documents.

### 3.2 Ownership rules

- Buffers are allocated and freed only by the PDHU domain; OBC never holds raw image pointers and cannot free/modify image memory.
- Ownership transfers are explicit and acknowledged; a descriptor cannot be written while OBC reads health/control fields; DMA spans are checked before use.
- Invalid descriptor, unexpected sequence, length mismatch, CRC/integrity failure, timeout or freed-while-busy → reject/quarantine; no partial product is marked valid.
- Backpressure: when storage/credits low, PDHU withholds credit and suspends capture before control service degrades; OBC rejects requests without all permits (mode, thermal, power, storage, readiness).
- Reset/restart: OBC cannot assume in-flight acquisition/compression/storage survived. Hardware state is reconciled before resuming; P03 interrupted-commit recovery restores last verified metadata/data.

## 4. Failure modes and required tests

| Failure / hazard | Design response | Required evidence status |
|---|---|---|
| DMA/FPGA completes partial/truncated transfer | Length/sequence/completion check, CRC/integrity fail → quarantine product, withhold credit | HIL upset/truncated transfer (OPEN) |
| Bit upset in image buffer/metadata | Integrity check at verify/compression/storage/downlink; sequence/metadata checks | HIL fault injection/ECC if available (OPEN) |
| Compression error | Per-product integrity preserves detection; retry/uncompressed fallback per approved policy | Fault injection/target test (OPEN) |
| Power loss during storage commit | Atomic metadata commit/journal; previous valid state or quarantine incomplete; no silent corruption | Interrupted commit at every point (OPEN) |
| Storage full/backlog | Withhold credits, priority scheduling, oldest/lowest-priority product policy (mission-approved), never corrupt control | Backlog/soak/saturation test (OPEN) |
| Downlink loss/window change | Bounded retries within window, preserve stored product, link-timeout policy | Link loss/saturated downlink HIL (OPEN) |
| Payload saturation starves command/housekeeping | Reserved OBC/comms resources; PDHU isolated; credits limit payload control traffic | Saturation latency evidence (OPEN; risks RSK-013 and RSK-007) |
| Malicious/corrupted DMA into OBC memory | Memory protection/DMA containment; descriptor-only boundary; quarantine | Target MPU/MMU/DMA HIL (M03/P01 OPEN) |
| Mode abort / partial capture | Abort per mode, discard/quarantine incomplete product, restore idle state | Mode-specific abort HIL (OPEN) |
| Split/restarted OBC issues duplicate request | Request IDs/epoch/capabilities; PDHU idempotency/status reconciliation | Redundancy/recovery test (OPEN) |

## 5. Scheduling and product prioritisation concept (P04)

- OBC command/housekeeping and link supervision must use resources (CPU, memory, transport, scheduling) reserved independently from bulk payload traffic.
- Within PDHU, assign product priorities reflecting mission value/latency (e.g., critical event/low-volume telemetry products over bulk PAN/NIR imagery) and allowed age; ensure high-priority control/health responses are never queued behind bulk storage/downlink work.
- Retry policy bounded by attempts, time/window and storage pressure; never replay uncertain non-idempotent operations without status reconciliation.
- Downlink scheduler chooses products within approved windows; metadata/health first where required; deletes/overwrites only per approved retention policy.

Exact priority classes, quotas, retention and retry counts require mission analysis; no values are invented here.

## 6. Current implementation and verification status

- No files exist beyond `pdhu/README.md` and `flight/payload/README.md`.
- Host kernel tests (`channels`, `stress`, pool) demonstrate bounded queues/memory in the kernel model only and say nothing about PDHU throughput, DMA, storage or product integrity.
- No FPGA/HDL, DMA engine, compression code, persistent storage driver or downlink scheduler is in this repository.
- All P01–P04, F11, P02/P03 hardware HIL and fault-injection tests are OPEN; no bandwidth, storage or real-time claims are made.

## 7. Required inputs and exit conditions

Inputs: approved detector/FPGA/PDHU interfaces and schematics, image formats/rates, compression/integrity standard, storage hardware/power-fail model, downlink budget/ICD, product priority/retention policy, memory/DMA containment design and HIL equipment.

Exit evidence: descriptor-only path review; saturation test proving command/housekeeping latency unaffected; DMA/integrity fault tests; interrupted-commit/power-loss tests; backlog/downlink-loss tests; independent review of raw traces. None is satisfied at this milestone.

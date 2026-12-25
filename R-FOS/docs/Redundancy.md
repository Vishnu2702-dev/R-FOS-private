# Redundant OBC and Fencing Architecture

Document 14 · R-FOS 0.2.0-host · Status: **architecture/requirements only**; no redundancy arbitration, peer protocol, checkpoint or fencing code implemented. Requirements R01–R02 are OPEN.

## 1. Problem and safety objective

TN-Scan-1 proposes a redundant OBC pair (A and B). The central hazard is not merely failure of one OBC but **split-brain**: both computers believing they may issue commands or drive shared buses/actuators. Software-only voting is insufficient if a common fault, corrupted memory, stale peer or compromised state is shared. The design therefore requires an external hardware arbiter with physically exclusive enable lines and persistent monotonic epoch, plus explicit inhibit evidence.

No redundant hardware, arbiter, checkpoint store, electrical grant/readback path or peer transport has been supplied (HW-014). All statements below are proposed architecture.

## 2. Proposed architecture

### 2.1 External arbiter (hardware root of authority)

- Owns mutually exclusive command-authority enables to OBC A and OBC B and a persistent monotonic epoch/sequence space that survives resets/power cycles.
- On reset/boot, **grants neither OBC**; boot does not confer command authority.
- Grant requires both OBCs/arbiter to satisfy approved conditions; ambiguous state, missing enable readback, stale/inconsistent checkpoint or exhausted epoch **inhibits both**.
- No automatic switchback to the previously failed OBC without controlled recovery and explicit grant epoch.
- Arbiter itself is a single point of failure; its failure modes should default to inhibit. Independent watchdog, clock and power domains must be shown by schematics/analysis to be genuinely independent (common cause remains a hazard, RSK-002/RSK-008).
- Fencing must cover shared buses, DMA, payload/communications paths and actuator enables, not only a logical "master" flag; readback must confirm the losing side is actually quiescent/isolated before grant.

### 2.2 Warm-standby roles and peer protocol

- **Active:** OBC holding current valid grant epoch; issues commands within mode/authority limits; sends to peer: firmware/configuration digest, mode, command sequence high-water marks, command completion journal, epoch, health and checkpoint freshness.
- **Standby:** OBC not holding grant; validates peer firmware/config digest, epoch, health, checkpoint integrity/freshness; observes peer liveness; cannot issue actuation commands; maintains readiness for controlled recovery.
- **Checkpoints:** periodically capture/commit consistent state (mode, high-water sequence marks, completed command journal, pending non-idempotent action status, health, config digest) to a location writable/readable by recovery path with integrity/version/epoch/freshness metadata. Checkpoint commit must be power-safe and not expose secrets.
- **Failover sequence (proposed):**
  1. Detect active loss/timeout/fault; arbiter immediately inhibits both outputs and confirms electrical readback.
  2. Revoke old epoch; no peer timeout alone grants authority.
  3. Verify candidate's configuration matches approved baseline; validate peer/checkpoint integrity, epoch and freshness.
  4. If fresh valid checkpoint exists, perform controlled recovery boot/reconciliation; if absent/stale/mismatched, require cold recovery/operator-approved path.
  5. Reconcile any uncertain non-idempotent action using subsystem readback/operator decision; never blindly replay.
  6. Validate candidate health, configuration, hardware state and inhibits released only per approved sequence; arbiter increments epoch and grants one OBC.
  7. No automatic switchback.

### 2.3 Reconfiguration and compatibility

- Both OBCs run approved, accounted firmware/configurations with verifiable identity/digest. A mismatch blocks grant or forces controlled recovery as defined by mission authority.
- Updates occur one OBC at a time through trusted update path (Security.md); standby must not assume peer healthy merely because it responds. Failure during update/recovery must keep outputs inhibited.
- Epoch exhaustion, clock skew, reset loops, split firmware version, stale checkpoint replay and lost readback all default to both-inhibited or recovery-safe.

## 3. Requirements mapping and missing evidence

| Requirement | Intent | Current status |
|---|---|---|
| R01 | Permit only one fenced OBC to issue commands; inhibit both on ambiguous grant | OPEN; no arbiter/hardware/protocol code |
| R02 | Check peer configuration and checkpoint freshness before controlled recovery boot | OPEN; no peer/config/checkpoint implementation |

Missing hardware/inputs: redundant OBC boards and interconnect, arbiter design/part, enable and readback wiring, epoch persistent store, shared-bus/DMA isolation mechanism, watchdog/reset/power independence analysis, checkpoint non-volatile storage, peer transport, secure update/key handling, orbit-level common-cause/radiation analysis. See `registers/hardware_dependencies.csv` HW-013–HW-015 and `risks.csv` RSK-008.

## 4. Verification plan (none executed)

Required before any redundancy credit:

- **Bench/schematic proof** of independent clock/watchdog/reset/power domains and mutually exclusive enable/readback; independent review.
- **HIL fault-injection campaigns:**
  - simultaneous boot; both boot with no grant;
  - split-brain stimulus: each OBC attempts commands while grant belongs to other; verify losing side inhibited;
  - failed/ambiguous inhibit and missing readback → both inhibited;
  - active loss/timeout at various stages; verify epoch increment, inhibit-both before new grant;
  - stale, corrupted, missing or mismatched checkpoint/firmware/config → recovery blocked or cold path, no unsafe resume;
  - reset during checkpoint/update/commit; power loss at every commit point;
  - epoch exhaustion, clock skew, peer loss/recovery, repeated switch attempts (no automatic switchback);
  - replay of old epoch/checkpoints and pending command high-water marks;
  - shared bus/DMA contention with losing OBC attempting access;
  - common-cause failure analysis (e.g., shared power/clock fault surviving both).
- **Witness/evidence:** raw synchronized traces, calibrated times, injector log, independent review, requirement trace closure R01–R02. All currently NOT EXECUTED.

## 5. Implementation status

No C source exists in `flight/supervisor/` (only README) or any redundancy module. The host kernel's single-core task model does not implement or verify peer protocol, epoch, fencing or checkpoint logic. No `R-FOS-BOOT-LEON4`, redundancy firmware or hardware claim is made.

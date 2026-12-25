# Bootloader, Secure Update and Security Architecture

Document 10 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: architecture/requirements only; **no bootloader, crypto, key service, command authentication or update code is implemented**. The LEON3/QEMU development boot image is loaded directly by QEMU and is not a secure bootloader.

## 1. Scope and honest status

TN-Scan-1 requires trusted startup, authenticated updates, authenticated commands, replay protection, key custody and redundancy authority. In this repository:

- `bootloader/README.md` and `security/README.md` are placeholders linking to requirements.
- No image parser, signature verification, cryptographic primitive, key store, anti-rollback counter, command decoder, replay journal, authenticated telemetry or provisioning tool exists.
- The QEMU `leon3_generic` development boot image (ADR-0008) is loaded directly by QEMU `-kernel` with no bootloader, signature verification, rollback counter, recovery path or key handling; it is not secure boot or update evidence.
- Host tests and QEMU development self-tests do not test security properties. The host `rf_store` and the QEMU dev image's kernel storage tests use volatile RAM (`hal/host.c`), which cannot demonstrate persistence or rollback resistance.
- No cryptographic algorithm, key size, certification (e.g. FIPS/Common Criteria) or compliance claim is made. Algorithm selection and approval are OPEN.

Requirements B01–B03 and S01–S02 are **OPEN**; see [Trace.csv](../requirements/Trace.csv).

## 2. Threat model (initial, to be refined with mission security authority)

Assets: boot images and configuration, update packages, anti-rollback state, command authority and sequence/epoch state, telemetry integrity, key material/handles, payload command metadata, redundancy grant/epoch state, fault/reset logs.

Adversaries / hazards to consider:

- Forged or modified command frames, replayed across resets, duplicate/out-of-window commands, role escalation, malformed bounds/lengths.
- Corrupted or malicious boot/update image, downgrade to vulnerable version, interrupted update/power loss, reset storm during verification.
- Stolen or misused credential, unauthorized key rotation/revocation, secret leakage via logs or telemetry.
- Corrupted volatile/Non-volatile state, malicious DMA or memory corruption, common-cause fault affecting both OBCs, split-brain granting both command authority.
- Supply-chain or build compromise; unaudited configuration/toolchain changes.

Assumed physical protections (must be validated by hardware/security review, not yet available): physical root/anchor integrity, access control during provisioning, trusted time/ephemeris policy, isolated key storage/custody, board-level debug disable, radiation/SEU effects assessed separately.

## 3. Boot and trusted update architecture (design intent)

### 3.1 Startup sequence (B01–B03)

1. **Immutable startup/verifier** runs from protected boot media or immutable ROM/trust anchor. It initialises minimal clocks/watchdog/SRAM, records reset cause, and owns image selection; ordinary application tasks cannot select the boot image.
2. **Candidate image verification:** bounded image length/headers, hardware identity, image role (primary/recovery), version floor and signed manifest covering all executable bytes; verify signature/hash with an approved crypto provider before any execution; verify again at boot as required by the chosen chain.
3. **Selection:** boot the highest admissible verified image subject to anti-rollback floor and recovery rules. No unverified fallback. Failed verification records cause/version/failure counter and tries the bounded recovery path; retry count bounded and persistent across reset.
4. **Hand-off:** disable/relinquish unneeded boot interfaces, configure memory protection, transfer control with a defined boot parameter block; kernel starts in Safe/Inhibit state until supervisor health/authority gates pass.
5. **Power loss / reset storm:** atomically commit state; on interrupted commit select the last independently verified admissible image or remain inhibited. Exhausted retries or corrupt metadata triggers recovery authorization or inhibited state.

### 3.2 Staged updates (B03)

- Updates are staged to inactive storage and verified by the boot/verification domain before commitment. Header/manifest binds target hardware, role, version, length, digest and signature.
- Anti-rollback version state and update outcome are committed atomically **after** acceptance; power loss at every commit point must leave a recoverable last-known-good state or inhibited recovery.
- Separate recovery authorization/key path from normal update path. Downgrade/version-floor, replay of old update, mismatched board identity and partial writes must reject.
- A/B or active/recovery partitioning, flash/NVRAM geometry, erase/write endurance, ECC and boot ROM capabilities depend on hardware selection (HW-013, B01–B03).

### 3.3 Verification roadmap

- Host-side model tests and the QEMU LEON3 development boot are insufficient for boot trust; final evidence requires an approved target or controlled platform with boot ROM/flash/security model, power-cut injection at every commit, invalid image/signature/version/reset storm tests, anti-rollback and recovery-path witnesses, fault injection and independent review.
- Until then, no boot or update functionality is claimed.

## 4. Command, telemetry and key security architecture (design intent)

### 4.1 Ground/space command path (S01, F09–F10)

- Wire format is a versioned, canonical byte encoding (no native C structs), with bounded lengths, target identity, epoch, sequence, command type, role/permission, payload and authenticator. Exact packet standard (e.g. CCSDS/Space Packet) and canonical test vectors are OPEN (HW-011).
- Receiver checks framing/length/bounds, target/identity, epoch, sequence/role/mode permissions and authenticator before durable decision/action. Duplicate handles must be safe/reconciled; stale/out-of-window/replayed commands reject; replay state survives reset via persistent journal/epoch (B03/S01).
- Commands requiring actuation must pass authority fencing and hardware interlocks; rejected commands record non-secret audit outcome. Non-idempotent actions with uncertain completion require subsystem readback or operator decision, never blind retry.
- Link timeout and loss enter approved autonomy/link-loss policy; command queues prioritise command/housekeeping above payload under saturation.

### 4.2 Key management (S02)

- Key service exposes opaque key handles to callers; raw keys never enter commands, logs, telemetry, crash dumps or ordinary task memory. Operations: provisioning, verification/authentication, rotation, revocation, version selection; audit records identify key ID/revision without secrets.
- Hardware root of trust/key store, provisioning ceremony, access control, zeroisation, rollback of key revisions, dual-control and recovery authorization are required; none exists here (HW-015).
- Rotation/revocation must be atomic with respect to command acceptance; revoked/unknown key IDs reject; compromised-key recovery procedure requires mission security authority.
- Algorithm/crypto provider selection, side-channel and fault-injection resistance must be independently assessed; no certification claim is made.

## 5. Redundancy and authority security (R01–R02)

See [Redundancy.md](Redundancy.md). Key points: external arbiter owns mutually exclusive enable lines and persistent monotonic epoch; boot grants neither; ambiguous/stale/inconsistent state inhibits both; active sends configuration digest, mode, journal high-water marks, epoch, health/freshness; standby verifies integrity and age and cannot replay pending non-idempotent actions; fencing covers buses and DMA; independent clocks/watchdog/reset/power domains need schematic proof. Common-mode software/hardware failures remain hazards.

## 6. Current implementation and evidence status

| Area | Current state | Requirement |
|---|---|---|
| Boot startup/image load | Not implemented; QEMU dev image (`ports/leon3`) is loaded directly via QEMU `-kernel` with no bootloader/authentication; draft GR740 assembly is syntax-only | B01 |
| QEMU development boot security | None; no image authentication, anti-rollback, signed update, persistent state or key handling; emulator-scoped demonstrator only | B01–B03, S01–S02 |
| Image authentication/recovery retries | Not implemented; no crypto provider | B02 |
| Signed update/anti-rollback/journal | Not implemented; storage is volatile 4096-byte RAM | B03 |
| Command authentication/anti-replay | Not implemented; architecture only | S01 |
| Key handles/rotation/revocation/audit | Not implemented | S02 |
| Telemetry/command canonical vectors | Not implemented; wire standard unspecified | F10 |
| Redundancy/fencing | Architecture only | R01–R02 |

## 7. Control of security claims

No statement in this repository should be read as a security certification, cryptographic strength claim, tamper-proofing claim or compliance statement. Any future claim requires: approved threat model and security requirements, controlled crypto implementation or validated module, hardware root/key-store evidence, target/HIL negative tests, key-custody audit and independent security review.

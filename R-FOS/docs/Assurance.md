# Assurance, Standards Applicability and Risk

Document 19 · R-FOS 0.2.0-host + dev-leon3-qemu · Status: preliminary applicability and risk assessment only. **No compliance, certification or qualification claim is made.**

## 1. Assurance posture

R-FOS 0.2.0-host is a first-party engineering baseline with host-simulation evidence; `dev-leon3-qemu` adds a separate first-party emulator-scoped development boot demonstrator (QEMU `leon3_generic`, cooperative, flat-register, uncalibrated). Neither is a certified or flight-assured product. The evidence-first rules are recorded in ADR-0007 and ADR-0008: HOST requirements map to executed CTest cases; OPEN requirements have no credit; QEMU development checks live in supplementary `Trace-QEMU.csv` and close no normative requirement; unavailable hardware/timing/security/qualification tests are explicitly NOT EXECUTED; final release packages are withheld until genuinely complete.

Assurance authorities and mission owners must still define: safety criticality allocation and hazard analysis, applicable standards tailoring, verification independence, development assurance levels, tool qualification/approval, coding-standard deviations, configuration/change control approval, radiation/parts assurance and acceptance authority. None of these approvals exists here.

## 2. Standards applicability matrix (preliminary, no tailoring approved)

| Reference (candidate) | Locus / relevance | Assessment and missing evidence | Status |
|---|---|---|---|
| ECSS-E-ST-40C Rev.1 (2025) | Software requirements, design, verification, delivery | Draft SRS/architecture/trace exist for host subset; complete clause matrix, tailoring, deliverable cross-references and independent review missing | OPEN (V01) |
| ECSS-Q-ST-80C Rev.2 (2025) | Software product assurance, criticality, dependability | Use of system hazards to classify components missing; no PA plan, independent assurance or product assurance records | OPEN |
| ECSS-Q-ST-30C Rev.1 (2017) | Dependability, FDIR, reliability | No accepted reliability budget, failure mode analysis, FDIR hazard closure or quantitative availability evidence | OPEN |
| ECSS-Q-ST-60-15C Rev.1 (2025) | Radiation hardness assurance | No orbit environment, part/lot data, radiation report or board mitigation evidence | OPEN |
| NASA NPR 7150.2D / NASA-STD-8739.8B | Software engineering/assurance and independent verification | No controlled classification, bidirectional hazard links, independent coverage assessment, appointed IV&V authority | OPEN |
| MISRA C:2025 | C coding standard | Controlled rules not acquired; compiler warnings/static analysis do not establish MISRA compliance; no deviation process | OPEN |
| SEI CERT C (2016) | Secure coding, e.g., INT30-C, ARR30-C | Partial review of unsigned wrap/bounds in host kernel; no complete ruleset assessment or secure-coding audit | OPEN |
| NIST SP 800-193 (informed reference) | Platform firmware resiliency: protect, detect, recover | Architecture references only; no boot/update/crypto implementation, no hardware root of trust or recovery verification | OPEN |
| Security certification (e.g., FIPS/CC) | Crypto/key handling | No crypto algorithm/provider/key store exists; no certification claim | NOT APPLICABLE/NOT CLAIMED |

Standards texts/loci must be re-verified by the assurance authority before contract use; this table is not legal or certification advice.

## 3. Risk register summary

Full register: `registers/risks.csv` (15 open risks). Key risks:

| Risk ID | Description | Severity | Primary mitigation / status |
|---|---|---|---|
| RSK-001 | Host simulation or QEMU LEON3 development-boot evidence mistaken for target/flight readiness | High | Explicit HOST/OPEN and QEMU-DEV separation; ADR-0007/0008; FRA says NOT FLIGHT READY; final packages withheld |
| RSK-002 | No approved GR740 board/BSP/TRM/SPARC C compiler/HIL bench | Critical | Hardware dependency register; draft GR740 assembly only; local GCC/QEMU are LEON3 dev only, not GR740 credit; acquire approved hardware/toolchain |
| RSK-003 | POSIX host threads/1 MiB stacks differ from target resources | Low/Medium | Documented host-only model; target stack sizing open K11 |
| RSK-004 | Cooperative no-preemption host model could hang tests or hide timing faults | Medium | 30 s timeouts, explicit limits; target pre-emptive port K10/K13 required |
| RSK-005 | Pool guards cannot detect all corruption (interior/concurrent/stale/ECC/DMA) | Medium | Quarantine + tests; M03/M04 open; guards documented as diagnostics only |
| RSK-006 | Single-held-mutex restriction may force awkward/unsafe concurrency designs | Medium | Documented RF-005; architecture decision before mission freeze |
| RSK-007 | Volatile storage/software IRQ/no hardware watchdog provide no persistence/fault evidence | High | F02/F03/H01–H04 open; HIL/NVRAM/watchdog required |
| RSK-008 | Absent boot trust, auth, anti-rollback, fencing, recovery could allow unsafe authority | Critical | Requirements B01–B03/S01–S02/R01–R02 open; security architecture only |
| RSK-009 | Windows port, Zig cross checks and upstream historical evidence unverified | Medium | Not credited; recorded NOT EXECUTED |
| RSK-010 | Mission parameters, ICDs, budgets, safe limits unavailable | High | Hardware dependencies HW-008–HW-015; requirements OPEN |
| RSK-011 | Trace/host test counts misread as mission-readiness percentage | Medium | Reports pair counts with OPEN status; no readiness percentage derived |
| RSK-012 | No accredited independent human verification (AI engineering may share blind spots) | Medium | First-party limitation stated; invite independent review; reproducible digest/harness |
| RSK-013 | Payload/PDHU bulk traffic/storage backlog starves command/housekeeping or corrupts products | High | Descriptor isolation, reserved resources, credit/backpressure, HIL saturation/interruption open |
| RSK-014 | Non-preemptive host tests pass while hidden scheduling/timing defects await target | Medium | Explicit host limits, timeout, target pre-emption/timing tests |
| RSK-015 | QEMU `leon3_generic` cooperative flat-register development boot evidence mistaken for GR740/LEON4 target, pre-emption, calibrated timing, security or flight evidence | High | ADR-0008 scope; emulator-only banner and `not_verified` list; supplementary QEMU-DEV trace; no normative requirement closed; final target/flight packages withheld |

## 4. Defect and deviation status

Current audit/defect register (`registers/defects.csv`) has 18 entries: 8 REVE-OS findings (external archive; unremediated) and 10 R-FOS baseline/dev-boot findings. In 0.2.0-host and `dev-leon3-qemu`:

- **Fixed and host-verified:** RF-002 (equal-effective-priority waiter ordering; baseline failure reproduced), RF-003 (pool guard coverage/overrun/quarantine; baseline probe reproduced).
- **Partially fixed / host-only:** RF-001 (POSIX host port added; separate QEMU LEON3 dev demonstrator is emulator-only; Windows and GR740 target still unverified/open), RF-008 (POSIX tooling verified; QEMU dev runner/capture verified in `leon3_generic`; Windows/target not executed).
- **Fixed and emulator-dev verified (self-test support only):** RF-010 (`wait_physical_tick_and_advance` resynchronizes accounted GPTimer count; no kernel change or target credit).
- **Implemented, inspection-verified, test gap open:** RF-004 (missed counter saturation; dedicated near-`UINT64_MAX` test not reachable via public advance).
- **Tracked/superseded:** RF-009 (upstream audit claim A04 not reproducible). 
- **Open limitations/design gaps:** RF-005 (single mutex), RF-006 (volatile HAL/persistence/IRQ), RF-007 (mission/boot/security PDHU unimplemented).

No deviation from a certified standard is claimed because no certification baseline exists.

## 5. Verification independence and evidence integrity

- All 0.2.0-host and `dev-leon3-qemu` evidence is **first-party engineering verification** produced by the programme's own harness; this is not accredited independent verification (V01/V04/V05 OPEN).
- Evidence integrity relies on normalized source hashes, tool versions, UTC timestamps, raw JUnit outputs, trace checks and immutable baseline archive hashes for the host baseline, and on reproducible ELF/BIN hashes, raw serial transcripts, normalized repeatability checks and machine-readable scope limits for the QEMU development boot. See `releases/evidence/2026-12-24-host-macos-arm64/` and `releases/evidence/2026-12-24-leon3-qemu/`.
- The LEON3/QEMU development boot is emulator-scoped, cooperative, flat-register and uncalibrated; it is not a GR740 target BSP, pre-emption, timing, security or flight-assurance result.
- Historical upstream Windows evidence and unrun Zig/Cortex-M7 object checks are not credited. REVE-OS host/shim results are audit-only and not transferable to this product.
- Known evidence limitations: no formal coverage metric (statement/branch/MC/DC), no structural coverage tool, no independent oracle/randomized differential testing, no long-duration soak, no target measurements; QEMU raw timer counts vary across runs and only normalized functional output is identical. These are OPEN assurance gaps.

## 6. Assurance exit criteria before flight claim

1. Approved system hazard analysis, safety-criticality allocation, assurance levels and standards tailoring (V01).
2. Approved mission/board/ICD/security inputs and frozen configuration baseline.
3. Complete target port and HIL evidence for all OPEN requirements with calibrated, witnessed raw data and independent review (V03–V04, HIL matrix).
4. Full traceability including hazards, verification results, coverage, deviations and independent assessment (V05).
5. Controlled build from tagged source with SBOM, toolchain qualification/approval, reproducible hashes and signed release authorization.
6. Independent safety/security/quality authority approval; no item waived without documented rationale.

None of these criteria is met at R-FOS 0.2.0-host or by the `dev-leon3-qemu` emulator demonstrator; see [Flight-Readiness-Assessment.md](Flight-Readiness-Assessment.md).

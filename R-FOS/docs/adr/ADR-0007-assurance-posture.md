# ADR-0007 — Evidence-first assurance posture; no compliance or flight claims

- Status: Accepted (2026-12-24)
- Related: `docs/Assurance.md`, `requirements/Trace.csv`, `registers/evidence.csv`, `docs/audit/`

## Context
The programme brief requires evidence-first discipline, explicit HOST vs target status, traceability and no fabricated compliance/flight claims. The upstream R-FOS archive already followed a similar posture; REVE-OS contained broader unverified/untested claims and missing raw evidence. The current environment lacks target hardware, toolchain and many mission inputs.

## Decision
- Treat `requirements/Trace.csv` as normative for this increment: HOST rows must map to executed CTest cases; OPEN rows must not be claimed as done. No simulation test closes a target requirement.
- Verification evidence must come from commands actually run on the recorded host, with tool versions, timestamps, normalized source hashes, outputs and pass counts in machine-readable form (`build/verify/verification.json`).
- Label all target/assembly evidence as assembly-only/NOT EXECUTED as applicable; label HIL as unexecuted; do not claim standards compliance (DO-178C, ECSS, etc.), WCET bounds, cryptographic certification, hardware execution or flight qualification.
- Findings and deviations are recorded in registers; closed items require reproduction/regression evidence. Final deliverables (flight archives, certification-style PDF/XLSX reports, bootable images) are produced only when the corresponding verification exists.
- For this milestone, deliver an honest host-verified source baseline (`R-FOS 0.2.0-host`) and engineering evidence; defer final packaged deliverables until completeness.

## Consequences
- Documentation may report incomplete scope and OPEN items; that is required, not a failure to hide.
- Verification scope is explicitly POSIX host simulation on macOS arm64; results do not transfer to target timing or hardware.
- Trace/open counts are reported with test counts, never converted into mission-readiness percentages.

## Alternatives rejected
- Estimate unavailable measurements or copy upstream Windows results as current evidence: rejected.
- Produce final zips/PDFs labelled complete now: rejected because target, mission, security and qualification requirements are OPEN.

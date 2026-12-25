# ADR-0001 — Select R-FOS as programme foundation

- Status: Accepted (2026-12-24)
- Decision owners: Engineering (AI organisation acting for Rêve Spatial Aerospace)
- Related: `docs/audit/Comparison.md`, `registers/migration.csv`

## Context
Two archives were supplied. Audit A (`REVE-OS Claude.zip`) is a broad research platform with a cooperative kernel and reproduced P0 defects in time/re-entrancy/identity. Audit B (`Reve Chat GPT.zip`, R-FOS 0.1.0-host) is a compact deterministic host kernel with honest scope boundaries, 13 reproducible host tests after a POSIX adapter, and three bounded defects (two reproduced by failing probes, one inspection-only). Neither has target capability.

## Decision
Use R-FOS as the foundation repository (`R-FOS/`, version 0.2.0-host). Copy only reviewed R-FOS kernel/HAL/test structure; rewrite programme documentation and registers; do not copy or link any REVE-OS source, binaries, generated artefacts or documentation claims. Treat REVE-OS as an external research reference only.

## Consequences
- Small, auditable host kernel retained; fixes can be verified with deterministic tests.
- REVE-OS flight/ground/Rust breadth is not available in the programme; mission functions must be built deliberately.
- All target, persistence, security and mission requirements remain OPEN.

## Alternatives rejected
- REVE-OS as foundation: cooperative-only execution, reproduced time/tick/handle/heap defects, missing evidence and much larger unverified surface.
- Clean-sheet rewrite: unnecessary; R-FOS kernel/API is small enough to harden incrementally.

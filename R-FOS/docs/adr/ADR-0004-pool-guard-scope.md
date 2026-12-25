# ADR-0004 — Software pool guard scope and honesty about containment

- Status: Accepted (2026-12-24)
- Related: `memory/pool.c`, `include/rf_pool.h`, `tests/unit/pool.c`

## Context
The 0.1.0 pool placed a single trailing 32-bit canary after a 128-byte block and validated it only on release. A reproduced probe showed a write one byte past a 1-byte request still returned `RF_OK`. The code is a software test allocator, not an MPU/MMU, yet "guarded pool" wording could overstate protection.

## Decision
- Validate a leading canary, a trailing canary, the stored requested length and poisoned bytes between requested length and fixed capacity (`RF_BYTES=128`).
- On any mismatch, quarantine the block permanently until shutdown/reset, clear its ID, decrement `used`, increment `quarantined`, and return `RF_CORRUPT`.
- Provide `RF_INJECTION`-only helpers (`rf_damage_guard`, `rf_damage_head`) for fault-injection tests; test in-block overrun directly through the returned data pointer.
- Document explicitly that writes within the requested region, concurrent writes during use, stale pointers into reused blocks, hardware ECC/MPU/MMU containment and DMA corruption are **not** covered.

## Consequences
- Head, tail and requested-size overrun corruptions in a completed block are detectable at next validation/release and the block is not reused.
- Guard checks are not a security or safety barrier; requirements M03/M04 remain OPEN. No performance/WCET claim is made.

## Alternatives rejected
- Full redzones with OS guard pages per allocation: inappropriate for fixed-size target pool and host-dependent.
- Claim existing tail guard sufficient: contradicted by reproduction RFB-03.

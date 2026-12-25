# Evidence bundle — LEON3/QEMU development boot (2026-12-24)

Scope: **QEMU `leon3_generic` (LEON3/SPARC V8 emulator) development boot only.** Not GR740/LEON4 hardware, not pre-emptive, not register-window/FPU complete, not calibrated timing, not boot-trust/security and not flight qualification.

This bundle was produced by:

```sh
cd R-FOS
python3 -B ports/leon3/capture_evidence.py --runs 10
```

on macOS 27.2.1 arm64 (Python 3.9.6), using locally built GNU GCC 14.2.0 `sparc-elf` / GNU binutils 2.43 and Homebrew QEMU 11.2.0 `qemu-system-sparc` (`/opt/homebrew/bin`). Host verified with the controlled QEMU development runner; raw logs are unmodified.

## Files

- `target_verification.json` — machine-readable record (schema `rfos-leon3-qemu-evidence-1`): scope, tools, build flags, image hashes, ELF layout/key symbols, boot assertions, phase results, repeatability details and explicit `not_verified` list. It links to `requirements/Trace-QEMU.csv` (supplementary emulator-development trace; normative `requirements/Trace.csv` remains 20 HOST / 38 OPEN).
- `boot-serial.txt` — canonical serial transcript from the controlled QEMU boot, 1,192 bytes, SHA-256 `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82` (final GPTimer interrupt count 16). Contains the banner, 12 phase result lines and final PASS summary.
- `qemu-repeatability.txt` — canonical plus ten repeat runs; all exit 0 and pass all phases after masking uncalibrated timer counts. Functional normalized transcript is identical across runs (SHA-256 `014bc9918583c58f86697a5f15dd6e2fb170f36c4f21dd4371c97297338097d8`); raw transcripts had two variants differing only in final GPTimer interrupt count (16 or 17).
- `build.txt` — tool versions, primary build log, clean rebuild into a second directory, and byte-identical ELF/BIN comparison.
- `elf-info.txt` — `readelf -h/-l/-S`, `size -A` and `nm -n` key layout for the ELF; image entry `0x40000000`, ELF32 MSB SPARC executable.
- `rfos-leon3.map` — linker map from the controlled build.

Controlled images live in `releases/boot/leon3-qemu/` (copied from the primary build):

- `rfos-leon3.elf` SHA-256 `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3` (253,936 bytes);
- `rfos-leon3.bin` SHA-256 `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b` (45,056 bytes).

The reproducible development boot package is `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip`.

## Scope reminders

- The emulated GPTimer0 nominal ~1 ms period is not calibrated spacecraft time. Raw interrupt counts depend on host/QEMU scheduling and are not deterministic; only the functional transcript after normalizing counts is claimed identical.
- The boot loop advances kernel time explicitly with `rf_advance(1)` after observing an emulated timer interrupt; this is cooperative evidence, not pre-emption or autonomous scheduler-tick evidence.
- Phase 8 exercises `missed=1` and `UINT64_MAX` tick rejection; it does not close the RF-004 near-`UINT64_MAX` missed-counter saturation test gap.
- No normative target requirement (K10–K13, J02–J03, H04, B01 or any other OPEN row) is closed by this bundle.

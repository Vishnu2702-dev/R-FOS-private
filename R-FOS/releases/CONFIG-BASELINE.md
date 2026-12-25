# Configuration Baseline — `CFG-RFOS-0.2.0-host-2026-12-24` + `dev-leon3-qemu`

Status: **interim controlled host-simulation baseline plus separate emulator-scoped LEON3/QEMU development boot increment; not a flight release and not independently approved.**
Tree: `R-FOS/` (not a Git worktree). Date: 2026-12-24.

## 1. Identity

| Item | Value |
|---|---|
| Project | Rêve Flight Operating System (R-FOS), TN-Scan-1 programme |
| Version | `0.2.0-host` (`project(RFOS VERSION 0.2.0)`) host-simulation baseline; separate `dev-leon3-qemu` emulator development boot increment (not a flight/target version) |
| Baseline ID | `CFG-RFOS-0.2.0-host-2026-12-24` (host baseline), with dated `dev-leon3-qemu` evidence/artifacts (2026-12-24) |
| Original Archive A (preserved, not migrated) | `../REVE-OS Claude.zip` SHA-256 `88af6690ae8c5e5861a96dc65355bc16e8fabf4b447572323963f52ddeecec93` |
| Original Archive B (selected foundation) | `../Reve Chat GPT.zip` SHA-256 `e6c4c56e906a830ca7c89e95af40489e8be7bfb0cd207438cee760c343311e10` |
| Normative requirement baseline | `requirements/Trace.csv` SHA-256 `a624fae7c085f5ab62fc26663dab65206b349b26dfad31244e3c37ebf9d2a185`; 58 rows = 20 HOST / 38 OPEN |
| Supplementary emulator trace | `requirements/Trace-QEMU.csv` SHA-256 `ded5f9500e6795464c8fa43b904ae432ebe7bef135fc02e6c88aafcdb5449724`; 16 QEMU-DEV checks (QEMU-01..16); closes no normative requirement |
| Machine-readable baseline register | `registers/config_baseline.csv` (CFG-001..CFG-058) |
| File integrity manifest | `releases/SHA256SUMS` over all programme files except `build/` outputs, `.DS_Store` and itself (144 entries; generated after these baseline records are finalized) |
| Controlled host evidence JSON | `releases/verification.json` SHA-256 `f14e4077df1883b191877377d65d015d647f28630eaab9da73755db39171cf2d` (identical to evidence bundle copy) |
| Controlled QEMU evidence JSON | `releases/evidence/2026-12-24-leon3-qemu/target_verification.json` SHA-256 `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174` (schema `rfos-leon3-qemu-evidence-1`) |
| Scope-honest development boot package | `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` SHA-256 `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3` (QEMU `leon3_generic` only; not a final deliverable) |

## 2. Frozen key artifacts (SHA-256)

### 2.1 Host baseline (`0.2.0-host`, unchanged by the QEMU increment)

| Artifact | Path | SHA-256 | Verification / state |
|---|---|---|---|
| Host build config | `CMakeLists.txt` | `f224d3fb16ec71106a265243e475a9fea4e19a053f4bf71b681c4e4f8a8c28f2` | 0.2.0 host build verified; Windows branch unexecuted |
| Fairness fix | `kernel/sync.c` | `678ac65ceed0530c468cf0629f95cc9f083717d4425a1ecae54b61f9bc14f2dd` | RF-002 fixed/host verified |
| Wait state | `kernel/private.h` | `e4caec4a7b423d026c60e7ab93b427319ba8eeccf1a6f4a56e68ec321fa91697` | wait_seq/wait_clock fields |
| Saturated timer | `kernel/time.c` | `748d7a54cf35aa79e70751e11abbbf893f60a27205c5b8c386f228de77910b99` | RF-004 implemented; boundary test gap OPEN |
| Signal wait sequence | `kernel/signal.c` | `3fab75562380b328c1699f3206111f5c6903c0a23d9cc89b978949fbc502c571` | Used by fairness test |
| Guarded pool | `memory/pool.c` | `ed2cd05846c74e5b7ddb207b3b605653538adb932f4d1f048f9bdc84ccd870ab` | RF-003 fixed/host verified; diagnostics only |
| POSIX host port | `ports/host/posix.c` | `84c8fbdfa6dffd56c5e407086481011e0d26d4f3cff1b178b75c2caa8ae7b3c4` | Host simulation only |
| Fairness regression | `tests/integration/fairness.c` | `6f081bbedbf31e5e69884c663fe1cb08968bc172e3045a8d70771fc3710a22a5` | Baseline failure reproduced; fixed passes |
| Pool tests | `tests/unit/pool.c` | `70a1bedca79789e5c70ccdc5fcaf9c5ab3b6871aa19793dca4a341ee4412271b` | Head/tail/overrun/quarantine/exhaustion |
| Verification driver | `tools/verify.py` | `7fb8aca138d3d902216b050149c23a77e0ff3a4a9ac6628f596ceecbbb2f185d` | Controlled run executed 2026-12-24 |
| Draft reset assembly | `ports/gr740/startup.S` | `4ab62927f5d951397f04a1c6c533bfe4e294298c1004a5dd03144ada1f3411ae` | ASSEMBLY SYNTAX ONLY via GNU as 2.43 |
| Draft trap table assembly | `ports/gr740/trap_table.S` | `4e21d116d00b5d05d8ecad8b50fb4d7d96bd510602727200966c3817d044278a` | ASSEMBLY SYNTAX ONLY via GNU as 2.43 |
| Draft linker contract | `ports/gr740/contract.ld` | `79d8b0d8f832f4d79d03d3ed5f2f8816efdf120a899d92657ae3a38ec654386c` | Text-reviewed only; not linked |
| Debug JUnit | `releases/evidence/2026-12-24-host-macos-arm64/Debug-results.xml` | `f36c3343f420333280f2eafa766b77e43d0f3ce6c2b3ab4e76b570232580d885` | 16/16 passed |
| Release JUnit | `releases/evidence/2026-12-24-host-macos-arm64/Release-results.xml` | `e1e6b3e11f2f6a25c2e9388e72bb8a1874055430a1aca2397542f0ebd409fcae` | 16/16 passed |
| Sanitized JUnit | `releases/evidence/2026-12-24-host-macos-arm64/Sanitized-results.xml` | `cec9ee29eb746e1748051fef35d4e43f73c8d1913b457467a00b0882c4fdcf22` | 16/16 passed |
| Draft object (build output, not shipped) | `build/gr740/startup.o` | `3a3eb6db1888e64996e0ce6b4d4dfab3d0ff0f8dcc7c178838c0ce46fc515737` | ELF32 MSB SPARC relocatable, 808 B, syntax only |
| Draft object (build output, not shipped) | `build/gr740/trap_table.o` | `ed4d8e54191f8c498a7c6fc8015de2992f83a83fed95a403f521ce374d6a9ff6` | ELF32 MSB SPARC relocatable, 11,844 B, syntax only |

### 2.2 LEON3/QEMU development boot increment (`dev-leon3-qemu`, emulator scope only)

| Artifact | Path | SHA-256 | Verification / state |
|---|---|---|---|
| Reproducible build script | `ports/leon3/build.sh` | `2c37a79500a69ad5265da90fd0f019cc319875e74ba8201dce4e5a61ab71b167` | Two clean builds byte-identical ELF/BIN |
| Boot runner | `ports/leon3/run-qemu.py` | `9c90a7f7687bf23aa3afbe2a9b1b3baa718d34560a257e70ad0406ff31a30bae` | QEMU `leon3_generic` only; validates PASS marker/final summary |
| Evidence capture script | `ports/leon3/capture_evidence.py` | `11113ca81b02b5137e296e2ecccee433e3eec6c0ddf2fe8735b499555157df11` | Rebuild x2 + canonical + 10 repeats; emulator scope only |
| Port README | `ports/leon3/README.md` | `94db56bcfcb2c47e1f45f55430ba93fc8e1a06339874619b22749d385dbf7e28` | Build/run/evidence instructions and limits |
| Startup/trap/context/dev-test assembly | `ports/leon3/startup.S`, `traps.S`, `context.S`, `trap_tests.S` | `879d803f…`, `14ab674e…`, `77ebffe6…`, `f7546340…` | Cooperative flat-register dev port; no window/FPU/pre-emption |
| Port C sources and headers | `ports/leon3/bsp.c`, `console.c`, `port.c`, `runtime.c`, `selftest.c`, `leon3.ld`, `leon3.h`, `include/stdint.h` | `06e50466…`, `805aaad9…`, `a9eaf8e2…`, `fc544fc6…`, `0e5af9d1…`, `6289847e…`, `7d68764f…`, `d180173b…` | Full hashes in `registers/config_baseline.csv` (CFG-035..046) and `releases/SHA256SUMS` |
| QEMU evidence JSON | `releases/evidence/2026-12-24-leon3-qemu/target_verification.json` | `88424e085dd7673ab71747048f9be2d78fded5287ecbaa4347b7f494cafb3174` | Schema `rfos-leon3-qemu-evidence-1`; result PASS; canonical + 10 repeats |
| Canonical serial transcript | `releases/evidence/2026-12-24-leon3-qemu/boot-serial.txt` | `9b9850ebaf833633d30418752900e9d0b7f0626f904cbe0c00efa57d434d6e82` | 1,192 B; 12/12 phases; final timer count 16 (uncalibrated) |
| Repeatability log | `releases/evidence/2026-12-24-leon3-qemu/qemu-repeatability.txt` | `cac09eb59744a9a3b496fe7cae95d3a64898a995a96768e7b1962730917220c7` | Canonical + 10 repeats; normalized functional transcript unique; raw count 16/17 |
| Build/reproducibility log | `releases/evidence/2026-12-24-leon3-qemu/build.txt` | `3a333dc717f3f2d20364cced2092208683bde739d707159bdbe5feef0ee65005` | GCC 14.2.0, binutils 2.43, QEMU 11.2.0; byte-identical ELF/BIN |
| ELF layout output | `releases/evidence/2026-12-24-leon3-qemu/elf-info.txt` | `cc3b34b10a95dc1a6e50f3ecfe1aff6439d892acdf7642efc6b8a049f5ef2796` | ELF32 MSB SPARC EXEC, entry `0x40000000`; text 44,361 / data 12 / bss 313,776 |
| Linker map | `releases/evidence/2026-12-24-leon3-qemu/rfos-leon3.map` | `0b2cffd8e405d9e6be0d16b851f201dd2277ad2c203aa1850c0cb2f81f1076e3` | QEMU-model layout only; not GR740 |
| QEMU evidence bundle README | `releases/evidence/2026-12-24-leon3-qemu/README.md` | `450b2be0bc2ad01c4730830e201d28cd1c23f0fa9623a3d8987e4184cfd77a76` | Scope and file/hash summary |
| Controlled development ELF | `releases/boot/leon3-qemu/rfos-leon3.elf` | `777de56a5d06ae676715fcec0cfc1627fbfdee5165a1d1a6420c6fe73eae2df3` | 253,936 B; boot-tested via QEMU `-kernel`; emulator-only dev artifact |
| Controlled development raw BIN | `releases/boot/leon3-qemu/rfos-leon3.bin` | `e5c6d2f70a4ccec0ffbc8f653c8f652126792b33e353efbcadd2b43c8e1aae9b` | 45,056 B; not independently boot-tested; emulator-only dev artifact |
| Development package README | `releases/boot/leon3-qemu/README.md` | `33cade3a32740e32b2b402ee582113c53b76e1f9a21b7679759c40f2d598fefc` | Scope, contents, QEMU boot command, hard limits |
| Development package checksums | `releases/boot/leon3-qemu/SHA256SUMS` | `ac453a59c28452739da8f35da08bc45b05da881f88c3ed0786b8fb0840a1f98e` | Covers `README.md`, `rfos-leon3.bin`, `rfos-leon3.elf` |
| Scope-honest development boot package | `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` | `49ff35c79c5cf9e91828c02897ea4ef94515862f3562ba00e42be955dea3fef3` | 97,287 B; README, SHA256SUMS, ELF, BIN; not a final deliverable |

## 3. What is controlled / what is not

- **Controlled:** host hashed source/test/config/tool/trace inputs, raw host JUnit outputs, host verification JSON, audit logs, provenance and draft-assembly log; emulator-scoped `ports/leon3/` sources, `requirements/Trace-QEMU.csv`, ADR-0008, QEMU evidence bundle, controlled QEMU ELF/BIN, package README/SHA256SUMS/zip; all non-build files listed in `releases/SHA256SUMS`. `tools/verify.py` checked its input fingerprint before/after the host run (44 normalized input files; unchanged during run).
- **Not controlled/approved:** no Git commit/tag, signed release, independent review, approved GR740 target hardware/toolchain baseline, GR740 boot image, flight software baseline, mission ICDs, security key/threat baseline or standards tailoring. The QEMU development port and its build/run/evidence tools are programme-authored emulator aids, not an approved target BSP or flight toolchain; local GCC 14.2.0/binutils 2.43 and Homebrew QEMU 11.2.0 are external development tools, unapproved for flight/GR740. No "flight" label applies.
- **Build outputs excluded from manifest:** `build/` (Debug/Release/Sanitized/verify test directories, `build/gr740` draft objects, `build/leon3*`, CMake/Ninja artifacts). The inherited `build/README.md` from the original archive is not part of this recomposed tree.
- **Documentation and QEMU increment edits:** prose under `docs/`, `registers/`, `releases/` and the separate `ports/leon3/`/`requirements/Trace-QEMU.csv` increment are outside `tools/verify.py`'s normalized host source hash set; the 44-input host fingerprint and all host evidence hashes remain unchanged. QEMU artifacts/evidence are hashed separately in `registers/config_baseline.csv` (CFG-029..058) and `releases/SHA256SUMS`; any future edits require regenerating the manifest and updating registers.

## 4. Baseline verification status

- Host verification UTC `2026-12-24T18:10:14.146429Z` to `2026-12-24T18:10:28.901438Z`; Debug/Release/Sanitized each 16/16 passed; Clang Static Analyzer 24 TUs no diagnostics; synthetic HIL parser 2/2; trace 20 HOST / 38 OPEN.
- LEON3/QEMU development boot UTC `2026-12-24T18:54:18.803946Z` to `2026-12-24T18:54:21.284873Z`; QEMU 11.2.0 `leon3_generic`; two clean builds byte-identical (ELF `777de56a…`, BIN `e5c6d2f7…`); 12/12 self-test phases passed in canonical + 10 repeat runs; unique normalized transcript `014bc991…`; raw timer count 16 or 17 (uncalibrated); supplementary `Trace-QEMU.csv` QEMU-01..16; closes no normative requirement.
- GR740/LEON4 target, hardware/HIL, Windows, mission, security, independent assurance and flight evidence: **NOT EXECUTED / NOT IMPLEMENTED / OPEN**.
- Final deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`, PDF/XLSX reports, GR740/target/flight bootable images) are **withheld** until the Flight Readiness gates close. The only produced boot package is the explicitly scoped QEMU development package `rfos-leon3-qemu-dev-boot-2026-12-24.zip`, which confers no target/flight readiness credit.

## 5. Integrity check

```sh
cd R-FOS
shasum -a 256 -c releases/SHA256SUMS
(cd releases/boot/leon3-qemu && shasum -a 256 -c SHA256SUMS)
```

Expected: every listed file `OK`. The manifest cannot hash itself; its integrity may be checked externally. Regenerate it only after approved file changes and record the change in `registers/changes.csv`.

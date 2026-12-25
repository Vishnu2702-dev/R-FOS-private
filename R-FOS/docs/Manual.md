# Build, Operator and Developer Manual — R-FOS 0.2.0-host + dev-leon3-qemu

Document 18 · Verified host environment: macOS 27.2.1 arm64, AppleClang 21.0.0, CMake 4.5.2, Ninja 1.13.2, Python 3.9.6. Linux/POSIX expected to work similarly but was **not executed here**; Windows port retained but **not executed**. No vehicle hardware, driver installation or service is needed. No GR740/LEON4 target image is built. A separate, scope-honest **LEON3/QEMU development boot** image (§4.1) is built and run in QEMU `leon3_generic` only; it is not a GR740/target/flight image.

## 1. Prerequisites

Host verification needs only:

- POSIX OS (macOS verified; Linux untested here) with C11 compiler (AppleClang/Clang/GCC), pthreads in libc/`Threads::Threads`;
- CMake ≥ 3.20 (4.5.2 used), Ninja (or another generator), Python 3 standard library;
- Clang Static Analyzer (`clang --analyze`).

Optional draft assembly check requires a GNU binutils built for `sparc-elf` (we used a locally built binutils 2.43 `as-new`; not installed in project). The separate LEON3/QEMU development boot (§4.1) additionally requires a locally built `sparc-elf-gcc` 14.2.0 / binutils 2.43 and `qemu-system-sparc` 11.2.0; these are development tools only and not approved for flight or GR740 target use. No approved GR740/LEON4 board or SPARC C compiler is available; no Zig is used. No pip packages or network downloads are required by the build.

The original archives and extracted audit copies live outside `R-FOS/` (`../work/...`); do not point the build at them and do not modify the original zip files.

## 2. Quick build and test (verified)

From `R-FOS/`:

```sh
cmake -S . -B build/debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang
cmake --build build/debug --parallel 4
ctest --test-dir build/debug --output-on-failure
```

Expected: 16/16 passed. Build flags include `-Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes`; warnings fail the build. `RF_INJECTION` is defined for host builds to enable test-injection seams (`rf_inject`, `rf_damage_guard`, `rf_damage_head`).

Release and sanitizer configurations (also executed by `tools/verify.py`):

```sh
cmake -S . -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang
cmake --build build/release --parallel 4
ctest --test-dir build/release --output-on-failure

cmake -S . -B build/sanitized -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=clang \
  -DCMAKE_C_FLAGS="-O1 -fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build/sanitized --parallel 4
ctest --test-dir build/sanitized --output-on-failure
```

Campaign scenario (already registered as CTest `campaign` and `loss`):

```sh
./build/debug/campaign          # 4096 simulated releases with full background FIFO
./build/debug/campaign --loss   # withheld IRQ after 8 completions; expects heartbeat latch at tick 10
```

Campaign prints host wall-clock observations (nanoseconds). They include OS scheduling noise and are **not** timing/real-time evidence.

## 3. Reproduce the controlled evidence run

```sh
python3 -B tools/verify.py --out build/verify
```

- Reinitialises `build/verify/{Debug,Release,Sanitized}` (`cmake --fresh`), builds, runs CTest with JUnit output, rejects any fail/error/skip/duplicate, checks trace links, runs synthetic HIL parser tests, runs Clang Static Analyzer on all compiled host TUs, and writes `build/verify/verification.json`. It fails if source inputs change during the run.
- Expected terminal summary: `Debug: 16/16 passed`, `Release: 16/16 passed`, `Sanitized: 16/16 passed`, `Trace links OK: 20 HOST requirements, 38 OPEN requirements`, path to `verification.json`.
- Preserve a run by copying the JSON and JUnit XMLs into a dated directory under `releases/evidence/`; do not overwrite prior controlled evidence without recording the change. The controlled 2026-12-24 run is at `releases/evidence/2026-12-24-host-macos-arm64/`.
- Docker/container/VM instructions are not supplied; dependency versions are in `releases/SBOM.md`.

## 4. Manual tests and helper commands

```sh
python3 -B tests/hil/test_screen.py -v            # 2 synthetic parser tests
python3 -B tests/hil/check_trace.py capture.csv   # parser rejection screen on a real capture (none exists)
python3 -B tools/analyze.py build/debug           # requires compile_commands.json from configure
```

Draft SPARC assembly syntax check (optional; syntax only, no target credit):

```sh
AS=/path/to/sparc-elf-as      # GNU binutils 2.43 as-new was used
$AS -o build/gr740/startup.o ports/gr740/startup.S
$AS -o build/gr740/trap_table.o ports/gr740/trap_table.S
file build/gr740/startup.o build/gr740/trap_table.o
```

Expected `ELF 32-bit MSB relocatable, SPARC`. Do not describe this as compiling or porting R-FOS.

### 4.1 LEON3/QEMU development boot (emulator scope only)

Requires a `sparc-elf` GNU toolchain (verified with locally built GCC 14.2.0 and GNU binutils 2.43 in `../work/toolchain/sparc-elf/bin`, or set `RF_SPARC_BIN`) and `qemu-system-sparc` (verified with QEMU 11.2.0). These are development tools only, not approved for flight or GR740 target use. See [ports/leon3/README.md](../ports/leon3/README.md) and ADR-0008.

```sh
ports/leon3/build.sh
python3 -B ports/leon3/run-qemu.py --elf build/leon3/rfos-leon3.elf --log build/leon3/boot-serial.txt
python3 -B ports/leon3/capture_evidence.py --runs 10   # controlled rebuild + evidence; overwrites dated bundle
```

Expected: `run-qemu.py` exit 0 after `BOOT SELFTEST PASS (LEON3/QEMU development scope only)` and `final_timer_irqs=<N> swi=1 unexpected=0`; `capture_evidence.py` additionally requires byte-identical ELF/BIN from two clean builds and identical normalized functional transcripts across canonical + 10 repeat runs. Raw emulated GPTimer interrupt counts vary (observed 16/17). The image is cooperative, flat-register (`-mflat`), uncalibrated and QEMU-model-specific; do not present it as GR740/LEON4 or flight evidence. Direct boot package usage is described in [releases/boot/leon3-qemu/README.md](../releases/boot/leon3-qemu/README.md).

## 5. Developer workflow and change control

1. Read the interface, owner and requirements in `requirements/Trace.csv`; create a requirement ID for new behaviour or update an existing one with rationale.
2. Keep kernel code in `configs/core.cmake` freestanding and host-specific code under `hal/` or `ports/host/`; do not add host/OS headers to kernel or freestanding files.
3. Add tests under `tests/` using `CHECK`/`OK` macros (explicit exit on failure; checks remain active in Release). Register the executable in `tests/suites.cmake` with the 30 s timeout. Every CTest name must be referenced by at least one HOST requirement and vice versa.
4. Bound all tables/scans/memory; handle integer overflow and invalid inputs explicitly; test negative paths, stale handles, capacities and teardown. Do not use native structs as wire formats.
5. Run `python3 -B tools/verify.py --out build/verify`; inspect compiler warnings, test outputs, hash set and trace counts. Update `registers/changes.csv`, `registers/defects.csv`, `registers/risks.csv`, `registers/evidence.csv`, `docs/Known-Issues.md`, `docs/Verification.md`, `releases/History.md`/`SBOM.md` as applicable and preserve prior evidence.
6. Do not state target/flight/timing/security/qualification results from host tests. If target or mission code changes, update the relevant open requirement and evidence only when that verification actually ran.

## 6. Configuration and build options

| Option / file | Behavior |
|---|---|
| `-DCMAKE_BUILD_TYPE=Debug/Release` | Standard build types; checks are explicit macros, not `assert` |
| `-DCMAKE_C_COMPILER=clang` | AppleClang/Clang/GCC accepted; other compiler IDs fail configure intentionally |
| `-DRF_OBJECT_ONLY=ON` | Builds `core` object with `-ffreestanding` only and skips host port (used by cross object configs) |
| `configs/samrh71-objects.cmake` | Cortex-M7 Clang object check entry; NOT EXECUTED here |
| `configs/gr740-objects.cmake` | Requires external `RF_SPARC_CC` and `RF_SPARC_FLAGS`; NOT EXECUTED (no approved GR740 SPARC C compiler; the QEMU dev build uses `ports/leon3/build.sh`) |
| `ports/leon3/build.sh` | Emulator-scoped LEON3/QEMU development boot build only (verified in QEMU `leon3_generic`; not GR740/flight) |
| `RF_INJECTION` | Host test-only compile definition enabling fault/damage injection helpers; not for flight |

Windows: `CMakeLists.txt` selects `ports/host/windows.c` and no extra Threads link. This path is inherited/unverified here; do not use it as evidence. It expects a Windows host/fiber environment.

## 7. Troubleshooting

- **`Use Clang, AppleClang or GCC`**: unsupported compiler ID or using MSVC; use Clang/AppleClang/GCC host toolchain.
- **CMake `Threads` not found**: POSIX host needs pthreads; ensure compiler can link `Threads::Threads`.
- **`rf_run` returns `RF_IDLE`**: all tasks blocked/suspended/finished; advance time explicitly (`rf_advance`) and run again for timeouts/timers.
- **`RF_STATE` from `rf_init`/task calls**: caller is inside a task or already initialised/reinitialised incorrectly; dispatcher/task context rules are in [Kernel-and-API.md](Kernel-and-API.md).
- **Test suite hangs (timeout 30 s)**: a task spinning without kernel boundary cannot be pre-empted in the host model; inspect test logic. Report as limitation/test defect, not timing evidence.
- **UBSan/ASan failure**: fix root cause and rerun all configurations; do not exclude files or disable flags in evidence.
- **Missing `compile_commands.json` for analyzer**: configure with CMake first; `CMAKE_EXPORT_COMPILE_COMMANDS` is enabled in `CMakeLists.txt`.

## 8. Packaging and release boundaries

No `package.py` target or final named deliverable archive is provided. Final named deliverables (`R-FOS-COMPLETE.zip`, `R-FOS-HOST.zip`, `R-FOS-LEON4.zip`, `R-FOS-BOOT-LEON4.zip`, `R-FOS-KERNEL.zip`), PDF/XLSX certification reports and GR740/flight images are withheld until target/HIL/security/assurance evidence exists (see [Flight-Readiness-Assessment.md](Flight-Readiness-Assessment.md)). Upstream manual packaging instructions are not carried forward as valid. The only boot package produced is the explicitly scoped development package `releases/rfos-leon3-qemu-dev-boot-2026-12-24.zip` for QEMU `leon3_generic` demonstration; it is not a final deliverable or flight release.

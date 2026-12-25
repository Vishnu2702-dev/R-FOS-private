#!/usr/bin/env bash
# Reproducible build of the R-FOS LEON3/QEMU development boot image.
#
# Scope: QEMU leon3_generic (LEON3/SPARC V8 emulator) only.  This is NOT a
# GR740/LEON4 hardware BSP, not a pre-emptive port and not a flight image.
#
# Usage:
#   ports/leon3/build.sh [output-dir]
# Environment:
#   RF_SPARC_BIN=/path/to/dir  directory containing sparc-elf-gcc, ld, objcopy, etc.
#                              (default: sparc-elf-gcc in PATH, else the local
#                              ../work/toolchain/sparc-elf/bin workspace toolchain)
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"

OUT="${1:-$ROOT/build/leon3}"
if [ -z "${RF_SPARC_BIN:-}" ]; then
  if command -v sparc-elf-gcc >/dev/null 2>&1; then
    RF_SPARC_BIN="$(dirname "$(command -v sparc-elf-gcc)")"
  elif [ -x "$ROOT/../work/toolchain/sparc-elf/bin/sparc-elf-gcc" ]; then
    RF_SPARC_BIN="$ROOT/../work/toolchain/sparc-elf/bin"
  else
    echo "error: sparc-elf-gcc not found; set RF_SPARC_BIN to the toolchain bin directory" >&2
    exit 1
  fi
fi

CC="$RF_SPARC_BIN/sparc-elf-gcc"
LD="$RF_SPARC_BIN/sparc-elf-ld"
OBJCOPY="$RF_SPARC_BIN/sparc-elf-objcopy"
SIZE="$RF_SPARC_BIN/sparc-elf-size"
READELF="$RF_SPARC_BIN/sparc-elf-readelf"
for tool in "$CC" "$LD" "$OBJCOPY" "$SIZE" "$READELF"; do
  if [ ! -x "$tool" ]; then
    echo "error: required tool not executable: $tool" >&2
    exit 1
  fi
done

# Core sources mirror configs/core.cmake.  Do not add host OS calls here.
CORE_SOURCES=(
  kernel/core.c
  kernel/time.c
  fdir/monitor.c
  kernel/signal.c
  kernel/sync.c
  kernel/queue.c
  memory/pool.c
)
PORT_C_SOURCES=(
  hal/host.c
  ports/leon3/runtime.c
  ports/leon3/console.c
  ports/leon3/port.c
  ports/leon3/bsp.c
  ports/leon3/selftest.c
)
PORT_S_SOURCES=(
  ports/leon3/startup.S
  ports/leon3/traps.S
  ports/leon3/context.S
  ports/leon3/trap_tests.S
)

CFLAGS=(
  -std=c11 -mcpu=v8 -mflat -msoft-float -O2 -g
  -ffreestanding -fno-builtin -fno-stack-protector
  -fno-asynchronous-unwind-tables -fno-unwind-tables
  -Wall -Wextra -Wpedantic -Werror -Wconversion -Wshadow -Wstrict-prototypes
  -fdebug-prefix-map="$ROOT"=.
  -DRF_INJECTION
  -Iinclude -Ikernel -Iports/leon3 -Iports/leon3/include
)
ASFLAGS=(-mcpu=v8 -mflat -msoft-float -Iports/leon3/include)
LDFLAGS=(
  -mcpu=v8 -mflat -msoft-float -nostdlib
  -T ports/leon3/leon3.ld
  -Wl,--build-id=none
)

rm -rf "$OUT"
mkdir -p "$OUT"

echo "== R-FOS LEON3/QEMU development build =="
echo "root: $ROOT"
echo "out:  $OUT"
"$CC" --version | head -n 1
"$LD" --version | head -n 1

OBJECTS=()
for src in "${CORE_SOURCES[@]}"; do
  obj="$OUT/$(basename "${src%.c}").o"
  echo "CC $src -> ${obj#"$ROOT"/}"
  "$CC" "${CFLAGS[@]}" -c "$src" -o "$obj"
  OBJECTS+=("$obj")
done
for src in "${PORT_C_SOURCES[@]}"; do
  obj="$OUT/$(basename "${src%.c}").o"
  echo "CC $src -> ${obj#"$ROOT"/}"
  "$CC" "${CFLAGS[@]}" -c "$src" -o "$obj"
  OBJECTS+=("$obj")
done
for src in "${PORT_S_SOURCES[@]}"; do
  obj="$OUT/$(basename "${src%.S}").o"
  echo "AS $src -> ${obj#"$ROOT"/}"
  "$CC" "${ASFLAGS[@]}" -c "$src" -o "$obj"
  OBJECTS+=("$obj")
done

ELF="$OUT/rfos-leon3.elf"
BIN="$OUT/rfos-leon3.bin"
MAP="$OUT/rfos-leon3.map"
echo "LD -> ${ELF#"$ROOT"/}"
"$CC" "${LDFLAGS[@]}" -o "$ELF" "${OBJECTS[@]}" -Wl,-Map="$MAP"
echo "OBJCOPY -> ${BIN#"$ROOT"/}"
"$OBJCOPY" -O binary "$ELF" "$BIN"

echo "== image size =="
"$SIZE" "$ELF"
echo "ELF: $ELF"
echo "BIN: $BIN"

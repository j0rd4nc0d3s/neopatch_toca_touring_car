#!/usr/bin/env bash
# Build the TOCA port-I/O emulator (32-bit) with mingw-w64.
# Output: build/dinput.dll  and  build/portio_test.exe
set -euo pipefail
cd "$(dirname "$0")"
CC=i686-w64-mingw32-gcc
# Extra compiler flags can be passed in (CI sets EXTRA_CFLAGS=-Werror so warnings fail the build).
EXTRA="${EXTRA_CFLAGS:-}"   # intentionally unquoted below: may hold several flags
mkdir -p build

# shellcheck disable=SC2086
# Proxy DLL. --kill-at exports the plain name "DirectInputCreateA" (no @16).
$CC -O2 -Wall -Wextra $EXTRA -shared -static-libgcc -o build/dinput.dll src/portio.c src/sha256.c src/patchtab.c src/patches_1_1a.c src/widescreen.c src/blitguard.c src/race.c \
    -Wl,--kill-at

# shellcheck disable=SC2086
# Self-test program (needs build/dinput.dll next to it at run time).
$CC -O1 -Wall $EXTRA -static-libgcc -o build/portio_test.exe tests/portio_test.c

echo "built:"; ls -la build/dinput.dll build/portio_test.exe
echo "exports:"; i686-w64-mingw32-objdump -p build/dinput.dll | sed -n '/Export Table/,/^$/p;/\[Ordinal/,/^$/p' | head -12

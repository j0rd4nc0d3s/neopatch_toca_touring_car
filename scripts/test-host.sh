#!/usr/bin/env bash
# Build and run the host unit tests of the pure patch-table core (needs only gcc, no game, no Wine).
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="${TMPDIR:-/tmp}/toca_patchtab_test.$$"
trap 'rm -f "$OUT"' EXIT
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" \
    tests/patchtab_test.c src/sha256.c src/patchtab.c src/patches_1_1a.c src/widescreen.c src/blitguard.c src/race.c
"$OUT"
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" tests/music_test.c
"$OUT"
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" tests/music_pcm_test.c
"$OUT"
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" tests/cd_probe_test.c
"$OUT"
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" tests/cd_extract_test.c
"$OUT"
# fseeko/ftello/off_t are POSIX, not C99: glibc hides them under -std=c99 without these macros.
gcc -std=c99 -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64 -Wall -Wextra -Werror -o "$OUT" tests/cd_image_test.c src/sha256.c
"$OUT"
gcc -std=c99 -Wall -Wextra -Werror -o "$OUT" tests/xidi_test.c
"$OUT"

#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/A2 test.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc=(i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -static-libgcc)
"${cc[@]}" tests/xidi_win32.c -ldinput -ldxguid -o "$dir/test.exe"
run() { echo "A2 $1"; (cd "$dir"; "${WINE:-wine}" ./test.exe "$1"); }
run fallback
for flag in -DINCOMPLETE -DCOMPLETE; do
    "${cc[@]}" "$flag" -shared -Wl,--kill-at tests/xidi_mock.c -o "$dir/Xidi.32.dll"
    if [[ $flag == -DINCOMPLETE ]]; then run fallback; fi
done
for mode in conflict badcode badffb off reentry concurrent di caps pos; do run "$mode"; done
if [[ -n ${1:-} ]]; then
    cp "$1" "$dir/Xidi.32.dll"
    cp installer/xidi/Xidi.ini "$dir/"
    run real
fi

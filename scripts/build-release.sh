#!/usr/bin/env bash
# Builds the zip a user downloads from a GitHub release.
# Usage: scripts/build-release.sh <tag>      e.g. scripts/build-release.sh v1.0.0
#
# It packs the committed installer and documentation plus the COMPILED dinput.dll, cd_extract.exe and portio_test.exe
# from build/ (run ./build.sh first; if build/ is missing it is built here). The zip has one root
# folder, and the order and timestamps of the files are fixed so the same commit gives the same zip layout.
set -euo pipefail

tag="${1:?usage: $0 <tag>   e.g. v1.0.0}"
if [[ ! "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
  echo "error: '$tag' is not a tag like v1.0.0" >&2
  exit 2
fi

cd "$(dirname "$0")/.."

if [[ ! -f build/dinput.dll || ! -f build/portio_test.exe || ! -f build/cd_extract.exe ]]; then
  if [[ -n "${CI:-}" ]]; then echo "error: build output missing in CI (download the toca-fix-build artifact)" >&2; exit 1; fi
  echo "build/ is missing: running build.sh"
  ./build.sh
fi

name="neopatch_toca_touring_car-${tag}"
stage="dist/stage/${name}"
out="dist/${name}.zip"
rm -rf dist/stage "$out"
mkdir -p "$stage/selftest"

# Installer: the script looks for dinput.dll next to itself.
cp installer/Install-TocaFix.bat installer/Install-TocaFix.ps1 installer/Extract-CD.ps1 "$stage/"
# Music extractor called by the installer (it reads the user's own CD or image; no audio is shipped).
cp build/cd_extract.exe "$stage/cd_extract.exe"
cp build/dinput.dll "$stage/dinput.dll"
mkdir -p "$stage/xidi"
cp installer/xidi/Xidi.ini "$stage/xidi/"
cp installer/Install-Xidi.ps1 "$stage/"
cp installer/toca_fix.ini "$stage/toca_fix.ini"

# Self-test: portio_test.exe needs dinput.dll next to it.
cp build/portio_test.exe "$stage/selftest/portio_test.exe"
cp build/dinput.dll "$stage/selftest/dinput.dll"
cat > "$stage/selftest/README-TEST.txt" <<'TXT'
Self-test / Autotest
====================

EN: This checks, on your PC, that dinput.dll emulates the VGA port instructions that make the game crash.
    It does not need the game. Double-click portio_test.exe (or run it from a terminal).
    The last line must say "RESULT: ALL PASS". If it says FAIL, please open an issue and include the output.
    Optional: run "portio_test.exe --plain" to test with no toca_fix.ini (every option off).
    (To test the options, put a toca_fix.ini with Log=1 and DisclessMode=1 in this folder: see ../README.md.)

ES: Esto comprueba, en tu PC, que dinput.dll emula las instrucciones de puertos VGA que hacen que el juego se cierre.
    No necesita el juego. Haz doble clic en portio_test.exe (o ejecutalo desde una terminal).
    La ultima linea debe decir "RESULT: ALL PASS". Si dice FAIL, abre un issue e incluye la salida.
    Opcional: ejecuta "portio_test.exe --plain" para probar sin toca_fix.ini (todas las opciones desactivadas).
    (Para probar las opciones, pon aqui un toca_fix.ini con Log=1 y DisclessMode=1: mira ../README.es.md.)
TXT

cp README.md README.es.md LICENSE CHANGELOG.md "$stage/"

# Fixed timestamps (the commit date) and sorted order.
epoch="$(git log -1 --format=%ct 2>/dev/null || date +%s)"
export TZ=UTC
if [[ "$(uname -s)" == Darwin ]]; then
  stamp=$(date -r "$epoch" +%Y%m%d%H%M.%S)
else
  stamp=$(date -d "@$epoch" +%Y%m%d%H%M.%S)
fi
find "$stage" -exec touch -h -t "$stamp" {} +
(cd dist/stage && find "$name" -type f | LC_ALL=C sort | zip -X -q "../${name}.zip" -@)
rm -rf dist/stage

echo "Built $out"
unzip -l "$out"

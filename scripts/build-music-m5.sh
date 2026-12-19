#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scripts/build-music-m2.sh
stage=$(mktemp -d "$PWD/build/m5.XXXXXX")
out="$stage/M5/Herramientas"
mkdir -p "$out"
unzip -jq build/NeoPatch-M2.zip 'M2/Herramientas/*' -x '*/Extract-Music.ps1' -d "$out"
cp installer/Extract-CD.ps1 "$out/"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -DEXTRACT_CD -static-libgcc tools/cd_probe.c src/sha256.c -o "$out/cd_extract.exe"
cat > "$stage/M5/1-EXTRAER.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Herramientas\Extract-CD.ps1"
if errorlevel 1 pause
BAT
cat > "$stage/M5/2-JUGAR.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Herramientas\Music-M0.ps1" -FromCD
if errorlevel 1 pause
BAT
cat > "$stage/M5/LEEME.txt" <<'TXT'
M5 - Musica desde CD, imagen o WAV. Extrae todo en una carpeta local nueva con 1 GB libre.
1. Ejecuta 1-EXTRAER.bat y elige el origen:
   1 = CD original (insertalo antes), 2 = imagen (TOCA.nrg o el .cue de un BIN/CUE; no hace
   falta montarla), 3 = carpeta con tus WAV (por ejemplo la carpeta Music de M4.2).
   Una ISO se rechaza con una explicacion: solo contiene datos, no musica.
2. Si aparecen cinco WAV en Music, ejecuta 2-JUGAR.bat, selecciona tourcars.exe y comprueba
   la musica del menu y de una carrera. Sal desde el menu. Tu instalacion no cambia.
Envia solo los ZIP ENVIAR-*.zip, nunca los WAV ni la carpeta Music.
Para repetir con otro origen usa una carpeta nueva (Music existente no se sobrescribe).
TXT
perl -pi -e 's/\r?\n/\r\n/' "$stage/M5/"*.bat "$stage/M5/"*.txt "$out/"*.ps1
(cd "$stage" && COPYFILE_DISABLE=1 zip -qr NeoPatch-M5.zip M5)
mv "$stage/NeoPatch-M5.zip" build/
unzip -tq build/NeoPatch-M5.zip
echo "$out"

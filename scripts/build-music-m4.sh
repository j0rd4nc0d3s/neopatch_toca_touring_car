#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
scripts/build-music-m2.sh
stage=$(mktemp -d "$PWD/build/m4.XXXXXX")
out="$stage/M4/Herramientas"
mkdir -p "$out"
unzip -jq build/NeoPatch-M2.zip 'M2/Herramientas/*' -x '*/Extract-Music.ps1' -d "$out"
cp installer/Extract-CD.ps1 "$out/"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -DEXTRACT_CD -static-libgcc tools/cd_probe.c src/sha256.c -o "$out/cd_extract.exe"
cat > "$stage/M4/1-EXTRAER.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Herramientas\Extract-CD.ps1"
if errorlevel 1 pause
BAT
cat > "$stage/M4/2-JUGAR.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Herramientas\Music-M0.ps1" -FromCD
if errorlevel 1 pause
BAT
cat > "$stage/M4/LEEME.txt" <<'TXT'
M4.2 - CD original. Extrae todo en una carpeta local nueva con 1 GB libre.
1. Inserta el CD fisico, cierra reproductores y ejecuta 1-EXTRAER.bat.
Si hay varias copias compatibles, indica la letra del lector. Puede tardar varios minutos.
No retires el CD ni cierres la consola hasta que aparezca ENVIAR-M4-....zip.
Si falla, envia ese ZIP. No hace falta ejecutar M3.
2. Si hay cinco WAV en Music, retira el CD. Puedes escucharlos directamente.
Para probarlos en el juego ejecuta 2-JUGAR.bat, selecciona tourcars.exe,
comprueba menu y Silverstone y sal desde el menu. Se usa una copia temporal.
Envia solo los ZIP ENVIAR-M4-*.zip, nunca los WAV ni la carpeta Music.
Tu instalacion no cambia. Conserva Music para no repetir la extraccion.
TXT
perl -pi -e 's/\r?\n/\r\n/' "$stage/M4/"*.bat "$stage/M4/"*.txt "$out/"*.ps1
(cd "$stage" && COPYFILE_DISABLE=1 zip -qr NeoPatch-M4.2.zip M4)
mv "$stage/NeoPatch-M4.2.zip" build/
unzip -tq build/NeoPatch-M4.2.zip
echo "$out"

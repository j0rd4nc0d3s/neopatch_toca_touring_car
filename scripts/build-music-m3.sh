#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
stage=$(mktemp -d "$PWD/build/m3.XXXXXX")
out="$stage/M3/Herramientas"
mkdir -p "$out"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -static-libgcc tools/cd_probe.c src/sha256.c -o "$out/cd_probe.exe"
cp installer/Probe-CD.ps1 "$out/"
cat > "$stage/M3/INICIAR.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Herramientas\Probe-CD.ps1"
if errorlevel 1 pause
BAT
cat > "$stage/M3/LEEME.txt" <<'TXT'
M3 - Diagnostico del CD original de TOCA
Extrae el ZIP en el escritorio. Inserta el CD fisico y espera a que lo reconozca Windows.
Cierra el juego y cualquier reproductor. No hace falta montar la imagen NRG.
Ejecuta INICIAR.bat. Deja el disco dentro hasta que aparezca ENVIAR-M3-....zip.
Copia solo ese ZIP a la carpeta compartida. Si tienes unidades virtuales con discos
montados, indica la letra del lector fisico para interpretar los resultados.
Se consulta la tabla de pistas de cada unidad optica. Solo si la estructura coincide
se leen breves fragmentos dos veces en memoria. El informe no incluye audio.
No se instala nada ni se cambia el juego. No se necesita escuchar musica en esta prueba.
TXT
perl -pi -e 's/\r?\n/\r\n/' "$stage/M3/"*.bat "$stage/M3/"*.txt "$out/"*.ps1
(cd "$stage" && COPYFILE_DISABLE=1 zip -qr NeoPatch-M3.zip M3)
mv "$stage/NeoPatch-M3.zip" build/
unzip -tq build/NeoPatch-M3.zip
echo "$out"

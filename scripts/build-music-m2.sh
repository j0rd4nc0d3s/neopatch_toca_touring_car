#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
stage=$(mktemp -d "$PWD/build/music.XXXXXX")
out="$stage/M2/Herramientas"
mkdir -p "$out"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -DMUSIC_LOCAL -shared -static-libgcc \
    -o "$out/dinput.dll" src/portio.c src/sha256.c src/patchtab.c src/patches_1_1a.c \
    src/widescreen.c src/blitguard.c src/race.c src/music_trace.c src/music_wave.c -Wl,--kill-at -lwinmm
cp installer/Extract-Music.ps1 installer/Music-M0.ps1 "$out/"
cat > "$stage/M2/INICIAR.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Herramientas\Music-M0.ps1" -LocalMusic
if errorlevel 1 pause
BAT
cat > "$out/toca_fix.ini" <<'INI'
[toca-fix]
Log=1
DisclessMode=1
Widescreen=1
Race60FPS=1
DrawDistance=3
OpponentDetail=1
OpponentGrid=1
RainTiming=1
Music=1
INI
sed 's/Music=1/Music=0/' "$out/toca_fix.ini" > "$out/A.ini"
sed 's/Log=1/Log=0/' "$out/A.ini" > "$out/J.ini"
cat > "$stage/M2/LEEME.txt" <<'TXT'
M2 - Musica local. Extrae el ZIP en el escritorio y deja 700 MB libres.
Cierra TOCA y abre INICIAR.bat. Selecciona tourcars.exe y tu TOCA.nrg sin montar.
Si dejas TOCA.nrg junto al BAT se usa automaticamente. No copies nada al juego.
La prueba B (toca_fix.ini) usa Music=1. A y J son referencias sin musica local.
Escucha el menu y entra en Silverstone con musica activada. Cambia el volumen,
pausa y reanuda. Comprueba los efectos y vuelve al menu. Sal del juego.
Si puedes, deja el menu unos 3 min 20 s para comprobar la repeticion.
No cierres la consola. La copia temporal y los WAV se retiran al salir.
Envia solo ENVIAR-M2-....zip e indica donde se oye musica y cualquier corte.
Si la imagen no coincide, se guarda el error en el informe. No se toca el original.
TXT
perl -pi -e 's/\r?\n/\r\n/' "$stage/M2/"*.bat "$stage/M2/"*.txt "$out/"*.ps1 "$out/"*.ini
(cd "$stage" && COPYFILE_DISABLE=1 zip -qr NeoPatch-M2.zip M2)
mv "$stage/NeoPatch-M2.zip" build/
unzip -tq build/NeoPatch-M2.zip
echo "$out"

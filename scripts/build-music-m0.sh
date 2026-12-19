#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
stage=$(mktemp -d "$PWD/build/music.XXXXXX")
out="$stage/M0/Herramientas"
mkdir -p "$out"
i686-w64-mingw32-gcc -O2 -Wall -Wextra -Werror -DMUSIC_TRACE -shared -static-libgcc \
    -o "$out/dinput.dll" src/portio.c src/sha256.c src/patchtab.c src/patches_1_1a.c \
    src/widescreen.c src/blitguard.c src/race.c src/music_trace.c -Wl,--kill-at
cp installer/Music-M0.ps1 "$out/"
cat > "$stage/M0/INICIAR.bat" <<'BAT'
@echo off
powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File "%~dp0Herramientas\Music-M0.ps1"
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
INI
cp "$out/toca_fix.ini" "$out/A.ini"
sed 's/Log=1/Log=0/' "$out/A.ini" > "$out/J.ini"
cat > "$stage/M0/LEEME.txt" <<'TXT'
M0 - Solo referencia de Miles. No reproduce WAV locales.
Si ya tienes el CD o la imagen montada con audio, dejalo disponible.
Sin unidad de audio es normal que no suene musica. No instales nada.
Cierra TOCA y extrae el ZIP en el escritorio. Deja 500 MB libres.
Ejecuta INICIAR.bat y selecciona tourcars.exe. No cierres la consola.
Escucha el menu. Entra en una carrera de Silverstone con musica activada,
cambia el volumen, pausa y reanuda. Vuelve al menu y sal del juego.
Si hay musica, comprueba si se reinicia en el menu pasados 3 min 17 s.
Envia ENVIAR-M0-....zip e indica cuando hubo musica y si habia CD montado.
A es J con registro activo. No tienes que copiar nada. La prueba usa una
copia temporal y la retira al salir. Tu configuracion habitual queda intacta.
TXT
perl -pi -e 's/\r?\n/\r\n/' "$stage/M0/"*.bat "$stage/M0/"*.txt "$out/"*.ps1 "$out/"*.ini
(cd "$stage" && COPYFILE_DISABLE=1 zip -qr NeoPatch-M0.zip M0)
mv "$stage/NeoPatch-M0.zip" build/
unzip -tq build/NeoPatch-M0.zip
echo "$out"

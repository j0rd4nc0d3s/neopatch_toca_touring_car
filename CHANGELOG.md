# Changelog / Registro de cambios

All notable changes to this project are documented here. Each version has an English and a Spanish section.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

Todos los cambios importantes de este proyecto se documentan aquí. Cada versión tiene una sección en inglés y otra en español.
El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y el proyecto usa [Versionado Semántico](https://semver.org/lang/es/).

## [Unreleased]

## [1.4.0] - Unreleased

### English

- Optional Xbox support for TOCA 1.1a through the user's Xidi v5.0.0 Win32 DLL. The supplied profile maps the left stick, combined triggers and D-pad. Set `Xidi=1` to enable it.
- Original DirectInput force feedback drives rumble. NeoPatch retries invalid zero-time initial effects and limits excessive sine magnitudes on Xidi virtual devices. Native 50 ms impacts play for 150 ms with a square-root intensity curve on Xidi controllers. No logging or separate feedback setting is required.

### Español

- Soporte opcional de mando Xbox para TOCA 1.1a con la DLL Win32 de Xidi v5.0.0 del usuario. El perfil incluido configura el stick izquierdo, los gatillos combinados y la cruceta. Se activa con `Xidi=1`.
- La vibración procede de los efectos DirectInput originales. NeoPatch reintenta los efectos iniciales rechazados por tiempos nulos y limita las magnitudes sinusoidales excesivas en dispositivos virtuales Xidi. Los impactos de 50 ms se reproducen durante 150 ms con una curva de intensidad de raíz cuadrada en mandos Xidi. Funciona sin activar registros ni opciones adicionales.

## [1.3.2] - 2026-12-19

### English

- The `v1.3.1` tag was pushed before this section existed, so it has no release; 1.3.2 contains those changes.
- Removed the music prototype scripts used during development (M0–M5); the installer and `cd_extract.exe` replace them.
- README: the game is enjoyable at both 30 and 60 FPS in play-testing (wet handling is still not compared under controlled conditions), and music was checked on several circuits.

### Español

- La etiqueta `v1.3.1` se subió antes de que existiera esta sección y no tiene release; la 1.3.2 incluye esos cambios.
- Eliminados los scripts prototipo de música usados durante el desarrollo (M0–M5); los sustituyen el instalador y `cd_extract.exe`.
- README: en las pruebas de juego es disfrutable a 30 y a 60 FPS (la conducción en mojado sigue sin compararse en condiciones controladas) y la música se comprobó en varios circuitos.

## [1.3.0] - 2026-12-19

### English

- Original music without the CD (`Music=1`, 1.1a exe only). The installer can copy the five audio tracks from your original CD, an NRG or BIN/CUE image or a folder of WAVs to `NeoPatch\Music`. Every track is checked by length and SHA-256 fingerprints before it is written. An ISO is refused because it has no audio. No music is distributed.
- Tested on Windows 11: extraction from the physical CD and from an NRG image, and music in the menus and in races without the CD. A from-scratch install with the 1.3.0 installer and the recommended settings was checked with dgVoodoo2: graphics enhancements, music and startup videos.
- The installer asks about every enhancement (16:9, 60 FPS, rain, draw distance, opponent detail) and about playing without the CD. Enter accepts the value already in `toca_fix.ini` (a missing option counts as off) or, on a new install, the recommended one; `toca_fix.ini` now ships with the recommended values. Options it does not ask about are kept.
- Files and folders (game, CD or mounted ISO, 1.1a patch, disc image) are chosen in a File Explorer window instead of typing paths.
- At the end the installer reminds you that these enhancements need dgVoodoo2.
- Documented the dgVoodoo2 GDI setting that restored both original startup videos on the Windows 11 test PC, with a reference `dgVoodoo.conf`.

### Español

- Música original sin el CD (`Music=1`, solo con el exe 1.1a). El instalador puede copiar las cinco pistas de audio de tu CD original, de una imagen NRG o BIN/CUE o de una carpeta de WAV a `NeoPatch\Music`. Cada pista se comprueba por longitud y huellas SHA-256 antes de escribirla. Una ISO se rechaza porque no tiene audio. No se distribuye ninguna música.
- Probado en Windows 11: extracción desde el CD físico y desde una imagen NRG, y música en los menús y en carrera sin el CD. Se comprobó una instalación desde cero con el instalador 1.3.0 y los valores recomendados, con dgVoodoo2: mejoras gráficas, música y vídeos de inicio.
- El instalador pregunta por cada mejora (16:9, 60 FPS, lluvia, distancia de dibujado, detalle de rivales) y por jugar sin el CD. Enter acepta el valor que ya tenga `toca_fix.ini` (si falta una opción, cuenta como desactivada) o, en una instalación nueva, el recomendado; `toca_fix.ini` trae ahora los valores recomendados. Se conservan las opciones por las que no pregunta.
- Los ficheros y carpetas (juego, CD o ISO montada, parche 1.1a, imagen de disco) se eligen en una ventana del Explorador, sin escribir rutas.
- Al terminar, el instalador recuerda que estas mejoras necesitan dgVoodoo2.
- Documentada la opción GDI de dgVoodoo2 que recuperó ambos vídeos originales de inicio en el equipo de pruebas con Windows 11, con un `dgVoodoo.conf` de referencia.

## [1.2.0] - 2026-12-19

### English

- Optional 60 FPS race target, time-adjusted rain, ×2.5 or ×3 draw distance and two independent opponent detail settings for the High preset. Flags, wipers and horizon animations follow elapsed race time at 60 FPS.
- All five options default to off. See the README for the supported INI values and profile J, tested visually on Windows with TOCA 1.1a. Wet handling at 30 and 60 FPS has yet to be compared under controlled conditions.

### Español

- Objetivo opcional de 60 FPS en carrera, lluvia ajustada al tiempo, distancia ×2,5 o ×3 y dos ajustes independientes de detalle de rivales en calidad Alta. A 60 FPS las banderas, el limpiaparabrisas y las animaciones del horizonte siguen el tiempo de carrera.
- Las cinco opciones están desactivadas por defecto. El README incluye los valores admitidos del INI y el perfil J, probado visualmente en Windows con TOCA 1.1a. Queda pendiente comparar la conducción en mojado a 30 y 60 FPS en condiciones controladas.

## [1.1.0] - 2026-12-18

### English

#### Added

- A table of in-memory patches in `dinput.dll`, keyed by the SHA-256 of `tourcars.exe`. A patch is applied only on a recognised build, only if its option is on, and only if the bytes at its address are exactly the expected ones; otherwise it is skipped and the reason is written to `toca_portio.log` (with `Log=1`).
- Host unit tests for that table (`scripts/test-host.sh`), run in CI.
- `Widescreen=1` (off by default, 1.1a exe only): the "High" resolution becomes 854x480 (16:9), the 3D view is Hor+ and the race HUD is anchored to the sides of the 16:9 screen. All its patches are applied together or none. The starting gantry moves 214 pixels to the right in the full 854 layout.
- The patch table can now also hook game code: whole instructions move into a small stub that calls C code. Stubs are written while their memory is read-write and then made read-execute (never both).
- `scripts/verify-patches.py`, a local check of every patch against your own `tourcars.exe`.

#### Fixed

- `DisclessMode=1` did not enable the single-player modes without a disc: the game answers "no CD" whenever the CD path equals the game path, whatever the drive type. Confirmed with the real game. On the 1.1a exe a checked 5-byte patch (`nocd-argcmp`) fixes it.

### Español

#### Añadido

- Una tabla de parches en memoria en `dinput.dll`, indexada por el SHA-256 de `tourcars.exe`. Un parche se aplica solo en una versión reconocida, solo si su opción está activada y solo si los bytes de su dirección son exactamente los esperados; si no, se omite y el motivo se escribe en `toca_portio.log` (con `Log=1`).
- Tests unitarios en el host para esa tabla (`scripts/test-host.sh`), ejecutados en la CI.
- `Widescreen=1` (desactivado por defecto, solo exe 1.1a): la resolución "Alta" pasa a 854x480 (16:9), la vista 3D es Hor+ y el HUD de carrera se ancla a los lados de la pantalla 16:9. Sus parches se aplican todos juntos o ninguno. El semáforo y su brazo se desplazan 214 píxeles a la derecha en la vista completa de 854.
- La tabla de parches ahora también puede enganchar código del juego: instrucciones completas pasan a un pequeño stub que llama a código C. Los stubs se escriben mientras su memoria es de lectura-escritura y después pasa a lectura-ejecución (nunca ambas).
- `scripts/verify-patches.py`, una comprobación local de cada parche contra tu propio `tourcars.exe`.

#### Corregido

- `DisclessMode=1` no habilitaba los modos de un jugador sin disco: el juego responde "sin CD" siempre que la ruta del CD sea igual a la de la carpeta del juego, sea cual sea el tipo de unidad. Confirmado con el juego real. En el exe 1.1a lo corrige un parche comprobado de 5 bytes (`nocd-argcmp`).

## [1.0.0] - 2026-12-15

### English

#### Added

- `dinput.dll`, a 32-bit proxy DLL for `tourcars.exe` that emulates the VGA port instructions (`IN`/`OUT`, `INS`/`OUTS`) behind the Windows 10/11 crash `0xC0000096` (DAC palette ports `0x3C7`/`0x3C8`/`0x3C9` and the retrace status port `0x3DA`). `DirectInputCreateA` is forwarded to the real system `dinput.dll`.
- `toca_fix.ini` options, both off by default: `Log=1` (diagnostic logs) and `DisclessMode=1` (optional: play from the game folder without the CD).
- `portio_test.exe`, a self-test that checks the emulation on your PC without the game.
- `Install-TocaFix.bat` / `Install-TocaFix.ps1`, an interactive installer: finds the game, copies the missing files from the CD or a mounted ISO (never overwriting), runs the 1.1a patch that you supply, installs the DLL and the `.ini`, and creates a shortcut with the game's icon. Offers a `.bak` backup (default: yes) before replacing any file; supports `-DryRun` and parameters for unattended use.
- Build script (`build.sh`), release packaging (`scripts/build-release.sh`), CI, tag-triggered releases with `SHA256SUMS` and a build-provenance attestation, CodeQL, Dependabot, `CODEOWNERS`, `SECURITY.md` and a pull request template.
- English and Spanish documentation (`README.md`, `README.es.md`).

#### Known limitations

- Indeo IV41 videos do not play, except the Codemasters intro.
- The patch step and starting the game from a clean install have not been tested end to end yet.

### Español

#### Añadido

- `dinput.dll`, una DLL proxy de 32 bits para `tourcars.exe` que emula las instrucciones de puertos VGA (`IN`/`OUT`, `INS`/`OUTS`) causantes del cierre `0xC0000096` en Windows 10/11 (puertos de paleta DAC `0x3C7`/`0x3C8`/`0x3C9` y puerto de estado de retrazado `0x3DA`). `DirectInputCreateA` se reenvía al `dinput.dll` real del sistema.
- Opciones de `toca_fix.ini`, ambas desactivadas por defecto: `Log=1` (registros de diagnóstico) y `DisclessMode=1` (opcional: jugar desde la carpeta del juego sin el CD).
- `portio_test.exe`, un autotest que comprueba la emulación en tu PC sin necesitar el juego.
- `Install-TocaFix.bat` / `Install-TocaFix.ps1`, un instalador interactivo: localiza el juego, copia lo que falta desde el CD o una ISO montada (sin sobrescribir nunca), ejecuta el parche 1.1a que aportas tú, instala la DLL y el `.ini`, y crea un acceso directo con el icono del juego. Ofrece copia `.bak` (por defecto: sí) antes de reemplazar cualquier fichero; admite `-DryRun` y parámetros para uso no interactivo.
- Script de compilación (`build.sh`), empaquetado de releases (`scripts/build-release.sh`), CI, releases al empujar un tag con `SHA256SUMS` y atestación de procedencia, CodeQL, Dependabot, `CODEOWNERS`, `SECURITY.md` y plantilla de pull request.
- Documentación en inglés y español (`README.md`, `README.es.md`).

#### Limitaciones conocidas

- Los vídeos Indeo IV41 no se reproducen, salvo la intro de Codemasters.
- El paso del parche y el arranque del juego desde una instalación limpia aún no se han probado de extremo a extremo.

[Unreleased]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.3.2...HEAD
[1.3.2]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.3.0...v1.3.2
[1.3.0]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.2.0...v1.3.0
[1.2.0]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.1.0...v1.2.0
[1.1.0]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.0.0...v1.1.0
[1.0.0]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/releases/tag/v1.0.0

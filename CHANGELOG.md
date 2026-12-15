# Changelog / Registro de cambios

All notable changes to this project are documented here. Each version has an English and a Spanish section.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses [Semantic Versioning](https://semver.org/).

Todos los cambios importantes de este proyecto se documentan aquí. Cada versión tiene una sección en inglés y otra en español.
El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/) y el proyecto usa [Versionado Semántico](https://semver.org/lang/es/).

## [Unreleased]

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

[Unreleased]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/j0rd4nc0d3s/neopatch_toca_touring_car/releases/tag/v1.0.0

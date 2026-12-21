# TOCA Touring Car Championship (1997) - fix for Windows 10/11

**Makes TOCA Touring Car Championship (Codemasters, 1997, PC) start on Windows 10 and 11 instead of crashing with error `0xC0000096`.**

This tool works on **your own copy of the game**. It asks before each step and keeps a backup copy of any file it replaces (you can say no).

[Leer en español](README.es.md)

---

## Legal note

- **No game files are included or distributed here.** You need your own copy of the game (the original CD or an ISO of it). The files are copied from *your* disc to *your* game folder on *your* PC.
- **The 1.1a game patch is not included.** You provide it yourself (`patchefg.exe` or `patchsi.exe`, depending on your disc).
- **dgVoodoo is not included.** It is a manual step with its own license, and the graphics enhancements (16:9) and the startup videos need it: <https://github.com/dege-diosg/dgVoodoo2>.
- This is an unofficial hobby project, not affiliated with the developer or the publisher of the game. "TOCA Touring Car Championship" and "Codemasters" belong to their owners. The MIT license of this repository covers only the files in it; it gives no rights over the game.

## What is the problem?

Windows 95/98 let programs talk to the graphics card directly with the processor instructions `IN` and `OUT`. The game does this to set its colour palette. Windows 10/11 forbids it and closes the game with error `0xC0000096`. Graphics wrappers such as dgVoodoo cannot help, because the crash happens before DirectDraw is used.

## What does this tool do?

| Part | What it does |
|---|---|
| `dinput.dll` | A small library placed next to `tourcars.exe`. The game loads it (it asks for `dinput.dll`) and it emulates those forbidden instructions, so the game no longer crashes. It uses Windows DirectInput by default and optionally supports Xbox controllers through Xidi. On a recognised `tourcars.exe` build (checked by SHA-256) it can also apply small, byte-checked in-memory patches, each one switched by an option in `toca_fix.ini`. |
| `Install-TocaFix.bat` / `.ps1` | A guided installer. It finds the game, copies the files that are missing from your CD/ISO, runs the 1.1a patch that you provide, installs `dinput.dll`, optionally recovers the original music from your CD or image, writes `toca_fix.ini` and creates a shortcut with the game's icon. |
| `Extract-CD.ps1` + `cd_extract.exe` | Used by the installer to copy the music from your original CD, an NRG or BIN/CUE image, or a folder of your own WAVs. It checks that they are the TOCA tracks before writing anything. No music is included. |
| `toca_fix.ini` | [Options and supported values](#options-toca_fixini). It holds the recommended values, which the installer proposes at each question. A missing option stays off in the DLL. |
| `selftest\portio_test.exe` | A self-test that checks on your PC that the emulation works. It does not need the game. |

## What you need

- Windows 10 or 11.
- **The game already installed**, so that `tourcars.exe` exists in its folder. (The original `setup.exe` does not run on Windows 10/11; the installer of this tool needs the game folder to exist and cancels if it does not find `tourcars.exe`.)
- **Your original CD or a mounted ISO** (any drive or folder that contains `DATA\` and `speech\pc\`).
- **The 1.1a patch** (`patchefg.exe` / `patchsi.exe`), supplied by you.
- **dgVoodoo2**, needed for the graphics enhancements (16:9) and the startup videos, and for better graphics and resolution (manual, not included, not touched by the installer).

## Step by step (no technical knowledge needed)

1. **Download the zip.** Open the [Releases page](../../releases/latest) and download `neopatch_toca_touring_car-vX.Y.Z.zip`.
2. **Unzip it.** Right-click the zip and choose **Extract All...** (do not run anything from inside the zip).
3. **Mount the ISO** if you use one: right-click the `.iso` and choose **Mount**. If you have the physical CD, put it in the drive.
4. **Open the installer.** Double-click **`Install-TocaFix.bat`**.
   - If Windows says *"Windows protected your PC"*, click **More info** and then **Run anyway**. The installer is plain text: you can open `Install-TocaFix.ps1` with Notepad and read exactly what it does.
   - If the game is in a protected folder such as `C:\Program Files (x86)`, right-click `Install-TocaFix.bat` and choose **Run as administrator**; otherwise the installer stops with a message.
5. **Answer the questions.** The installer shows what it will do and asks before each step. *Its messages are in Spanish.* Questions end in `[S/n]` or `[s/N]`: the capital letter is the default, so just press Enter to accept it; type `y` or `s` for yes and `n` for no.
   1. *Where is the game?* It tries to find `tourcars.exe` by itself and asks you to confirm it. Otherwise a File Explorer window opens to pick it. No step asks you to type a path.
   2. *Where is the CD?* Confirm the detected drive, or pick the CD drive or mounted ISO in the window.
   3. *Which voice languages to install?* It offers the ones that exist on your disc.
   4. *Apply patch 1.1a?* If you say yes, pick the patch you downloaded in the window; its installer opens and you follow it.
   5. *Play without the CD?* See [Play without the disc](#play-without-the-disc-disclessmode-optional). *Recover the original music?* Choose 1 (original CD), 2 (NRG image or the `.cue` of a BIN/CUE, in a window) or 3 (folder of WAVs, in a window). See [Music](#music-music-optional). Then it asks about every enhancement: 16:9, 60 FPS, rain, draw distance and opponent detail. You can also enable Xbox support with Xidi. See [Options](#options-toca_fixini).
   - At each question, Enter accepts the proposal: the value already in your `toca_fix.ini` (a missing option counts as off) or, on a new install, the recommended one (graphics enhancements on, ×3 distance and Xbox support off). *Play without the CD* is only proposed when the game folder is complete.
   6. *Create a shortcut on the Desktop too?* Optional.
   - Whenever the installer is about to **replace** a file, it asks whether to keep a `.bak` copy (default: yes).
6. **Done.** Start the game with the shortcut **TOCA Touring Cars** that the installer created (not with `tourcars.exe` directly: the game needs its launch arguments, otherwise it shows *"You cannot run the TourCars.exe program directly !"*).

Want to see what would happen first? Run it from a terminal with `-DryRun`: it shows the steps and changes nothing.

### Installer options (advanced)

`Install-TocaFix.bat` passes its arguments to the script, for unattended use:

`-Yes -GameExe <path> -Source <path> -Languages <list|all> -PatchExe <path> -DllPath <path> -Discless yes|no -Music no|CD|Image|Wav -MusicSource <path> -DesktopShortcut yes|no -CdDrive G: -SkipPatch -DryRun`

With `-Yes`, the enhancements and *Play without the CD* take the value from `toca_fix.ini` or, on a new install, the recommended one, and without `-Music` the music is not extracted.

## Options (`toca_fix.ini`)

Close the game and edit `toca_fix.ini` next to `tourcars.exe`. Use one line per option under `[toca-fix]`. Missing options default to `0`. The installer asks about every option except `Log`, and keeps everything it does not ask about. **The graphics enhancements need dgVoodoo2** (16:9 does not work without it); the installer reminds you at the end.

| Option | Supported values | Effect |
| --- | --- | --- |
| `Xidi` | `0` / `1` | Xbox controller and rumble via Xidi v5.0.0 Win32. Optional, 1.1a only. |
| `Log` | `0` / `1` | Diagnostics off or on. Each launch with logging enabled overwrites `toca_portio.log`. |
| `DisclessMode` | `0` / `1` | Play with or without the CD. See the shortcut requirements below. |
| `Music` | `0` / `1` | No music, or the original music from `NeoPatch\Music`. 1.1a exe only. |
| `Widescreen` | `0` / `1` | At High resolution, 640×480 or 854×480. |
| `Race60FPS` | `0` / `1` | Target 30 or 60 FPS during races. |
| `DrawDistance` | `0`, `1`, `3` | Original distance (×1), ×2.5 or ×3, respectively. |
| `OpponentDetail` | `0` / `1` | On High, opponents switch models at 20 and 40 game units or at 40 and 80. |
| `OpponentGrid` | `0` / `1` | On High, simultaneous high and medium detail limits rise from 4 and 5 to 16 per level. Distance still determines the model. |
| `RainTiming` | `0` / `1` | Original or time-adjusted fall speed for normal rain. Recommended at 60 FPS. |

**Maximum distance is ×3.** Use only the codes in the table. `DrawDistance=2` keeps the original distance. For ×2.5 enter `DrawDistance=1`. Fractional values are unsupported. Visible range also depends on the circuit and weather. For all other options use `0` for off and `1` for on.

### Race profile J (v1.2.0)

With the v1.2.0 DLL and the 1.1a executable, select High graphics quality. Add or update these five lines under `[toca-fix]`. Keep your existing `DisclessMode` and `Widescreen` settings. Use `Log=0` for normal play.

```ini
Race60FPS=1
DrawDistance=3
OpponentDetail=1
OpponentGrid=1
RainTiming=1
```

Profile J was visually checked on Windows. If the starting grid stutters, try `OpponentGrid=0` first. For the original timing, set both `Race60FPS=0` and `RainTiming=0`. In play-testing the game is enjoyable at both 30 and 60 FPS; wet skids at 30 and 60 FPS have not been compared under controlled conditions, so identical handling is not claimed.

### Music (`Music`, optional)

The game plays its music as CD audio tracks, which Windows 10/11 no longer does for the original code. The installer copies those five tracks from **your own copy** to `NeoPatch\Music` in the game folder (about 260 MB) and sets `Music=1`. After that the game plays music without the CD.

- Supported sources: the original CD in a drive (or a virtual drive with audio tracks), an **NRG** or **BIN/CUE** image (pick the `.cue`; no need to mount it) or a folder with the five WAVs (44,100 Hz, 16-bit, stereo; any file names).
- An **ISO** does not work: it holds only the data track, without the music. The installer explains this and carries on without music.
- The length and SHA-256 fingerprints of every track are checked before writing. If anything does not match, nothing is installed and the game runs as before, without music. A `informe-musica-*.zip` report with no audio or paths is left in `NeoPatch`.
- To redo it, delete `NeoPatch\Music` and run the installer again. If the five tracks are already there, they are not extracted again.
- **Tested on Windows 11 with the 1.1a exe:** extraction from the physical CD and from an NRG image; music in the menus and on several circuits without the CD. A from-scratch install with the 1.3.0 installer, the recommended settings and dgVoodoo2 was checked: graphics enhancements, music and startup videos.

### Play without the disc (`DisclessMode`, optional)

An optional setting for PCs that have no CD drive, or for people who do not want to insert the disc every time. You decide: the installer asks (on a new install it proposes *Yes*, the recommended value) or you edit `toca_fix.ini`.

- With `DisclessMode=1` the game reads `DATA`, `Video`, `fe` and the voices from **its own folder**, so the installation must be complete: the installer copies them from your own CD/ISO first. It does not install anything the game does not already have from your own copy.
- **There is no copy protection to remove.** The game only decides "CD present" from two things: its first two command-line paths (game folder and CD) must be different, and the CD path must have the drive type CD-ROM (it does not look for a special disc). With this option the shortcut passes `"." "." 0`, `dinput.dll` answers "CD-ROM" for that pseudo drive `.:\`, and a checked 5-byte in-memory patch (`nocd-argcmp`) stops the game treating the two equal paths as "no CD". The patch is only applied to the exact 1.1a `tourcars.exe` it was written for (recognised by its SHA-256); any other build is left untouched. Real drives are not touched.
- **This project only offers the option; each user is responsible for how they use it.** You must own your original copy of the game. Do not use it with a copy you do not own.
- Without the option (`DisclessMode=0`) the shortcut passes the CD drive letter (for example `"." "G:" 0`) and the original disc must be in that drive.
- **Verified with the real game (2026-12-15):** on the 1.1a exe, with no disc in the PC, the game starts and every game mode is available (`toca_portio.log` shows `patch nocd-argcmp: applied`).

### 16:9 widescreen (`Widescreen`, optional)

With `Widescreen=1` the game's **High** resolution (graphics menu) becomes **854x480 (16:9)** instead of 640x480, and:

- the 3D view is **Hor+**: you see more on the sides and nothing is stretched (every camera; mirrors keep their look);
- the race HUD is placed for 16:9: the main single-player elements and the rev-counter keep their 640-wide position and move with the side of the screen they belong to (left side stays, centre +107 pixels, right side +214). Other elements keep the game's own proportional placement, and so does the whole HUD in two-player split screen.

It only works on the **1.1a** `tourcars.exe`; on any other exe nothing is changed. All its patches are applied together or not at all (`toca_portio.log` with `Log=1` says which).
**dgVoodoo2 is required** for this option: Windows does not offer an 854x480 mode by itself, and the High preset looks for an 854x480 mode, so without dgVoodoo listing it High keeps no usable mode. The menus keep running at 640x480, which dgVoodoo centres on screen. dgVoodoo also turns 854x480 into your screen's resolution. First settings to try in `dgVoodoo.conf` (dgVoodoo's own options):

```ini
[DirectX]
Resolution                 = h:3840, v:2160   ; or h:2560, v:1440 / h:1920, v:1080
[DirectXExt]
ExtraEnumeratedResolutions = 854x480
```

**Tested on Windows with 1.1a and dgVoodoo2.** Checks covered 854×480 racing, centred 640×480 menus, the single-player HUD, headlights and the starting gantry (housing, lights and arm shifted 214 pixels to the right so the arm reaches the screen edge).

With `Log=1`, each launch overwrites `toca_portio.log`. Save a copy before restarting the game.

For startup videos, enable `gdi` in the `[GeneralExt]` section of `dgVoodoo.conf`. If `SystemHookFlags` already contains other flags, append `gdi` with a comma. On the Windows 11 test PC, both videos played in full with sound in fullscreen mode, without converting the AVI files or changing the DLL.

```ini
[GeneralExt]
SystemHookFlags = gdi
```

The [test PC configuration](docs/examples/dgVoodoo.conf.example) includes all settings used at 4K, including 16× anisotropic filtering. To try it, back up your configuration and copy the example next to `tourcars.exe` as `dgVoodoo.conf`. Adjust `Resolution` under `[DirectX]` to match your display.

## Xbox controller and rumble (optional)

On TOCA 1.1a, NeoPatch uses the game's original force feedback effects to drive rumble through Xidi. Steering response stays under the game's control. Windows 11 testing with an Xbox Series X controller confirmed D-pad navigation and rumble on kerbs, off track and during impacts.

The controller plays 50 ms impact pulses for 150 ms. Lighter hits feel stronger while full-strength hits retain their maximum intensity. A glancing contact can remain silent if TOCA generates no pulse. This adjustment leaves damage, physics and surface rumble unchanged.

1. Download and extract [Xidi v5.0.0](https://github.com/samuelgr/Xidi/releases/tag/v5.0.0) separately. NeoPatch includes the controller profile. The installer checks the hash of that release's Win32 DLL.
2. Answer **yes** to the Xbox prompt and select **`Win32\Xidi.32.dll`**. You can keep an existing custom profile. For manual setup, copy that DLL and `xidi\Xidi.ini` from the NeoPatch ZIP into the folder containing `tourcars.exe`. Set `Xidi=1` under `[toca-fix]` in `toca_fix.ini`. **Keep NeoPatch's `dinput.dll`.** Leave out Xidi's `dinput.dll`, `dinput8.dll` and `winmm.dll` proxies.
3. Connect the controller before starting the game. Select joystick, analogue steering and analogue acceleration. Try **Low** sensitivity if steering feels too quick.

Use the left stick to steer, RT to accelerate and LT to brake. The triggers share an axis and cancel each other when pressed together. The D-pad sends keyboard arrows even during races. The triggers may still move the menu cursor.

**Upgrading from RC1, RC2 or RC3.** Replace the NeoPatch DLL and use the included profile to turn off Xidi logging. Keep `Xidi=1`, set `Log=0` and remove the obsolete `XidiRetryFFB` line. Rumble fixes now apply automatically.

If the DLL is missing or fails to load, the game uses Windows input. With several devices connected, check which receives feedback. To troubleshoot, try the Xbox controller alone and temporarily enable `Log=1` to inspect `toca_portio.log`. To revert, close the game, set `Xidi=0` and restart. Remove `Xidi.32.dll` and `Xidi.ini` only if added for this option, or restore your previous copies.

## Play with better graphics (dgVoodoo)

This is a manual step that the installer does not do. Download dgVoodoo2 from its own page and copy `DDraw.dll`, `D3DImm.dll` and `dgVoodoo.conf` next to `tourcars.exe`. Do it **after** running the installer. Resolutions such as 1600x1200 have been tried.

## Status and limitations

Verified:

- The self-test `portio_test.exe` passes (palette reads/writes, `rep outsb/insb`, 16-bit `OUT`, retrace polling and the options), in both modes: with a `toca_fix.ini` (`Log=1`, `DisclessMode=1`) and with `--plain` (no `.ini`). It runs in CI on every change. Without the DLL the same program dies with `0xC0000096`.
- **With the real game (2026-12-15), `DisclessMode=1`, no disc:** the game starts and all modes are available (1.1a exe, Windows 11).
- **With the real game (2026-12-15):** `tourcars.exe` (1.1a patched) + this `dinput.dll` + dgVoodoo2 runs on Windows 11 with picture and sound OK, launched as `Tourcars.exe "." "G:" 0` with the original CD in drive `G:`.
- The installer was tested on a fresh folder that held only the v1.0 `tourcars.exe`, with the original English CD as the source: 781 files copied, identical to the CD; a second run copies nothing; replacing `toca_fix.ini` or the shortcut makes `.bak` copies; the dry run changes nothing; a missing `tourcars.exe` cancels.

**Not tested yet:**

- The **patch step** from start to finish (it needs the patch's own graphical window).
- **Starting the game from a clean installation** made with this installer.

Known limitations:

- Without a CD path (`DisclessMode` off and no disc) the *start game* menu only offers LAN/COMM, because the single-player entries need the "CD present" check.
- The installer only recognises the v1.0 `tourcars.exe` (788,480 bytes) as "not patched yet"; any other build is assumed to be patched already.

## Undo

Delete `dinput.dll`, `toca_fix.ini` and the `NeoPatch` folder from the game folder. Nothing else is modified. If you made a `.bak` copy of a file the installer replaced, rename it back (turn on *View -> Show -> File name extensions* in File Explorer).

## Common problems

| What you see | What it means / what to do |
|---|---|
| *"No se encuentra tourcars.exe"* (cannot find it) | The game is not installed in that folder. Install it first, then run the installer again. |
| *"No se puede escribir en ..."* (cannot write) | The game is in a protected folder. Right-click `Install-TocaFix.bat` and choose **Run as administrator**. |
| *"El origen ... no parece el CD de TOCA"* (the source does not look like the TOCA CD) | The folder or drive must contain `DATA\` and `speech\pc\`. Mount the ISO or insert the disc and try again. |
| The black window closes at once | Open `Install-TocaFix.bat` from the unzipped folder, not from inside the zip. |
| The game closes at start with `0xC0000096` | `dinput.dll` is not next to `tourcars.exe`, or you start the game from a different copy of the folder. |
| Videos are black or missing | Check both AVI files in `Video` and enable `SystemHookFlags = gdi` in `[GeneralExt]` of `dgVoodoo.conf`. |
| No music | Check `Music=1` in `toca_fix.ini` and the five `trackNN.wav` files in `NeoPatch\Music`. If extraction failed, open the `informe-musica-*.zip` in `NeoPatch`. |
| An antivirus complains | A DLL that emulates processor instructions can look odd to an antivirus. The source code is in `src/portio.c` and you can build it yourself. |

## Check your download

Each release has a `SHA256SUMS` file and a build-provenance attestation:

```
sha256sum -c SHA256SUMS
gh attestation verify neopatch_toca_touring_car-vX.Y.Z.zip --repo j0rd4nc0d3s/neopatch_toca_touring_car
```

On Windows PowerShell: `Get-FileHash .\neopatch_toca_touring_car-vX.Y.Z.zip` and compare it with `SHA256SUMS`.

## For developers

```
src/portio.c           the proxy DLL (VGA port emulation + options)
tests/portio_test.c    the self-test
installer/             Install-TocaFix.bat / .ps1, Extract-CD.ps1 (music) and an example toca_fix.ini
scripts/               build-release.sh, extract-changelog.sh, check-no-binaries.sh, harden-repo.sh
build.sh               builds build/dinput.dll, build/cd_extract.exe and build/portio_test.exe
.github/               CI, release and CodeQL workflows, CODEOWNERS, SECURITY.md, PR template, Dependabot
```

- **Build:** `./build.sh` (needs `mingw-w64`, compiler `i686-w64-mingw32-gcc`). The test must run on Windows next to `dinput.dll`: `portio_test.exe` and `portio_test.exe --plain`.
- **Release:** add the version to `CHANGELOG.md` (English and Spanish), merge to `main`, then push a tag such as `v1.0.0`. The workflow checks the tag, builds, tests, packages `neopatch_toca_touring_car-<tag>.zip`, writes `SHA256SUMS`, attests the build and creates the GitHub release with the notes taken from the changelog.
- **Pull requests:** see [.github/PULL_REQUEST_TEMPLATE.md](.github/PULL_REQUEST_TEMPLATE.md). Never commit game files, game patches or dgVoodoo.

### Technical notes

- Root cause: `tourcars.exe` programs the VGA DAC palette (ports `0x3C7`/`0x3C8`/`0x3C9`; for example the read-palette routine at VA `0x49EA8A` crashes at `0x49EA9E`) and polls the vertical retrace (port `0x3DA`, VA `0x482B96` and `0x49CFF7`). Windows NT raises `STATUS_PRIVILEGED_INSTRUCTION`. WER signature: `tourcars.exe`, fault offset `0x0009ea9e`, exception `0xc0000096`.
- `dinput.dll` installs a vectored exception handler that emulates the instruction against a small VGA DAC and status-register model (fake 60 Hz retrace) and continues. By default `DirectInputCreateA` goes to `SysWOW64\dinput.dll`.
- The "CD present" check (patched build, VA `0x4687D2`): `present = (argv[0] != argv[1]) && GetDriveTypeA("<first char of argv[1]>:\") == DRIVE_CDROM`. It tests the drive *type* only, not the media.
- Launch line used by the original setup: `"<GameDir>\Tourcars.exe" "<GameDir>" "<CDPath>" <CardHintIndex>` (exactly three tokens in v1.0; the 1.1a build also accepts a fourth one, `BILINEAR_CARS`).
- Two builds were seen: the CD build (PE timestamp 1998-01-23) and the 1.1a patched build (1998-01-14), same size, different code, same VGA code. v1.0 (788,480 bytes) is what the installer treats as "not patched yet".

## License

[MIT](LICENSE). It covers only the files in this repository, not the game.

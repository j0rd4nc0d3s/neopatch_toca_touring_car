# toca-fix 1.x: NO-CD fix and in-memory improvements for the 1.1a exe

Date: 2026-12-15. Status: approach and iteration order approved by the user in conversation.

## Intent and why

The project makes TOCA Touring Car Championship (1997) run on Windows 10/11 with a small `dinput.dll`
placed next to `tourcars.exe`. The user wants a clean, auditable alternative to heavier fixes (tocafix):
a light layer that works together with dgVoodoo2 and changes as little of the game as possible.
tocafix and the AuToMaNiAk005 widescreen fix are used only as maps of where to look, never copied.

## Goals

1. `DisclessMode=1` really works: all single-player modes available with no disc in the PC.
2. Native resolution and Hor+ widescreen in races (any aspect wider than 4:3); find the highest
   resolution that does not break the game, to be used with dgVoodoo.
3. Draw distance x2.5 (configurable).
4. Race at 60 fps instead of 30 (game-side limiter, not only dgVoodoo's limit).
5. Cheats menu.
6. Later iteration: Xbox Series gamepad (as in the Colin McRae project).

## Non-goals / anti-goals

- No replacement of `ddraw.dll` or of the renderer; dgVoodoo2 stays the graphics layer.
- No modified `tourcars.exe` is distributed; nothing from the game is shipped.
- No interpolation engine, no memory rollback, no process injection.
- Must never silently patch an unknown build: a mismatch means "skip and log", not "guess".

## Constraints

- Target exe: v1.1a, 790,016 bytes (the v1.0 exe is 788,480 bytes). Other builds are not patched.
- 32-bit, MSVC 5 build, image base 0x400000, no relocations, no packer.
- Cannot run the game from the dev environment: every step is tested by the user on Windows, with the log on.
- Everything stays toggleable in `toca_fix.ini`; undo = delete `dinput.dll`.

## Approaches considered

- **A. In-memory patches from `dinput.dll` (chosen).** Small, auditable, compatible with dgVoodoo, reversible.
  Trade-off: every address must be found for our build and tested by hand.
- B. Statically patched exe (like the widescreen fix). Simple at run time, but needs a local binary patcher,
  and the file must not be distributed. Harder to toggle options.
- C. tocafix-style `ddraw.dll` replacement. Largest feature set, but fragile, conflicts with dgVoodoo,
  and bound to v1.0. Rejected.

## Design

### Patch table
A table of patches keyed by SHA-256 of the exe. Each patch has: name, address, expected bytes, new bytes (or a hook),
ini switch. Before applying, the expected bytes are compared; on mismatch the patch is skipped and logged.
Addresses are found by instruction signature against v1.0 (mapping already measured, offsets differ per area):

| Point | v1.0 | 1.1a |
|---|---|---|
| CD check | 0x468171 | 0x4687d2 |
| Projection setup | 0x48f4e3 | 0x48fa83 |
| Draw distance (fog / far clip) | 0x48f069 | 0x48f609 |
| Frame time `dt` | 0x412b00 | 0x412ab0 |
| Present | 0x48229e | 0x48269e |
| Race limiter | 0x4662eb | 0x469f9b (to verify) |
| Camera projection copy | 0x47a3d0 | two candidates: 0x47a7d0 / 0x47ab10 (to resolve) |

### 0. NO-CD
Cause: the check at 0x4687d2 returns "CD present" only if `argv[0] != argv[1]` (HD path vs CD path) and
`GetDriveTypeA("X:\") == DRIVE_CDROM`. Disc-less mode launched `"." "." 0`, so the paths were equal and the
drive type was never consulted. Fix: the shortcut passes a different, short CD path that starts with `.`
(first candidate `"." "./" 0`); the existing `GetDriveTypeA` hook answers CD-ROM for `.:\`.
The CD path is copied into a ~0x18-byte stack buffer when speech paths are built, so it must stay short.
Fallback if the launcher argument is not accepted: hook the comparison inside `dinput.dll`.
The installer and README are updated; the "not verified" note stays until the user confirms.

### 2. Widescreen Hor+
Scale column 0 of the camera clip matrix by k = (4/3)/aspect and divide the screen half-width by k keeping the
centre, only for full-width 16-bit viewports (the idea documented for the reference, re-derived on 1.1a).
k comes from the display aspect or from the ini. 16:9 first; the max sensible resolution is found by testing
with dgVoodoo (the Colin McRae project hit a limit at 1080p, this one may differ). The menu/HUD stay 4:3-centred
in the first pass.

### 3. Draw distance
Scale fog start/end passed to the projection setup by `draw_distance` (default 2.5); this also moves the far clip.

### 4. 60 fps
The simulation is variable-timestep (`dt` measured from QueryPerformanceCounter, no lower clamp). Plan: raise the
race limiter from 30 to 60, add a floor to `dt` so `1/dt` cannot divide by zero, then find what is frame-counted
instead of dt-scaled (AI, effects, timers) and compensate. Fallback if that is too invasive: fixed 30 Hz
simulation with 60 Hz presents. Front end stays at 30 fps.

### 5. Cheats menu
A menu entry using the game's own menu structures and the known cheat flags in the config record; designed in
detail when its iteration starts.

## Iteration order
0 NO-CD fix, 1 patch-table infrastructure, 2 widescreen, 3 draw distance, 4 60 fps, 5 cheats menu, 6 gamepad.
Each iteration ends with a user test on Windows and an updated CHANGELOG/README status.

## Left to the builder
Exact stub encoding, log format, how the ini section is named per patch, and unit tests for the patch-table
logic (it can be tested on Linux against the exe bytes without running the game).

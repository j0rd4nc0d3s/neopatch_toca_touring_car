# tourcars.exe 1.1a: reverse-engineering notes

Target: TOCA Touring Car Championship, `tourcars.exe` 1.1a, 790,016 bytes,
SHA-256 `8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba`.
Image base 0x400000, no relocations. v1.0 (788,480 bytes, SHA-256 `785014f1...d722bd`) addresses are given in brackets.

Addresses were found by matching 14-40 instruction windows (absolute addresses normalised) between the v1.0 and
1.1a disassemblies (`objdump -d -M intel`), then checked by hand. Check any address against the real exe with
`python3 -I scripts/verify-patches.py <tourcars.exe> --dump <VA> <N>`.

Public references used only as maps (no code taken): the tocafix project's `docs/re-notes.md` (v1.0) and the
AuToMaNiAk005 widescreen fix (v1.0, diffed against the original exe).

## Command line and CD check
- CD check 0x4687d2 [0x468171]: returns 1 iff `strcmp(argv0, argv1) != 0` and `GetDriveTypeA("<argv1[0]>:\") == 5`.
  Both are evaluated; the equal-paths flag is built at 0x468812 (`neg; sbb; inc`). Patch `nocd-argcmp`.
- The CD path is copied into a short stack buffer when speech paths are built: keep it short.

## Display modes
- Current mode pointer `[0x4b9ad0]` -> { +0 width, +4 height, +8 bpp, ... }.
- EnumDisplayModes callback 0x49f67d [0x49e93d]: rejects width outside 320..640 (`cmp [ebp-4],0x280` at 0x49f6a7)
  and keeps only 320x240, 512x384, 640x480 (640 slot at 0x49f6f0). Patched: the `jne` at 0x49f6f7 becomes two nops, so any width in range with height 480 is kept (640x480 for the menus AND 854x480). The 8-bit list (menus) takes index 2 = third entry (0x468348), the 16-bit list is searched by width (High preset).
- Graphics preset -> mode: 0x46a093 / 0x46a0a6 / 0x46a0b9 (Low 320x240, Medium 512x384, High 640x480). The lookup loop (bound at 0x46a0e3) only scanned the first 3 list entries; a failed lookup returns -1 and 0x481940 then clamps to the LAST entry.

## 3D camera and projection
- Camera matrix copy 0x47a7d0 [0x47a3d0](float m[16]): `rep movs` into 0x4b98e0 [0x4b9640], then builds the
  combined matrix 0x5625b0 [0x5622a8] from the view 0x562570. Callers 0x48f0ac, 0x48f2ef, 0x48f5fb.
  0x47ab10 has the same shape but other globals (called from 0x49a6b7): not the camera.
- Clip-space x = column 0 (m[0], m[4], m[8], m[12]); clip test |x| <= w. Hor+ = scale column 0 by (4/3)/aspect.
- Screen projection 0x48fa83 [0x48f4e3](short vp[4] = x, y, w, h): halfW 0x5bacb8, halfH 0x5bacbc,
  xoff 0x5b6864, yoff 0x5b6868. Single caller 0x487225.
- Race projection setup with fog/far clip 0x48f609 [0x48f069] (draw distance, later iteration).
- The AuToMaNiAk005 fix instead edits the FOV of one camera (0x460b87 [0x460aa7]; seven identical blocks exist,
  it is the 4th) and adds 0x2aaaab to raw float bits at 0x480609 [0x480209]. Not used here.

## Race HUD layout
- Layout function 0x41ad80, `ret 8`, exits 0x41dddf and 0x41de05; single caller 0x44fb00 (race set-up).
  Hook points before the exits: 0x41ddd8 and 0x41ddfe (`pop edi; pop esi; pop ebp; pop ebx; add esp,0x10`).
- Branches on the mode width 320 / 512 / 640 at 0x41aea9.., 0x41b000.., 0x41dc0d.. (640 checks at 0x41aebb,
  0x41b00e, 0x41dc1f).
- HUD elements are arrays (one entry per view, stride 8) of `{short x, y, w, h}`. 0x41a4d0 nudges +0 (x) and +2 (y)
  only, so +4/+6 are sizes.
- Most x values are proportional to the width: `x = width * c / 640` (magic 0x66666667, `sar 8`); y uses
  0x88888889 with the height.
- Rev-counter: in the 640 branch, 12 entries of the table 0x4adb88 (8 bytes each, first word = x in 640 units)
  are copied twice each to 0x4c3120 + 16*i (+0 and +8), i.e. 24 rects 0x4c3120..0x4c31d8.
- Rects known to be single-player screen positions (the 11 the reference fix moves): 0x4c2ff0, 0x4c3020, 0x4c3040,
  0x4c30b8, 0x4c30e8, 0x4c3100, 0x4c31e8, 0x4c3298, 0x4c33c0, 0x4c33e8, 0x4c3410.
- Other rect-shaped stores of the layout (not moved yet; some may be sprite-sheet rects): 0x4c2ff8, 0x4c3008,
  0x4c3028, 0x4c30c0, 0x4c30c8, 0x4c30d0, 0x4c30f0, 0x4c3108, 0x4c3110, 0x4c3118, 0x4c31f0, 0x4c32a0, 0x4c32c0,
  0x4c3320, 0x4c3330, 0x4c3338, 0x4c3350, 0x4c3358, 0x4c3368, 0x4c3370, 0x4c33c8, 0x4c33f0, 0x4c33f8, 0x4c3400,
  0x4c3418, 0x4c3420, 0x4c3428, 0x4c3430, 0x4c3438, 0x4c3440, 0x4c3460.

## Widescreen rule used
After the layout (with the 854 mode): proportional rects get `x640 = sign(x) * ceil(abs(x) * 640 / 854)`, rev-counter rects are
already in 640 units; then `x = x640 + {0, 107, 214}` by the third of 640 the rect centre (`x640 + w/2`) falls in.

The game truncates the signed division towards zero (e.g. 0x41b41e..0x41b429). Rounding away from zero recovers the original coordinate.

## Menu mode, and what 0x487b0e really is (found with in-game screenshots)
- 0x487b0e (`ret 0xc`, caller 0x48e90c) is the per-vertex LIGHTING routine: it builds a 3x3 light basis from 0x4b9920..,
  uses the sine table 0x53d840 and writes the vertex colour bytes at +0x30..+0x33. It is NOT a sprite projector: do not
  hook it (an earlier attempt scaled its basis by 0.75 for Hor+; removed). The code from 0x487ef9 is a separate
  near-plane polygon clipper/projector that uses halfW.
- The menus use the 8-bit mode list, index 2 (0x468348). dgVoodoo's list put 854x480 there, so the callback entry
  (hook 0x49f67d) hides 854x480 at 8 bpp: the menus run at 640x480 and dgVoodoo centres them.
- dgVoodoo enumerates every size once per refresh rate (640x480 seven times, 720x480 six...) and offers 720x480,
  800x600, ... The game keeps the first 20 modes per depth, so the table filled with duplicates before 854x480 and the
  High preset lookup failed (-> last entry, 720x480). The hook keeps only 320x240, 512x384, 640x480 (8 bpp) plus
  854x480 (16 bpp), each once.
- Light flares: the car-lights routine is 0x436c80 (sole caller 0x446e0b). It queues polygons (0x497080 / 0x442210) that
  are drawn by the Direct3D hardware path (flush 0x497190, DrawPrimitive), which uses the PROJECTION matrix given to
  IDirect3DDevice2::SetTransform(3). That same matrix is then passed to 0x47a7d0 (the software camera copy). The three
  setup sites (0x48f0a5, 0x48f2e8, 0x48f5f4; matrices at ebp-0x58, -0x40, -0x80) are hooked just before the `lea; push;
  push 3`, scaling column 0 once when the mode is 854 wide. This replaces the old hook on the copy (0x47a7e5).
  Symptom before: flares ~1.33x further from the centre than the tail lights, seen only in non-640 modes.

## Starting gantry (1.1a)
- Windows traces showed 854 in both the scene table and the Direct3D viewport during racing.
  Disabling Hor+ left the housing and arm fixed. The surface copy at 0x47146c (return 0x471491)
  appeared only in 640 mode. The race copy returning to 0x439f6b already targeted 854x480.
- The 854 trace of the sprite queue at 0x490c10 showed the same two destinations in all three
  start states (returns 0x41f7fe/0x41f818, 0x41f873/0x41f88d and 0x41f947/0x41f961).
  The housing at 0x4f2988 was (229,50,256,128) and the arm at 0x4f2980 was (485,50,155,128).
  The lights were at x=240,289,338 and y=52,113. Both rows derive x from the housing
  (0x41f82a and 0x41f8fe) plus 11 and increments of 49.
- Hook 0x4505b9 follows the layout branches and displaces the nine-byte store of the first
  lamp offset (11). In 854 mode, move the full pair right by 214 before the game queues it.
  Confirmed on Windows: shifted x values are 443 and 699, with exclusive right edge 854 and lamps at 454,503,552.
  The compact variant (0x45051d..0x450541, width 184 and a 1x1 arm) is left alone.
- Removed the temporary queue, copy, stretch and glyph probes. With Log=1 the layout logs the
  resulting positions. Save toca_portio.log before relaunching with logging enabled (CREATE_ALWAYS).

## Phase 3 · Race timing on 1.1a

- 0x44fdc0..0x44fddc passes 2 and 30+30 to 0x469f10. That routine stores
  floor(QPC frequency × numerator / denominator) at 0x52ec90. The race patch
  changes only the numerator to 1. Menu setup at 0x46371a still passes 2 and 60.
- 0x412a80 stores frequency / 25 at 0x4be148. Race calls 0x412ab0 then
  0x469f9b at 0x44a511/0x44a516. The timer computes a Q16.16 step at 0x4ad080
  and a reciprocal at 0x4ad084. For signed IDIV at 0x412ba9 the smallest safe
  positive divisor is 3. Guard only this lower bound at 0x412b96 with Race60FPS.
  Keep the game's first step, split steps above 1.5 units and cap at 3 units.
- Log=1 samples up to 120 one-second windows. At limiter entry count only
  return 0x44a51b. Count race display calls to 0x48269e returning to 0x41fa1b
  or 0x45ff95. Count simulation dispatches at 0x44a322, including extra calls
  via 0x41fa11 and 0x45ff8b. These counts do not measure unique displayed images.
  Exclude gaps >= 500 ms. Compare sum_dt_q16 / 65536 per elapsed second
  during steady driving (nominally 25). Matching sums alone cannot prove
  trajectories, collision response or AI agree. XBOOSTME can double dt.

## Phase 3 · Projection experiment

0x48f609 takes six stack arguments. The second is the near plane and the fourth
feeds the depth terms at 0x48f615 and range calculations at 0x48f909/0x48f976.
The eight calls at 0x423379, 0x447fdc, 0x448313, 0x448840, 0x44e837, 0x451059,
0x451be8 and 0x45f281 pass 0x4f2938 as the fourth argument. DrawDistance=1
scales its stack copy by 5/2 for near=0.25 and far in [100,250] only. Excludes
0x468464 and the two 2000-unit passes at 0x45f13c/0x45f205. The separate
projection at 0x48f825 still uses 2000. Verify visible range, fog, object
selection and performance on Windows before calling this a 2.5x visual gain.

## Phase 3 · Cheat inventory

0x4773af checks 22 entries in 0x4b9728 via 0x4759c0. 0x477419 filters
by mode before 0x476e48 toggles a dword at config + 0x48 + 4 * index.
Indices in order, starting at zero:

- 0–5 CMMICRO, CMCHUN, CMSTARS, CMTOON, CMMAYHEM, CMLOGRAV
- 6–11 CMRAINUP, CMCATDOG, CMNOHITS, CMUPSIDE, CMHANDY, CODIES
- 12–17 CMDISCO, CMFOLLOW, CMLOCK, GONGOGO, CMCOPTER, XBOOSTME
- 18–21 JHAMMO, CMIMPOSS, CMGARAGE, PATSCREEM

CMDISCO is rejected unconditionally. Config +4 equal to 1 allows only
0,1,10,19 and equal to 3 allows only 0,1,10,15,18. The other modes pass
the check except for CMDISCO. Indices 14,20,21 trigger additional writes
after the toggle. Do not treat them as independent switches. This is a
static inventory. Activation, reversal and persistence still need game tests.

## Phase 3 · Flags, wipers and distance trial 3

Windows comparison C/D at 2.5x showed fast flags and wipers at 60 FPS only.
The track archive's twelfth record is FLAGS.C3D (Brands Hatch). 0x44d72f
initialises 0x50-byte objects at 0x4d2b20 via 0x45b880. The flag count
is at 0x4f2a5c and 0x45b8c0 changes the animation index modulo 3 every
four calls. At 0x421e6d, set ECX to zero on skipped animation ticks.
The displaced LEA and CMP then take the normal empty-loop path (EBP=0).

The dashboard archive contains the wiper model. 0x42db50 updates its
angle (0x4d5360), velocity (+2), direction/state (0x4d5378) and timer
(0x4d5370). 0x460d08 consumes the orientation. The only call, 0x421ed0,
follows the flag loop. At 0x42db65 the hook supplies the state load in
EAX, or idle state 0 on skipped ticks. Five NOPs in the stub prevent
the original load overwriting EAX. No persistent state is cleared.

Both use the same accumulator, 30/25 times the game's Q16.16 step, with
at most one advance per call. Log field anim counts scheduled ticks in
this path only when Race60FPS is enabled. No change to vehicle integration.
DrawDistance=1 keeps 2.5x. DrawDistance=3 scales the same stack argument
by 3, at most 750 units. Visible extent and frame cost need testing.

## Phase 3 · Opponent detail and horizon trial 4

The Windows E/F runs confirmed normal flags and wipers. Over complete
windows, submissions rose from 30.02/s to 60.03/s while accumulated dt
stayed near 25.01 units/s. Both runs set the far plane to 750 instead of
250. Neither that argument nor elapsed simulation time establishes how
far models remain detailed or how the car responds off track.

0x427648 calls 0x423ff0 for horizontal squared distance (axis limit 80).
0x427656 exempts the followed car from the distance switch. Comparisons
at 0x427687 and 0x4276e9 use 0x4f293c and 0x4f295c. OpponentDetail=1
changes both Q16.16 operands before each square in preset 3 at 0x452477
and 0x45248c, from 20/40 to 40/80. The original demotion loops at
0x4277a9 and 0x427872 still enforce the high/medium budgets of 4/5.
Log field lod2 reports the squared thresholds (400,1600 or 1600,6400).

The first horizon record in SILVHOR.BFP and THRUHOR.BFP includes PLANE.
0x43cf60 loads horizon objects through 0x44ecd0. 0x446b0c calls 0x43dfc0,
which advances the list at 0x4dc910 (stride 0xc8) by fixed increments.
Race60FPS schedules this whole list independently at 30 Hz using dt.
0x43dfca can substitute an empty count in EAX without writing 0x4dc908.
The air counter counts scheduled nonempty list updates, not visible planes.
The separate routine at 0x43f0c0 is unchanged. Check visually in Windows.

Log=1 samples view zero's followed car (0x4d37a0) using the position
calculation at 0x4274d4, base 0x4cd81c, stride 0x53c, offsets 0 and 8.
Motion times are real milliseconds since the first valid sample, including
pauses. Compare continuous segments of the same car only. This cannot
identify wheel slip or input differences. Vehicle integration is unchanged.

### Trial H · Windows feedback, 2026-12-19

At 60 FPS the aircraft now looks correct. The tester accepted the 3x
distance and reported a clear improvement in opponent detail. The INI
comparison disabled both features together. Keep the existing model
budgets for this baseline. The tester also used 16x anisotropic filtering
in dgVoodoo2, an external setting.

Rain may look slightly faster than at 30 FPS. This observation alone
does not establish a difference in wet handling. A controlled G/H
comparison of the same off-track manoeuvre remains open.

The tester saw no persistent mirror. The 1.1a control labels include
CAMARA TRASERA and REAR CAMERA (file offsets 0xb2d4c and 0xb2d84),
separate from CHANGE CAMERA. These labels do not establish a permanent
mirror or a default key binding.

## Phase 3 · Trial 5

The user confirmed both camera controls in Windows. No camera changes.

OpponentGrid=1 changes only the two byte stores in preset 3 at 0x4524a1
and 0x4524a8 (4/5 to 16/16). The selection loop fills the high and
medium lists at EBP-0x108 and EBP-0x148 before checking either limit.
Each has 16 dword slots. The limits only control subsequent demotions,
so raising them does not increase the length of the initial lists.
The followed car takes a separate branch. Log field high_peak is the
maximum pre-demotion high count per window, sampled at 0x4277a9.
A value above four with caps=16,16 exercises the additional high budget.
This is not a count of cars visible on screen. Check frame cost on a full grid.

0x462000 sets up the first precipitation path. The default Y increment
at 0x4622b7 is -0x9999. Config +0x60 reverses the sign and +0x5c reduces
the magnitude. 0x461afa loads that increment into ECX, then 0x461b1a
stores the composite Y step. 0x446d5e calls 0x4623b0, which adds the
step to particle Y at 0x4626b1 without applying dt. RainTiming=1
scales only the ordinary -0x9999 load by min(1, dt * 30/25) in Q16.16.
The same step contributes to the streak endpoint at 0x462643, so
check streak length too. The alternate 0x462d20 path uses other values. No vehicle changes.
At 0x462670 rain_calls counts nonempty passes and rain_dy sums their
vertical increments, once per pass. Compare totals per real second in
single player. These are not measurements of individual drops on screen.

0x48f909 derives a band from (far + 150)/64, rounded to the nearest
integer. 0x48f971 passes band-1 and band to 0x47e6f0, preserving the
first two thresholds (2 and 3). The last two change from 5,6 to 13,14
for far 250 versus 750. 0x47d916 classifies by squared distance and
0x489f7a skips classes >=3 in one draw pass. Log field bands samples
the last two globals, which can reflect other projection passes.
This does not identify a separate tree or grandstand model switch.
0x451adf tests 0x4f2978 before forcing 10/100. The third argument
from 0x4af5c4 is not read at EBP+0x10 in 0x48f609. No independent
fog adjustment or additional scenery patch in this trial.

### Trial J · Windows feedback

The tester reported that the combined graphics settings worked well and
confirmed both existing camera controls. No camera issue was reported.
No trial J log or controlled wet-skid comparison was available for review.
Keep J as the visual reference. The README uses its five race settings
and leaves logging, disc mode and widescreen to the user.

## Fase 4A cerrada · Validación en Windows 11 (2026-12-19)

El usuario activó `SystemHookFlags = gdi` en `[GeneralExt]` de `dgVoodoo.conf` y arrancó
desde su acceso habitual, con la DLL que ya tenía instalada. Vio ambos vídeos completos
a pantalla completa con sonido. La configuración de dgVoodoo2 explica que se pueda presentar
contenido GDI del reproductor AVI. La opción no instala un decodificador.

La prueba temporal con YUY2 y GDI se quedó en negro sin sonido y requirió cierre forzado.
La causa del bloqueo permanece desconocida. La reproducción validada corresponde al arranque
habitual, sin conversión adicional. No se verificaron los hashes de la DLL ni de los AVI en
ese arranque. No se generaliza a equipos que carezcan de un decodificador compatible.

Decisión de cierre: documentar el ajuste y conservar la reproducción del juego. Los experimentos
con FFmpeg, escalado MCI y redirección de archivos quedan en la rama local de pruebas.

## Fase 4B · Música (investigación preliminar)
- La música usa la API *Red Book* de Miles: importaciones `_AIL_redbook_*` de `mss32.dll` (IAT 0x6364e4..0x6364fc):
  `open` 0x6364fc, `play` 0x6364f8, `track_info` 0x6364f4, `stop` 0x6364f0, `close` 0x6364ec, `set_volume` 0x6364e8,
  `status` 0x6364e4. `mss32.dll` importa `mciSendCommandA`, lo que sugiere MCI `cdaudio`.
- Envoltorios del juego: abrir 0x47a217 (`AIL_redbook_open(0)`; si devuelve 0, el juego omite la música),
  reproducir 0x47a268(pista, volumen, ms, 1), parar 0x47a315, cerrar 0x47a363, volumen 0x47a3a1 y el
  *pulso* 0x47a3c4 (llamado desde 0x44a27c, 0x44a368 en carrera y 0x4634ad en menús): pasado
  (fin - inicio + 2000 ms) consulta `status`; si vale 3 (parado), solo reinicia una pista válida cuando el pulso permite repetir.
- Pista de menús: 2 (0x468b90). Selección de pistas 3 a 6
  (véase el detalle inferior). Tabla de duraciones (palabras, ×100 ms) en 0x4af022: pista 3 = 3169, 4 = 2989,
  5 = 3355, 6 = 3124, que son unos 2 s menos que las duraciones reales del NRG.
- `TOCA.nrg` (627.720.830 bytes, NRG v2): contiene 6 pistas. La 1 es de datos (2048 B/sector, ISO) y las
  **pistas 2 a 6 son CD-DA de 2352 B/sector** con señal real (RMS de 3300 a 3900 sobre 32767; picos de 19000 a 25000).
  Duraciones: 194,7 s, 318,9 s, 301,0 s, 337,6 s y 314,4 s (24 min 27 s en total, unos 259 MB en PCM).
  La carpeta `toca_cd` extraída **no contiene pistas CD-DA** (solo la pista de datos), como ocurre con una ISO de la pista de datos.
- Pendiente de comprobar en juego: qué pista suena en cada pantalla y en cada circuito.

### Selección de pista en el ejecutable 1.1a

- En 0x426ed0, si el campo de 32 bits en EDX+4 vale 1, se usa el índice de 16 bits en
  EDX+0x5f4 para leer 0x4ae798 (3,4,5,6 repetidos tres veces). En el otro caso se usa
  el índice de 32 bits en EDX+0x1c para leer 0x4ae7a8 (3,4,5,6,3,4,5,6,3,4).
  Ambas ramas llegan a 0x426f0e. El cruce de índices figura más abajo. Falta validar las modalidades.
- 0x449c60 lee directamente el byte de 0x4ae799 (4 en disco) y 0x449c80 llama a 0x47a268
  con volumen 100. Falta identificar la pantalla o evento y descartar cambios en memoria.
- Las otras llamadas directas localizadas a 0x47a268 son 0x468b90 y 0x47a435.

### Fase 4B · Verificación cruzada del 19 de diciembre de 2026

**Control del bucle.** En 0x47a268 solo se leen los argumentos de pista y
volumen. El tercer argumento calculado por el llamante y el cuarto argumento no
controlan la duración ni el bucle. La duración procede de track_info. En 0x47a41e
se comprueba el parámetro del pulso, después de borrar el indicador de reproducción.
0x4634ad pasa 1 y permite repetir. 0x44a27c y 0x44a368 pasan 0 y no reanudan la
pista desde ese pulso. No se descartan nuevas órdenes desde otros eventos.

**Selección estática.** 0x426ec0 sale si cfg+0x31c vale cero. 0x441c45 cambia
ese campo y deriva a iniciar o parar. 0x448000 y 0x4488a7 también inician la selección.
El volumen solicitado procede de cfg+0x30c tanto en la ruta normal como en el menú.
0x47a3a1 envía el volumen a Miles. El bucle reutiliza el guardado al iniciar
(0x562544). El juego importa siete funciones Red Book, sin pause ni resume.
Queda observar el menú de pausa, pérdida de foco, repeticiones y transiciones.

0x456b49 pasa cfg+0x1c a 0x44e52b, que elige directorio mediante 0x44e5a7.
0x45ee76 lee cfg+0x5f4 y 0x45ffb0 selecciona los nombres de 0 a 8.
Cruce de ambas tablas con los bytes de selección musical, sin validación auditiva:

| Índice | Directorio | Nombre | Pista |
|---|---|---|---|
| 0 | DONINGTO | Donington GP | 3 |
| 1 | SILVBGP | Silverstone | 4 |
| 2 | THRUXTON | Thruxton | 5 |
| 3 | BRANDS | Brands Hatch | 6 |
| 4 | OULTON | Oulton Park | 3 |
| 5 | DONSHORT | Donington corto | 4 |
| 6 | CROFT | Croft | 5 |
| 7 | KNOCKHIL | Knockhill | 6 |
| 8 | SNETTERT | Snetterton | 3 |
| 9 | LAVALAND | Lavaland (solo tabla de directorios) | 4 |

Los últimos bytes de 0x4ae798 no prueban que existan más circuitos. Pendiente
identificar el contexto de la pista fija de 0x449c60 y las modalidades de cada rama.

**Imagen local.** NER5, DAOX y CUEX coinciden en los siguientes intervalos
desde INDEX 01 hasta el siguiente o el lead-out, excluyendo el pregap de la pista 2.

| Pista | LBA 01 | Offset en bytes | Sectores | Duración (s) |
|---|---:|---:|---:|---:|
| 2 | 180006 | 369005088 | 14604 | 194,720 |
| 3 | 194610 | 403353696 | 23921 | 318,947 |
| 4 | 218531 | 459615888 | 22573 | 300,973 |
| 5 | 241104 | 512707584 | 25321 | 337,613 |
| 6 | 266425 | 572262576 | 23579 | 314,387 |

Fin exclusivo 627720384, LBA 290004. Total 258715296 bytes PCM. Para un segundo
desde el segundo 10 de cada pista, la diferencia absoluta media entre muestras
sucesivas del mismo canal da 172–1248 en little-endian frente a 20266–21916 en
big-endian. Evidencia a favor de PCM little-endian en esta imagen concreta.
No se debe extrapolar el orden de bytes ni los offsets a otras imágenes.

**Salida de efectos.** 0x479403..0x479480 selecciona uno o dos canales, 22050
o 44100 Hz y reintenta a frecuencias inferiores hasta 11025 Hz. La DLL local
exporta AIL_open_stream y otras funciones de flujo. Reutilizar ese mezclador
podría reducir la fidelidad de CD-DA o vincular el volumen musical a los efectos.

### M0 y M1 · Preparación de la referencia

La ruta que pide la pista 4 a volumen 100 incluye en 0x4498a1 la dirección
0x4af240 de DATA/CHAMPFIN.BFP. Sugiere el final del campeonato, pendiente de
confirmación en juego. Las siete importaciones stdcall tienen sufijos de pila
@4, @8, @4, @4, @16, @12 y @4 en orden de IAT ascendente. M0 registra las llamadas
reales. Los valores tras la flecha para close y track/start/end son respectivamente
un marcador cero y el final del intervalo. Sin una unidad accesible, open puede
fallar e impedir que se observen las peticiones posteriores.

El extractor de prueba limita la entrada mediante SHA-256 a la NRG verificada.
Lee los límites de DAOX y los coteja con CUEX. La prueba local cotejó por SHA-256
el PCM de cada WAV con el intervalo independiente de la tabla anterior y comprobó
la reutilización de las cinco salidas. No se distribuye el PCM. Quedan pendientes
otras variantes de imagen, casos sintéticos adicionales y la escucha en Windows.

### M0 en Windows y prueba M2

El 19 de diciembre, Windows enumeró dos unidades CD-ROM. Miles devolvió identificadores
válidos y el juego consultó las pistas 2, 4 y 2 (menú, Silverstone y menú).
Los tres intervalos fueron [0,0]. En 0x47a268 el juego abandona la petición si la
diferencia es cero. No hubo play. Se observaron dos órdenes de volumen 70.
La traza no demuestra qué disco estaba montado ni por qué falló la consulta.

M2 conserva esa selección y ofrece los tiempos del disco en milisegundos desde LBA 0.
El reproductor de prueba usa cuatro bloques de 50 ms y ganancia local lineal 0–127,
pendiente de comparación auditiva. La prueba Wine con silencio agotó inicialmente
el plazo de parada durante el arranque en frío. Esperando que waveOut esté listo
antes de parar, pasaron los dos ciclos. Falta validar la salida rápida durante la
inicialización en Windows. El lanzador privado retira los WAV junto a la copia temporal.

### M2 · Windows 11, 19 de diciembre de 2026

El usuario confirma música correcta en el menú y Silverstone. Extracción completa,
salida 0. Selección 2 → 4 → 2, volumen solicitado 40 en todas las llamadas.
Los tres play devolvieron 1 y las tres salidas waveOut terminaron con rc=0.
Se detuvieron antes del final por órdenes del juego. La primera sesión de menú
duró unos 99 s, insuficiente para observar la repetición. No se verificaron cambios
de volumen, fin natural ni las demás pistas. Las dos unidades enumeradas no
demuestran que un disco físico se pueda leer en ninguna de ellas.

La comprobación de la NRG de referencia pertenece al extractor privado de M2.
El SHA-256 obligatorio de tourcars.exe 1.1a es independiente y se conserva.

### M4.1 y M4.2 · CD físico

El informe del 19 de diciembre a las 19:20 muestra error 21 en E y tres lecturas
idénticas de la TOC de G. LBA de audio 209368, 223972, 247893, 270466, 295787
y lead-out 319367. Las pistas 2–5 tienen la duración de la NRG y la 6 suma un
sector (23580 sectores). M4.1 rechazó la TOC antes de solicitar audio. M4.2
admite esta tabla, mantiene la verificación de muestras y conserva los 2352
bytes adicionales. En Wine se simuló la TOC con PCM de la NRG y un sector
marcador. No hay evidencia todavía sobre el contenido de ese sector físico.

### M4.2 · Extracción física validada en Windows (19 de diciembre de 2026)

G: superó la identificación y las cinco lecturas de muestra repetidas con bloques
de 16 sectores, sin intercambio de bytes ni desplazamiento en las muestras.
Se extrajeron los cinco WAV y se publicó Music. Comparación independiente de
los SHA-256 del informe de las 19:27 con WAV canónicos reconstruidos en memoria
a partir de la NRG local:

- Pistas 2–5 idénticas en su totalidad.
- La pista 6 coincide al añadir al PCM de la NRG un sector final de 2352 bytes
  a cero y ajustar las longitudes RIFF y data. Son 588 muestras estéreo de
  silencio (1/75 s). Se conserva el sector del CD sin modificarlo.

La coincidencia describe este disco y lector. El informe de extracción no
acredita la reproducción en el juego con el CD retirado.

### M4.2 · Reproducción sin CD validada en Windows (19 de diciembre de 2026)

Tras extraer desde G:, el tester retiró el CD y lanzó `2-JUGAR.bat`. Informó de
música en los menús, en Silverstone y en Donington. No se generó el ZIP de
juego, así que no hay registro de las pistas solicitadas. Silverstone usa la
pista 4 según la tabla estática y M0/M2. No se sabe qué variante de Donington se
probó (GP usa la 3 y el trazado corto la 4), así que la pista 3 sigue sin
confirmar en juego, igual que la 5 y la 6.

### M5 · Imágenes y carpetas de WAV (pruebas en el Mac y en Wine)

`cd_extract.exe` admite `--image` (NRG o CUE) y `--wav` (carpeta). Cada origen
se convierte en la misma tabla (LBA de cada pista y posición de su INDEX 01 en
un archivo) y pasa por las comprobaciones del CD físico: pista 1 de datos y
pistas 2–6 de audio con las longitudes de referencia (la 6 admite el sector de
más del CD), huella de cada pista en INDEX 01 + 746 sectores y escritor WAV
común. En imágenes se exige además desplazamiento cero y un único orden de bytes.
No se rellena, recorta ni reordena nada para forzar una coincidencia.

- NRG: NER5 (CUEX/DAOX) y NERO v1 (CUES/DAOI), solo DAO de una sesión. Se
  rechazan TAO (ETNF/ETN2) y varias sesiones. Sustituye a la huella fija del
  archivo de M2: la identidad la dan las huellas del audio.
- CUE: FILE BINARY o WAVE (PCM 44100 Hz, estéreo, 16 bits), TRACK AUDIO,
  MODE1/2352, MODE2/2352 y MODE1/2048 (en un archivo propio), INDEX 00/01 y
  PREGAP virtual solo tras una pista de datos. Rutas relativas dentro de la
  carpeta del CUE, sin unidad, raíz ni `..`. Se rechazan MP3/OGG, MOTOROLA,
  POSTGAP, otros modos y una pista de audio que continúe en el archivo
  siguiente (pausa guardada al inicio del archivo de la pista siguiente).
- ISO: se reconoce (CD001 en 0x8001 o extensión) y se explica que solo tiene
  datos. No se intenta nada más.
- WAV: cada `*.wav` de la carpeta debe ser una de las cinco pistas. La pista se
  decide por la longitud de los datos y la huella, nunca por el nombre. Se
  ignoran bloques como LIST. Dos archivos para la misma pista o una pista que
  falta detienen la importación antes de escribir.

Comprobado con la NRG privada: el lector genérico de NRG, un BIN/CUE único con
la pausa de la pista 2 dentro del archivo, un BIN por pista (INDEX 00 al inicio
del archivo de la pista 2) y la importación de WAV con nombres arbitrarios y un
bloque LIST producen los cinco WAV idénticos byte a byte al audio de la NRG.
Lo mismo con `cd_extract.exe` de MinGW en Wine 11.0 para NRG e importación de
WAV, y el rechazo de una ISO sintética. Los BIN/CUE se generaron a partir de la
NRG: no hay todavía un BIN/CUE real de otro programa de grabación. Pendiente:
validación del lanzador M5 en Windows (los diálogos de PowerShell no se pueden
ejecutar en el Mac). Las rutas con caracteres fuera de la página de códigos ANSI
no están soportadas por el extractor.

### M5 · Validación en Windows (19 de diciembre de 2026)

Opción 2 del lanzador con la NRG sin montar: estructura 1..6, fin 290004, las
cinco huellas con desplazamiento 0 y sin intercambio de bytes. Los SHA-256 de
los cinco WAV del informe de las 20:36 coinciden con los WAV canónicos
reconstruidos en el Mac a partir de la NRG. El ZIP de juego de las 20:36 registra
la secuencia 2 → 6 → 2 → 3 → 2, siempre con `play -> 1`, `waveOut end rc=0`
y cierre ordenado (salida 0). Quedan confirmadas en juego las pistas 2, 3, 4
(M2) y 6. La pista 5 (Thruxton, Croft) sigue confirmada solo por análisis
estático. La importación de una carpeta de WAV no se ha probado en Windows.

## 1.3.0: from-scratch Windows validation (2026-12-19)

- Fresh game install on Windows 11, then the 1.3.0 release zip installer (`PRUEBA-1.3.0.zip`), accepting every proposal: recommended `toca_fix.ini` (DisclessMode, Music, Widescreen, Race60FPS, RainTiming, DrawDistance=3, OpponentDetail, OpponentGrid), music extracted by the installer, files picked in Explorer windows.
- Reported by the user with dgVoodoo2 (`SystemHookFlags = gdi`): installation OK, graphics enhancements OK, music OK, startup videos OK. No logs were requested for this closing check.

## After 1.3.0: user play-testing (2026-12-19)

- Music: the user reports that it works on several circuits with the 1.3.0 install. The circuits were not listed, so track 5 (Thruxton, Croft) is still not individually confirmed by a log.
- 30 vs 60 FPS: the user finds the game enjoyable at both rates. This is a subjective report, not a controlled comparison of wet handling, so physics equivalence is still not claimed.
- The development prototypes (Extract-Music.ps1, Music-M0.ps1, Probe-CD.ps1, build-music-m0..m5.sh, tests/music-extract.ps1) were removed; the M0–M5 sections above describe them for history.

## 2026-12-21 · A2, ensayo de entrada y force feedback

[Diseño y direcciones](superpowers/specs/2026-12-21-xidi-a2-design.md).
En 1.1a, 0x472F4B sondea WinMM antes de la posible reinicialización en 0x472F60.
La creación DirectInput 5 de 0x49325E puede llegar después. La primera llamada a cualquiera
de las tres funciones decide el proveedor. En la compilación normal, Xidi ausente del INI
o desactivado deja intactas las entradas de WinMM.

El arnés tests/xidi_win32.c usa una imagen sintética para las importaciones y una ventana
de prueba para DirectInput. En Wine con Xidi.32.dll Win32 v5.0.0, el ID 0 de WinMM y el
primer dispositivo DirectInput del ensayo correspondieron a Xidi Virtual Controller 1.
QueryInterface Device2A, formato c_dfDIJoystick, cooperativo 9, autocentrado 1, deadzone
5000 y Acquire devolvieron S_OK. Los tres perfiles B, C y D dieron el mismo resultado al
reproducir la inicialización de 0x47EB58 con dos ejes, dirección nula y ganancia 10000.

| CreateEffect | Campo inicial del juego | HRESULT inicial | Segundo ensayo en el arnés | HRESULT |
|---|---|---|---|---|
| ConstantForce | dwDuration = 0 | 0x80070057 | dwDuration = 1000 µs | S_OK |
| Sine | dwPeriod = 0, duración infinita | 0x80070057 | dwPeriod = 1000 µs | S_OK |

Con esos objetos, SetParameters con 0x20000141 y 0x20000100 y Stop devolvieron S_OK
a intensidad cero. El ensayo cambia una sola magnitud temporal de inicialización por efecto.
A–E conservan los parámetros originales. El rechazo inicial explica por qué podría haber
entrada sin vibración. Falta observar las llamadas del propio juego en Windows 11 y probar
la respuesta física. Ningún resultado de Wine acredita ausencia de regresiones audiovisuales.

Para reproducir el ensayo usar scripts/test-xidi-wine.sh con WINE apuntando al ejecutable
Wine y la ruta de Win32/Xidi.32.dll como argumento opcional. Sin DLL externa prueba solo
proveedores simulados y retorno al sistema. La compilación privada añade -DXIDI_TRACE
a EXTRA_CFLAGS y requiere Log=1 para observar las llamadas COM. No distribuir esa variante.

### Perfil privado F · 2026-12-21

Solo con XIDI_TRACE, Log=1, Xidi=1 y XidiRetryFFB=1. En las dos llamadas de creación
verificadas, si el resultado original es E_INVALIDARG y no hay objeto, comprobar con
GetDeviceInfo el GUID de instancia virtual Xidi v5 (producto 1–4, proveedor FFFF,
sufijo XIDIVC y dos ceros). Reintentar una vez sobre copias de DIEFFECT y, para Sine,
DIPERIODIC. Corregir únicamente el tiempo inicial nulo a 1000 µs con amplitud cero.
No cambiar SetParameters ni Stop. Sin la clave se conserva la observación A–E.

El arnés Win32 ejecutó el propio reintento de F en Wine con la plantilla de C y
Xidi.32.dll v5.0.0. Ambos reintentos, inicio a intensidad cero y parada dieron S_OK.
La prueba también verifica que no se alteran las estructuras originales, que un GUID
distinto no se reconoce y que el proveedor de sistema y el perfil apagado no reintentan.
Pendientes el juego real, respuesta del mando y regresiones audiovisuales en Windows 11.

### Windows 11 · F y candidata privada RC1

El usuario confirmó gatillos, vibración en pianos y fuera de pista, vídeos, música y 60 FPS.
Los registros de F muestran cuatro reintentos correctos y 27 Stop con éxito. De las muestras
sinusoidales, 34 fueron aceptadas (1314–9651) y siete rechazadas (10925–14818).
RC1 limita la magnitud a 10000 en una copia de la actualización del efecto sinusoidal
virtual identificado. El arnés con Xidi v5 comprobó mediante GetParameters los casos
9651, 10000, 10001, 10925 y 14818 sin descarga física. Mantiene el INI de NeoPatch de F.
El nuevo installer/xidi/Xidi.ini envía flechas con la cruceta también durante la carrera.
Pendientes navegación real, cambio de foco y vibración de RC1 en Windows.

### Integración 1.4.0

El usuario confirmó la cruceta y la conducción de RC1 en Windows 11. El registro de RC1
contiene 41 límites de intensidad, 111 actualizaciones muestreadas y 68 paradas con éxito.
La dirección seguía siendo reactiva en Baja y se decidió conservar la respuesta original.

La compilación normal solo requiere Xidi=1 y la DLL Win32. Se retiran las sondas privadas,
XIDI_TRACE y XidiRetryFFB. Se conservan las dos creaciones en 0x47EC06 y 0x47ECAA,
las actualizaciones en 0x47ED3A y 0x47EDBF y las liberaciones en 0x47EED5 y 0x47EF0A. Los seis bloques
de seis bytes de src/xidi_ffb.c terminan en la dirección de retorno original. Se verifican
con scripts/verify-patches.py. La dirección del stick y los ajustes de conducción siguen
en manos de TOCA. El arnés de Wine prueba creación y lectura de magnitudes sin vibración
física. El usuario confirmó el funcionamiento de la compilación final con los impactos
de RC3 en Windows 11 el 21 de diciembre de 2026 (Xbox Series X y RTX 5070 Ti).

### Impactos de RC3 en 1.4.0

El juego envía un impulso constante desde 0x40FEB2. En RC2 el usuario percibió mejor
los choques frontales al pasar de 50 a 150 ms. En RC3 mejoraron también los alcances.
Se registraron seis actualizaciones aceptadas. No se pudo asignar cada una a un contacto
físico concreto. No se añaden órdenes para roces que TOCA no traduzca a fuerza.

La DLL normal aplica la duración de RC2 y la intensidad de RC3 solo al impulso de 50000 µs
con flags 0x20000141 de un efecto constante virtual identificado. Sobre una copia aplica
signo(m) × redondeo(√(10000 × |m|)) en el intervalo nominal, conservando cero y extremos.
El descriptor original y la dirección quedan intactos. Se retiraron los registros por
impacto y las macros de compilación experimentales. El arnés verifica los seis valores
de RC2, simetría y monotonía, y consulta la duración en Xidi con fuerza cero.

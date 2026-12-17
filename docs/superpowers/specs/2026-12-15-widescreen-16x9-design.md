# Widescreen 16:9 (option B: real wide mode) design

Date: 2026-12-15. Status: approach chosen by the user (B, real wide mode, in-memory, with anti-virus precautions).
Parent spec: `2026-12-15-toca-fix-v2-design.md` (iteration 2).

## Intent
Play races in true 16:9 with a correct HUD, on a 2160p monitor, with dgVoodoo2 upscaling the 3D to
1080p, 1440p or 2160p. Clean and principled: positions follow anchoring rules, not hand-tuned numbers.

## Goals
- The game's "High" resolution preset becomes 854x480 (16:9) instead of 640x480 when `Widescreen=1`.
- Hor+ 3D: the 16:9 view shows more on the sides; nothing is stretched, in every camera (also post-race).
- HUD elements anchored left stay, centred ones move by +107, right ones by +214 (854 - 640).
- dgVoodoo lists 854x480 by itself (no custom resolution in the GPU control panel) and renders the 3D at
  1080p / 1440p / 2160p. The maximum that works without glitches is found by testing those three.

## Non-goals
- Other aspect ratios (16:10, 21:9). 16:9 only.
- Centring the front-end menus in the first pass (they are 640-wide pictures; investigated last, may ship as a known limitation).
- Any change to the exe on disk.

## Anti-goals
- No hand-written machine code beyond tiny call stubs; logic lives in C.
- No memory that is writable and executable at the same time (stubs: write as RW, then switch to RX).
- No process injection, packing or obfuscation.

## Constraints
- 1.1a exe only (hash-gated); every patch byte-checked; `Widescreen=1` in `[toca-fix]`, default off.
- Must coexist with `DisclessMode` and with dgVoodoo2.

## Approaches
- A. Anamorphic Hor+ at 640x480 stretched by dgVoodoo: one patch, but HUD and menus stretched. Rejected by the user.
- **B. Real 854x480 mode (chosen):** the game's width constants become 854, a camera hook gives Hor+, HUD positions
  move by anchor. More work, correct HUD.
- B-on-disk (patch the exe like the AuToMaNiAk005 fix): rejected, hand assembly, no tests, modifies the user's file.

## Facts found on 1.1a (v1.0 in brackets)
- Current mode pointer `[0x4b9ad0]` -> {w, ...}. Layout selects by width 320/512/640 at
  0x41aebb [0x41af3c], 0x41b00e [0x41b08f], 0x41dc1f [0x41dca0] (`cmp eax,0x280`).
- Mode filter (EnumDisplayModes callback 0x49f67d): upper width bound 0x49f6a7, exact 640x480 slot 0x49f6f0.
- Preset "High" -> width 640 at 0x46a0b9 (`mov [ebp-4],0x280`).
- Camera matrix copy 0x47a7d0, hook point 0x47a7e5 (`be b0 25 56 00`), camera matrix 0x4b98e0.
- Screen projection 0x48fa83(vp): halfW 0x5bacb8, halfH 0x5bacbc, xoff 0x5b6864, yoff 0x5b6868.
- HUD: gauge table 0x4adb80 (8-byte entries, first word = x; used by the 640 layout at 0x41dc2f);
  word constants 0x450490 (0xe5) and 0x450499 (0x1e5) stored to 0x4f2988 / 0x4f2980;
  layout stores at 0x41b430, 0x41b88b, 0x41b8e5, 0x41b923, 0x41b94a, 0x41b9b0, 0x41b9f9, 0x41ba40,
  0x41ba67, 0x41baaa, 0x41bafc, 0x41bfc3 (16-bit x positions into 0x4c2ff0..0x4c3410).
- The reference fix also hacks the FOV per camera (0x460b87 [0x460aa7], 0x480609 [0x480209]) by adding to raw float
  bits; we do not, the camera-matrix hook covers every camera.

## Design
1. Patch-table "hook" kind: replace N>=5 bytes with `call stub`; the stub saves registers, calls a C function,
   restores, runs the displaced instruction(s), returns. Built in RW memory, then switched to RX.
2. Mode: the five `0x280` constants above -> `0x356` (byte patches).
3. Hor+: after the camera matrix copy, multiply column 0 of 0x4b98e0 by k = 0.75 when the current viewport is
   full width (854); hook the screen projection 0x48fa83 to know the viewport width; redo the scaling of the copy in
   place when the full-width state changes between copies (race-load ordering).
4. HUD: classify every layout store, the table and the two constants as left / centre / right anchored and add
   0 / +107 / +214. Implemented as data plus one hook after the layout function where possible.
5. dgVoodoo: README documents `ExtraEnumeratedResolutions` (854x480) and the forced `Resolution` for 1080p/1440p/2160p.

## Left to the builder
Stub encoding details, the exact anchor of each HUD element (to be written down in `docs/re-notes-1.1a.md`),
and whether the 12 stores are best fixed in one post-layout hook or per store.

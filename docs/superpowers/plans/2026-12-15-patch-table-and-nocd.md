# Patch table and NO-CD fix Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `dinput.dll` applies in-memory patches only to a recognised `tourcars.exe` build (checked by SHA-256 and by expected bytes), and the first patch makes `DisclessMode=1` really show the single-player menu with no disc.

**Architecture:** A pure-C patch-table core (`sha256`, `patchtab`) with no Windows calls, unit-tested on the Linux host with plain `gcc`. `portio.c` only does the Windows part: hash its own exe, look up the build, make code writable, call the core, log each result. Patches are data in `src/patches_1_1a.c`.

**Tech Stack:** C99, mingw-w64 (`i686-w64-mingw32-gcc`) for the DLL, host `gcc` for unit tests, bash scripts, GitHub Actions.

**Spec:** `docs/superpowers/specs/2026-12-15-toca-fix-v2-design.md` (this plan covers its iterations 0 and 1; widescreen, draw distance, 60 fps and cheats get their own plans after the user has tested these).

## Global Constraints

- Target exe: v1.1a, 790,016 bytes, SHA-256 `8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba`. Any other build is not patched.
- A patch is applied only if the bytes at its address equal the expected bytes; otherwise skip and log. Never guess.
- Every patch is switchable in `toca_fix.ini` (section `[toca-fix]`); all off by default, as today.
- No game files or game bytes beyond the few expected/replacement bytes of each patch go into the repo.
- 32-bit, image base 0x400000, no relocations: addresses are plain virtual addresses.
- CI builds with `-Werror`; `scripts/check-no-binaries.sh` must keep passing.
- The undo story stays "delete `dinput.dll`".
- Work on a new branch `feature/patch-table-nocd` (not on `main`); no pushing.

## Review Focus

- exe missing or unreadable when hashing: no crash, no patches, one log line.
- exe of a different size or hash (v1.0, a cracked exe): no patches, log says "unknown build" with the hash.
- Expected bytes differ at the address: that patch is skipped, the others still run.
- `DisclessMode=0` or no ini: the NO-CD patch is not applied and the shortcut with a real CD letter behaves as before.
- `Log=0`: nothing is written to disk by the patch code.

---

### Task 1: SHA-256 and patch-table core

**Files:**
- Create: `src/sha256.h`, `src/sha256.c`, `src/patchtab.h`, `src/patchtab.c`
- Create: `tests/patchtab_test.c`, `scripts/test-host.sh`

**Interfaces:**
- Produces (`sha256.h`):
  - `void tf_sha256(const uint8_t *data, size_t n, uint8_t out[32]);`
  - `void tf_hex(const uint8_t digest[32], char out[65]);` (lowercase, NUL-terminated)
- Produces (`patchtab.h`):
  - `typedef struct { const char *name; const char *ini_key; uint32_t va; uint8_t len; const uint8_t *expect; const uint8_t *repl; } TfPatch;` (`expect` and `repl` both `len` bytes)
  - `typedef struct { const char *sha256_hex; const char *label; const TfPatch *patches; size_t npatches; } TfBuild;`
  - `typedef enum { TF_PATCH_APPLIED, TF_PATCH_MISMATCH, TF_PATCH_DISABLED } TfPatchResult;`
  - `TfPatchResult tf_patch_apply(const TfPatch *p, int enabled, uint8_t *mem);` — `mem` points at the bytes living at `p->va`; compares to `expect`, copies `repl` only if equal and `enabled`.
  - `const TfBuild *tf_find_build(const char *sha256_hex);` — NULL if unknown.
  - `extern const TfBuild tf_builds[]; extern const size_t tf_nbuilds;` (defined in Task 2).

- [ ] **Step 1: Write the failing tests** in `tests/patchtab_test.c` (own `main`, `CHECK` macro like `tests/portio_test.c`, exit code 1 on any failure):
  - `tf_sha256("abc")` hex equals `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`; empty input hex equals `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855`; a 1,000,000-byte buffer of `'a'` equals `cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0`.
  - `tf_patch_apply` with a local `TfPatch{len=5, expect={f7,d8,1b,c0,40}, repl={31,c0,90,90,90}}`: matching buffer + enabled → `TF_PATCH_APPLIED` and buffer equals `repl`; matching + disabled → `TF_PATCH_DISABLED`, buffer unchanged; one byte different + enabled → `TF_PATCH_MISMATCH`, buffer unchanged (all bytes, including the ones that did match).
  - `tf_find_build("nope")` returns NULL.
- [ ] **Step 2: Create `scripts/test-host.sh`** (`set -euo pipefail`, compiles `tests/patchtab_test.c src/sha256.c src/patchtab.c src/patches_1_1a.c` with `gcc -std=c99 -Wall -Wextra -Werror` into `$TMPDIR` or `build/`, runs it). Run it; expected: compile error (files missing).
- [ ] **Step 3: Implement** `sha256.c` (standard FIPS 180-4, no globals) and `patchtab.c` (`tf_patch_apply` with `memcmp`/`memcpy`; `tf_find_build` linear search with `strcmp` over `tf_builds`). Add a stub `src/patches_1_1a.c` defining `tf_builds` with 0 entries and `tf_nbuilds = 0` so the test links.
- [ ] **Step 4: Run** `bash scripts/test-host.sh`; expected: every CHECK passes, exit 0.
- [ ] **Step 5: Commit** (on branch `feature/patch-table-nocd`, created first with `git switch -c feature/patch-table-nocd`): `git add src/sha256.* src/patchtab.* src/patches_1_1a.c tests/patchtab_test.c scripts/test-host.sh && git commit -m "feat: add SHA-256 and patch-table core with host unit tests"`

### Task 2: The 1.1a build entry and the NO-CD patch

**Files:**
- Modify: `src/patches_1_1a.c`, `tests/patchtab_test.c`

**Interfaces:**
- Consumes: `TfPatch`, `TfBuild`, `tf_builds`, `tf_find_build`, `tf_patch_apply` from Task 1.
- Produces: `tf_builds[0]` = `{ sha256_hex = "8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba", label = "TOCA 1.1a (790,016 bytes)", patches = {nocd-argcmp}, npatches = 1 }`. The patch: `name="nocd-argcmp"`, `ini_key="DisclessMode"`, `va=0x468812`, `len=5`, `expect=f7 d8 1b c0 40` (`neg eax; sbb eax,eax; inc eax`), `repl=31 c0 90 90 90` (`xor eax,eax; nop; nop; nop`). Effect: "CD path equals HD path" is always false, so the CD check at 0x4687d2 depends only on `GetDriveTypeA`, which `DisclessMode` already answers as CD-ROM for `.:\`.

- [ ] **Step 1: Write the failing tests** (append to `tests/patchtab_test.c`):
  - `tf_find_build` of the hash above returns a build whose `npatches == 1` and `patches[0].name` is `"nocd-argcmp"`.
  - Table sanity over every build and patch: `sha256_hex` has 64 lowercase hex chars; `len` is 1..16; `expect` and `repl` differ; `va` is within 0x401000..0x4abdbc (the `.text` range of 1.1a); no two patches of one build overlap.
  - Applying the NO-CD patch to a 12-byte fixture `03 00 83 c4 08 f7 d8 1b c0 40 89 45` at offset 5 yields `03 00 83 c4 08 31 c0 90 90 90 89 45`.
- [ ] **Step 2: Run** `bash scripts/test-host.sh`; expected: the new CHECKs fail (build not found).
- [ ] **Step 3: Fill in `src/patches_1_1a.c`** with the entry above.
- [ ] **Step 4: Run** `bash scripts/test-host.sh`; expected: all pass.
- [ ] **Step 5: Commit** `feat: add the 1.1a build entry with the nocd-argcmp patch`.

### Task 3: Apply the table from `dinput.dll`

**Files:**
- Modify: `src/portio.c`, `build.sh`, `.github/workflows/ci.yml`
- Test: extend `tests/portio_test.c` only if it can run without the game (see Step 1)

**Interfaces:**
- Consumes: everything from Tasks 1–2.
- Produces: `static void apply_patches(const char *exe_path)` in `portio.c`, called from `DllMain` after the options are read and the log is open.

- [ ] **Step 1: Implement `apply_patches`:** read the whole file at `exe_path` (`CreateFileA` + `ReadFile` into a `HeapAlloc` buffer; on any failure log `patches: cannot read exe (error N), nothing patched` and return), hash with `tf_sha256` + `tf_hex`, look up with `tf_find_build`. Unknown → log `patches: unknown build sha256=<hex> size=<n>, nothing patched` and return. Known → log the label, then for each patch: `enabled = GetPrivateProfileIntA("toca-fix", p->ini_key, 0, ini) != 0`; call `VirtualProtect(va, len, PAGE_EXECUTE_READWRITE)`, `tf_patch_apply((const TfPatch*)p, enabled, (uint8_t*)(uintptr_t)p->va)`, restore protection, `FlushInstructionCache`, and log `patch <name>: applied|SKIPPED (bytes differ)|off`. All logging goes through the existing `logf_`, which writes nothing when `Log=0`.
- [ ] **Step 2: Build wiring:** add `src/sha256.c src/patchtab.c src/patches_1_1a.c` to the `build.sh` DLL compile line; add a step `bash scripts/test-host.sh` to the `build` job in `ci.yml` (before the Windows test job; ubuntu has `gcc`), keeping action pins unchanged.
- [ ] **Step 3: Verify the build:** `EXTRA_CFLAGS=-Werror ./build.sh` succeeds; `bash scripts/test-host.sh` passes; `bash scripts/check-no-binaries.sh` passes.
- [ ] **Step 4: Verify without the game** using Wine, which is installed: run `build/portio_test.exe` in both modes (with an ini of `Log=1`, `DisclessMode=1`, and with `--plain`) as CI does; expected: same pass result as before, and in the `Log=1` run `toca_portio.log` contains one `patches: unknown build` line (the test exe is not a TOCA build) with no crash. If Wine cannot run it, say so in the final report instead of claiming it passed.
- [ ] **Step 5: Commit** `feat: apply hash-checked in-memory patches from dinput.dll`.

### Task 4: Docs and release notes

**Files:**
- Modify: `README.md`, `README.es.md`, `CHANGELOG.md`

- [ ] **Step 1:** In both READMEs, replace the "There is no copy protection to remove… `dinput.dll` answers CD-ROM" explanation for `DisclessMode` with the real mechanism (the game only compares the HD and CD path strings and asks for the drive type; `DisclessMode` now also neutralises the string comparison with a checked 5-byte patch, only on the 1.1a exe). Keep the "Not verified with the real game yet" note until the user confirms; update the limitation line about the single-player menu accordingly. Document that on any other exe build no patch is applied.
- [ ] **Step 2:** Add under `## [Unreleased]` in `CHANGELOG.md`, in English and Spanish, an `Added` entry for the patch table (hash and byte checks, log lines) and a `Fixed` entry for `DisclessMode` not enabling single-player without a disc.
- [ ] **Step 3: Verify:** `grep -n "patch" README.md README.es.md CHANGELOG.md` shows the new text in both languages; the shortcut arguments in the installer are unchanged (`"." "." 0` still correct with this patch).
- [ ] **Step 4: Commit** `docs: describe the patch table and the NO-CD fix`.

### Task 5: Hand-off for the user's test on Windows

**Files:** none.

- [ ] **Step 1:** Build the release zip with `scripts/build-release.sh` if it works locally; otherwise just report `build/dinput.dll`.
- [ ] **Step 2:** Give the user this checklist, nothing more: copy the new `dinput.dll` into the game folder; set `Log=1` and `DisclessMode=1` in `toca_fix.ini`; remove the CD from `G:`; start with the existing shortcut; expect in `toca_portio.log`: `patch nocd-argcmp: applied`; expect the "start game" menu with single-player modes. If the menu is still LAN-only, ask for `toca_portio.log` and `toca_files.log`.
- [ ] **Step 3:** Report what was and was not verified (host tests, build, Wine run) and that the real-game test is pending.

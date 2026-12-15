## What does this change?

<!-- Explain the problem and the fix in plain words. -->

## Checklist

- [ ] No game files in this pull request (no `.exe`, `.dll`, ISO/NRG images, archives, saves or other copyrighted data). In particular: no game patches (`patchefg.exe`, `patchsi*.exe`), no `tourcars.exe`, no dgVoodoo files.
- [ ] No copy protection is removed or bypassed. The game has none (it only checks that the drive is a CD-ROM drive); the only disc-related behaviour is the optional **`DisclessMode`**, which stays **off by default**, is switched on by the user and requires them to own the original game.
- [ ] Every new option is **off by default** and documented in `README.md` and `README.es.md`.
- [ ] `./build.sh` builds with no warnings and `portio_test.exe` passes, both with `toca_fix.ini` (`Log=1`, `DisclessMode=1`) and with `--plain`.
- [ ] `CHANGELOG.md` is updated, in English and Spanish.
- [ ] I tested it, and I wrote down exactly what I tested (Windows version, graphics card, game version/patch, installed from CD or ISO).
- [ ] No personal data (names, e-mail addresses, paths with a user name, serial numbers) in files, logs or screenshots.

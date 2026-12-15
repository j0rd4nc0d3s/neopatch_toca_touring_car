/* patches_1_1a.c - patch data for known tourcars.exe builds.
 *
 * TOCA 1.1a (790,016 bytes). Addresses were found by instruction signature against the v1.0 exe
 * and checked by hand against the 1.1a disassembly.
 */
#include "patchtab.h"

/* nocd-argcmp: the CD check at 0x4687d2 answers "CD present" only if the HD path and the CD path
 * (the first two command-line tokens) differ AND GetDriveTypeA("X:\") is a CD-ROM. DisclessMode
 * starts the game with both paths equal, so the equal-paths flag forced "no CD" whatever the drive type.
 * At 0x468812 the strcmp result is turned into "paths are equal":  neg eax / sbb eax,eax / inc eax.
 * We replace that with  xor eax,eax / nop x3  so "paths are equal" is always false. */
static const uint8_t nocd_expect[5] = {0xf7, 0xd8, 0x1b, 0xc0, 0x40};
static const uint8_t nocd_repl[5]   = {0x31, 0xc0, 0x90, 0x90, 0x90};

static const TfPatch patches_1_1a[] = {
    {"nocd-argcmp", "DisclessMode", 0x468812, 5, nocd_expect, nocd_repl, NULL, NULL},
};

const TfBuild tf_builds[] = {
    {"8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba", "TOCA 1.1a (790,016 bytes)",
     patches_1_1a, sizeof patches_1_1a / sizeof patches_1_1a[0]},
};
const size_t tf_nbuilds = sizeof tf_builds / sizeof tf_builds[0];

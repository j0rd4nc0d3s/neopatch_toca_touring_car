/* patchtab.h - table of in-memory patches, keyed by the SHA-256 of tourcars.exe.
 * Pure C, no Windows calls: portio.c does the VirtualProtect part and calls tf_patch_apply(). */
#ifndef TF_PATCHTAB_H
#define TF_PATCHTAB_H
#include <stddef.h>
#include <stdint.h>

typedef struct {
    const char    *name;     /* shown in the log */
    const char    *ini_key;  /* key in [toca-fix] of toca_fix.ini that switches it on (default off) */
    uint32_t       va;       /* virtual address in the exe (image base 0x400000, no relocations) */
    uint8_t        len;      /* length of expect and repl */
    const uint8_t *expect;   /* bytes that must be there */
    const uint8_t *repl;     /* bytes written instead */
} TfPatch;

typedef struct {
    const char   *sha256_hex;  /* lowercase hex of the whole exe */
    const char   *label;
    const TfPatch *patches;
    size_t         npatches;
} TfBuild;

typedef enum { TF_PATCH_APPLIED, TF_PATCH_MISMATCH, TF_PATCH_DISABLED } TfPatchResult;

/* mem points at the bytes that live at p->va. Writes p->repl only if enabled and mem == p->expect. */
TfPatchResult tf_patch_apply(const TfPatch *p, int enabled, uint8_t *mem);

/* NULL if the hash is not a known build. */
const TfBuild *tf_find_build(const char *sha256_hex);

extern const TfBuild tf_builds[];
extern const size_t  tf_nbuilds;

#endif

/* patchtab.h - table of in-memory patches, keyed by the SHA-256 of tourcars.exe.
 * Pure C, no Windows calls: portio.c does the VirtualProtect part and calls tf_patch_apply(). */
#ifndef TF_PATCHTAB_H
#define TF_PATCHTAB_H
#include <stddef.h>
#include <stdint.h>

/* Registers saved by a hook stub (pushad then pushfd), as the C hook sees them. esp is the value
 * at the patch site, so [esp] is the site's top of stack (e.g. the return address at a function entry). */
typedef struct {
    uint32_t eflags, edi, esi, ebp, esp, ebx, edx, ecx, eax;
} TfRegs;

typedef void (*TfHookFn)(TfRegs *regs);

typedef struct {
    const char    *name;     /* shown in the log */
    const char    *ini_key;  /* key in [toca-fix] of toca_fix.ini that switches it on (default off) */
    uint32_t       va;       /* virtual address in the exe (image base 0x400000, no relocations) */
    uint8_t        len;      /* length of expect and repl */
    const uint8_t *expect;   /* bytes that must be there */
    const uint8_t *repl;     /* byte patch, or optional instructions to replay instead of expect in a hook */
    const char    *group;    /* all-or-nothing group: applied only if every member matches (NULL = standalone) */
    TfHookFn       hook;     /* NULL = byte patch. For a hook, len >= 5 covers whole instructions. After the C hook
                              * the stub runs repl (default expect), which must be position-independent. */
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

/* e9 rel32: jump from from_va (the jmp itself) to to_va. */
void tf_encode_jmp(uint8_t out[5], uint32_t from_va, uint32_t to_va);

/* Writes at out (to run at out_va): pushad; pushfd; push esp; call target; add esp,4; popfd; popad;
 * the n displaced bytes; jmp patch_va + n. Returns its length (n + 18). */
size_t tf_build_stub(uint8_t *out, uint32_t out_va, uint32_t patch_va, const uint8_t *displaced, uint8_t n,
                     uint32_t target);

/* 1 if every patch of the group has its expected bytes where read_at(va) points. */
int tf_group_ok(const TfBuild *b, const char *group, const uint8_t *(*read_at)(uint32_t va));

/* What to do with each patch, decided on untouched memory before anything is written. */
typedef enum { TF_DO_OFF, TF_DO_APPLY, TF_DO_SKIP_BYTES, TF_DO_SKIP_GROUP } TfDecision;

/* Phase 1. enabled[i] says whether patch i is switched on. out[i]: OFF if switched off, SKIP_BYTES if its own
 * bytes differ, SKIP_GROUP if another member of its group cannot be applied, else APPLY. */
void tf_plan(const TfBuild *b, const int *enabled, const uint8_t *(*read_at)(uint32_t va), TfDecision *out);

/* Turns every APPLY member of the group into SKIP_GROUP (e.g. a stub or VirtualProtect failed). */
void tf_fail_group(const TfBuild *b, TfDecision *d, const char *group);

/* NULL if the hash is not a known build. */
const TfBuild *tf_find_build(const char *sha256_hex);

extern const TfBuild tf_builds[];
extern const size_t  tf_nbuilds;

#endif

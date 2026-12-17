#include "patchtab.h"
#include <string.h>

TfPatchResult tf_patch_apply(const TfPatch *p, int enabled, uint8_t *mem)
{
    if (!enabled) return TF_PATCH_DISABLED;
    if (memcmp(mem, p->expect, p->len) != 0) return TF_PATCH_MISMATCH;
    memcpy(mem, p->repl, p->len);
    return TF_PATCH_APPLIED;
}

const TfBuild *tf_find_build(const char *sha256_hex)
{
    size_t i;
    for (i = 0; i < tf_nbuilds; i++)
        if (strcmp(tf_builds[i].sha256_hex, sha256_hex) == 0) return &tf_builds[i];
    return NULL;
}

void tf_encode_jmp(uint8_t out[5], uint32_t from_va, uint32_t to_va)
{
    uint32_t rel = to_va - (from_va + 5);
    out[0] = 0xe9;
    memcpy(out + 1, &rel, 4);
}

size_t tf_build_stub(uint8_t *out, uint32_t out_va, uint32_t patch_va, const uint8_t *displaced, uint8_t n,
                     uint32_t target)
{
    size_t k = 0;
    uint32_t rel;
    out[k++] = 0x60;                       /* pushad   */
    out[k++] = 0x9c;                       /* pushfd   */
    out[k++] = 0x54;                       /* push esp (-> TfRegs*) */
    out[k++] = 0xe8;                       /* call target */
    rel = target - (out_va + (uint32_t)k + 4);
    memcpy(out + k, &rel, 4);
    k += 4;
    out[k++] = 0x83; out[k++] = 0xc4; out[k++] = 0x04;   /* add esp,4 */
    out[k++] = 0x9d;                       /* popfd    */
    out[k++] = 0x61;                       /* popad    */
    memcpy(out + k, displaced, n);
    k += n;
    tf_encode_jmp(out + k, out_va + (uint32_t)k, patch_va + n);
    return k + 5;
}

int tf_group_ok(const TfBuild *b, const char *group, const uint8_t *(*read_at)(uint32_t va))
{
    size_t i;
    for (i = 0; i < b->npatches; i++) {
        const TfPatch *p = &b->patches[i];
        if (p->group && strcmp(p->group, group) == 0 && memcmp(read_at(p->va), p->expect, p->len) != 0) return 0;
    }
    return 1;
}

void tf_fail_group(const TfBuild *b, TfDecision *d, const char *group)
{
    size_t i;
    for (i = 0; i < b->npatches; i++)
        if (b->patches[i].group && strcmp(b->patches[i].group, group) == 0 && d[i] == TF_DO_APPLY)
            d[i] = TF_DO_SKIP_GROUP;
}

void tf_plan(const TfBuild *b, const int *enabled, const uint8_t *(*read_at)(uint32_t va), TfDecision *out)
{
    size_t i;
    for (i = 0; i < b->npatches; i++) {
        const TfPatch *p = &b->patches[i];
        if (!enabled[i]) out[i] = TF_DO_OFF;
        else if (memcmp(read_at(p->va), p->expect, p->len) != 0) out[i] = TF_DO_SKIP_BYTES;
        else out[i] = TF_DO_APPLY;
    }
    for (i = 0; i < b->npatches; i++)
        if (b->patches[i].group && out[i] != TF_DO_APPLY && out[i] != TF_DO_SKIP_GROUP)
            tf_fail_group(b, out, b->patches[i].group);
}

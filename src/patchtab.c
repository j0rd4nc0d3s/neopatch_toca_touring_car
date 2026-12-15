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

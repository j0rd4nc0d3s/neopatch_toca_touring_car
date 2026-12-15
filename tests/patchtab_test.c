/*
 * patchtab_test.c - host unit tests for the pure patch-table core (no Windows, no game).
 * Build and run with: bash scripts/test-host.sh
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/sha256.h"
#include "../src/patchtab.h"

static int g_fail;
#define CHECK(cond, msg) do { if (cond) printf("  PASS  %s\n", msg); \
    else { printf("  FAIL  %s\n", msg); g_fail++; } } while (0)

static void hex_of(const void *data, size_t n, char out[65])
{
    uint8_t d[32];
    tf_sha256((const uint8_t *)data, n, d);
    tf_hex(d, out);
}

int main(void)
{
    char h[65];
    uint8_t *big;

    printf("[1] SHA-256\n");
    hex_of("abc", 3, h);
    CHECK(strcmp(h, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0, "sha256(\"abc\")");
    hex_of("", 0, h);
    CHECK(strcmp(h, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0, "sha256(\"\")");
    big = (uint8_t *)malloc(1000000);
    memset(big, 'a', 1000000);
    hex_of(big, 1000000, h);
    free(big);
    CHECK(strcmp(h, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") == 0, "sha256(1,000,000 x 'a')");

    printf("[2] tf_patch_apply\n");
    {
        static const uint8_t expect[5] = {0xf7, 0xd8, 0x1b, 0xc0, 0x40};
        static const uint8_t repl[5]   = {0x31, 0xc0, 0x90, 0x90, 0x90};
        TfPatch p = {"t", "K", 0x1000, 5, expect, repl};
        uint8_t a[5], b[5], c[5];
        memcpy(a, expect, 5); memcpy(b, expect, 5); memcpy(c, expect, 5);
        c[4] ^= 0xff;
        CHECK(tf_patch_apply(&p, 1, a) == TF_PATCH_APPLIED && memcmp(a, repl, 5) == 0, "matching + enabled: applied");
        CHECK(tf_patch_apply(&p, 0, b) == TF_PATCH_DISABLED && memcmp(b, expect, 5) == 0, "matching + disabled: untouched");
        {
            uint8_t before[5];
            memcpy(before, c, 5);
            CHECK(tf_patch_apply(&p, 1, c) == TF_PATCH_MISMATCH && memcmp(c, before, 5) == 0,
                  "one byte differs: mismatch, nothing written");
        }
    }

    printf("[3] build lookup\n");
    CHECK(tf_find_build("nope") == NULL, "unknown hash -> NULL");

    printf("[4] 1.1a build entry\n");
    {
        static const char H[] = "8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba";
        const TfBuild *b = tf_find_build(H);
        size_t bi, pi, pj, k;
        CHECK(b != NULL && b->npatches == 1 && strcmp(b->patches[0].name, "nocd-argcmp") == 0,
              "1.1a hash found, one patch named nocd-argcmp");
        for (bi = 0; bi < tf_nbuilds; bi++) {
            const TfBuild *x = &tf_builds[bi];
            int hexok = strlen(x->sha256_hex) == 64;
            for (k = 0; hexok && k < 64; k++) {
                char c = x->sha256_hex[k];
                if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) hexok = 0;
            }
            CHECK(hexok, "build hash is 64 lowercase hex chars");
            for (pi = 0; pi < x->npatches; pi++) {
                const TfPatch *p = &x->patches[pi];
                CHECK(p->len >= 1 && p->len <= 16, "patch length 1..16");
                CHECK(memcmp(p->expect, p->repl, p->len) != 0, "patch changes something");
                CHECK(p->va >= 0x401000 && p->va + p->len <= 0x4abdbc, "patch lies inside .text of 1.1a");
                for (pj = pi + 1; pj < x->npatches; pj++) {
                    const TfPatch *q = &x->patches[pj];
                    CHECK(p->va + p->len <= q->va || q->va + q->len <= p->va, "patches do not overlap");
                }
            }
        }
        if (b) {
            static const uint8_t fx[12] = {0x03,0x00,0x83,0xc4,0x08,0xf7,0xd8,0x1b,0xc0,0x40,0x89,0x45};
            static const uint8_t want[12] = {0x03,0x00,0x83,0xc4,0x08,0x31,0xc0,0x90,0x90,0x90,0x89,0x45};
            uint8_t buf[12];
            memcpy(buf, fx, 12);
            CHECK(tf_patch_apply(&b->patches[0], 1, buf + 5) == TF_PATCH_APPLIED && memcmp(buf, want, 12) == 0,
                  "nocd-argcmp turns neg/sbb/inc into xor eax,eax + 3 nops");
            CHECK(b->patches[0].va == 0x468812 && strcmp(b->patches[0].ini_key, "DisclessMode") == 0,
                  "nocd-argcmp at 0x468812, switched by DisclessMode");
        }
    }

    printf("%s (%d failure%s)\n", g_fail ? "FAILED" : "ALL PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}

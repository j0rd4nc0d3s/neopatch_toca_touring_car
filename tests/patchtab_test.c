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

static uint32_t g_mem_bad;
/* Fake memory for tf_group_ok: returns each patch's expected bytes, except at g_mem_bad. */
static const uint8_t *fake_read(uint32_t va)
{
    static const uint8_t m100[2] = {1, 2}, m200[2] = {5, 6}, m300[2] = {1, 2}, bad[2] = {0xff, 0xff};
    if (va == g_mem_bad) return bad;
    return va == 0x100 ? m100 : va == 0x200 ? m200 : m300;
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
        TfPatch p = {"t", "K", 0x1000, 5, expect, repl, NULL, NULL};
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

    printf("[5] hooks and groups\n");
    {
        uint8_t j[5], st[64];
        const uint8_t disp[5] = {0xbe, 0xb0, 0x25, 0x56, 0x00};
        uint32_t rel;
        size_t n;
        tf_encode_jmp(j, 0x47a7e5, 0x10000000);
        rel = (uint32_t)(0x10000000u - 0x47a7eau);
        CHECK(j[0] == 0xe9 && memcmp(j + 1, &rel, 4) == 0, "tf_encode_jmp: e9 + rel32 from the next instruction");
        n = tf_build_stub(st, 0x20000000, 0x47a7e5, disp, 5, 0x30000000);
        CHECK(n == 3 + 5 + 3 + 2 + 5 + 5, "stub length: pushad pushfd push esp, call, add esp, popfd popad, displaced, jmp");
        CHECK(st[0] == 0x60 && st[1] == 0x9c && st[2] == 0x54 && st[3] == 0xe8, "stub starts pushad; pushfd; push esp; call");
        rel = (uint32_t)(0x30000000u - (0x20000000u + 8));
        CHECK(memcmp(st + 4, &rel, 4) == 0, "stub call targets the C hook");
        CHECK(st[8] == 0x83 && st[9] == 0xc4 && st[10] == 0x04 && st[11] == 0x9d && st[12] == 0x61,
              "stub then add esp,4; popfd; popad");
        CHECK(memcmp(st + 13, disp, 5) == 0, "stub runs the displaced bytes");
        rel = (uint32_t)((0x47a7e5u + 5) - (0x20000000u + 23));
        CHECK(st[18] == 0xe9 && memcmp(st + 19, &rel, 4) == 0, "stub jumps back after the patch site");
    }
    {
        static const uint8_t e1[2] = {1, 2}, r1[2] = {3, 4}, e2[2] = {5, 6}, r2[2] = {7, 8};
        static const TfPatch ps[3] = {
            {"a", "K", 0x100, 2, e1, r1, "g", NULL},
            {"b", "K", 0x200, 2, e2, r2, "g", NULL},
            {"c", "K", 0x300, 2, e1, r1, NULL, NULL},
        };
        static const TfBuild b = {"x", "x", ps, 3};
        g_mem_bad = 0;
        CHECK(tf_group_ok(&b, "g", fake_read) == 1, "group ok when every patch matches");
        g_mem_bad = 0x200;
        CHECK(tf_group_ok(&b, "g", fake_read) == 0, "group fails when one patch differs");
        g_mem_bad = 0x300;
        CHECK(tf_group_ok(&b, "g", fake_read) == 1, "a standalone patch does not affect the group");
    }

    printf("%s (%d failure%s)\n", g_fail ? "FAILED" : "ALL PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}

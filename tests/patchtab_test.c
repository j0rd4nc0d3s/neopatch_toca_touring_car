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
#include "../src/widescreen.h"
#include "../src/race.h"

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

static uint8_t g_wmem[3][2];
/* Writable fake memory at 0x100 / 0x200 / 0x300. */
static const uint8_t *wmem_at(uint32_t va) { return g_wmem[va / 0x100 - 1]; }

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
        CHECK(b != NULL && strcmp(b->patches[0].name, "nocd-argcmp") == 0, "1.1a hash found, first patch nocd-argcmp");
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
                CHECK(p->hook ? ((p->repl == NULL || p->va == 0x42db65 || p->va == 0x461afa) && p->len >= 5) : (p->repl && memcmp(p->expect, p->repl, p->len) != 0),
                      "byte patch changes something / hook displaces >= 5 bytes");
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

    printf("[6] widescreen\n");
    {
        static const char H[] = "8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba";
        static const struct { const char *name; uint32_t va; int hook; } want[] = {
            {"ws-mode-filter-max", 0x49f6a7, 0}, {"ws-mode-filter-slot", 0x49f6f7, 0}, {"ws-preset-high", 0x46a0b9, 0}, {"ws-preset-scan", 0x46a0e3, 0},
            {"ws-layout-1", 0x41aebb, 0}, {"ws-layout-2", 0x41b00e, 0}, {"ws-layout-3", 0x41dc1f, 0},
            {"ws-gantry", 0x4505b9, 1},
            {"ws-proj-1", 0x48f08b, 1}, {"ws-proj-2", 0x48f2cd, 1}, {"ws-proj-3", 0x48f5da, 1},
            {"ws-hud-exit-1", 0x41ddd8, 1}, {"ws-hud-exit-2", 0x41ddfe, 1},
        };
        const TfBuild *b = tf_find_build(H);
        size_t w, i;
        float m[16];
        for (w = 0; b && w < sizeof want / sizeof want[0]; w++) {
            const TfPatch *f = NULL;
            char msg[128];
            for (i = 0; i < b->npatches; i++) if (strcmp(b->patches[i].name, want[w].name) == 0) f = &b->patches[i];
            snprintf(msg, sizeof msg, "%s at 0x%06x, group widescreen, key Widescreen, %s", want[w].name,
                     (unsigned)want[w].va, want[w].hook ? "hook" : "byte patch");
            CHECK(f && f->va == want[w].va && f->group && strcmp(f->group, "widescreen") == 0 &&
                  strcmp(f->ini_key, "Widescreen") == 0 && (f->hook != NULL) == want[w].hook, msg);
            if (f && strcmp(want[w].name, "ws-mode-filter-slot") == 0) {
                /* the 640 slot stays accepted (menus run at 640x480); only the `jne` after its width compare is
                 * removed so 854x480 also passes the height test */
                CHECK(f->len == 2 && memcmp(f->expect, "\x75\x09", 2) == 0 && memcmp(f->repl, "\x90\x90", 2) == 0,
                      "ws-mode-filter-slot: jne +9 -> two nops (640x480 AND 854x480 are enumerated)");
            } else if (f && strcmp(want[w].name, "ws-preset-scan") == 0) {
                /* the preset lookup only scanned the first 3 modes; the list now also holds 854x480 */
                CHECK(f->len == 4 && memcmp(f->expect, "\x83\x7d\xf8\x03", 4) == 0 && memcmp(f->repl, "\x83\x7d\xf8\x14", 4) == 0,
                      "ws-preset-scan: lookup bound 3 -> 20 (whole mode table)");
            } else if (f && !want[w].hook) {
                CHECK(f->len >= 5 && memcmp(f->expect + f->len - 4, "\x80\x02\x00\x00", 4) == 0 &&
                      memcmp(f->repl + f->len - 4, "\x56\x03\x00\x00", 4) == 0 &&
                      memcmp(f->expect, f->repl, f->len - 4) == 0, "  640 -> 854 in the immediate, opcode kept");
            }
        }
        memset(m, 0, sizeof m);
        for (i = 0; i < 4; i++) m[i * 5] = 1.0f;
        {
            /* the D3D projection and the camera copy come from ONE matrix: scale it once, only in the 854 mode */
            float p[16];
            int k;
            for (k = 0; k < 16; k++) p[k] = (float)(k + 1);
            ws_scale_proj_for_mode(p, 854);
            CHECK(p[0] == 0.75f && p[4] == 5 * 0.75f && p[8] == 9 * 0.75f && p[12] == 13 * 0.75f && p[1] == 2.0f && p[5] == 6.0f,
                  "ws_scale_proj_for_mode(854) scales column 0 only");
            for (k = 0; k < 16; k++) p[k] = (float)(k + 1);
            ws_scale_proj_for_mode(p, 640); ws_scale_proj_for_mode(p, 720); ws_scale_proj_for_mode(p, 0);
            CHECK(p[0] == 1.0f && p[4] == 5.0f && p[8] == 9.0f && p[12] == 13.0f, "ws_scale_proj_for_mode leaves other modes alone");
            {
                const TfBuild *bb = tf_find_build("8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba");
                size_t q; int has = 0;
                for (q = 0; bb && q < bb->npatches; q++) if (strcmp(bb->patches[q].name, "ws-camera") == 0) has = 1;
                CHECK(!has, "no separate camera-copy hook (it would scale the already scaled matrix twice)");
            }
        }
        {
            short box[] = {229, 50, 256, 128}, arm[] = {485, 50, 155, 128};
            short compact[] = {229, 176, 184, 128}, hidden[] = {0, 0, 1, 1};
            for (i = 0; i < b->npatches; i++)
                CHECK(b->patches[i].va != 0x41faf0 && b->patches[i].va != 0x48fa83 &&
                      strncmp(b->patches[i].name, "trace-", 6), "no temporary probes");
            ws_anchor_gantry(box, arm, 320);
            ws_anchor_gantry(box, arm, 512);
            ws_anchor_gantry(box, arm, 640);
            CHECK(box[0] == 229 && arm[0] == 485, "gantry unchanged outside 854");
            ws_anchor_gantry(compact, hidden, 854);
            CHECK(compact[0] == 229 && hidden[0] == 0, "compact layout unchanged");
            ws_anchor_gantry(box, arm, 854);
            CHECK(box[0] == 443 && arm[0] == 699 && box[0]+box[2] == arm[0] &&
                  arm[0]+arm[2] == 854, "gantry stays joined at right edge");
            CHECK(box[1] == 50 && arm[1] == 50 && box[3] == 128 && arm[3] == 128,
                  "gantry vertical layout unchanged");
            ws_anchor_gantry(box, arm, 854);
            CHECK(box[0] == 443 && arm[0] == 699, "gantry never moves twice");
        }
        ws_scale_column0(m, 0.75f);
        CHECK(m[0] == 0.75f && m[4] == 0.0f && m[5] == 1.0f && m[10] == 1.0f && m[15] == 1.0f,
              "ws_scale_column0 scales only elements 0, 4, 8, 12");
        m[4] = 2.0f; m[12] = 4.0f; ws_scale_column0(m, 0.5f);
        CHECK(m[4] == 1.0f && m[12] == 2.0f && m[1] == 0.0f, "ws_scale_column0 on non-zero column entries");
        for (int x = -640; x <= 640; x++) {
            if (ws_unscale_x(x * WS_WIDTH / WS_BASE_W) != x) {
                CHECK(0, "recover every HUD x after integer truncation");
                break;
            }
        }
        CHECK(ws_unscale_x(854) == 640 && ws_unscale_x(0) == 0 && ws_unscale_x(603) == 452 && ws_unscale_x(-8) == -6,
              "ws_unscale_x inverts the proportional layout (rounded)");
        CHECK(ws_anchor_x(10, 40) == 10, "left third stays");
        CHECK(ws_anchor_x(300, 40) == 407, "middle third +107");
        CHECK(ws_anchor_x(453, 60) == 667, "right third +214");
        CHECK(ws_anchor_x(193, 40) == 193 && ws_anchor_x(194, 40) == 301,
              "edge: centre 213 is still left (640/3 = 213.3), 214 is middle");
    }

    printf("[7] two-phase plan (decide on untouched memory, then write)\n");
    {
        static const uint8_t e1[2] = {1, 2}, r1[2] = {3, 4}, e2[2] = {5, 6}, r2[2] = {7, 8};
        static const TfPatch ps[3] = {
            {"a", "K", 0x100, 2, e1, r1, "g", NULL},
            {"b", "K", 0x200, 2, e2, r2, "g", NULL},
            {"c", "K", 0x300, 2, e1, r1, NULL, NULL},
        };
        static const TfBuild b = {"x", "x", ps, 3};
        const int on[3] = {1, 1, 1};
        TfDecision d[3];
        size_t i;
        memcpy(g_wmem[0], e1, 2); memcpy(g_wmem[1], e2, 2); memcpy(g_wmem[2], e1, 2);
        tf_plan(&b, on, wmem_at, d);
        CHECK(d[0] == TF_DO_APPLY && d[1] == TF_DO_APPLY && d[2] == TF_DO_APPLY, "all members match: every patch APPLY");
        for (i = 0; i < 3; i++)
            if (d[i] == TF_DO_APPLY) memcpy((uint8_t *)wmem_at(ps[i].va), ps[i].repl, 2);
        CHECK(memcmp(g_wmem[0], r1, 2) == 0 && memcmp(g_wmem[1], r2, 2) == 0,
              "writing in order after the plan applies the whole group (regression: second member was skipped)");
        memcpy(g_wmem[0], e1, 2); g_wmem[1][0] = 0xee; memcpy(g_wmem[2], e1, 2);
        tf_plan(&b, on, wmem_at, d);
        CHECK(d[0] == TF_DO_SKIP_GROUP && d[1] == TF_DO_SKIP_BYTES && d[2] == TF_DO_APPLY,
              "one member differs: it is SKIP_BYTES, the rest of its group SKIP_GROUP, standalone unaffected");
        {
            const int off[3] = {0, 0, 1};
            memcpy(g_wmem[1], e2, 2);
            tf_plan(&b, off, wmem_at, d);
            CHECK(d[0] == TF_DO_OFF && d[1] == TF_DO_OFF && d[2] == TF_DO_APPLY, "switched off: OFF");
        }
        d[0] = d[1] = TF_DO_APPLY;
        tf_fail_group(&b, d, "g");
        CHECK(d[0] == TF_DO_SKIP_GROUP && d[1] == TF_DO_SKIP_GROUP && d[2] == TF_DO_APPLY,
              "tf_fail_group cancels every member of the group only");
    }

    printf("[8] blit guard\n");
    {
        static const char H[] = "8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba";
        static const struct { const char *name; uint32_t va; } want[] = {{"blit-lock-src", 0x46fb06}, {"blit-lock-dst", 0x46fb32}};
        static const uint8_t e_src[10] = {0xc7, 0x85, 0x7c, 0xff, 0xff, 0xff, 0x6c, 0x00, 0x00, 0x00};
        static const uint8_t e_dst[10] = {0x0f, 0xbf, 0x45, 0xfc, 0x8b, 0x8d, 0xec, 0xfe, 0xff, 0xff};
        const TfBuild *b = tf_find_build(H);
        size_t w, i;
        for (w = 0; b && w < 2; w++) {
            const TfPatch *f = NULL;
            char msg[96];
            for (i = 0; i < b->npatches; i++) if (strcmp(b->patches[i].name, want[w].name) == 0) f = &b->patches[i];
            snprintf(msg, sizeof msg, "%s at 0x%06x: 10-byte hook, group blitguard, key Widescreen", want[w].name,
                     (unsigned)want[w].va);
            CHECK(f && f->va == want[w].va && f->len == 10 && f->hook && f->group && strcmp(f->group, "blitguard") == 0 &&
                  strcmp(f->ini_key, "Widescreen") == 0 && memcmp(f->expect, w == 0 ? e_src : e_dst, 10) == 0, msg);
        }
    }

    printf("[9] sprites and menu mode\n");
    {
        static const char H[] = "8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba";
        static const struct { const char *name; uint32_t va; size_t len; const char *bytes; } hk[] = {
            {"ws-enum-8bit",    0x49f67d, 6, "\x55\x8b\xec\x83\xec\x0c"},
        };
        const TfBuild *b = tf_find_build(H);
        size_t w, i;
        for (w = 0; b && w < 1; w++) {
            const TfPatch *f = NULL;
            char msg[96];
            for (i = 0; i < b->npatches; i++) if (strcmp(b->patches[i].name, hk[w].name) == 0) f = &b->patches[i];
            snprintf(msg, sizeof msg, "%s hook at 0x%06x (group widescreen, key Widescreen)", hk[w].name, (unsigned)hk[w].va);
            CHECK(f && f->va == hk[w].va && f->len == hk[w].len && f->hook && f->group && strcmp(f->group, "widescreen") == 0 &&
                  strcmp(f->ini_key, "Widescreen") == 0 && memcmp(f->expect, hk[w].bytes, hk[w].len) == 0, msg);
        }
        {
            /* 0x487b0e is the vertex LIGHTING routine (writes vertex colours), not a sprite projector: never hook it */
            int found = 0;
            for (i = 0; b && i < b->npatches; i++) if (b->patches[i].va >= 0x487b0e && b->patches[i].va < 0x487ef9) found = 1;
            CHECK(!found, "no patch inside the vertex lighting routine 0x487b0e..0x487ef9");
        }
        {
            uint32_t seen = 0;
            CHECK(ws_enum_keep(320, 240, 8, &seen) == 1 && ws_enum_keep(512, 384, 8, &seen) == 1 &&
                  ws_enum_keep(640, 480, 8, &seen) == 1, "enum filter: 320x240, 512x384, 640x480 at 8 bpp are kept once");
            CHECK(ws_enum_keep(640, 480, 8, &seen) == 0 && ws_enum_keep(640, 480, 8, &seen) == 0,
                  "enum filter: the same mode again (another refresh rate) is dropped, so the 20-slot table is not flooded");
            CHECK(ws_enum_keep(854, 480, 8, &seen) == 0, "enum filter: 854x480 is hidden from the 8-bit (menu) list");
            CHECK(ws_enum_keep(720, 480, 8, &seen) == 0 && ws_enum_keep(720, 480, 16, &seen) == 0 &&
                  ws_enum_keep(800, 600, 16, &seen) == 0 && ws_enum_keep(1280, 720, 8, &seen) == 0 &&
                  ws_enum_keep(640, 400, 8, &seen) == 0 && ws_enum_keep(320, 200, 8, &seen) == 0,
                  "enum filter: any other size (720x480 ...) is dropped");
            CHECK(ws_enum_keep(640, 480, 16, &seen) == 1 && ws_enum_keep(854, 480, 16, &seen) == 1 &&
                  ws_enum_keep(854, 480, 16, &seen) == 0 && ws_enum_keep(512, 384, 16, &seen) == 1,
                  "enum filter: the 16-bit list keeps 640x480 and 854x480 once each");
            CHECK(ws_enum_keep(640, 480, 32, &seen) == 0 && ws_enum_keep(640, 480, 0, &seen) == 0,
                  "enum filter: other bit depths are left to the game (dropped here)");
        }
    }

    {
        const TfBuild *b = &tf_builds[0];
        unsigned sites = 0;
        for (size_t i = 0; i < b->npatches; i++) {
            const TfPatch *p = &b->patches[i];
            if (!strcmp(p->ini_key, "OpponentGrid")) {
                int high = p->va == 0x4524a1;
                CHECK((high || p->va == 0x4524a8) && !p->hook && p->group &&
                      !strcmp(p->group, "opponent-grid") && p->len == 7 &&
                      p->expect[6] == (high ? 4 : 5) && p->repl &&
                      !memcmp(p->expect, p->repl, 6) && p->repl[6] == 16,
                      "High preset changes only the demotion limits");
                sites |= high ? 1 : 2;
            }
            if (p->va == 0x461afa && p->hook == race_rain && !strcmp(p->ini_key, "RainTiming") &&
                p->len == 6 && p->repl && !memcmp(p->repl, "\x90\x90\x90\x90\x90\x90", 6)) sites |= 4;
            if (!strcmp(p->ini_key, "Log") && !p->repl) {
                if (p->va == 0x462670 && p->hook == race_log_rain) sites |= 8;
                if (p->va == 0x4277a9 && p->hook == race_log_grid) sites |= 16;
            }
        }
        CHECK(sites == 31, "independent grid, rain and diagnostic sites");
        CHECK(race_rain_step(-0x9999, 27307) == -19661 &&
              race_rain_step(-0x9999, 54613) == -0x9999, "rain follows 60 and 30 Hz steps");
        CHECK(race_rain_step(-0x9999, 0) == 0 && race_rain_step(-0x9999, INT32_MAX) == -0x9999 &&
              race_rain_step(0x9999, 27307) == 0x9999 && race_rain_step(-0x6666, 27307) == -0x6666,
              "paused, stalled, reversed and alternate particles");
    }
    printf("[10] race timing and projection\n");
    {
        const TfBuild *b = &tf_builds[0];
        unsigned count = 0, lod = 0;
        for (size_t i = 0; i < b->npatches; i++) {
            const TfPatch *p = &b->patches[i];
            if (!strcmp(p->ini_key, "OpponentDetail")) {
                unsigned d = p->va == 0x452477 ? 20 : 40;
                uint8_t bytes[] = {0xb8,0,0,d,0,0xba,0,0,d,0};
                CHECK(p->group && !strcmp(p->group, "opponent-detail") && !p->hook &&
                      p->len == 10 && !memcmp(p->expect, bytes, 10), "original LOD operands");
                bytes[3] = bytes[8] = 2*d;
                CHECK(p->len == 10 && p->repl && !memcmp(p->repl, bytes, 10), "double both LOD operands");
                lod |= p->va == 0x452477 ? 1 : p->va == 0x45248c ? 2 : 4;
            }
            if (strcmp(p->ini_key, "Race60FPS")) continue;
            count++;
            CHECK(p->group && !strcmp(p->group, "race60"), "race patches share a group");
            CHECK((p->va == 0x44fdc0 && p->len == 4 && p->expect[3] == 2 && p->repl[3] == 1) ||
                  (p->va == 0x412b96 && p->hook) ||
                  (p->va == 0x43dfca && p->hook == race_air && p->len == 5 && !p->repl) ||
                  (p->va == 0x421e6d && p->hook == race_flags) ||
                  (p->va == 0x42db65 && p->hook == race_wiper && p->len == 5 && p->repl &&
                   !memcmp(p->repl, "\x90\x90\x90\x90\x90", 5)), "race timing and animation sites");
        }
        CHECK(count == 5, "race patches present");
        CHECK(lod == 3, "both opponent detail thresholds");
        unsigned phase_air = 5u << 15, ticks = 0;
        for (int i = 0; i < 60; i++) {
            TfRegs r = {.eax = 3, .ecx = 123};
            ticks += race_air_tick(&r, &phase_air, 27307);
            CHECK(r.eax == (i % 2 ? 0u : 3u) && r.ecx == 123, "skip only the horizon loop");
        }
        CHECK(ticks == 30, "30 horizon updates per second");
        CHECK(race_car_valid(0, 1) && race_car_valid(15, 16) &&
              !race_car_valid(-1, 16) && !race_car_valid(16, 17) &&
              !race_car_valid(1, 1) && !race_car_valid(0, 0), "camera car bounds");
        CHECK(race_far(0x451bed, 0x4000, 250<<16, 3) == 750<<16 &&
              race_far(0x451bed, 0x4000, 150<<16, 3) == 450<<16, "3x track projection");
        CHECK(race_far(0x451bed, 0x4000, 250<<16, 0) == 250<<16 &&
              race_far(0x451bed, 0x4000, 250<<16, 2) == 250<<16 &&
              race_far(0x468469, 0x4000, 200<<16, 3) == 200<<16, "off, unknown and menu unchanged");
        for (int fps = 30; fps <= 60; fps += 15) {
            unsigned phase = 0, advances = 0;
            for (int i = 0; i < fps * 10; i++)
                advances += race_animation_due(&phase, (25 << 16) / fps);
            CHECK(advances >= 299 && advances <= 300, "30 animation ticks/s at 30, 45 and 60 FPS");
            CHECK(!race_animation_due(&phase, 0) && !race_animation_due(&phase, -1), "no advance on pause");
            CHECK(race_animation_due(&phase, 98304) && !race_animation_due(&phase, 3), "no burst after stall");
        }
        {
            unsigned phase = 0, advances = 0;
            for (int i = 0; i < 300; i++)
                advances += race_animation_due(&phase, i % 2 ? 54614 : 54612);
            CHECK(advances >= 299, "preserve fractional phase across 30 FPS jitter");
        }
        CHECK(race_safe_dt(-1) == 3 && race_safe_dt(0) == 3 && race_safe_dt(2) == 3,
              "signed 2^32 / dt fits even on zero delta");
        CHECK(race_safe_dt(54613) == 54613 && race_safe_dt(27306) == 27306 &&
              race_safe_dt(27307) == 27307 && race_safe_dt(98304) == 98304, "30/60, jitter and long frame unchanged");
        RaceWindow win = {0};
        race_count_step(&win, 50000);
        race_count_step(&win, 50000);
        CHECK(win.steps == 2 && win.total == 100000, "count both updates on slow frames");
        CHECK(!race_tick(&win, 100, 60000), "first timing sample starts window");
        for (int i = 1; i < 60; i++) {
            race_count_step(&win, 27306);
            race_tick(&win, 100+i*1000, 60000);
        }
        race_count_step(&win, 27306);
        CHECK(race_tick(&win, 60100, 60000) && win.frames == 60 &&
              win.total == 60*27306, "60 frame window counts steps over a second");
        CHECK(!race_tick(&win, 120100, 60000) && !win.frames, "pause resets measurement");
        for (int i = 1; i < 30; i++) race_tick(&win, 120100+i*2000, 60000);
        CHECK(race_tick(&win, 180100, 60000) && win.frames == 30, "resume at 30");
        CHECK(race_far(0x451bed, 0x4000, 250<<16, 1) == 625<<16, "2.5x race far plane");
        CHECK(race_far(0x468469, 0x4000, 200<<16, 1) == 200<<16 &&
              race_far(0x45f141, 0x4000, 2000<<16, 1) == 2000<<16, "menu and long-range pass unchanged");
        CHECK(race_far(0x451bed, 0x4000, 0, 1) == 0 && race_far(0x451bed, 0x4000, INT32_MAX, 1) == INT32_MAX &&
              race_far(0x451bed, 0x4000, 625<<16, 1) == 625<<16, "reject invalid or already extended ranges");
    }

    printf("%s (%d failure%s)\n", g_fail ? "FAILED" : "ALL PASSED", g_fail, g_fail == 1 ? "" : "s");
    return g_fail ? 1 : 0;
}

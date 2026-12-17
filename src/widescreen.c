/*
 * widescreen.c - the 16:9 option for the 1.1a exe. Addresses: docs/re-notes-1.1a.md.
 *
 * The game's "High" preset runs at 854x480 (byte patches in patches_1_1a.c). Then:
 *  - Hor+: the camera matrix has no aspect input, so on an 854-wide viewport the picture would be stretched.
 *    Scale column 0 by 0.75 before both rendering paths use the projection in 854 mode.
 *  - HUD: the layout 0x41ad80 places most elements proportionally (x = width * c / 640) and the rev-counter from
 *    a table of 640-wide positions. After it runs, known screen rects {x, y, w, h} get their 640 x back and are
 *    anchored: left third +0, middle +107, right +214.
 */
#include "widescreen.h"

#define MODE_PTR     0x4b9ad0u   /* -> current display mode, first dword = width */
#define CFG_PTR      0x4b0660u   /* -> game config; +0xac == 2 for a two-player (split-screen) race */
#define WS_K         0.75f

void ws_scale_proj_for_mode(float m[16], int mode_w)
{
    if (mode_w == WS_WIDTH) ws_scale_column0(m, WS_K);
}

void ws_scale_column0(float m[16], float k)
{
    int r;
    for (r = 0; r < 4; r++) m[r * 4] *= k;
}

int ws_unscale_x(int x_wide)
{
    /* The game truncates x * 854 / 640 towards zero. Invert by rounding away from zero. */
    int64_t v = (int64_t)x_wide * WS_BASE_W;
    return (int)((v + (v < 0 ? 1 - WS_WIDTH : WS_WIDTH - 1)) / WS_WIDTH);
}

/* Only the full 640 layout has these two adjacent sprites. The compact
 * variant replaces the arm with a 1x1 rectangle at the origin. */
void ws_anchor_gantry(short box[4], short arm[4], int mode_w)
{
    if (mode_w != WS_WIDTH || box[0] != 229 || box[2] != 256 ||
        arm[0] != 485 || arm[2] != 155) return;
    box[0] += WS_WIDTH - WS_BASE_W;
    arm[0] += WS_WIDTH - WS_BASE_W;
}

int ws_anchor_x(int x640, int w)
{
    int c = 3 * (x640 + w / 2);          /* compare in thirds without rounding */
    if (c < WS_BASE_W) return x640;
    if (c < 2 * WS_BASE_W) return x640 + (WS_WIDTH - WS_BASE_W) / 2;
    return x640 + (WS_WIDTH - WS_BASE_W);
}

/* The game keeps the first 20 enumerated modes per bit depth and expects 320x240, 512x384 and 640x480 first, but
 * dgVoodoo lists every size once per refresh rate and offers many more sizes. Keep exactly the sizes the game
 * handles, each once: 8 bpp (menus) 320x240, 512x384, 640x480; 16 bpp (races) those plus 854x480. */
int ws_enum_keep(int w, int h, int bpp, uint32_t *seen)
{
    static const struct { int w, h; } sizes[] = {{320, 240}, {512, 384}, {640, 480}, {WS_WIDTH, 480}};
    int i, d;
    uint32_t bit;
    if (bpp == 8) d = 0; else if (bpp == 16) d = 1; else return 0;
    for (i = 0; i < 4 && !(sizes[i].w == w && sizes[i].h == h); i++) {}
    if (i == 4 || (i == 3 && d == 0)) return 0;
    bit = 1u << (i * 2 + d);
    if (*seen & bit) return 0;
    *seen |= bit;
    return 1;
}

#if defined(_WIN32)
#include <stdio.h>
void tf_log_str(const char *s);   /* portio.c */
/* ---- game-side hooks (32-bit Windows only: they read and write the game's own memory) ---- */
static int mode_width(void)
{
    const int *mode = *(int *const *)(uintptr_t)MODE_PTR;
    return mode ? mode[0] : 0;
}

/* The race camera matrix is built in a local of three setup functions (0x48ee2d, 0x48f0b5, 0x48f2fa) and handed to
 * BOTH IDirect3DDevice2::SetTransform(PROJECTION) (the hardware path: light flares, sprites ...) and the copy 0x47a7d0
 * (the software 3D path). Scaling it once, right before either uses it, keeps every path consistent.
 * The hook sits on `lea reg,[ebp-OFF]; push reg; push 3`, so the matrix is at ebp-OFF. */
static void scale_local_proj(const TfRegs *r, unsigned off)
{
    ws_scale_proj_for_mode((float *)(uintptr_t)(r->ebp - off), mode_width());
}

void ws_on_proj_1(TfRegs *r) { scale_local_proj(r, 0x58); }   /* 0x48f08b */
void ws_on_proj_2(TfRegs *r) { scale_local_proj(r, 0x40); }   /* 0x48f2cd */
void ws_on_proj_3(TfRegs *r) { scale_local_proj(r, 0x80); }   /* 0x48f5da */

/* Both rows of lamps use box[0] as their origin when the game queues them. */
void ws_on_gantry(TfRegs *r)
{
    short *box = (short *)(uintptr_t)0x4f2988u;
    short *arm = (short *)(uintptr_t)0x4f2980u;
    int width = mode_width();
    char line[96];
    (void)r;
    ws_anchor_gantry(box, arm, width);
    snprintf(line, sizeof line, "gantry mode=%d box=%d arm=%d right=%d\r\n",
             width, box[0], arm[0], arm[0] + arm[2]);
    tf_log_str(line);
}

/* DDSURFACEDESC at [esp+4]: +8 height, +0xc width, +0x54 bits per pixel. The 8-bit list is only used by the menus,
 * which must stay 640x480 (dgVoodoo then centres them); a bpp of 0 makes the callback skip the entry. Only exact
 * sizes pass (ws_enum_keep), because the slot patch lets any width with height 480 through the game's own filter. */
void ws_on_enum_mode(TfRegs *r)
{
    static uint32_t seen;
    static int dropped;
    uint8_t *d = *(uint8_t **)(uintptr_t)(r->esp + 4);
    int h, w, bpp;
    if (!d) return;
    h = *(int *)(d + 8); w = *(int *)(d + 0xc); bpp = *(int *)(d + 0x54);
    if (ws_enum_keep(w, h, bpp, &seen)) {
        char l[64];
        snprintf(l, sizeof l, "enum mode %dx%dx%d kept\r\n", w, h, bpp);
        tf_log_str(l);
    } else {
        *(int *)(d + 0x54) = 0;    /* neither 8 nor 16: the callback skips the entry */
        if (++dropped == 1) tf_log_str("enum mode: other sizes, duplicates and 854x480 at 8 bpp are hidden from the game\r\n");
    }
}

/* Screen rects laid out proportionally to the width (the single-player HUD). */
static const uint32_t prop_rects[] = {
    0x4c2ff0, 0x4c3020, 0x4c3040, 0x4c30b8, 0x4c30e8, 0x4c3100,
    0x4c31e8, 0x4c3298, 0x4c33c0, 0x4c33e8, 0x4c3410,
};

void ws_on_hud_layout(TfRegs *r)
{
    size_t i;
    const uint8_t *cfg = *(const uint8_t *const *)(uintptr_t)CFG_PTR;
    (void)r;
    if (mode_width() != WS_WIDTH) return;
    /* Split screen moves the rev-counter itself (0x41dda5..0x41ddee) and has a second set of rects: not mapped
     * yet, so its HUD keeps the game's proportional layout. */
    if (cfg && *(const int *)(cfg + 0xac) == 2) return;
    for (i = 0; i < sizeof prop_rects / sizeof prop_rects[0]; i++) {
        short *rc = (short *)(uintptr_t)prop_rects[i];
        rc[0] = (short)ws_anchor_x(ws_unscale_x(rc[0]), rc[2]);
    }
    /* Rev-counter: 12 table entries copied twice each to 0x4c3120 + 16*i (+0, +8), already in 640 units. */
    for (i = 0; i < 24; i++) {
        short *rc = (short *)(uintptr_t)(0x4c3120u + 8u * (uint32_t)i);
        rc[0] = (short)ws_anchor_x(rc[0], rc[2]);
    }
}
#else
/* Host build (unit tests): the hooks are never called. */
void ws_on_gantry(TfRegs *r) { (void)r; }
void ws_on_proj_1(TfRegs *r) { (void)r; }
void ws_on_proj_2(TfRegs *r) { (void)r; }
void ws_on_proj_3(TfRegs *r) { (void)r; }
void ws_on_hud_layout(TfRegs *r) { (void)r; }
void ws_on_enum_mode(TfRegs *r) { (void)r; }
#endif

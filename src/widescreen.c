/*
 * widescreen.c - the 16:9 option for the 1.1a exe. Addresses: docs/re-notes-1.1a.md.
 *
 * The game's "High" preset runs at 854x480 (byte patches in patches_1_1a.c). Then:
 *  - Hor+: the camera matrix has no aspect input, so on an 854-wide viewport the picture would be stretched.
 *    Column 0 (clip-space x) of the camera matrix copy 0x4b98e0 is multiplied by k = (4/3)/(16/9) = 0.75,
 *    only while the current viewport is full width (854): mirrors and other small views keep their look.
 *  - HUD: the layout 0x41ad80 places most elements proportionally (x = width * c / 640) and the rev-counter from
 *    a table of 640-wide positions. After it runs, known screen rects {x, y, w, h} get their 640 x back and are
 *    anchored: left third +0, middle +107, right +214.
 */
#include "widescreen.h"

#define MODE_PTR     0x4b9ad0u   /* -> current display mode, first dword = width */
#define CFG_PTR      0x4b0660u   /* -> game config; +0xac == 2 for a two-player (split-screen) race */
#define WS_K         0.75f

int ws_scene_width(int cur_w, int mode_w)
{
    return mode_w == WS_WIDTH ? WS_WIDTH : cur_w;
}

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
    long v = (long)x_wide * WS_BASE_W;
    return (int)(v >= 0 ? (v + WS_WIDTH / 2) / WS_WIDTH : -((-v + WS_WIDTH / 2) / WS_WIDTH));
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
int tf_opt_horplus(void);         /* portio.c: HorPlus key of toca_fix.ini, default 1 */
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
    if (!tf_opt_horplus()) return;   /* diagnostic: 854 mode without the horizontal compensation */
    ws_scale_proj_for_mode((float *)(uintptr_t)(r->ebp - off), mode_width());
}

void ws_on_proj_1(TfRegs *r) { scale_local_proj(r, 0x58); }   /* 0x48f08b */
void ws_on_proj_2(TfRegs *r) { scale_local_proj(r, 0x40); }   /* 0x48f2cd */
void ws_on_proj_3(TfRegs *r) { scale_local_proj(r, 0x80); }   /* 0x48f5da */

/* The scene viewport table (0x4c3a98, built by 0x41faf0 from these two globals) feeds the pass that draws the track
 * scenery: the semaphore, its gantry, the stands. Left at 640 wide, that pass is clipped to the left 640 columns and
 * projected as 4:3. At entry of the builder, bring the globals in line with the real mode. */
#define SCENE_W 0x4c3a76u
#define SCENE_H 0x4c3a78u
void ws_on_scene_vp(TfRegs *r)
{
    short *pw = (short *)(uintptr_t)SCENE_W, *ph = (short *)(uintptr_t)SCENE_H;
    const int *mode = *(int *const *)(uintptr_t)MODE_PTR;
    int w = ws_scene_width(*pw, mode ? mode[0] : 0);
    char l[120];
    (void)r;
    snprintf(l, sizeof l, "scene viewport table: was %dx%d, mode %dx%d -> width %d  (HorPlus=%d)\r\n", *pw, *ph, mode ? mode[0] : -1, mode ? mode[1] : -1, w, tf_opt_horplus());
    tf_log_str(l);
    if (w != *pw) {
        *pw = (short)w;
        if (mode && mode[1] > 0) *ph = (short)mode[1];
    }
}

/* Log only: the SEQUENCE of viewports. A line is written whenever the size or the caller changes from the previous
 * call (up to 80 lines), so a pass that alternates every frame shows up as a repeating pattern. The D3D viewport
 * structure that the game already filled (vp+8: size, x, y, width, height ...) is logged too. */
void ws_on_viewport(TfRegs *r)
{
    /* At the function entry: [esp] = return address, [esp+4] = short vp[4] = {x, y, w, h}. */
    static unsigned long prev_k0 = ~0ul, prev_k1, prev_ret;
    static int nlines;
    static unsigned long calls;
    const short *vp = *(const short *const *)(uintptr_t)(r->esp + 4);
    unsigned long ret = *(const unsigned long *)(uintptr_t)r->esp;
    unsigned long k0, k1;
    if (!vp) return;
    calls++;
    k0 = ((unsigned long)(unsigned short)vp[0] << 16) | (unsigned short)vp[1];
    k1 = ((unsigned long)(unsigned short)vp[2] << 16) | (unsigned short)vp[3];
    if (k0 == prev_k0 && k1 == prev_k1 && ret == prev_ret) return;
    prev_k0 = k0; prev_k1 = k1; prev_ret = ret;
    if (nlines >= 80) return;
    nlines++;
    {
        char l[200];
        const unsigned long *d3d = (const unsigned long *)(const void *)(vp + 4);   /* D3DVIEWPORT2 at vp+8 */
        snprintf(l, sizeof l, "viewport call %lu: (%d,%d) %dx%d  d3d x=%lu y=%lu w=%lu h=%lu  game mode width=%d  from 0x%lx\r\n",
                 calls, vp[0], vp[1], vp[2], vp[3], d3d[1], d3d[2], d3d[3], d3d[4], mode_width(), ret);
        tf_log_str(l);
    }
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
void ws_on_scene_vp(TfRegs *r) { (void)r; }
void ws_on_proj_1(TfRegs *r) { (void)r; }
void ws_on_proj_2(TfRegs *r) { (void)r; }
void ws_on_proj_3(TfRegs *r) { (void)r; }
void ws_on_viewport(TfRegs *r) { (void)r; }
void ws_on_hud_layout(TfRegs *r) { (void)r; }
void ws_on_enum_mode(TfRegs *r) { (void)r; }
#endif

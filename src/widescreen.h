/* widescreen.h - 16:9 option (Widescreen=1): 854x480 mode, Hor+ camera, HUD anchored to the wide screen. */
#ifndef TF_WIDESCREEN_H
#define TF_WIDESCREEN_H
#include <stdint.h>
#include "patchtab.h"

#define WS_WIDTH   854   /* 480 * 16/9, rounded */
#define WS_BASE_W  640   /* the game's own layout width */

/* Pure helpers (host-tested). */
void ws_scale_column0(float m[16], float k);           /* m[0], m[4], m[8], m[12] *= k */
int  ws_unscale_x(int x_wide);                          /* x laid out proportionally at 854 -> its 640 value */
int  ws_anchor_x(int x640, int w);
void ws_scale_basis_x(uint8_t *ebp, float k);          /* billboard routine 0x487b0e: floats at ebp-0x4c, -0x3c, -0x2c *= k */
int  ws_enum_keep(int w, int h, int bpp, uint32_t *seen); /* exact mode whitelist, each mode once; see widescreen.c */                      /* + 0 / 107 / 214 by the third the centre falls in */

/* Hooks (called from patch-table stubs, only on the 1.1a exe). */
void ws_on_camera(TfRegs *r);       /* 0x47a7e5: camera matrix just copied to 0x4b98e0 */
void ws_on_viewport(TfRegs *r);     /* 0x48fa83: screen projection set from a viewport short[4] */
void ws_on_sprite_basis(TfRegs *r); /* 0x487d0f: billboard/flare basis built, before it is used */
void ws_on_enum_mode(TfRegs *r);    /* 0x49f67d: EnumDisplayModes callback entry */
void ws_on_hud_layout(TfRegs *r);   /* 0x41ddd8 / 0x41ddfe: end of the race HUD layout 0x41ad80 */

#endif

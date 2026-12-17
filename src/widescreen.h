/* widescreen.h - 16:9 option (Widescreen=1): 854x480 mode, Hor+ camera, HUD anchored to the wide screen. */
#ifndef TF_WIDESCREEN_H
#define TF_WIDESCREEN_H
#include <stdint.h>
#include "patchtab.h"

#define WS_WIDTH   854   /* 480 * 16/9, rounded */
#define WS_BASE_W  640   /* the game's own layout width */

/* Pure helpers (host-tested). */
void ws_scale_proj_for_mode(float m[16], int mode_w);   /* column 0 *= 0.75 only when mode_w is 854 */
void ws_scale_column0(float m[16], float k);           /* m[0], m[4], m[8], m[12] *= k */
int  ws_unscale_x(int x_wide);                          /* x laid out proportionally at 854 -> its 640 value */
void ws_anchor_gantry(short box[4], short arm[4], int mode_w);
int  ws_anchor_x(int x640, int w);
int  ws_enum_keep(int w, int h, int bpp, uint32_t *seen); /* exact mode whitelist, each mode once; see widescreen.c */                      /* + 0 / 107 / 214 by the third the centre falls in */

/* Hooks (called from patch-table stubs, only on the 1.1a exe). */
void ws_on_gantry(TfRegs *r);       /* 0x4505b9: after gantry layout, before lamp offsets */
void ws_on_proj_1(TfRegs *r);       /* 0x48f08b: race projection matrix about to be used (matrix at ebp-0x58) */
void ws_on_proj_2(TfRegs *r);       /* 0x48f2cd: same, matrix at ebp-0x40 */
void ws_on_proj_3(TfRegs *r);       /* 0x48f5da: same, matrix at ebp-0x80 */
void ws_on_enum_mode(TfRegs *r);    /* 0x49f67d: EnumDisplayModes callback entry */
void ws_on_hud_layout(TfRegs *r);   /* 0x41ddd8 / 0x41ddfe: end of the race HUD layout 0x41ad80 */

#endif

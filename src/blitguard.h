/* blitguard.h - safety net for the game's 8-bit glyph/sprite blit 0x46f9ac (text, icons).
 * The routine locks two DirectDraw surfaces and never checks the result: when a Lock fails, the surface
 * description stays as stack garbage and the routine writes through a wild pointer. These hooks run right after
 * each Lock, log what failed, and make the routine draw nothing (they zero the height the row loop checks). */
#ifndef TF_BLITGUARD_H
#define TF_BLITGUARD_H
#include "patchtab.h"

void bg_on_lock_src(TfRegs *r);   /* 0x46fb06, after Lock(source surface) */
void bg_on_lock_dst(TfRegs *r);   /* 0x46fb32, after Lock(destination surface) */

#endif

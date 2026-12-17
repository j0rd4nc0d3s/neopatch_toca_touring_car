#include "blitguard.h"

#if defined(_WIN32)
#include <windows.h>
#include <stdio.h>
#include <string.h>

void tf_log_str(const char *s);   /* portio.c */

/* Frame layout of 0x46f9ac (ebp-based): args at ebp+8 (dst  surf holder), ebp+0xc (dst rect, 4 shorts),
 * ebp+0x10 (src surf holder), ebp+0x14 (src rect); locals: rect of the 2nd lock at ebp-0xb0 (4 dwords),
 * rect of the 1st lock at ebp-0x94, height of the 1st surface at ebp-0x11c (the row loop's bound). */
#define LOCAL_HEIGHT  (-0x11c)
#define MAX_REPORTS   16

static int g_reports;

static int peek(uint32_t va, void *out, size_t n)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)va, out, n, &got) && got == n;
}

typedef long (__stdcall *SurfFn1)(void *self);                /* IsLost */
typedef long (__stdcall *SurfFn2)(void *self, void *arg);     /* GetSurfaceDesc */

/* Reads slot `off` of the surface's vtable (0 if the surface pointer is not readable). */
static uint32_t slot_fn(uint32_t surf, uint32_t off)
{
    uint32_t vtbl = 0, fn = 0;
    if (!surf || !peek(surf, &vtbl, 4) || !vtbl || !peek(vtbl + off, &fn, 4)) return 0;
    return fn;
}

static void report(const char *which, TfRegs *r, int holder_arg, int rect_off)
{
    uint32_t holder = 0, surf = 0, rc[4] = {0, 0, 0, 0};
    uint32_t desc[27];
    char line[480];
    uint32_t fn_lost, fn_desc, mode_ptr = 0, mode[3] = {0, 0, 0}, cfg_ptr = 0, preset = 0xffffffffu, detail = 0xffffffffu;
    long hr_lost = -1, hr_desc = -1;
    if (g_reports++ >= MAX_REPORTS) return;
    peek(r->ebp + (uint32_t)holder_arg, &holder, 4);
    if (holder) peek(holder, &surf, 4);
    peek(r->ebp + (uint32_t)rect_off, rc, sizeof rc);
    memset(desc, 0, sizeof desc);
    desc[0] = sizeof desc;
    fn_lost = slot_fn(surf, 0x60);
    fn_desc = slot_fn(surf, 0x58);
    if (fn_lost) hr_lost = ((SurfFn1)(uintptr_t)fn_lost)((void *)(uintptr_t)surf);
    if (fn_desc) hr_desc = ((SurfFn2)(uintptr_t)fn_desc)((void *)(uintptr_t)surf, desc);
    /* What the game itself believes: current mode {w, h, bpp} and the graphics preset / detail of its config. */
    if (peek(0x4b9ad0, &mode_ptr, 4) && mode_ptr) peek(mode_ptr, mode, sizeof mode);
    if (peek(0x4b0660, &cfg_ptr, 4) && cfg_ptr) { peek(cfg_ptr + 0x324, &preset, 4); peek(cfg_ptr + 0x328, &detail, 4); }
    snprintf(line, sizeof line,
             "BLIT-GUARD %s Lock failed hr=0x%08lx rect=(%d,%d)-(%d,%d) surface=0x%08x IsLost=0x%08lx "
             "GetSurfaceDesc=0x%08lx -> %ux%u pitch=%u flags=0x%x caps=0x%x bpp=%u | game mode=%ux%ux%u "
             "preset=%u detail=%u\r\n",
             which, (unsigned long)r->eax, (int)rc[0], (int)rc[1], (int)rc[2], (int)rc[3], surf,
             (unsigned long)hr_lost, (unsigned long)hr_desc, desc[3], desc[2], desc[4], desc[1], desc[26], desc[21],
             mode[0], mode[1], mode[2], preset, detail);
    tf_log_str(line);
}

static void bail_out(TfRegs *r)
{
    uint32_t zero = 0;
    /* the row loop leaves when y >= this height; the routine then unlocks both surfaces and returns */
    WriteProcessMemory(GetCurrentProcess(), (LPVOID)(uintptr_t)(r->ebp + (uint32_t)LOCAL_HEIGHT), &zero, 4, NULL);
}

void bg_on_lock_src(TfRegs *r)
{
    if (r->eax == 0) return;
    report("source", r, 0x8, -0x94);
    bail_out(r);
}

void bg_on_lock_dst(TfRegs *r)
{
    if (r->eax == 0) return;
    report("destination", r, 0x10, -0xb0);
    bail_out(r);
}
#else
void bg_on_lock_src(TfRegs *r) { (void)r; }
void bg_on_lock_dst(TfRegs *r) { (void)r; }
#endif

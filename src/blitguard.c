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

typedef long (__stdcall *SurfFn)(void *self, void *arg);

/* Calls IDirectDrawSurface slot `off` (0x58 GetSurfaceDesc, 0x60 IsLost) defensively. */
static long call_slot(uint32_t surf, uint32_t off, void *arg, int *ok)
{
    uint32_t vtbl, fn;
    *ok = 0;
    if (!surf || !peek(surf, &vtbl, 4) || !vtbl || !peek(vtbl + off, &fn, 4) || !fn) return 0;
    *ok = 1;
    return ((SurfFn)(uintptr_t)fn)((void *)(uintptr_t)surf, arg);
}

static void report(const char *which, TfRegs *r, int holder_arg, int rect_off)
{
    uint32_t holder = 0, surf = 0, rc[4] = {0, 0, 0, 0};
    uint32_t desc[27];
    char line[320];
    int ok1, ok2;
    long hr_lost, hr_desc;
    if (g_reports++ >= MAX_REPORTS) return;
    peek(r->ebp + (uint32_t)holder_arg, &holder, 4);
    if (holder) peek(holder, &surf, 4);
    peek(r->ebp + (uint32_t)rect_off, rc, sizeof rc);
    memset(desc, 0, sizeof desc);
    desc[0] = sizeof desc;
    hr_lost = call_slot(surf, 0x60, NULL, &ok1);
    hr_desc = call_slot(surf, 0x58, desc, &ok2);
    snprintf(line, sizeof line,
             "BLIT-GUARD %s Lock failed hr=0x%08lx rect=(%d,%d)-(%d,%d) surface=0x%08x IsLost=%s0x%08lx "
             "GetSurfaceDesc=%s0x%08lx -> %ux%u pitch=%u flags=0x%x caps=0x%x bpp=%u\r\n",
             which, (unsigned long)r->eax, (int)rc[0], (int)rc[1], (int)rc[2], (int)rc[3], surf,
             ok1 ? "" : "n/a ", (unsigned long)hr_lost, ok2 ? "" : "n/a ", (unsigned long)hr_desc,
             desc[3], desc[2], desc[4], desc[1], desc[26], desc[21]);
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

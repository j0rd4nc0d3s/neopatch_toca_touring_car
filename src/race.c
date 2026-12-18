#include "race.h"

/* 0x412ba9 divides 2^32 by the signed Q16.16 step. Even 2 overflows IDIV. */
int32_t race_safe_dt(int32_t dt)
{
    return dt < 3 ? 3 : dt;
}

/* Return addresses of calls passing the track distance from 0x4f2938.
 * Only modify the stack copy, never the source shared across camera changes. */
int32_t race_far(uint32_t ret, int32_t near_z, int32_t far_z)
{
    switch (ret) {
    case 0x42337e: case 0x447fe1: case 0x448318: case 0x448845:
    case 0x44e83c: case 0x45105e: case 0x451bed: case 0x45f286:
        if (near_z == 0x4000 && far_z >= (100 << 16) && far_z <= (250 << 16))
            return far_z * 5 / 2;
    }
    return far_z;
}

void race_count_step(RaceWindow *w, int32_t dt)
{
    w->steps++;
    w->total += dt;
}

/* Reset on a gap between consecutive callbacks, not on the age of the window. */
int race_tick(RaceWindow *w, int64_t now, int64_t hz)
{
    if (!w->last || now < w->last || now - w->last >= hz / 2) {
        *w = (RaceWindow){.start = now, .last = now};
        return 0;
    }
    w->last = now;
    w->frames++;
    return now - w->start >= hz;
}

#ifdef _WIN32
#include <windows.h>
#include <stdio.h>
void tf_log_str(const char *s);

void race_guard_dt(TfRegs *r)
{
    int32_t *dt = (int32_t *)(uintptr_t)0x4ad080;
    (void)r;
    *dt = race_safe_dt(*dt);
}

void race_projection(TfRegs *r)
{
    int32_t *s = (int32_t *)(uintptr_t)r->esp;
    int32_t original = s[4];
    static unsigned samples;
    s[4] = race_far((uint32_t)s[0], s[2], original);
    if (original != s[4] && samples < 8) {
        char line[100];
        samples++;
        snprintf(line, sizeof line, "distance ret=0x%x far_q16=%d -> %d\r\n",
                 (unsigned)s[0], (int)original, (int)s[4]);
        tf_log_str(line);
    }
}

/* Log-only probes. Count calls into the display path separately from dt samples.
 * These are submissions, not proof of distinct images reaching the monitor. */
static RaceWindow window;

/* Common game-state dispatch, including second updates on slow frames. */
void race_update(TfRegs *r)
{
    (void)r;
    race_count_step(&window, *(const int32_t *)(uintptr_t)0x4ad080);
}

void race_present(TfRegs *r)
{
    uint32_t ret = *(const uint32_t *)(uintptr_t)r->esp;
    if (ret == 0x41fa1b || ret == 0x45ff95) window.submits++;
}

void race_sample(TfRegs *r)
{
    static LARGE_INTEGER freq;
    static unsigned lines;
    LARGE_INTEGER now;
    char line[180];
    if (*(const uint32_t *)(uintptr_t)r->esp != 0x44a51b) {
        window = (RaceWindow){0};
        return;
    }
    if (lines >= 120 || !QueryPerformanceCounter(&now)) return;
    if (!freq.QuadPart && !QueryPerformanceFrequency(&freq)) return;
    if (!race_tick(&window, now.QuadPart, freq.QuadPart)) return;
    snprintf(line, sizeof line, "race ms=%lld frames=%u submits=%u steps=%u sum_dt_q16=%lld limit_ticks=%u qpc_hz=%lld\r\n",
             (now.QuadPart - window.start) * 1000 / freq.QuadPart, window.frames, window.submits, window.steps,
             (long long)window.total, (unsigned)*(const uint32_t *)(uintptr_t)0x52ec90, freq.QuadPart);
    tf_log_str(line);
    lines++;
    window = (RaceWindow){.start = now.QuadPart, .last = now.QuadPart};
}
#else
void race_update(TfRegs *r) { (void)r; }
void race_guard_dt(TfRegs *r) { (void)r; }
void race_projection(TfRegs *r) { (void)r; }
void race_present(TfRegs *r) { (void)r; }
void race_sample(TfRegs *r) { (void)r; }
#endif

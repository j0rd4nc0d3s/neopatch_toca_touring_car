#ifndef MUSIC_TRACE_H
#define MUSIC_TRACE_H
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static inline int music_matches(const uintptr_t *slots, const uintptr_t *expected)
{
    for (int i = 0; i < 7; ++i)
        if (!expected[i] || slots[i] != expected[i]) return 0;
    return 1;
}

static inline void music_line(char *line, size_t size, unsigned ms, const char *event,
                              unsigned a, unsigned b, unsigned result)
{
    snprintf(line, size, "music %u %s %u %u -> %u\r\n", ms,event,a,b,result);
}
#endif

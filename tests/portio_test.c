/*
 * portio_test.c - exercises the exact kind of port I/O tourcars.exe does and
 * checks that portio.dll (installed as dinput.dll next to this exe) emulates it.
 *
 * Without the DLL this program dies with 0xC0000096 on the first OUT.
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static int g_fail;
#define CHECK(cond, msg) do { if (cond) printf("  PASS  %s\n", msg); \
    else { printf("  FAIL  %s\n", msg); g_fail++; } } while (0)

static inline void    outb(uint16_t p, uint8_t v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static inline uint8_t inb (uint16_t p) { uint8_t v; __asm__ volatile("inb %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static inline void    outw(uint16_t p, uint16_t v) { __asm__ volatile("outw %0,%1" :: "a"(v), "Nd"(p)); }

int main(int argc, char **argv)
{
    HMODULE h;
    uint8_t rb[6], wb[6] = {10, 20, 30, 40, 50, 60};
    unsigned n, i, polls;
    const uint8_t *s;
    uint8_t *d;
    DWORD t0, t1;

    h = LoadLibraryA("dinput.dll");
    printf("portio_test: dinput.dll (proxy) %s\n", h ? "loaded" : "NOT loaded");
    if (!h) return 2;

    printf("[1] DAC write/read round trip (same sequence as the game's palette code)\n");
    outb(0x3C8, 7);                               /* write index */
    outb(0x3C9, 1); outb(0x3C9, 2); outb(0x3C9, 3);
    outb(0x3C9, 4); outb(0x3C9, 5); outb(0x3C9, 6);
    outb(0x3C7, 7);                               /* read index (this is the crash site, rva 0x9ea9e) */
    CHECK(inb(0x3C9) == 1 && inb(0x3C9) == 2 && inb(0x3C9) == 3, "entry 7 = 1,2,3");
    CHECK(inb(0x3C9) == 4 && inb(0x3C9) == 5 && inb(0x3C9) == 6, "entry 8 = 4,5,6 (auto-increment)");

    printf("[2] REP OUTSB / REP INSB on 0x3C9 (bulk palette upload/download)\n");
    outb(0x3C8, 100);
    s = wb; n = 6;
    __asm__ volatile("cld; rep outsb" : "+S"(s), "+c"(n) : "d"((uint16_t)0x3C9) : "memory");
    CHECK(n == 0 && s == wb + 6, "rep outsb consumed 6 bytes");
    outb(0x3C7, 100);
    d = rb; n = 6;
    __asm__ volatile("cld; rep insb" : "+D"(d), "+c"(n) : "d"((uint16_t)0x3C9) : "memory");
    CHECK(memcmp(rb, wb, 6) == 0, "rep insb read back 10,20,30,40,50,60");

    printf("[3] 16-bit OUT (index+data in one word access)\n");
    outw(0x3C8, 0x2A09);                          /* low=index 9 @0x3C8, high=0x2A @0x3C9 */
    outb(0x3C9, 0x15); outb(0x3C9, 0x3F);
    outb(0x3C7, 9);
    CHECK(inb(0x3C9) == 0x2A && inb(0x3C9) == 0x15 && inb(0x3C9) == 0x3F, "word write behaves as two byte writes");

    printf("[4] Vertical retrace polling on 0x3DA must terminate and look like ~60 Hz\n");
    t0 = GetTickCount();
    for (i = 0; i < 10; i++) {
        polls = 0;
        while ((inb(0x3DA) & 8) && polls++ < 2000000) ;      /* wait for retrace to end   */
        polls = 0;
        while (!(inb(0x3DA) & 8) && polls++ < 2000000) ;     /* wait for next retrace     */
        if (polls >= 2000000) { printf("  FAIL  retrace never arrived\n"); g_fail++; break; }
    }
    t1 = GetTickCount();
    printf("  10 frames took %lu ms (expect ~167)\n", (unsigned long)(t1 - t0));
    CHECK(t1 - t0 >= 100 && t1 - t0 <= 400, "frame timing plausible");

    {
        int plain = (argc > 1 && strcmp(argv[1], "--plain") == 0);
        HANDLE f, lg;
        DWORD e, got = 0;
        char buf[4096] = {0};
        printf("[5] Options from toca_fix.ini (%s)\n", plain ? "no ini: everything off" : "Log=1, DisclessMode=1");
        f = CreateFileA("definitely_missing_file.xyz", GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
        e = GetLastError();
        CHECK(f == INVALID_HANDLE_VALUE && e == ERROR_FILE_NOT_FOUND, "CreateFileA still fails normally with err 2");
        CHECK(GetDriveTypeA("C:\\") == DRIVE_FIXED, "GetDriveTypeA(C:\\) is untouched (DRIVE_FIXED)");
        if (!plain) CHECK(GetDriveTypeA(".:\\") == DRIVE_CDROM, "DisclessMode on: \".:\\\" is reported as CD-ROM");
        lg = CreateFileA("toca_files.log", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (lg != INVALID_HANDLE_VALUE) { ReadFile(lg, buf, sizeof buf - 1, &got, NULL); CloseHandle(lg); }
        if (plain) {
            CHECK(GetDriveTypeA(".:\\") != DRIVE_CDROM, "DisclessMode off: \".:\\\" is NOT reported as CD-ROM");
            CHECK(lg == INVALID_HANDLE_VALUE, "Log off: toca_files.log is not created");
        } else {
            CHECK(strstr(buf, "FAIL CreateFileA") && strstr(buf, "definitely_missing_file.xyz"), "Log on: failed open recorded");
            CHECK(strstr(buf, "GetDriveTypeA") && strstr(buf, "emulated"), "Log on: emulated drive query recorded");
        }
    }

    printf("\nRESULT: %s (%d failures)\n", g_fail ? "FAIL" : "ALL PASS", g_fail);
    return g_fail ? 1 : 0;
}

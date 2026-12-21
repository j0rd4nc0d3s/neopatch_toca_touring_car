/*
 * portio.c - user-mode x86 port I/O emulation for
 *            TOCA Touring Car Championship (Codemasters, 1997, PC).
 *
 * WHY
 *   tourcars.exe programs the VGA DAC palette (ports 0x3C7/0x3C8/0x3C9) and
 *   polls the VGA status register (0x3DA) with raw IN/OUT instructions.
 *   Windows 9x allowed that from ring 3; Windows NT/10/11 raises
 *   STATUS_PRIVILEGED_INSTRUCTION (0xC0000096) and the process dies.
 *   No DirectDraw wrapper (dgVoodoo, DDrawCompat) can help because the code
 *   runs before / independently of DirectDraw.
 *
 * HOW
 *   This DLL is dropped next to tourcars.exe as "dinput.dll" (the game
 *   imports DirectInputCreateA statically and Windows searches the
 *   application directory first). It installs a vectored exception handler
 *   that catches the privileged instruction, emulates it against a small
 *   VGA DAC / status-register model, advances EIP and resumes.
 *   DirectInputCreateA is forwarded to the real system dinput.dll.
 *
 * LOGGING
 *   toca_portio.log          one line per *new* (eip, port, direction, size)
 *   toca_portio_summary.log  all unique accesses with hit counts (rewritten ~1/s)
 *   Both are written next to tourcars.exe.
 *
 * Build: see build.sh   (i686-w64-mingw32-gcc, 32-bit)
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "patchtab.h"
#include "race.h"
#include "sha256.h"
#include "xidi.h"
#include "xidi_policy.h"

#define LOG_NAME      "toca_portio.log"
#define SUMMARY_NAME  "toca_portio_summary.log"
#define MAX_KEYS      1024

/* Fake vertical retrace: 60 Hz, ~1.2 ms retrace pulse. */
#define VRET_PERIOD_US 16667ULL
#define VRET_PULSE_US  1200ULL

typedef struct {
    uint32_t eip;
    uint16_t port;
    uint8_t  is_out;
    uint8_t  size;
    uint32_t count;
    uint32_t first_val;
    uint32_t last_val;
} Key;

static Key              g_keys[MAX_KEYS];
static int              g_nkeys;
static CRITICAL_SECTION g_cs;
static HANDLE           g_log = INVALID_HANDLE_VALUE;
static char             g_dir[MAX_PATH];
static uint32_t         g_imgbase;
static LARGE_INTEGER    g_qpf, g_t0;
static DWORD            g_last_summary;

/* ---- VGA DAC shadow state ---------------------------------------------- */
static uint8_t g_pal[256][3];
static int     g_wr_idx, g_wr_comp, g_rd_idx, g_rd_comp;

/* ---- logging ------------------------------------------------------------ */
static void logf_(const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    DWORD n, w;
    if (g_log == INVALID_HANDLE_VALUE) return;
    va_start(ap, fmt);
    n = (DWORD)vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    if (n > sizeof buf - 1) n = sizeof buf - 1;
    WriteFile(g_log, buf, n, &w, NULL);
}

/* Used by hooks in other files. */
void tf_log_str(const char *s) { logf_("%s", s); }

/* Options from toca_fix.ini (next to the exe). All default to 0 = off. */
static int g_opt_log;       /* Log=1          : write toca_portio*.log and toca_files.log      */
static int g_opt_discless;  /* DisclessMode=1 : answer "CD-ROM" for the ".:\" pseudo drive    */

static void write_summary(void)
{
    char path[MAX_PATH + 32];
    HANDLE h;
    char buf[256];
    DWORD w;
    int i;
    if (!g_opt_log) return;
    snprintf(path, sizeof path, "%s\\" SUMMARY_NAME, g_dir);
    h = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (h == INVALID_HANDLE_VALUE) return;
    for (i = 0; i < g_nkeys; i++) {
        const Key *k = &g_keys[i];
        int n = snprintf(buf, sizeof buf,
            "rva=0x%06x  %-3s port=0x%03x size=%u  count=%u  first=0x%x last=0x%x\r\n",
            (unsigned)(k->eip - g_imgbase), k->is_out ? "OUT" : "IN", k->port,
            k->size, k->count, k->first_val, k->last_val);
        WriteFile(h, buf, (DWORD)n, &w, NULL);
    }
    CloseHandle(h);
}

static void account(uint32_t eip, uint16_t port, int is_out, int size,
                    uint32_t val, uint32_t times)
{
    int i;
    for (i = 0; i < g_nkeys; i++) {
        Key *k = &g_keys[i];
        if (k->eip == eip && k->port == port && k->is_out == is_out && k->size == size) {
            k->count += times;
            k->last_val = val;
            return;
        }
    }
    if (g_nkeys < MAX_KEYS) {
        Key *k = &g_keys[g_nkeys++];
        k->eip = eip; k->port = port; k->is_out = (uint8_t)is_out; k->size = (uint8_t)size;
        k->count = times; k->first_val = k->last_val = val;
        logf_("NEW rva=0x%06x %-3s port=0x%03x size=%d val=0x%x (t+%lums)\r\n",
              (unsigned)(eip - g_imgbase), is_out ? "OUT" : "IN", port, size, val,
              (unsigned long)GetTickCount());
    }
}

/* ---- device model ------------------------------------------------------- */
static uint8_t vretrace_status(void)
{
    LARGE_INTEGER now;
    uint64_t us, ph;
    QueryPerformanceCounter(&now);
    us = (uint64_t)(now.QuadPart - g_t0.QuadPart) * 1000000ULL / (uint64_t)g_qpf.QuadPart;
    ph = us % VRET_PERIOD_US;
    return (ph < VRET_PULSE_US) ? 0x09 : 0x00;   /* bit3 = vretrace, bit0 = blanking */
}

static uint8_t port_in8(uint16_t port)
{
    switch (port) {
    case 0x3DA:
    case 0x3BA: return vretrace_status();
    case 0x3C7: return 0x03;                      /* DAC state: read mode */
    case 0x3C8: return (uint8_t)g_wr_idx;
    case 0x3C9: {
        uint8_t v = g_pal[g_rd_idx][g_rd_comp];
        if (++g_rd_comp == 3) { g_rd_comp = 0; g_rd_idx = (g_rd_idx + 1) & 255; }
        return v;
    }
    default:    return 0;
    }
}

static void port_out8(uint16_t port, uint8_t v)
{
    switch (port) {
    case 0x3C7: g_rd_idx = v; g_rd_comp = 0; break;
    case 0x3C8: g_wr_idx = v; g_wr_comp = 0; break;
    case 0x3C9:
        g_pal[g_wr_idx][g_wr_comp] = v & 0x3F;
        if (++g_wr_comp == 3) { g_wr_comp = 0; g_wr_idx = (g_wr_idx + 1) & 255; }
        break;
    default: break;                               /* everything else: ignored */
    }
}

/* 16/32-bit port accesses behave as consecutive byte accesses on VGA. */
static uint32_t port_in(uint16_t port, int size)
{
    uint32_t v = 0; int i;
    for (i = 0; i < size; i++) v |= (uint32_t)port_in8((uint16_t)(port + i)) << (8 * i);
    return v;
}
static void port_out(uint16_t port, uint32_t v, int size)
{
    int i;
    for (i = 0; i < size; i++) port_out8((uint16_t)(port + i), (uint8_t)(v >> (8 * i)));
}

static void set_acc(CONTEXT *c, int size, uint32_t v)
{
    if (size == 1)      c->Eax = (c->Eax & ~0xFFu)   | (v & 0xFFu);
    else if (size == 2) c->Eax = (c->Eax & ~0xFFFFu) | (v & 0xFFFFu);
    else                c->Eax = v;
}
static uint32_t get_acc(const CONTEXT *c, int size)
{
    if (size == 1) return c->Eax & 0xFFu;
    if (size == 2) return c->Eax & 0xFFFFu;
    return c->Eax;
}

/* ---- instruction decode / emulate -------------------------------------- */
/* Returns 1 if handled (EIP advanced), 0 if not an instruction we know. */
static int emulate(CONTEXT *c)
{
    const uint8_t *ip = (const uint8_t *)c->Eip;
    int len = 0, opsz = 4, rep = 0, df = (c->EFlags >> 10) & 1;
    uint8_t op;
    uint16_t port;
    int size;
    uint32_t v;

    for (;;) {                                    /* prefixes */
        uint8_t b = ip[len];
        if (b == 0x66)                { opsz = 2; len++; }
        else if (b == 0xF3 || b == 0xF2) { rep = 1; len++; }
        else if (b == 0x67 || b == 0x2E || b == 0x36 || b == 0x3E ||
                 b == 0x26 || b == 0x64 || b == 0x65) { len++; }
        else break;
        if (len > 4) return 0;
    }
    op = ip[len++];

    switch (op) {
    case 0xE4: case 0xE5:                         /* IN  AL/eAX, imm8 */
        port = ip[len++]; size = (op == 0xE4) ? 1 : opsz;
        v = port_in(port, size); set_acc(c, size, v);
        account(c->Eip, port, 0, size, v, 1);
        break;
    case 0xE6: case 0xE7:                         /* OUT imm8, AL/eAX */
        port = ip[len++]; size = (op == 0xE6) ? 1 : opsz;
        v = get_acc(c, size); port_out(port, v, size);
        account(c->Eip, port, 1, size, v, 1);
        break;
    case 0xEC: case 0xED:                         /* IN  AL/eAX, DX */
        port = (uint16_t)c->Edx; size = (op == 0xEC) ? 1 : opsz;
        v = port_in(port, size); set_acc(c, size, v);
        account(c->Eip, port, 0, size, v, 1);
        break;
    case 0xEE: case 0xEF:                         /* OUT DX, AL/eAX */
        port = (uint16_t)c->Edx; size = (op == 0xEE) ? 1 : opsz;
        v = get_acc(c, size); port_out(port, v, size);
        account(c->Eip, port, 1, size, v, 1);
        break;
    case 0x6C: case 0x6D: {                       /* [REP] INS */
        uint32_t n = rep ? c->Ecx : 1, i;
        port = (uint16_t)c->Edx; size = (op == 0x6C) ? 1 : opsz;
        v = 0;
        for (i = 0; i < n; i++) {
            v = port_in(port, size);
            memcpy((void *)c->Edi, &v, (size_t)size);
            c->Edi += df ? (uint32_t)-size : (uint32_t)size;
        }
        if (rep) c->Ecx = 0;
        if (n) account(c->Eip, port, 0, size, v, n);
        break; }
    case 0x6E: case 0x6F: {                       /* [REP] OUTS */
        uint32_t n = rep ? c->Ecx : 1, i;
        port = (uint16_t)c->Edx; size = (op == 0x6E) ? 1 : opsz;
        v = 0;
        for (i = 0; i < n; i++) {
            v = 0;
            memcpy(&v, (const void *)c->Esi, (size_t)size);
            port_out(port, v, size);
            c->Esi += df ? (uint32_t)-size : (uint32_t)size;
        }
        if (rep) c->Ecx = 0;
        if (n) account(c->Eip, port, 1, size, v, n);
        break; }
    case 0xFA: case 0xFB: case 0xF4:              /* CLI / STI / HLT: no-op */
        account(c->Eip, (uint16_t)(0xF000 | op), 1, 1, 0, 1);
        break;
    default:
        return 0;
    }
    c->Eip += (uint32_t)len;
    return 1;
}

static LONG CALLBACK veh(PEXCEPTION_POINTERS ep)
{
    int ok;
    DWORD now;
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_PRIV_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;

    EnterCriticalSection(&g_cs);
    ok = emulate(ep->ContextRecord);
    if (!ok) {
        const uint8_t *p = (const uint8_t *)ep->ContextRecord->Eip;
        logf_("UNHANDLED privileged instruction at rva=0x%06x bytes: %02x %02x %02x %02x %02x %02x\r\n",
              (unsigned)(ep->ContextRecord->Eip - g_imgbase),
              p[0], p[1], p[2], p[3], p[4], p[5]);
        write_summary();
    } else {
        now = GetTickCount();
        if (now - g_last_summary > 1000) { g_last_summary = now; write_summary(); }
    }
    LeaveCriticalSection(&g_cs);
    return ok ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

/* ---- file / drive diagnostics (LOG ONLY, behaviour is not changed) -------- */
/* IAT hooks on the main module for CreateFileA, OpenFile, GetDriveTypeA,
 * LoadLibraryA and WinExec. Every distinct (api, ok/fail, argument) is logged
 * once to toca_files.log so we can see what the game looks for and fails to find. */
#define MAX_SEEN 2048
typedef HANDLE (WINAPI *PFN_CreateFileA)(LPCSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
typedef HFILE  (WINAPI *PFN_OpenFile)(LPCSTR, LPOFSTRUCT, UINT);
typedef UINT   (WINAPI *PFN_GetDriveTypeA)(LPCSTR);
typedef HMODULE(WINAPI *PFN_LoadLibraryA)(LPCSTR);
typedef UINT   (WINAPI *PFN_WinExec)(LPCSTR, UINT);

static PFN_CreateFileA   real_CreateFileA;
static PFN_OpenFile      real_OpenFile;
static PFN_GetDriveTypeA real_GetDriveTypeA;
static PFN_LoadLibraryA  real_LoadLibraryA;
static PFN_WinExec       real_WinExec;

static HANDLE g_flog = INVALID_HANDLE_VALUE;
static char   g_seen[MAX_SEEN][160];
static int    g_nseen;

static void note(const char *api, int ok, DWORD err, const char *arg, const char *extra)
{
    char key[160], line[400], es[32] = "";
    DWORD w;
    int i, n;
    if (g_flog == INVALID_HANDLE_VALUE || !arg) return;
    if (!ok) snprintf(es, sizeof es, "  err=%lu", (unsigned long)err);
    snprintf(key, sizeof key, "%s|%d|%s", api, ok, arg);
    EnterCriticalSection(&g_cs);
    for (i = 0; i < g_nseen; i++)
        if (_stricmp(g_seen[i], key) == 0) { LeaveCriticalSection(&g_cs); return; }
    if (g_nseen < MAX_SEEN) strcpy(g_seen[g_nseen++], key);
    n = snprintf(line, sizeof line, "%-4s %-13s %s%s  (t+%lums)\r\n",
                 ok ? "OK" : "FAIL", api, arg, es, (unsigned long)GetTickCount());
    (void)extra;
    if (n > 0) WriteFile(g_flog, line, (DWORD)(n > (int)sizeof line ? (int)sizeof line : n), &w, NULL);
    LeaveCriticalSection(&g_cs);
}

static HANDLE WINAPI hk_CreateFileA(LPCSTR n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa,
                                    DWORD d, DWORD f, HANDLE t)
{
    HANDLE h = real_CreateFileA(n, a, s, sa, d, f, t);
    DWORD err = GetLastError();
    note("CreateFileA", h != INVALID_HANDLE_VALUE, err, n, NULL);
    SetLastError(err);
    return h;
}
static HFILE WINAPI hk_OpenFile(LPCSTR n, LPOFSTRUCT of, UINT style)
{
    HFILE r = real_OpenFile(n, of, style);
    DWORD err = GetLastError();
    note("OpenFile", r != HFILE_ERROR, err, n, NULL);
    SetLastError(err);
    return r;
}
static UINT WINAPI hk_GetDriveTypeA(LPCSTR n)
{
    static const char *names[] = {"UNKNOWN", "NO_ROOT_DIR", "REMOVABLE", "FIXED",
                                  "REMOTE", "CDROM", "RAMDISK"};
    UINT r = real_GetDriveTypeA(n);
    char a[160];
    /* Disc-less mode: the game builds "<first char of CD path>:\" and requires
     * DRIVE_CDROM. The launcher passes ".\." as the CD path, so the root is ".:\".
     * That is not a real drive, so answer CD-ROM for it. Real drive letters are untouched. */
    if (g_opt_discless && n && n[0] == '.' && n[1] == ':') {
        snprintf(a, sizeof a, "\"%s\" -> %u (CDROM, emulated; real=%u)", n, DRIVE_CDROM, r);
        note("GetDriveTypeA", 1, 0, a, NULL);
        return DRIVE_CDROM;
    }
    snprintf(a, sizeof a, "\"%s\" -> %u (%s)", n ? n : "(null)", r, r < 7 ? names[r] : "?");
    note("GetDriveTypeA", 1, 0, a, NULL);
    return r;
}
static HMODULE WINAPI hk_LoadLibraryA(LPCSTR n)
{
    HMODULE h = real_LoadLibraryA(n);
    DWORD err = GetLastError();
    note("LoadLibraryA", h != NULL, err, n, NULL);
    SetLastError(err);
    return h;
}
static UINT WINAPI hk_WinExec(LPCSTR n, UINT show)
{
    note("WinExec", 1, 0, n, NULL);
    return real_WinExec(n, show);
}

static void hook_iat(const char *dll, const char *func, void *hook, void **orig)
{
    BYTE *base = (BYTE *)GetModuleHandleA(NULL);
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d;
    if (!dd.VirtualAddress) return;
    for (d = (IMAGE_IMPORT_DESCRIPTOR *)(base + dd.VirtualAddress); d->Name; d++) {
        IMAGE_THUNK_DATA *oft, *ft;
        if (_stricmp((const char *)(base + d->Name), dll) != 0) continue;
        oft = (IMAGE_THUNK_DATA *)(base + (d->OriginalFirstThunk ? d->OriginalFirstThunk : d->FirstThunk));
        ft  = (IMAGE_THUNK_DATA *)(base + d->FirstThunk);
        for (; oft->u1.AddressOfData; oft++, ft++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            DWORD old;
            if (oft->u1.Ordinal & IMAGE_ORDINAL_FLAG32) continue;
            ibn = (IMAGE_IMPORT_BY_NAME *)(base + oft->u1.AddressOfData);
            if (strcmp((const char *)ibn->Name, func) != 0) continue;
            if (VirtualProtect(&ft->u1.Function, sizeof(DWORD), PAGE_READWRITE, &old)) {
                *orig = (void *)(uintptr_t)ft->u1.Function;
                ft->u1.Function = (DWORD)(uintptr_t)hook;
                VirtualProtect(&ft->u1.Function, sizeof(DWORD), old, &old);
            }
            return;
        }
    }
}

/* ---- in-memory patches (see patchtab.h / patches_1_1a.c) ---------------- */
static const uint8_t *mem_at(uint32_t va) { return (const uint8_t *)(uintptr_t)va; }

/* Hook stubs live in one page that is never writable and executable at the same time:
 * it is filled while PAGE_READWRITE (before the game runs) and then switched to PAGE_EXECUTE_READ. */
static uint8_t *g_stub_page;
static size_t   g_stub_used;
#define STUB_PAGE_SIZE 4096
#define MAX_PATCHES    64

static uint8_t *stub_alloc(size_t n)
{
    uint8_t *r;
    if (!g_stub_page) {
        g_stub_page = (uint8_t *)VirtualAlloc(NULL, STUB_PAGE_SIZE, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        if (!g_stub_page) return NULL;
    }
    if (g_stub_used + n > STUB_PAGE_SIZE) return NULL;
    r = g_stub_page + g_stub_used;
    g_stub_used += (n + 15) & ~(size_t)15;
    return r;
}

static int stub_seal(void)
{
    DWORD old;
    if (!VirtualProtect(g_stub_page, STUB_PAGE_SIZE, PAGE_EXECUTE_READ, &old)) return 0;
    FlushInstructionCache(GetCurrentProcess(), g_stub_page, STUB_PAGE_SIZE);
    return 1;
}

/* Hash the exe, find its build in the table and apply every patch whose toca_fix.ini key is on and whose
 * expected bytes are really there. Unknown build, unreadable exe or differing bytes: nothing is touched. */
static void apply_patches(const char *exe_path, const char *ini_path)
{
    HANDLE f;
    DWORD size, got = 0;
    uint8_t *buf, digest[32];
    char hex[65];
    const TfBuild *b;
    size_t i, j;
    char xidi_value[8];
    GetPrivateProfileStringA("toca-fix","Xidi","0",xidi_value,sizeof xidi_value,ini_path);
    int use_xidi=xidi_enabled(xidi_value);
    int any = use_xidi;
    int on[MAX_PATCHES];
    TfDecision d[MAX_PATCHES];
    uint8_t *stubs[MAX_PATCHES];

    /* Do not read and hash a 790 KB exe under the loader lock if no patch is switched on. */
    for (i = 0; i < tf_nbuilds && !any; i++)
        for (j = 0; j < tf_builds[i].npatches; j++)
            if (GetPrivateProfileIntA("toca-fix", tf_builds[i].patches[j].ini_key, 0, ini_path) != 0) { any = 1; break; }
#ifdef MUSIC_LOCAL
    int music_enabled = GetPrivateProfileIntA("toca-fix", "Music", 0, ini_path) == 1;
    if (music_enabled) any = 1;
#elif defined(MUSIC_TRACE)
    if (g_opt_log) any = 1;
#endif
    if (!any) {
        logf_("patches: none switched on in toca_fix.ini, exe not read\r\n");
        return;
    }

    f = CreateFileA(exe_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        logf_("patches: cannot open exe (error %lu), nothing patched\r\n", GetLastError());
        return;
    }
    size = GetFileSize(f, NULL);
    buf = (size != INVALID_FILE_SIZE && size) ? (uint8_t *)HeapAlloc(GetProcessHeap(), 0, size) : NULL;
    if (!buf || !ReadFile(f, buf, size, &got, NULL) || got != size) {
        logf_("patches: cannot read exe (size=%lu read=%lu error=%lu), nothing patched\r\n", size, got, GetLastError());
        if (buf) HeapFree(GetProcessHeap(), 0, buf);
        CloseHandle(f);
        return;
    }
    CloseHandle(f);
    tf_sha256(buf, size, digest);
    HeapFree(GetProcessHeap(), 0, buf);
    tf_hex(digest, hex);

    b = tf_find_build(hex);
    if (!b) {
        logf_("patches: unknown build sha256=%s size=%lu, nothing patched\r\n", hex, size);
        return;
    }
    logf_("patches: %s\r\n", b->label);
#if defined(MUSIC_TRACE) || defined(MUSIC_LOCAL)
#ifdef MUSIC_LOCAL
    if (music_enabled) {
#else
    if (g_opt_log) {
#endif
        extern void music_trace_install(void);
        music_trace_install();
    }
#endif
    if (use_xidi && size==790016 &&
        !strcmp(hex,"8ce25f70a2cb7b24be7235ffd61ed5e1b2306fb6700cec9c9c4691948b1edfba"))
        xidi_install(g_opt_log);
    if (b->npatches > MAX_PATCHES) {
        logf_("patches: table too large (%u), nothing patched\r\n", (unsigned)b->npatches);
        return;
    }
    /* Phase 1: decide everything on untouched memory. */
    for (i = 0; i < b->npatches; i++)
        on[i] = GetPrivateProfileIntA("toca-fix", b->patches[i].ini_key, 0, ini_path) != 0;
    tf_plan(b, on, mem_at, d);
    for (i = 0; i < b->npatches; i++)
        if (d[i] == TF_DO_SKIP_BYTES && b->patches[i].group)
            logf_("group %s: SKIPPED (bytes differ in %s at 0x%06x)\r\n",
                  b->patches[i].group, b->patches[i].name, (unsigned)b->patches[i].va);
    /* Phase 2: every site must be writable; a failure cancels its whole group. */
    for (i = 0; i < b->npatches; i++) {
        const TfPatch *p = &b->patches[i];
        DWORD old;
        if (d[i] != TF_DO_APPLY) continue;
        if (!VirtualProtect((void *)(uintptr_t)p->va, p->len, PAGE_EXECUTE_READWRITE, &old)) {
            logf_("patch %s: VirtualProtect failed (error %lu)\r\n", p->name, GetLastError());
            if (p->group) tf_fail_group(b, d, p->group); else d[i] = TF_DO_SKIP_GROUP;
            continue;
        }
        VirtualProtect((void *)(uintptr_t)p->va, p->len, old, &old);
    }
    /* Phase 3: build every stub in the read-write page, then make it read-execute. */
    for (i = 0; i < b->npatches; i++) {
        const TfPatch *p = &b->patches[i];
        stubs[i] = NULL;
        if (d[i] != TF_DO_APPLY || !p->hook) continue;
        stubs[i] = stub_alloc((size_t)p->len + 18);
        if (!stubs[i]) {
            logf_("patch %s: no stub memory\r\n", p->name);
            if (p->group) tf_fail_group(b, d, p->group); else d[i] = TF_DO_SKIP_GROUP;
            continue;
        }
        tf_build_stub(stubs[i], (uint32_t)(uintptr_t)stubs[i], p->va, p->repl ? p->repl : p->expect, p->len,
                      (uint32_t)(uintptr_t)p->hook);
    }
    if (g_stub_page && !stub_seal()) {
        logf_("patches: cannot make the hook stubs executable (error %lu)\r\n", GetLastError());
        for (i = 0; i < b->npatches; i++)
            if (b->patches[i].hook && d[i] == TF_DO_APPLY) {
                if (b->patches[i].group) tf_fail_group(b, d, b->patches[i].group); else d[i] = TF_DO_SKIP_GROUP;
            }
    }
    /* Phase 4: write the sites. */
    for (i = 0; i < b->npatches; i++) {
        const TfPatch *p = &b->patches[i];
        void *at = (void *)(uintptr_t)p->va;
        DWORD old;
        char off_msg[64];
        static const char *const why[] = {"off", "applied", "SKIPPED (bytes differ)",
                                          "SKIPPED (another patch of its group cannot be applied)"};
        if (d[i] == TF_DO_APPLY && VirtualProtect(at, p->len, PAGE_EXECUTE_READWRITE, &old)) {
            if (p->hook) {
                tf_encode_jmp((uint8_t *)at, p->va, (uint32_t)(uintptr_t)stubs[i]);
                memset((uint8_t *)at + 5, 0x90, p->len - 5u);
            } else {
                memcpy(at, p->repl, p->len);
            }
            VirtualProtect(at, p->len, old, &old);
            FlushInstructionCache(GetCurrentProcess(), at, p->len);
        }
        snprintf(off_msg, sizeof off_msg, "off (%s=0 or missing in toca_fix.ini)", p->ini_key);
        logf_("patch %s: %s\r\n", p->name,
              d[i] == TF_DO_APPLY && p->hook ? "hooked" : d[i] == TF_DO_OFF ? off_msg : why[d[i]]);
    }
}

/* ---- DirectInputCreateA forwarder -------------------------------------- */
typedef HRESULT (WINAPI *PFN_DICREATEA)(HINSTANCE, DWORD, LPVOID *, LPVOID);

__declspec(dllexport) HRESULT WINAPI
DirectInputCreateA(HINSTANCE hinst, DWORD version, LPVOID *out, LPVOID outer)
{
    static PFN_DICREATEA real;
    TfCreate create=xidi_create();
    if (create) {
        HRESULT hr=create(hinst,version,out,outer);
        logf_("Xidi: DirectInputCreateA version=%lx hr=%08lx\r\n",version,(DWORD)hr);
        return hr;
    }
    if (!real) {
        char p[MAX_PATH + 16];
        HMODULE h;
        GetSystemDirectoryA(p, MAX_PATH);         /* SysWOW64 in a 32-bit process */
        strcat(p, "\\dinput.dll");
        h = LoadLibraryA(p);
        if (h) {
            FARPROC proc = GetProcAddress(h, "DirectInputCreateA");
            memcpy(&real, &proc, sizeof real);
        }
        EnterCriticalSection(&g_cs);
        logf_("DirectInputCreateA -> %s (%s)\r\n", p, real ? "ok" : "FAILED");
        LeaveCriticalSection(&g_cs);
    }
    if (!real) return E_FAIL;
    return real(hinst, version, out, outer);
}

/* ---- fatal-exception log -------------------------------------------------- */
/* If the game dies with an unhandled exception, write where (module + offset), the registers and whether the
 * address is inside our hook stubs, so a crash can be told apart from the game simply exiting. */
/* Reads n bytes of our own process without faulting (a failed read just returns 0). */
static int peek(uint32_t va, void *out, size_t n)
{
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (LPCVOID)(uintptr_t)va, out, n, &got) && got == n;
}

/* Walks the ebp chain (the game is compiled with frame pointers) and dumps the frame at the crash, so the
 * arguments and locals of the faulting function can be read from the log. */
static void crash_frames(uint32_t ebp)
{
    uint32_t i, frame = ebp;
    uint32_t w[8];
    logf_("  call chain (return addresses):");
    for (i = 0; i < 10 && frame; i++) {
        uint32_t pair[2];
        if (!peek(frame, pair, sizeof pair)) break;
        logf_(" %08x", pair[1]);
        if (pair[0] <= frame) break;
        frame = pair[0];
    }
    logf_("\r\n  frame dump (ebp-0x130 .. ebp+0x30):\r\n");
    for (i = 0; i < (0x130 + 0x30) / 4; i += 8) {
        uint32_t at = ebp - 0x130 + i * 4;
        if (!peek(at, w, sizeof w)) break;
        logf_("    ebp%+05d: %08x %08x %08x %08x %08x %08x %08x %08x\r\n", (int)(at - ebp),
              w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7]);
    }
}

static LONG WINAPI crash_filter(EXCEPTION_POINTERS *ep)
{
    const CONTEXT *c = ep->ContextRecord;
    uint32_t eip = (uint32_t)c->Eip;
    HMODULE m = NULL;
    char name[MAX_PATH] = "?";
    uint32_t base = 0;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           (LPCSTR)(uintptr_t)eip, &m) && m) {
        const char *sl;
        GetModuleFileNameA(m, name, MAX_PATH);
        sl = strrchr(name, '\\');
        if (sl) memmove(name, sl + 1, strlen(sl));
        base = (uint32_t)(uintptr_t)m;
    }
    logf_("CRASH code=0x%08lx at 0x%08x (%s+0x%x)%s\r\n", ep->ExceptionRecord->ExceptionCode, eip, name,
          eip - base, (g_stub_page && eip >= (uint32_t)(uintptr_t)g_stub_page &&
                       eip < (uint32_t)(uintptr_t)g_stub_page + STUB_PAGE_SIZE) ? "  [inside a hook stub]" : "");
    if (ep->ExceptionRecord->NumberParameters >= 2 &&
        (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION))
        logf_("  access violation: %s address 0x%08lx\r\n",
              ep->ExceptionRecord->ExceptionInformation[0] ? "write" : "read",
              (unsigned long)ep->ExceptionRecord->ExceptionInformation[1]);
    logf_("  eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx\r\n",
          c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp);
    crash_frames((uint32_t)c->Ebp);
    return EXCEPTION_CONTINUE_SEARCH;   /* let Windows handle it as before */
}

/* ---- DLL entry ---------------------------------------------------------- */
BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    if (reason == DLL_PROCESS_ATTACH) {
        char exe[MAX_PATH], path[MAX_PATH + 32], ini[MAX_PATH + 32], *slash;
        DisableThreadLibraryCalls(inst);
        InitializeCriticalSection(&g_cs);
        QueryPerformanceFrequency(&g_qpf);
        QueryPerformanceCounter(&g_t0);
        g_imgbase = (uint32_t)(uintptr_t)GetModuleHandleA(NULL);
        GetModuleFileNameA(NULL, exe, MAX_PATH);
        strcpy(g_dir, exe);
        slash = strrchr(g_dir, '\\');
        if (slash) *slash = 0;
        snprintf(ini, sizeof ini, "%s\\toca_fix.ini", g_dir);
        g_opt_log      = GetPrivateProfileIntA("toca-fix", "Log", 0, ini) != 0;
        g_opt_discless = GetPrivateProfileIntA("toca-fix", "DisclessMode", 0, ini) != 0;

        if (g_opt_log) {
            snprintf(path, sizeof path, "%s\\" LOG_NAME, g_dir);
            g_log = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
            snprintf(path, sizeof path, "%s\\toca_files.log", g_dir);
            g_flog = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL,
                                 CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        }
        logf_("toca-fix portio.dll loaded (log=%d discless=%d)\r\n  exe: %s\r\n  imagebase: 0x%08x\r\n  cmdline: %s\r\n",
              g_opt_log, g_opt_discless, exe, g_imgbase, GetCommandLineA());
        AddVectoredExceptionHandler(1, veh);
        SetUnhandledExceptionFilter(crash_filter);
        race_set_distance(GetPrivateProfileIntA("toca-fix", "DrawDistance", 0, ini));
        apply_patches(exe, ini);

        /* The file/drive hooks are only needed for logging or disc-less mode. */
        if (g_opt_log || g_opt_discless) {
            hook_iat("KERNEL32.dll", "CreateFileA",   (void *)hk_CreateFileA,   (void **)&real_CreateFileA);
            hook_iat("KERNEL32.dll", "OpenFile",      (void *)hk_OpenFile,      (void **)&real_OpenFile);
            hook_iat("KERNEL32.dll", "GetDriveTypeA", (void *)hk_GetDriveTypeA, (void **)&real_GetDriveTypeA);
            hook_iat("KERNEL32.dll", "LoadLibraryA",  (void *)hk_LoadLibraryA,  (void **)&real_LoadLibraryA);
            hook_iat("KERNEL32.dll", "WinExec",       (void *)hk_WinExec,       (void **)&real_WinExec);
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        logf_("process %s\r\n", reserved ? "exiting" : "unloading the DLL");
        write_summary();
    }
    return TRUE;
}

/* Only the two WinMM joystick imports of the recognised 1.1a image.
 * No LoadLibrary in xidi_install (process attach). */
#include "xidi.h"
#include "xidi_policy.h"
#include <mmsystem.h>
#include <stdio.h>
#include <stdint.h>
#include <wchar.h>

extern void tf_log_str(const char *);
typedef MMRESULT (WINAPI *Caps)(UINT_PTR,LPJOYCAPSA,UINT);
typedef MMRESULT (WINAPI *Pos)(UINT,LPJOYINFOEX);
typedef struct { TfCreate create; Caps caps; Pos pos; } Api;
static Api original, candidate;
enum { SYSTEM_API, PENDING, LOADING, XIDI_API };
static volatile LONG state;
static int logging;

static void report(const char *line)
{
    if (logging) tf_log_str(line);
}

static int module_path(WCHAR *path)
{
    static const WCHAR name[]=L"Xidi.32.dll";
    WCHAR *base;
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if (!n || n>=MAX_PATH || !(base=wcsrchr(path,L'\\')) ||
        (size_t)(base-path)+1+ARRAYSIZE(name)>MAX_PATH) return 0;
    memcpy(base+1,name,sizeof name);
    return 1;
}

static int resolve(void)
{
    WCHAR path[MAX_PATH];
    if (!module_path(path)) return 0;
    HMODULE h=LoadLibraryExW(path,NULL,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
                                      LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!h) {
        char msg[100];
        snprintf(msg,sizeof msg,"input: Xidi.32.dll load error %lu\r\n",GetLastError());
        report(msg);
        return 0;
    }
    /* Retain module for process lifetime, including outstanding COM objects. */
    candidate.create=(TfCreate)(void *)GetProcAddress(h,"dinput_DirectInputCreateA");
    candidate.caps=(Caps)(void *)GetProcAddress(h,"winmm_joyGetDevCapsA");
    candidate.pos=(Pos)(void *)GetProcAddress(h,"winmm_joyGetPosEx");
    if (!xidi_complete(!!candidate.create,!!candidate.caps,!!candidate.pos)) {
        report("input: incomplete exports\r\n");
        return 0;
    }
    return 1;
}

/* Contention during initialisation, including recursive entry from a DLL,
 * commits both APIs to the system. Never wait on the loader or publish half a table. */
static const Api *provider(const char *first)
{
    LONG s=InterlockedCompareExchange(&state,LOADING,PENDING);
    if (s==PENDING) {
        report(first);
        LONG next=resolve()?XIDI_API:SYSTEM_API;
        s=InterlockedCompareExchange(&state,next,LOADING)==LOADING ? next:SYSTEM_API;
        report(s==XIDI_API?"input: Xidi.32.dll active\r\n":"input: system fallback\r\n");
    } else if (s==LOADING) {
        s=InterlockedCompareExchange(&state,SYSTEM_API,LOADING);
    }
    return s==XIDI_API?&candidate:&original;
}

int xidi_active(void)
{
    return InterlockedCompareExchange(&state,SYSTEM_API,SYSTEM_API)==XIDI_API;
}

TfCreate xidi_create(void)
{
    return provider("input: first DirectInputCreateA\r\n")->create;
}

static MMRESULT WINAPI get_caps(UINT_PTR id,LPJOYCAPSA caps,UINT size)
{
    MMRESULT r=provider("input: first joyGetDevCapsA\r\n")->caps(id,caps,size);
    if (logging) {
        char msg[160];
        snprintf(msg,sizeof msg,"input caps id=%u result=%u name=%.31s\r\n",(unsigned)id,r,
                 !r && caps && size>=sizeof *caps ? caps->szPname:"");
        report(msg);
    }
    return r;
}

static MMRESULT WINAPI get_pos(UINT id,LPJOYINFOEX p)
{
    return provider("input: first joyGetPosEx\r\n")->pos(id,p);
}

static int redirect(FARPROC *slots)
{
    /* Both aligned slots are on one page. Require unmodified system targets.
     * Disk hash, image base and all four call sites are checked by the caller. */
    WCHAR path[MAX_PATH];
    UINT n=GetSystemDirectoryW(path,MAX_PATH);
    if (!n || n+12>=MAX_PATH) return 0;
    wcscpy(path+n,L"\\winmm.dll");
    HMODULE mm=GetModuleHandleW(path);
    if (!mm) {
        /* WOW64 can report the loaded module under SysWOW64 instead. */
        n=GetSystemWow64DirectoryW(path,MAX_PATH);
        if (n && n+12<MAX_PATH) {
            wcscpy(path+n,L"\\winmm.dll");
            mm=GetModuleHandleW(path);
        }
    }
    if (!mm) report("input: no system WinMM at System32 or SysWOW64\r\n");
    if (!mm || !slots[0] || !slots[1] ||
        slots[0]!=GetProcAddress(mm,"joyGetDevCapsA") ||
        slots[1]!=GetProcAddress(mm,"joyGetPosEx")) return 0;
    original.caps=(Caps)(void *)slots[0];
    original.pos=(Pos)(void *)slots[1];
    DWORD old,tmp;
    if (!VirtualProtect(slots,8,PAGE_READWRITE,&old)) return 0;
    slots[0]=(FARPROC)(void *)get_caps;
    slots[1]=(FARPROC)(void *)get_pos;
    if (VirtualProtect(slots,8,old,&tmp)) return 1;
    slots[0]=(FARPROC)(void *)original.caps;
    slots[1]=(FARPROC)(void *)original.pos;
    if (!VirtualProtect(slots,8,old,&tmp)) report("input: IAT protection restore failed\r\n");
    return 0;
}

static void install_image(unsigned char *image,int enabled,int log)
{
    if (!enabled) return;
    logging=log;
    if (!xidi_site(image+0x933e0,0xd0) || !xidi_site(image+0x924d3,0xd4) ||
        !xidi_site(image+0x92709,0xd4) || !xidi_site(image+0x92fda,0xd4) ||
        !redirect((FARPROC *)(image+0x2364d0))) {
        report("input: joystick IAT unavailable, using system\r\n");
        return;
    }
    if (!xidi_ffb_install(image)) {
        FARPROC *slots=(FARPROC *)(image+0x2364d0);
        DWORD old,tmp;
        /* If the page cannot be reopened, both wrappers still delegate to Windows. */
        if (VirtualProtect(slots,8,PAGE_READWRITE,&old)) {
            slots[0]=(FARPROC)(void *)original.caps;
            slots[1]=(FARPROC)(void *)original.pos;
            if (!VirtualProtect(slots,8,old,&tmp)) report("input: IAT restore failed\r\n");
        }
        report("input: FFB sites unavailable, using system\r\n");
        return;
    }
    InterlockedExchange(&state,PENDING);
}

void xidi_install(int log)
{
    WCHAR path[MAX_PATH];
    if (!module_path(path) || GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES) {
        if (log) tf_log_str("input: Xidi.32.dll missing, using system\r\n");
        return;
    }
    HMODULE image=GetModuleHandleW(NULL);
    if ((uintptr_t)image==0x400000) install_image((unsigned char *)image,1,log);
}

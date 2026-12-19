/* Private M0/M2 builds, 32-bit Miles ABI. */
#include <windows.h>
#include "music_trace.h"
extern void tf_log_str(const char *);
static uintptr_t original[7];
typedef DWORD (WINAPI *One)(DWORD);
typedef DWORD (WINAPI *Two)(DWORD,DWORD);
typedef DWORD (WINAPI *Three)(DWORD,DWORD,DWORD);
typedef void (WINAPI *Four)(DWORD,DWORD,DWORD *,DWORD *);

static DWORD record(const char *event,DWORD a,DWORD b,DWORD result)
{
    DWORD last = GetLastError();
    char line[128];
    music_line(line,sizeof line,GetTickCount(),event,a,b,result);
    tf_log_str(line);
    SetLastError(last);
    return result;
}
#ifdef MUSIC_LOCAL
#include "music_pcm.h"
extern int wave_ready(void), wave_range(unsigned,unsigned);
extern unsigned wave_ms(int);
extern DWORD wave_status(void), wave_stop(void), wave_play(int);
extern void wave_volume(DWORD);
static int token;
#define LOCAL_ID ((DWORD)(uintptr_t)&token)
#endif
static DWORD WINAPI status_cb(DWORD h)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) return record("status",h,0,wave_status());
#endif
    return record("status",h,0,((One)original[0])(h));
}
static DWORD WINAPI volume_cb(DWORD h,DWORD v)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) { wave_volume(v); return record("volume",h,v,v); }
#endif
    return record("volume",h,v,((Two)original[1])(h,v));
}
static void WINAPI close_cb(DWORD h)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) { record("close",h,0,wave_stop()); return; }
#endif
    ((void (WINAPI *)(DWORD))original[2])(h);
    record("close",h,0,0);
}
static DWORD WINAPI stop_cb(DWORD h)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) return record("stop",h,0,wave_stop());
#endif
    return record("stop",h,0,((One)original[3])(h));
}
static void WINAPI info_cb(DWORD h,DWORD track,DWORD *start,DWORD *end)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) {
        int ok=track>=2 && track<=6;
        if (start) *start=ok ? wave_ms(track) : 0;
        if (end) *end=ok ? wave_ms(track+1) : 0;
        record("track/start/end",track,start ? *start : 0,end ? *end : 0);
        return;
    }
#endif
    ((Four)original[4])(h,track,start,end);
    record("track/start/end",track,start ? *start : 0,end ? *end : 0);
}
static DWORD WINAPI play_cb(DWORD h,DWORD start,DWORD end)
{
#ifdef MUSIC_LOCAL
    if (h==LOCAL_ID) return record("play",start,end,wave_play(wave_range(start,end)));
#endif
    return record("play",start,end,((Three)original[5])(h,start,end));
}
static DWORD WINAPI open_cb(DWORD drive)
{
#ifdef MUSIC_LOCAL
    if (!drive && wave_ready()) return record("local-open",drive,0,LOCAL_ID);
    tf_log_str("music: incomplete set, using Miles\r\n");
#endif
    return record("open",drive,0,((One)original[6])(drive));
}

/* Called after the 1.1a SHA check, before game code runs. All slots share a page. */
void music_trace_install(void)
{
    static const char *names[] = {
        "_AIL_redbook_status@4","_AIL_redbook_set_volume@8","_AIL_redbook_close@4",
        "_AIL_redbook_stop@4","_AIL_redbook_track_info@16","_AIL_redbook_play@12",
        "_AIL_redbook_open@4"
    };
    const uintptr_t hooks[] = {
        (uintptr_t)status_cb,(uintptr_t)volume_cb,(uintptr_t)close_cb,(uintptr_t)stop_cb,
        (uintptr_t)info_cb,(uintptr_t)play_cb,(uintptr_t)open_cb
    };
    uintptr_t *slots = (uintptr_t *)0x6364e4;
    HMODULE miles = GetModuleHandleA("mss32.dll");
    DWORD old, ignored;
    if (!miles || (uintptr_t)GetModuleHandleA(NULL) != 0x400000) return;
    for (int i=0;i<7;++i) original[i]=(uintptr_t)GetProcAddress(miles,names[i]);
    if (!music_matches(slots,original) ||
        !VirtualProtect(slots,sizeof hooks,PAGE_READWRITE,&old)) {
        tf_log_str("music: group skipped\r\n");
        return;
    }
    memcpy(slots,hooks,sizeof hooks);
    if (!VirtualProtect(slots,sizeof hooks,old,&ignored)) {
        memcpy(slots,original,sizeof original);
        VirtualProtect(slots,sizeof hooks,old,&ignored);
        tf_log_str("music: group rolled back\r\n");
        return;
    }
#ifdef MUSIC_LOCAL
    tf_log_str("music: M2 local WAV enabled\r\n");
#else
    tf_log_str("music: M0 original Miles, tracing 7 imports\r\n");
#endif
}

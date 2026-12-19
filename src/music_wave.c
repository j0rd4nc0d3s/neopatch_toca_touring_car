#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include "music_pcm.h"

extern void tf_log_str(const char *);
static HANDLE worker;
static const unsigned *toc_lba=music_lba;
unsigned wave_ms(int t) { return toc_lba[t-2]*1000u/75; }
int wave_range(unsigned start,unsigned end)
{
    for (int t=2;t<=6;t++) if (start==wave_ms(t) && end==wave_ms(t+1)) return t;
    return 0;
}
static volatile LONG cancel, volume=127, unavailable;
static wchar_t paths[5][MAX_PATH];
enum { BLOCKS=4, SAMPLES=2205*2 }; /* 4 x 50 ms, stereo */
static struct { WAVEHDR hdr; int16_t pcm[SAMPLES]; } blocks[BLOCKS];

static HANDLE open_track(int t)
{
    HANDLE f=CreateFileW(paths[t-2],GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,
                         FILE_FLAG_SEQUENTIAL_SCAN,NULL);
    if (f==INVALID_HANDLE_VALUE) return NULL;
    unsigned char h[44];
    DWORD read;
    LARGE_INTEGER size;
    if (GetFileSizeEx(f,&size) && size.HighPart==0 &&
        ReadFile(f,h,sizeof h,&read,NULL) && read==sizeof h && valid_wav(h,size.LowPart,t)) return f;
    CloseHandle(f);
    return NULL;
}

int wave_ready(void)
{
    wchar_t dir[MAX_PATH];
    DWORD len=GetModuleFileNameW(NULL,dir,MAX_PATH);
    if (!len || len>=MAX_PATH) return 0;
    wchar_t *slash=wcsrchr(dir,L'\\');
    if (!slash) return 0;
    *slash=0;
    for (int t=2;t<=6;t++) {
        int n=swprintf(paths[t-2],MAX_PATH,L"%ls\\NeoPatch\\Music\\track%02d.wav",dir,t);
        if (n<0 || n>=MAX_PATH) return 0;
        HANDLE f=open_track(t);
        if (!f) return 0;
        if (t==6) toc_lba=GetFileSize(f,NULL)==physical_bytes(6)+44 ? physical_lba : music_lba;
        CloseHandle(f);
    }
    return 1;
}

static DWORD WINAPI stream(void *arg)
{
    int t=(int)(uintptr_t)arg;
    HANDLE f=open_track(t);
    if (!f) { tf_log_str("music: WAV unavailable\r\n"); return 1; }
    WAVEFORMATEX fmt={WAVE_FORMAT_PCM,2,44100,176400,4,16,0};
    HWAVEOUT out=NULL;
    unsigned left=GetFileSize(f,NULL)-44, prepared=0, next=0, pending=0;
    MMRESULT rc=waveOutOpen(&out,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL);
    if (rc) goto finish;
    memset(blocks,0,sizeof blocks);
    for (;prepared<BLOCKS;prepared++) {
        WAVEHDR *h=&blocks[prepared].hdr;
        h->lpData=(LPSTR)blocks[prepared].pcm;
        h->dwBufferLength=sizeof blocks[prepared].pcm;
        rc=waveOutPrepareHeader(out,h,sizeof *h);
        if (rc) goto finish;
    }
    tf_log_str("music: waveOut ready\r\n");
    while ((left || pending) && !InterlockedCompareExchange(&cancel,0,0)) {
        if (pending) {
            unsigned first=(next+BLOCKS-pending)%BLOCKS;
            if (blocks[first].hdr.dwFlags & WHDR_DONE) --pending;
        }
        if (!left || pending==BLOCKS) { Sleep(5); continue; }
        WAVEHDR *h=&blocks[next].hdr;
        DWORD bytes=min(left,sizeof blocks[next].pcm), got;
        if (!ReadFile(f,h->lpData,bytes,&got,NULL) || got!=bytes) {
            rc=MMSYSERR_READERROR;
            goto finish;
        }
        unsigned v=InterlockedCompareExchange(&volume,0,0);
        for (unsigned i=0;i<bytes/2;i++) blocks[next].pcm[i]=gain(blocks[next].pcm[i],v);
        h->dwBufferLength=bytes;
        rc=waveOutWrite(out,h,sizeof *h);
        if (rc) goto finish;
        left-=bytes;
        next=(next+1)%BLOCKS;
        ++pending;
    }
finish:
    if (out) {
        int failed=waveOutReset(out)!=MMSYSERR_NOERROR;
        for (unsigned i=0;i<prepared;i++) {
            if (waveOutUnprepareHeader(out,&blocks[i].hdr,sizeof(WAVEHDR))) failed=1;
        }
        if (waveOutClose(out)) failed=1;
        if (failed) {
            /* The driver may still own a buffer. Never reuse it in this process. */
            InterlockedExchange(&unavailable,1);
            tf_log_str("music: waveOut cleanup failed, playback disabled\r\n");
        }
    }
    CloseHandle(f);
    char line[100];
    snprintf(line,sizeof line,"music: waveOut end rc=%u remaining=%u\r\n",rc,left);
    tf_log_str(line);
    return rc;
}

void wave_volume(DWORD v) { InterlockedExchange(&volume,v>127?127:v); }
DWORD wave_status(void) { return worker && WaitForSingleObject(worker,0)==WAIT_TIMEOUT ? 1 : 3; }
DWORD wave_stop(void)
{
    if (!worker) return 0;
    InterlockedExchange(&cancel,1);
    if (WaitForSingleObject(worker,2000)!=WAIT_OBJECT_0) {
        tf_log_str("music: stop timeout\r\n");
        return 1;
    }
    CloseHandle(worker);
    worker=NULL;
    return 0;
}
DWORD wave_play(int t)
{
    if (t<2 || t>6 || wave_stop() || InterlockedCompareExchange(&unavailable,0,0)) return 0;
    InterlockedExchange(&cancel,0);
    worker=CreateThread(NULL,0,stream,(void *)(uintptr_t)t,0,NULL);
    return worker!=NULL;
}

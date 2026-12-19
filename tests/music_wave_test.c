/* Compile as a separate Win32 executable in an empty scratch folder. */
#include <stdio.h>
#include <windows.h>
#include "music_pcm.h"
extern int wave_ready(void);
extern unsigned wave_ms(int);
extern int wave_range(unsigned,unsigned);
extern DWORD wave_status(void), wave_stop(void), wave_play(int);
extern void wave_volume(DWORD);
static volatile LONG started;
void tf_log_str(const char *s)
{
    fputs(s,stdout);
    if (strstr(s,"waveOut ready")) InterlockedIncrement(&started);
}
int main(void)
{
    if (!CreateDirectoryA("NeoPatch",NULL) || !CreateDirectoryA("NeoPatch/Music",NULL)) return 1;
    if (wave_ready()) return 2;
    for (int t=2;t<=6;t++) {
        char path[80];
        snprintf(path,sizeof path,"NeoPatch/Music/track%02d.wav",t);
        FILE *f=fopen(path,"wb");
        if (!f) return 3;
        unsigned len=physical_bytes(t), riff=len+36;
        fwrite("RIFF",1,4,f);
        fwrite(&riff,4,1,f);
        fwrite(pcm_format,1,32,f);
        fwrite(&len,4,1,f);
        fseek(f,len+43,SEEK_SET);
        fputc(0,f);
        fclose(f);
    }
    if (!wave_ready()) return 4;
    if (wave_ms(2)!=209368u*1000/75 || wave_range(wave_ms(6),wave_ms(7))!=6) return 8;
    for (int t=2;t<=6;t+=2) {
        if (!wave_play(t)) return 5;
        for (int i=0;i<200 && started<t/2 && wave_status()==1;i++) Sleep(100);
        Sleep(800);
        wave_volume(70);
        if (wave_status()!=1 || wave_stop() || wave_status()!=3) return 6;
    }
    return started==3 ? 0 : 7;
}

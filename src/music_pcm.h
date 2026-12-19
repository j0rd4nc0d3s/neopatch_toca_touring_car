#ifndef MUSIC_PCM_H
#define MUSIC_PCM_H
#include <stdint.h>
#include <string.h>
/* INDEX 01 and lead-out from the NRG and the physical G: report. */
static const unsigned physical_lba[]={209368,223972,247893,270466,295787,319367};
static inline unsigned physical_bytes(int t) { return (physical_lba[t-1]-physical_lba[t-2])*2352; }
static const unsigned music_lba[]={180006,194610,218531,241104,266425,290004};
static inline unsigned track_ms(int track) { return music_lba[track-2]*1000u/75; }
static inline unsigned track_bytes(int track) { return (music_lba[track-1]-music_lba[track-2])*2352; }
static inline int track_range(unsigned start,unsigned end)
{
    for (int t=2;t<=6;t++) if (start==track_ms(t) && end==track_ms(t+1)) return t;
    return 0;
}
static inline int16_t gain(int16_t sample,unsigned volume)
{
    return (int16_t)((int)sample*(int)(volume>127?127:volume)/127);
}
/* Canonical 44-byte little-endian PCM WAV written by cd_extract.exe (tools/cd_extract.h). */
static const unsigned char pcm_format[32]={
    'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,2,0,68,172,0,0,
    16,177,2,0,4,0,16,0,'d','a','t','a'};
static inline int valid_wav(const unsigned char *h,unsigned size,int track)
{
    uint32_t riff,pcm;
    memcpy(&riff,h+4,4);
    memcpy(&pcm,h+40,4);
    return track>=2 && track<=6 && (size==track_bytes(track)+44 || size==physical_bytes(track)+44) &&
        riff==size-8 && pcm==size-44 && !memcmp(h,"RIFF",4) && !memcmp(h+8,pcm_format,32);
}
#endif

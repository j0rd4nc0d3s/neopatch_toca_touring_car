#ifndef CD_PROBE_H
#define CD_PROBE_H
#include "../src/music_pcm.h"
typedef struct {
    unsigned first, last;
    unsigned lba[101], control[101]; /* indexed by track, then lead-out */
} Disc;

static inline int parse_disc(const unsigned char *p, size_t n, Disc *d)
{
    if (n<4 || !p[2] || p[2]>p[3] || p[3]>99) return 0;
    unsigned count=p[3]-p[2]+2;
    if (n<4+8*count || (unsigned)p[0]*256+p[1]!=2+8*count) return 0;
    memset(d,0,sizeof *d);
    d->first=p[2];
    d->last=p[3];
    for (unsigned i=d->first;i<=d->last+1;i++) {
        const unsigned char *q=p+4+8*(i-d->first);
        if (q[2]!=(i>d->last ? 0xaa : i)) return 0;
        d->control[i]=q[1]&15;
        d->lba[i]=(uint32_t)q[4]<<24 | (unsigned)q[5]<<16 | (unsigned)q[6]<<8 | q[7];
        if (i>d->first && d->lba[i]<=d->lba[i-1]) return 0;
    }
    return 1;
}
/* Legacy READ_TOC returns MSF including the 150-sector lead-in. */
static inline int parse_msf(const unsigned char *p,size_t n,Disc *d)
{
    if (!parse_disc(p,n,d)) return 0;
    for (unsigned t=d->first;t<=d->last+1;t++) {
        const unsigned char *a=p+8+8*(t-d->first);
        if (a[0] || a[2]>=60 || a[3]>=75) return 0;
        unsigned sectors=(a[1]*60u+a[2])*75u+a[3];
        if (sectors<150) return 0;
        d->lba[t]=sectors-150;
    }
    return 1;
}
static inline int reference_disc(const Disc *d)
{
    if (d->first!=1 || d->last!=6 || !(d->control[1]&4) || d->lba[1]) return 0;
    int physical=!memcmp(d->lba+2,physical_lba,sizeof physical_lba);
    for (int t=2;t<=6;t++)
        if ((d->control[t]&4) || (!physical && d->lba[t+1]-d->lba[t]!=music_lba[t-1]-music_lba[t-2])) return 0;
    return 1;
}
static inline int same_disc(const Disc *a,const Disc *b) { return !memcmp(a,b,sizeof *a); }
static inline int read_ok(unsigned sectors,unsigned bytes)
{
    return sectors && sectors<=16 && bytes==sectors*2352;
}
static inline uint64_t raw_offset(unsigned lba) { return (uint64_t)lba*2048; }
#endif

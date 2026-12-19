#ifndef CD_EXTRACT_H
#define CD_EXTRACT_H
#include <stdio.h>
#include "cd_probe.h"
/* One complete read, a retryable failure, or a fatal media change. */
typedef int (*ReadSectors)(void *,unsigned,unsigned,unsigned char *);
static int copy_pcm(FILE *f,ReadSectors read_fn,void *ctx,unsigned start,unsigned count,int swap)
{
    unsigned char a[16*2352],b[16*2352],last[2352];
    unsigned limit=16;
    for (unsigned done=0;done<count;) {
        unsigned overlap=done && limit>1;
        unsigned n=count-done+overlap;
        if (n>limit) n=limit;
        unsigned lba=start+done-overlap;
        int ok=0, mismatch=0;
        for (int attempt=0;attempt<2 && !ok;attempt++) {
            int r=read_fn(ctx,lba,n,a);
            if (r<0) return 0;
            if (!r) continue;
            r=read_fn(ctx,lba,n,b);
            if (r<0) return 0;
            if (r && !memcmp(a,b,n*2352)) {
                if (overlap && memcmp(last,a,2352)) mismatch=1;
                else ok=1;
            }
        }
        if (!ok) {
            printf("retry lba=%u sectors=%u\n",lba,n);
            if (limit==1 || mismatch) return 0;
            limit/=2;
            continue;
        }
        memcpy(last,a+(n-1)*2352,2352);
        unsigned char *p=a+overlap*2352;
        unsigned bytes=(n-overlap)*2352;
        if (swap) for (unsigned i=0;i<bytes;i+=2) {
            unsigned char v=p[i]; p[i]=p[i+1]; p[i+1]=v;
        }
        if (fwrite(p,1,bytes,f)!=bytes) return 0;
        done+=n-overlap;
    }
    return 1;
}
static int write_track(FILE *f,ReadSectors read_fn,void *ctx,int t,unsigned start,unsigned end,int swap)
{
    if (t<2 || t>6 || end<=start || end-start>30000) return 0;
    uint32_t len=(end-start)*2352,riff=len+36;
    if (len!=track_bytes(t) && len!=physical_bytes(t)) return 0;
    return fwrite("RIFF",1,4,f)==4 && fwrite(&riff,1,4,f)==4 &&
        fwrite(pcm_format,1,32,f)==32 && fwrite(&len,1,4,f)==4 &&
        copy_pcm(f,read_fn,ctx,start,len/2352,swap);
}
#endif

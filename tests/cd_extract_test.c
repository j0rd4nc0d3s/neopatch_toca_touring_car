#include <assert.h>
#include "../tools/cd_extract.h"
static int fault, calls;
static FILE *image;
static int source(void *ctx,unsigned lba,unsigned n,unsigned char *p)
{
    (void)ctx;
    calls++;
    if (fault==1 || (fault==2 && n>1)) return 0;
    if (fault==3) return -1;
    if (image) {
        if (fseek(image,369005088L+(lba-180006)*2352L,SEEK_SET)) return 0;
        return fread(p,2352,n,image)==n;
    }
    for(unsigned i=0;i<n;i++) memset(p+i*2352,(lba+i)&255,2352);
    if (fault==4 && calls%2==0) p[0]^=1;
    return 1;
}
int main(int argc,char **argv)
{
    FILE *f=tmpfile();
    assert(f);
    for(fault=0;fault<=4;fault++) {
        calls=0;
        rewind(f);
        assert(copy_pcm(f,source,NULL,100,35,0)==(fault==0||fault==2));
        if (fault==3) assert(calls==1);
        if (fault==0||fault==2) {
            assert(ftell(f)==35*2352);
            rewind(f);
            for(int i=0;i<35*2352;i++) assert(fgetc(f)==100+i/2352);
        }
    }
    fclose(f);
    if (argc==3) {
        image=fopen(argv[1],"rb");
        assert(image);
        fault=0;
        for(int t=2;t<=6;t++) {
            char path[1024];
            snprintf(path,sizeof path,"%s/track%02d.wav",argv[2],t);
            f=fopen(path,"wbx");
            assert(f && write_track(f,source,NULL,t,music_lba[t-2],music_lba[t-1],0));
            assert(!fclose(f));
        }
        fclose(image);
    }
}

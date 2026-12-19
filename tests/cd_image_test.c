/* Host tests of the image readers (CUE/BIN, NRG, WAV). Synthetic data only, unless a private NRG
 * path and an empty work directory are given: then the real audio is checked through NRG, single-file
 * and multi-file BIN/CUE and imported WAVs, without keeping any audio afterwards. */
#include <assert.h>
#include <stdlib.h>
#include "../tools/cd_image.h"

static unsigned nrg_len(int t) { return music_lba[t-1]-music_lba[t-2]; }

static void test_cue(void)
{
    Cue c;
    Layout L;
    char err[128];
    /* Single BIN, redump style pregap stored in the file. */
    const char *one =
        "REM test\r\nFILE \"Toca (Track 1).bin\" BINARY\r\n  TRACK 01 MODE1/2352\r\n    INDEX 01 00:00:00\r\n"
        "  TRACK 02 AUDIO\r\n    INDEX 00 40:00:00\r\n    INDEX 01 40:02:00\r\n"
        "  TRACK 03 AUDIO\r\n    INDEX 01 43:20:00\r\n";
    assert(parse_cue(one,&c,err,sizeof err));
    assert(c.nfiles==1 && c.first==1 && c.last==3 && !strcmp(c.files[0].name,"Toca (Track 1).bin"));
    assert(c.t[2].audio && c.t[2].index1==(40*60+2)*75 && !c.t[1].audio);
    uint64_t size[1]={(uint64_t)((43*60+20)*75+1000)*2352}, off[1]={0};
    assert(layout_cue(&c,size,off,&L,err,sizeof err));
    assert(L.disc.lba[1]==0 && L.disc.lba[2]==(40*60+2)*75 && L.disc.lba[4]==(43*60+20)*75+1000);
    assert(L.offset[3]==(uint64_t)(43*60+20)*75*2352 && (L.disc.control[1]&4) && !(L.disc.control[2]&4));
    size[0]--;
    assert(!layout_cue(&c,size,off,&L,err,sizeof err)); /* not a whole number of sectors */

    /* One file per track, INDEX 00 in the next file and a separate 2048-byte data track. */
    const char *multi =
        "FILE \"data.iso\" BINARY\nTRACK 01 MODE1/2048\nINDEX 01 00:00:00\n"
        "FILE \"t2.wav\" WAVE\nTRACK 02 AUDIO\nPREGAP 00:02:00\nINDEX 01 00:00:00\n"
        "TRACK 03 AUDIO\nINDEX 00 01:00:00\nFILE \"sub/t3.bin\" BINARY\nINDEX 01 00:00:00\n";
    assert(parse_cue(multi,&c,err,sizeof err) && c.nfiles==3 && c.files[1].type==IMG_WAVE);
    assert(c.t[2].pregap==150 && c.t[3].file==2);
    uint64_t s3[3]={1000*2048,500*2352,40*2352}, o3[3]={0,44,0};
    assert(layout_cue(&c,s3,o3,&L,err,sizeof err));
    assert(L.disc.lba[2]==1150 && L.disc.lba[3]==1650 && L.disc.lba[4]==1690 && L.offset[2]==44 && L.file[3]==2);

    /* Rejections: virtual gap between audio tracks, unsafe paths, unknown modes and commands. */
    const char *gap = "FILE \"a.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:00\nTRACK 02 AUDIO\nPREGAP 00:02:00\nINDEX 01 00:10:00\n";
    assert(parse_cue(gap,&c,err,sizeof err));
    uint64_t s1[1]={2000*2352}, o1[1]={0};
    assert(!layout_cue(&c,s1,o1,&L,err,sizeof err));
    const char *bad[] = {
        "FILE \"../x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"C:\\x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"/x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"x.bin\" BINARY\nTRACK 01 MODE2/2336\nINDEX 01 00:00:00\n",
        "FILE \"x.mp3\" MP3\nTRACK 01 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:00\nPOSTGAP 00:02:00\n",
        "FILE \"x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:00:75\n",
        "FILE \"x.bin\" BINARY\nTRACK 01 AUDIO\nTRACK 02 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"x.bin\" BINARY\nTRACK 02 AUDIO\nINDEX 01 00:00:00\nTRACK 04 AUDIO\nINDEX 01 00:10:00\n",
        "TRACK 01 AUDIO\nINDEX 01 00:00:00\n",
        "FILE \"x.bin\" BINARY\nTRACK 01 AUDIO\nINDEX 01 00:10:00\nTRACK 02 AUDIO\nINDEX 01 00:05:00\n",
        "", NULL};
    for (int i=0;bad[i];i++) {
        int ok=parse_cue(bad[i],&c,err,sizeof err);
        if (ok) {
            uint64_t s[1]={100000*2352ULL}, o[1]={0};
            ok=layout_cue(&c,s,o,&L,err,sizeof err);
        }
        if (ok) { fprintf(stderr,"accepted bad cue %d\n",i); assert(0); }
    }
}

static void be(unsigned char *p,uint64_t v,int n) { for (int i=n-1;i>=0;i--,v>>=8) p[i]=(unsigned char)v; }

/* NRG chunk area for the reference layout: data 0..180006, audio tracks 2..6 back to back. */
static size_t make_nrg(unsigned char *p,int v2,uint64_t base)
{
    size_t n=0;
    int es=v2?42:30;
    memcpy(p+n,v2?"CUEX":"CUES",4); be(p+n+4,14*8,4); n+=8;
    for (int t=0;t<=7;t++) for (int idx=(t==0||t==7)?1:0;idx<=1;idx++) {
        unsigned char *e=p+n;
        int track=t==7?0xaa:t;
        int lba=t==0||t==1 ? -150 : (t==7 ? (int)music_lba[5] : (int)music_lba[t-2]-(t==2&&idx==0?150:0));
        if (t==1 && idx==1) lba=0;
        e[0]=t==1||t==0 ? 0x41 : (t==7?0x01:0x21);
        e[1]=(unsigned char)(t==7?0xaa:(track/10)*16+track%10);
        e[2]=(unsigned char)(t==0?0:idx); e[3]=0;
        if (v2) be(e+4,(uint32_t)lba,4);
        else { unsigned s=(unsigned)(lba+150); e[4]=0; e[5]=(unsigned char)(s/4500); e[6]=(unsigned char)(s/75%60); e[7]=(unsigned char)(s%75); }
        n+=8;
    }
    assert(n==8+14*8);
    memcpy(p+n,v2?"DAOX":"DAOI",4); be(p+n+4,22+6*es,4); n+=8;
    memset(p+n,0,22); p[n+20]=1; p[n+21]=6; n+=22;
    uint64_t pos=base;
    for (int t=1;t<=6;t++) {
        unsigned char *e=p+n;
        memset(e,0,es);
        unsigned sectors=t==1?180006-150:nrg_len(t);
        be(e+12,t==1?2048:2352,2); e[14]=t==1?0:7;
        if (t==2) pos+=150*2352;
        uint64_t end=pos+(uint64_t)sectors*(t==1?2048:2352);
        if (v2) { be(e+18,pos,8); be(e+26,pos,8); be(e+34,end,8); }
        else { be(e+18,pos,4); be(e+22,pos,4); be(e+26,end,4); }
        pos=end;
        n+=es;
    }
    memcpy(p+n,"END!\0\0\0\0",8); n+=8;
    return n;
}

static void test_nrg(void)
{
    static unsigned char area[4096];
    Layout L;
    char err[128];
    for (int v2=0;v2<=1;v2++) {
        size_t n=make_nrg(area,v2,307200);
        assert(parse_nrg_chunks(area,n,v2,627720384ULL,&L,err,sizeof err));
        assert(image_reference(&L.disc));
        assert(L.disc.lba[2]==180006 && L.disc.lba[7]==290004 && L.offset[2]==307200+(uint64_t)(180006-150)*2048+150*2352);
        area[n-8-6*(v2?42:30)+12+(v2?42:30)]^=1; /* sector size of track 2 */
        assert(!parse_nrg_chunks(area,n,v2,627720384ULL,&L,err,sizeof err));
        make_nrg(area,v2,307200);
        assert(!parse_nrg_chunks(area,n,v2,1000,&L,err,sizeof err)); /* offsets past the chunk area */
        assert(!parse_nrg_chunks(area,n-9,v2,627720384ULL,&L,err,sizeof err));
    }
    unsigned char tail[12];
    uint64_t at; int v2;
    memcpy(tail,"NER5",4); be(tail+4,627720384ULL,8);
    assert(nrg_tail(tail,627720830ULL,&at,&v2) && v2 && at==627720384ULL);
    memcpy(tail+4,"NERO",4); be(tail+8,600,4);
    assert(nrg_tail(tail,1000,&at,&v2) && !v2 && at==600);
    memcpy(tail+4,"XXXX",4);
    assert(!nrg_tail(tail,1000,&at,&v2));
    /* TAO images are refused explicitly. */
    memcpy(area,"ETN2\0\0\0\0END!\0\0\0\0",16);
    assert(!parse_nrg_chunks(area,16,1,1000,&L,err,sizeof err) && strstr(err,"TAO"));
}

static void put32(unsigned char *p,uint32_t v) { for (int i=0;i<4;i++,v>>=8) p[i]=(unsigned char)v; }

static void test_wav(void)
{
    unsigned char h[128];
    uint64_t off,len;
    memcpy(h,"RIFF",4); put32(h+4,200); memcpy(h+8,"WAVE",4);
    memcpy(h+12,"LIST",4); put32(h+16,5); memset(h+20,0,6);           /* odd chunk: padded */
    memcpy(h+26,pcm_format+4,4); memcpy(h+30,pcm_format+8,20);          /* "fmt " + 16-byte PCM */
    memcpy(h+50,"data",4); put32(h+54,2352*3);
    assert(wav_pcm(h,58,58+2352*3,&off,&len) && off==58 && len==2352*3);
    assert(!wav_pcm(h,58,58+2352*3-1,&off,&len));                    /* data past the end */
    h[36]=1;                                                            /* 1 channel */
    assert(!wav_pcm(h,58,58+2352*3,&off,&len));
    h[36]=2;
    memcpy(h+26,"fmX ",4);
    assert(!wav_pcm(h,58,58+2352*3,&off,&len));                       /* data before fmt */
    /* A chunk size that wraps a 32-bit offset must end the walk, not loop or move backwards. */
    memcpy(h+12,"LIST",4); put32(h+16,0xFFFFFFF8u);
    assert(!wav_pcm(h,58,58+2352*3,&off,&len));
    put32(h+16,0xFFFFFFFFu);
    assert(!wav_pcm(h,58,58+2352*3,&off,&len));
    assert(wav_track_of(track_bytes(4))==4 && wav_track_of(physical_bytes(6))==6 && !wav_track_of(1234));
}

/* ---- private checks with the real NRG ---- */

static FILE *nrg;
static const long offsets[]={369005088,403353696,459615888,512707584,572262576,627720384};

static void copy_range(FILE *to,long from,long bytes)
{
    static unsigned char buf[1<<20];
    assert(!fseek(nrg,from,SEEK_SET));
    while (bytes>0) {
        size_t n=(size_t)(bytes>(long)sizeof buf?(long)sizeof buf:bytes);
        assert(fread(buf,1,n,nrg)==n && fwrite(buf,1,n,to)==n);
        bytes-=(long)n;
    }
}
static void zeros(FILE *to,long bytes) { static unsigned char z[2352]; for (;bytes>0;bytes-=2352) assert(fwrite(z,1,2352,to)==2352); }

static void check_out(const char *dir)
{
    static unsigned char a[1<<20],b[1<<20];
    for (int t=2;t<=6;t++) {
        char p[1024];
        snprintf(p,sizeof p,"%s/track%02d.wav",dir,t);
        FILE *w=fopen(p,"rb");
        assert(w);
        long len=offsets[t-1]-offsets[t-2];
        unsigned char h[44];
        assert(fread(h,1,44,w)==44 && valid_wav(h,(unsigned)len+44,t));
        assert(!fseek(nrg,offsets[t-2],SEEK_SET));
        for (long left=len;left>0;) {
            size_t n=(size_t)(left>(long)sizeof a?(long)sizeof a:left);
            assert(fread(a,1,n,w)==n && fread(b,1,n,nrg)==n && !memcmp(a,b,n));
            left-=(long)n;
        }
        assert(fgetc(w)==EOF);
        fclose(w);
        remove(p);
    }
}

static int said(int r,const char *err) { if (r) fprintf(stderr,"error %d: %s\n",r,err); return r; }

static void private_checks(const char *image,const char *dir)
{
    char err[160], p[1024], q[1024];
    nrg=fopen(image,"rb");
    assert(nrg);
    /* 1. NRG through the generic reader. */
    assert(said(extract_image(image,dir,err,sizeof err),err)==0);
    check_out(dir);
    /* 2. Single BIN with a zeroed MODE1/2352 data track and the 150-sector gap in the file. */
    snprintf(p,sizeof p,"%s/toca.bin",dir);
    FILE *f=fopen(p,"wb");
    assert(f);
    zeros(f,(180006-150)*2352L);
    zeros(f,150*2352L);
    copy_range(f,offsets[0],offsets[5]-offsets[0]);
    fclose(f);
    snprintf(q,sizeof q,"%s/toca.cue",dir);
    f=fopen(q,"w");
    fprintf(f,"FILE \"toca.bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n");
    for (int t=2;t<=6;t++) {
        unsigned l=music_lba[t-2];
        fprintf(f,"  TRACK %02d AUDIO\n",t);
        if (t==2) fprintf(f,"    INDEX 00 %02u:%02u:%02u\n",(l-150)/4500,(l-150)/75%60,(l-150)%75);
        fprintf(f,"    INDEX 01 %02u:%02u:%02u\n",l/4500,l/75%60,l%75);
    }
    fclose(f);
    assert(said(extract_image(q,dir,err,sizeof err),err)==0);
    check_out(dir);
    remove(p);
    /* 3. One BIN per track, redump style: INDEX 00 at the start of track 2's file. */
    f=fopen(q,"w");
    fprintf(f,"FILE \"t01.bin\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n");
    for (int t=2;t<=6;t++) {
        char name[1024];
        snprintf(name,sizeof name,"%s/t%02d.bin",dir,t);
        FILE *b=fopen(name,"wb");
        if (t==2) zeros(b,150*2352L);
        copy_range(b,offsets[t-2],offsets[t-1]-offsets[t-2]);
        fclose(b);
        fprintf(f,"FILE \"t%02d.bin\" BINARY\n  TRACK %02d AUDIO\n%s    INDEX 01 00:%s:00\n",t,t,
                t==2?"    INDEX 00 00:00:00\n":"",t==2?"02":"00");
    }
    fclose(f);
    snprintf(p,sizeof p,"%s/t01.bin",dir);
    f=fopen(p,"wb");
    zeros(f,(180006-150)*2352L);
    fclose(f);
    assert(said(extract_image(q,dir,err,sizeof err),err)==0);
    check_out(dir);
    for (int t=1;t<=6;t++) { snprintf(p,sizeof p,"%s/t%02d.bin",dir,t); remove(p); }
    remove(q);
    /* 4. WAV import: extra chunk before data, names that do not say the track number. */
    char wavdir[900];
    snprintf(wavdir,sizeof wavdir,"%s/in",dir);
    assert(!mkdir_one(wavdir));
    for (int t=2;t<=6;t++) {
        snprintf(p,sizeof p,"%s/cancion %c.wav",wavdir,'A'+6-t);
        f=fopen(p,"wb");
        uint32_t len=(uint32_t)(offsets[t-1]-offsets[t-2]);
        unsigned char h[64];
        memcpy(h,"RIFF",4); put32(h+4,len+48); memcpy(h+8,"WAVE",4);
        memcpy(h+12,"LIST",4); put32(h+16,4); memcpy(h+20,"INFO",4);
        memcpy(h+24,pcm_format+4,28); put32(h+52,len);
        assert(fwrite(h,1,56,f)==56);
        copy_range(f,offsets[t-2],len);
        fclose(f);
    }
    assert(said(import_wav_dir(wavdir,dir,err,sizeof err),err)==0);
    check_out(dir);
    /* A second copy of a track is ambiguous and refused before writing anything. */
    snprintf(q,sizeof q,"%s/otra.wav",wavdir);
    f=fopen(q,"wb");
    snprintf(p,sizeof p,"%s/cancion A.wav",wavdir);
    FILE *src=fopen(p,"rb");
    static unsigned char buf[1<<20];
    for (size_t n;(n=fread(buf,1,sizeof buf,src))>0;) assert(fwrite(buf,1,n,f)==n);
    fclose(src); fclose(f);
    assert(import_wav_dir(wavdir,dir,err,sizeof err)!=0);
    snprintf(p,sizeof p,"%s/track06.wav",dir);
    assert(!fopen(p,"rb"));
    remove(q);
    for (int t=2;t<=6;t++) { snprintf(p,sizeof p,"%s/cancion %c.wav",wavdir,'A'+6-t); remove(p); }
    rmdir_one(wavdir);
    fclose(nrg);
    puts("private image checks passed");
}

int main(int argc,char **argv)
{
    test_cue();
    test_nrg();
    test_wav();
    if (argc==3) private_checks(argv[1],argv[2]);
    puts("cd_image tests passed");
    return 0;
}

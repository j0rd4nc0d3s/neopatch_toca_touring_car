/* cd_image.h - music sources other than a physical drive: NRG (NER5/NERO, DAO), BIN/CUE (one or several
 * files, BINARY or WAVE) and a folder of WAVs ripped earlier. Every source is turned into the same
 * Layout (track LBAs plus where INDEX 01 lives in which file) and then goes through the same checks as the
 * physical disc: the TOCA layout, a reference fingerprint per track at INDEX 01 + 746 sectors with no sample
 * shift, and the common WAV writer of cd_extract.h. Nothing is padded, trimmed or reordered to force a match. */
#ifndef CD_IMAGE_H
#define CD_IMAGE_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "cd_probe.h"
#include "cd_match.h"
#include "cd_extract.h"
#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#define img_seek(f,o) fseeko64((f),(off64_t)(o),SEEK_SET)
#define img_tell(f) ((uint64_t)ftello64(f))
#define IMG_SEP '\\'
static inline int mkdir_one(const char *p) { return _mkdir(p); }
static inline int rmdir_one(const char *p) { return _rmdir(p); }
#else
#include <sys/stat.h>
#include <unistd.h>
#include <dirent.h>
#define img_seek(f,o) fseeko((f),(off_t)(o),SEEK_SET)
#define img_tell(f) ((uint64_t)ftello(f))
#define IMG_SEP '/'
static inline int mkdir_one(const char *p) { return mkdir(p,0700); }
static inline int rmdir_one(const char *p) { return rmdir(p); }
#endif

#define IMG_FAIL(...) do { snprintf(err,en,__VA_ARGS__); return 0; } while (0)

typedef struct {
    Disc disc;
    int file[101];          /* index of the file that holds INDEX 01 of each track */
    uint64_t offset[101];   /* byte offset of INDEX 01 in that file */
} Layout;

/* TOCA layout: data track 1, audio 2..6 with the lengths of the reference pressing (6 may have the extra
 * sector seen on the physical disc). LBAs are not compared: images place the data track differently. */
static inline int image_reference(const Disc *d)
{
    if (d->first!=1 || d->last!=6 || !(d->control[1]&4)) return 0;
    for (int t=2;t<=6;t++) {
        unsigned len=d->lba[t+1]-d->lba[t];
        if ((d->control[t]&4) || (len*2352!=track_bytes(t) && len*2352!=physical_bytes(t))) return 0;
    }
    return 1;
}

/* ---- CUE ---- */

enum { IMG_BINARY=1, IMG_WAVE=2 };
typedef struct { char name[260]; int type; } CueFile;
typedef struct { int file, audio, sector, has1; long index1, pregap; } CueTrack;
typedef struct { unsigned nfiles, first, last; CueFile files[99]; CueTrack t[100]; } Cue;

static inline int cue_word(const char **s,char *out,size_t n)
{
    const char *p=*s;
    while (*p==' ' || *p=='\t') p++;
    size_t k=0;
    if (*p=='"') {
        for (p++;*p && *p!='"';p++) { if (k+1>=n) return 0; out[k++]=*p; }
        if (*p!='"') return 0;
        p++;
    } else {
        for (;*p && *p!=' ' && *p!='\t';p++) { if (k+1>=n) return 0; out[k++]=*p; }
    }
    out[k]=0;
    *s=p;
    return k>0;
}
static inline int cue_is(const char *a,const char *b)
{
    for (;*a && *b;a++,b++) {
        char x=*a, y=*b;
        if (x>='a' && x<='z') x=(char)(x-32);
        if (x!=y) return 0;
    }
    return !*a && !*b;
}
static inline int cue_msf(const char *s,long *frames)
{
    unsigned m,sec,f;
    char tail;
    if (sscanf(s,"%u:%u:%u%c",&m,&sec,&f,&tail)!=3 || sec>=60 || f>=75 || m>99) return 0;
    *frames=((long)m*60+sec)*75+f;
    return 1;
}
/* Relative paths inside the CUE's folder only: no drive, no root, no "..". */
static inline int cue_safe(const char *n)
{
    if (!*n || n[0]=='/' || n[0]=='\\' || strchr(n,':')) return 0;
    for (const char *p=n;*p;p++) if ((unsigned char)*p<32) return 0;
    for (const char *p=n;*p;) {
        const char *q=p;
        while (*q && *q!='/' && *q!='\\') q++;
        if (q-p==2 && p[0]=='.' && p[1]=='.') return 0;
        p=*q ? q+1 : q;
    }
    return 1;
}

static int parse_cue(const char *text,Cue *c,char *err,size_t en)
{
    memset(c,0,sizeof *c);
    int file=-1, cur=0, line=0;
    if (!strncmp(text,"\xef\xbb\xbf",3)) text+=3;
    while (*text) {
        char buf[512], kw[32], a[260], b[64];
        size_t k=0;
        line++;
        while (*text && *text!='\n') { if (*text!='\r' && k+1<sizeof buf) buf[k++]=*text; text++; }
        if (*text) text++;
        buf[k]=0;
        const char *s=buf;
        if (!cue_word(&s,kw,sizeof kw)) continue;
        if (cue_is(kw,"REM") || cue_is(kw,"TITLE") || cue_is(kw,"PERFORMER") || cue_is(kw,"SONGWRITER") ||
            cue_is(kw,"CATALOG") || cue_is(kw,"CDTEXTFILE") || cue_is(kw,"FLAGS") || cue_is(kw,"ISRC")) continue;
        if (cue_is(kw,"FILE")) {
            if (!cue_word(&s,a,sizeof a) || !cue_word(&s,b,sizeof b)) IMG_FAIL("CUE linea %d: FILE incompleto",line);
            if (!cue_safe(a)) IMG_FAIL("CUE linea %d: ruta no permitida (solo archivos de la misma carpeta)",line);
            if (c->nfiles>=99) IMG_FAIL("CUE: demasiados archivos");
            int type=cue_is(b,"BINARY") ? IMG_BINARY : cue_is(b,"WAVE") ? IMG_WAVE : 0;
            if (!type) IMG_FAIL("CUE linea %d: tipo %s no compatible (solo BINARY y WAVE sin compresion)",line,b);
            file=(int)c->nfiles++;
            snprintf(c->files[file].name,sizeof c->files[file].name,"%s",a);
            c->files[file].type=type;
        } else if (cue_is(kw,"TRACK")) {
            unsigned n;
            char tail;
            if (file<0) IMG_FAIL("CUE linea %d: TRACK antes de FILE",line);
            if (!cue_word(&s,a,sizeof a) || sscanf(a,"%u%c",&n,&tail)!=1 || !n || n>99 || !cue_word(&s,b,sizeof b))
                IMG_FAIL("CUE linea %d: TRACK no valido",line);
            if (cur && !c->t[cur].has1) IMG_FAIL("CUE: la pista %d no tiene INDEX 01",cur);
            if (cur && (int)n!=cur+1) IMG_FAIL("CUE linea %d: pistas no consecutivas",line);
            CueTrack *t=&c->t[n];
            if (cue_is(b,"AUDIO")) { t->audio=1; t->sector=2352; }
            else if (cue_is(b,"MODE1/2352") || cue_is(b,"MODE2/2352")) t->sector=2352;
            else if (cue_is(b,"MODE1/2048")) t->sector=2048;
            else IMG_FAIL("CUE linea %d: modo %s no compatible",line,b);
            t->file=file;
            if (!cur) c->first=n;
            cur=(int)n;
            c->last=n;
        } else if (cue_is(kw,"INDEX") || cue_is(kw,"PREGAP")) {
            int idx=0;
            unsigned n=0;
            char tail;
            long fr;
            if (!cur) IMG_FAIL("CUE linea %d: %s antes de TRACK",line,kw);
            if (cue_is(kw,"INDEX") && (!cue_word(&s,a,sizeof a) || sscanf(a,"%u%c",&n,&tail)!=1 || n>99))
                IMG_FAIL("CUE linea %d: INDEX no valido",line);
            idx=cue_is(kw,"INDEX") ? (int)n : -1;
            if (!cue_word(&s,a,sizeof a) || !cue_msf(a,&fr)) IMG_FAIL("CUE linea %d: tiempo no valido",line);
            CueTrack *t=&c->t[cur];
            if (idx<0) {
                if (t->has1 || t->pregap) IMG_FAIL("CUE linea %d: PREGAP fuera de lugar",line);
                t->pregap=fr;
            } else if (idx==1) {
                if (t->has1) IMG_FAIL("CUE linea %d: INDEX 01 repetido",line);
                t->has1=1;
                t->index1=fr;
                t->file=file;
                if (cur>(int)c->first && c->t[cur-1].file==file && c->t[cur-1].index1>=fr)
                    IMG_FAIL("CUE linea %d: INDEX 01 fuera de orden",line);
            } else if (idx>1 && !t->has1) IMG_FAIL("CUE linea %d: INDEX %u antes de INDEX 01",line,n);
        } else IMG_FAIL("CUE linea %d: orden %s no compatible",line,kw);
    }
    if (!cur) IMG_FAIL("CUE sin pistas");
    if (!c->t[cur].has1) IMG_FAIL("CUE: la pista %d no tiene INDEX 01",cur);
    return 1;
}

/* size[i]: bytes of track data in file i (the data chunk of a WAVE), base[i]: where that data starts. */
static int layout_cue(const Cue *c,const uint64_t *size,const uint64_t *base,Layout *L,char *err,size_t en)
{
    unsigned sector[99]={0}, start[99];
    uint64_t sectors[99];
    memset(L,0,sizeof *L);
    for (unsigned t=c->first;t<=c->last;t++) {
        const CueTrack *k=&c->t[t];
        if (sector[k->file] && sector[k->file]!=(unsigned)k->sector) IMG_FAIL("CUE: tamanos de sector distintos en %s",c->files[k->file].name);
        if (c->files[k->file].type==IMG_WAVE && !k->audio) IMG_FAIL("CUE: pista de datos en un WAVE");
        sector[k->file]=(unsigned)k->sector;
    }
    unsigned total=0;
    for (unsigned i=0;i<c->nfiles;i++) {
        if (!sector[i]) IMG_FAIL("CUE: %s no contiene el inicio de ninguna pista",c->files[i].name);
        if (!size[i] || size[i]%sector[i]) IMG_FAIL("CUE: %s no tiene un numero entero de sectores",c->files[i].name);
        sectors[i]=size[i]/sector[i];
        if (sectors[i]>400000) IMG_FAIL("CUE: %s es demasiado grande",c->files[i].name);
        start[i]=total;
        total+=(unsigned)sectors[i];
    }
    unsigned gaps=0;
    L->disc.first=c->first;
    L->disc.last=c->last;
    for (unsigned t=c->first;t<=c->last;t++) {
        const CueTrack *k=&c->t[t];
        if (k->pregap) {
            if (t==c->first || c->t[t-1].audio) IMG_FAIL("CUE: PREGAP virtual en la pista %u no compatible",t);
            gaps+=(unsigned)k->pregap;
        }
        if ((uint64_t)k->index1>=sectors[k->file]) IMG_FAIL("CUE: INDEX 01 de la pista %u fuera de %s",t,c->files[k->file].name);
        L->disc.lba[t]=start[k->file]+(unsigned)k->index1+gaps;
        L->disc.control[t]=k->audio ? 0 : 4;
        L->file[t]=k->file;
        L->offset[t]=base[k->file]+(uint64_t)k->index1*sector[k->file];
        if (t>c->first && L->disc.lba[t]<=L->disc.lba[t-1]) IMG_FAIL("CUE: pistas fuera de orden");
    }
    L->disc.lba[c->last+1]=total+gaps;
    /* An audio track must be readable from its own file alone. */
    for (unsigned t=c->first;t<=c->last;t++) {
        const CueTrack *k=&c->t[t];
        uint64_t len=L->disc.lba[t+1]-L->disc.lba[t];
        if (k->audio && (uint64_t)k->index1+len>sectors[k->file])
            IMG_FAIL("CUE: la pista %u continua en otro archivo (pausa al inicio del siguiente); no compatible",t);
    }
    return 1;
}

/* ---- NRG ---- */

static inline uint64_t img_be(const unsigned char *p,int n)
{
    uint64_t v=0;
    for (int i=0;i<n;i++) v=v<<8|p[i];
    return v;
}
/* Last 12 bytes of the file. NER5: "NER5" + 64-bit offset; NERO (v1): "NERO" + 32-bit offset in the last 8. */
static inline int nrg_tail(const unsigned char t[12],uint64_t size,uint64_t *at,int *v2)
{
    uint64_t end;
    if (!memcmp(t+4,"NERO",4)) { *at=img_be(t+8,4); *v2=0; end=size-8; }
    else if (!memcmp(t,"NER5",4)) { *at=img_be(t+4,8); *v2=1; end=size-12; }
    else return 0;
    return size>=12 && *at<end && end-*at<=(1u<<20);
}
static inline int bcd(unsigned char b,unsigned *out)
{
    if ((b>>4)>9 || (b&15)>9) return 0;
    *out=(b>>4)*10u+(b&15u);
    return 1;
}

static int parse_nrg_chunks(const unsigned char *p,size_t n,int v2,uint64_t chunk_off,Layout *L,char *err,size_t en)
{
    const unsigned char *cue=NULL, *dao=NULL;
    size_t cue_len=0, dao_len=0, pos=0;
    int done=0;
    memset(L,0,sizeof *L);
    while (pos+8<=n) {
        const unsigned char *h=p+pos;
        size_t len=(size_t)img_be(h+4,4);
        if (!memcmp(h,"END!",4)) { done=1; break; }
        if (len>n-pos-8) IMG_FAIL("NRG: bloque %.4s incompleto",h);
        if (!memcmp(h,"ETNF",4) || !memcmp(h,"ETN2",4)) IMG_FAIL("NRG grabada en modo TAO: no compatible todavia");
        if (!memcmp(h,v2?"CUEX":"CUES",4)) { if (cue) IMG_FAIL("NRG con varias sesiones: no compatible"); cue=h+8; cue_len=len; }
        if (!memcmp(h,v2?"DAOX":"DAOI",4)) { if (dao) IMG_FAIL("NRG con varias sesiones: no compatible"); dao=h+8; dao_len=len; }
        pos+=8+len;
    }
    if (!done) IMG_FAIL("NRG sin bloque final");
    if (!cue || !dao) IMG_FAIL("NRG sin tabla de pistas DAO");
    if (cue_len%8) IMG_FAIL("NRG: tabla CUE no valida");
    unsigned seen[101]={0}, leadout=0, has_leadout=0;
    for (size_t i=0;i<cue_len;i+=8) {
        const unsigned char *e=cue+i;
        unsigned track, idx;
        long lba;
        if (v2) lba=(long)(int32_t)(uint32_t)img_be(e+4,4);
        else {
            if (e[4] || e[6]>=60 || e[7]>=75) IMG_FAIL("NRG: tiempo no valido");
            lba=((long)e[5]*60+e[6])*75+e[7]-150;
        }
        if (!bcd(e[2],&idx)) IMG_FAIL("NRG: indice no valido");
        if (e[1]==0xaa) { if (idx==1 && lba>0) { leadout=(unsigned)lba; has_leadout=1; } continue; }
        if (!bcd(e[1],&track) || track>99) IMG_FAIL("NRG: pista no valida");
        if (!track || idx!=1) continue;
        if (lba<0 || seen[track]) IMG_FAIL("NRG: INDEX 01 no valido en la pista %u",track);
        seen[track]=1;
        L->disc.lba[track]=(unsigned)lba;
        L->disc.control[track]=e[0]>>4;
    }
    int es=v2?42:30;
    if (dao_len<22) IMG_FAIL("NRG: bloque DAO no valido");
    unsigned first=dao[20], last=dao[21];
    if (!first || first>last || last>99 || dao_len!=22+(size_t)(last-first+1)*es) IMG_FAIL("NRG: bloque DAO no valido");
    if (!has_leadout) IMG_FAIL("NRG sin final de disco");
    L->disc.first=first;
    L->disc.last=last;
    L->disc.lba[last+1]=leadout;
    for (unsigned t=first;t<=last;t++) {
        if (!seen[t] || L->disc.lba[t+1]<=L->disc.lba[t]) IMG_FAIL("NRG: pistas fuera de orden");
        const unsigned char *e=dao+22+(t-first)*es;
        unsigned ssize=(unsigned)img_be(e+12,2);
        uint64_t start=img_be(e+(v2?26:22),v2?8:4), end=img_be(e+(v2?34:26),v2?8:4);
        uint64_t len=L->disc.lba[t+1]-L->disc.lba[t];
        if (start>=end || end>chunk_off) IMG_FAIL("NRG: posiciones de la pista %u fuera del archivo",t);
        if (!(L->disc.control[t]&4) && (ssize!=2352 || end-start!=len*2352))
            IMG_FAIL("NRG: la pista de audio %u no tiene el tamano de la tabla",t);
        L->file[t]=0;
        L->offset[t]=start;
    }
    return 1;
}

/* ---- WAV ---- */

static inline uint32_t img_le(const unsigned char *p) { return p[0]|p[1]<<8|p[2]<<16|(uint32_t)p[3]<<24; }

/* PCM 44100 Hz, stereo, 16 bit only. Other chunks (LIST, id3...) before the data are skipped. */
static int wav_pcm(const unsigned char *h,size_t n,uint64_t size,uint64_t *off,uint64_t *len)
{
    if (n<12 || memcmp(h,"RIFF",4) || memcmp(h+8,"WAVE",4)) return 0;
    int fmt=0;
    for (size_t pos=12;pos+8<=n;) {
        uint32_t cl=img_le(h+pos+4);
        if (!memcmp(h+pos,"fmt ",4)) {
            if (cl<16 || pos+24>n) return 0;
            const unsigned char *f=h+pos+8;
            if (f[0]!=1 || f[1] || f[2]!=2 || f[3] || img_le(f+4)!=44100 || img_le(f+8)!=176400 ||
                f[12]!=4 || f[13] || f[14]!=16 || f[15]) return 0;
            fmt=1;
        } else if (!memcmp(h+pos,"data",4)) {
            *off=pos+8;
            *len=cl;
            return fmt && cl && *off+cl<=size;
        }
        uint64_t next=(uint64_t)pos+8+cl+(cl&1);
        if (next>n) break; /* sizes come from the file: never wrap or move backwards */
        pos=(size_t)next;
    }
    return 0;
}
static inline int wav_track_of(uint64_t len)
{
    for (int t=2;t<=6;t++) if (len==track_bytes(t) || len==physical_bytes(t)) return t;
    return 0;
}

/* ---- reading, verification and writing ---- */

typedef struct { FILE *f[99]; const Layout *L; } ImgReader;

static int img_read(void *ctx,unsigned lba,unsigned n,unsigned char *out)
{
    ImgReader *r=ctx;
    const Disc *d=&r->L->disc;
    for (unsigned t=d->first;t<=d->last;t++) {
        if (lba<d->lba[t] || lba+n>d->lba[t+1]) continue;
        FILE *f=r->f[r->L->file[t]];
        if (!f || img_seek(f,r->L->offset[t]+(uint64_t)(lba-d->lba[t])*2352)) return -1;
        return fread(out,2352,n,f)==n ? 1 : -1;
    }
    return -1;
}

/* 0 if the joined path does not fit: then nothing is opened or written. */
static inline int img_join(char *out,size_t n,const char *dir,const char *name)
{
    int k=snprintf(out,n,"%s%c%s",dir,IMG_SEP,name);
    if (k<0 || (size_t)k>=n) return 0;
#ifndef _WIN32
    for (char *p=out+strlen(dir);*p;p++) if (*p=='\\') *p='/';
#endif
    return 1;
}

/* Fingerprints of the five tracks, aligned and with one byte order, then the five WAVs. */
static int img_write(ImgReader *r,const char *outdir,char *err,size_t en)
{
    const Disc *d=&r->L->disc;
    static unsigned char buf[16*2352];
    int swap=-1;
    for (int t=2;t<=6;t++) {
        int order, frame=0;
        if (img_read(r,d->lba[t]+746,16,buf)!=1) IMG_FAIL("no se puede leer la pista %d",t);
        if (!identify_at(buf,t,&order,&frame)) IMG_FAIL("la pista %d no coincide con la musica de TOCA",t);
        if (frame) IMG_FAIL("la pista %d esta desplazada %d muestras; no compatible todavia",t,frame);
        if (swap>=0 && order!=swap) IMG_FAIL("orden de bytes distinto entre pistas");
        swap=order;
    }
    char path[1024];
    for (int t=2;t<=6;t++) {
        char name[16];
        snprintf(name,sizeof name,"track%02d.wav",t);
        if (!img_join(path,sizeof path,outdir,name)) IMG_FAIL("ruta de destino demasiado larga");
        printf("Extrayendo %s\n",name);
        FILE *f=fopen(path,"wbx");
        int ok=f && write_track(f,img_read,r,t,d->lba[t],d->lba[t+1],swap);
        if (f && fclose(f)) ok=0;
        if (!ok) {
            for (int k=2;k<=t;k++) {
                snprintf(name,sizeof name,"track%02d.wav",k);
                if (img_join(path,sizeof path,outdir,name) && (f || k<t)) remove(path);
            }
            IMG_FAIL("no se pudo escribir track%02d.wav",t);
        }
    }
    return 1;
}

static inline int img_ext(const char *p,const char *ext)
{
    size_t a=strlen(p), b=strlen(ext);
    return a>=b && cue_is(p+a-b,ext);
}

static uint64_t img_size(FILE *f)
{
    if (fseek(f,0,SEEK_END)) return 0;
    uint64_t s=img_tell(f);
    rewind(f);
    return s;
}

static int image_layout(const char *path,Layout *L,ImgReader *r,char *err,size_t en,int *code)
{
    FILE *f=fopen(path,"rb");
    *code=8;
    if (!f) {
        const char *base=path, *q;
        for (q=path;*q;q++) if (*q=='/' || *q=='\\') base=q+1;
        IMG_FAIL("no se puede abrir %.200s",base); /* no folders in the shared report */
    }
    uint64_t size=img_size(f);
    unsigned char tail[12], iso[5]={0};
    uint64_t at;
    int v2;
    if (size>=12 && !img_seek(f,size-12) && fread(tail,1,12,f)==12 && nrg_tail(tail,size,&at,&v2)) {
        size_t n=(size_t)(size-(v2?12:8)-at);
        unsigned char *p=malloc(n);
        int ok=p && !img_seek(f,at) && fread(p,1,n,f)==n && parse_nrg_chunks(p,n,v2,at,L,err,en);
        free(p);
        if (!ok) { fclose(f); if (!*err) snprintf(err,en,"NRG ilegible"); return 0; }
        r->f[0]=f;
        return 1;
    }
    if (img_ext(path,".CUE")) {
        if (size>(1u<<20)) { fclose(f); IMG_FAIL("CUE demasiado grande"); }
        char *text=calloc(1,(size_t)size+1);
        int ok=text && !img_seek(f,0) && fread(text,1,(size_t)size,f)==size;
        fclose(f);
        static Cue c;
        if (!ok || !parse_cue(text,&c,err,en)) { free(text); if (!*err) snprintf(err,en,"CUE ilegible"); return 0; }
        free(text);
        char dir[1024];
        if ((size_t)snprintf(dir,sizeof dir,"%s",path)>=sizeof dir) IMG_FAIL("ruta demasiado larga");
        char *cut=strrchr(dir,'/'), *cut2=strrchr(dir,'\\');
        if (cut2>cut) cut=cut2;
        if (cut) *cut=0; else snprintf(dir,sizeof dir,".");
        uint64_t sizes[99], base[99];
        for (unsigned i=0;i<c.nfiles;i++) {
            char p[1300];
            if (!img_join(p,sizeof p,dir,c.files[i].name)) IMG_FAIL("ruta demasiado larga");
            r->f[i]=fopen(p,"rb");
            if (!r->f[i]) IMG_FAIL("falta %s junto al CUE",c.files[i].name);
            sizes[i]=img_size(r->f[i]);
            base[i]=0;
            if (c.files[i].type==IMG_WAVE) {
                static unsigned char h[65536];
                size_t got=fread(h,1,sizeof h,r->f[i]);
                if (!wav_pcm(h,got,sizes[i],&base[i],&sizes[i]))
                    IMG_FAIL("%.200s no es WAV PCM 44100 Hz estereo 16 bits",c.files[i].name);
            }
        }
        return layout_cue(&c,sizes,base,L,err,en);
    }
    if ((size>0x8006 && !img_seek(f,0x8001) && fread(iso,1,5,f)==5 && !memcmp(iso,"CD001",5)) || img_ext(path,".ISO")) {
        fclose(f);
        *code=6;
        IMG_FAIL("una ISO solo contiene la pista de datos: no incluye las pistas de musica. Usa el CD original, "
                 "una imagen con audio (NRG, BIN/CUE) o tus WAV");
    }
    fclose(f);
    IMG_FAIL("formato no reconocido (NRG, CUE o carpeta de WAV)");
}

static void img_close(ImgReader *r) { for (int i=0;i<99;i++) if (r->f[i]) { fclose(r->f[i]); r->f[i]=NULL; } }

/* 0 = five WAVs in outdir. 6 = ISO without audio, 5 = not the TOCA music, 8 = unreadable or unsupported. */
static int extract_image(const char *path,const char *outdir,char *err,size_t en)
{
    static Layout L;
    ImgReader r={{0},&L};
    int code;
    err[0]=0;
    if (!image_layout(path,&L,&r,err,en,&code)) { img_close(&r); return code; }
    printf("pistas=%u..%u fin=%u\n",L.disc.first,L.disc.last,L.disc.lba[L.disc.last+1]);
    if (!image_reference(&L.disc)) {
        img_close(&r);
        snprintf(err,en,"la tabla de pistas no corresponde a TOCA (se esperan datos + 5 pistas de audio)");
        return 5;
    }
    int ok=img_write(&r,outdir,err,en);
    img_close(&r);
    return ok ? 0 : 5;
}

/* Every *.wav of the folder must be one of the five tracks. The track is decided by length and fingerprint,
 * never by the file name. */
static int import_wav_dir(const char *dir,const char *outdir,char *err,size_t en)
{
    static Layout L;
    ImgReader r={{0},&L};
    char names[99][260];
    unsigned count=0;
    err[0]=0;
#ifdef _WIN32
    char pattern[1100];
    WIN32_FIND_DATAA fd;
    HANDLE h=img_join(pattern,sizeof pattern,dir,"*.wav") ? FindFirstFileA(pattern,&fd) : INVALID_HANDLE_VALUE;
    if (h!=INVALID_HANDLE_VALUE) {
        do if (!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) && img_ext(fd.cFileName,".WAV") && count<99)
            snprintf(names[count++],260,"%.259s",fd.cFileName);
        while (FindNextFileA(h,&fd));
        FindClose(h);
    }
#else
    DIR *dp=opendir(dir);
    if (dp) {
        for (struct dirent *e;(e=readdir(dp))!=NULL;)
            if (img_ext(e->d_name,".WAV") && count<99) snprintf(names[count++],260,"%.259s",e->d_name);
        closedir(dp);
    }
#endif
    if (!count) { snprintf(err,en,"no hay archivos WAV en la carpeta"); return 8; }
    memset(&L,0,sizeof L);
    int owner[7]={0};
    uint64_t lens[7]={0};
    for (unsigned i=0;i<count;i++) {
        char p[1400];
        static unsigned char h[65536];
        uint64_t off,len;
        FILE *f=img_join(p,sizeof p,dir,names[i]) ? fopen(p,"rb") : NULL;
        if (!f) { img_close(&r); snprintf(err,en,"no se puede abrir %.200s",names[i]); return 8; }
        r.f[i]=f;
        uint64_t size=img_size(f);
        size_t got=fread(h,1,sizeof h,f);
        if (!wav_pcm(h,got,size,&off,&len)) { img_close(&r); snprintf(err,en,"%.200s no es WAV PCM 44100 Hz estereo 16 bits",names[i]); return 8; }
        int t=wav_track_of(len);
        if (!t) { img_close(&r); snprintf(err,en,"%.200s no tiene la duracion de ninguna pista de TOCA",names[i]); return 5; }
        if (owner[t]) { img_close(&r); snprintf(err,en,"%.120s y %.120s parecen la misma pista %d",names[owner[t]-1],names[i],t); return 5; }
        owner[t]=(int)i+1;
        lens[t]=len;
        L.file[t]=(int)i;
        L.offset[t]=off;
    }
    for (int t=2;t<=6;t++) if (!owner[t]) { img_close(&r); snprintf(err,en,"falta la pista %d",t); return 5; }
    L.disc.first=2;
    L.disc.last=6;
    L.disc.lba[2]=music_lba[0];
    for (int t=2;t<=6;t++) L.disc.lba[t+1]=L.disc.lba[t]+(unsigned)(lens[t]/2352);
    int ok=img_write(&r,outdir,err,en);
    img_close(&r);
    return ok ? 0 : 5;
}
#endif

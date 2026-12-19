#include <windows.h>
#include <winioctl.h>
#include <ntddcdrm.h>
#include <stdio.h>
#include "cd_probe.h"
#include "cd_match.h"

static int toc(HANDLE drive,Disc *d)
{
    CDROM_READ_TOC_EX req={0};
    CDROM_TOC data={0};
    DWORD got=0;
    req.Format=CDROM_READ_TOC_EX_FORMAT_TOC;
    req.SessionTrack=0;
    if (DeviceIoControl(drive,IOCTL_CDROM_READ_TOC_EX,&req,sizeof req,
                        &data,sizeof data,&got,NULL)) {
        if (parse_disc((unsigned char *)&data,got,d) && d->lba[d->first]==0) return 1;
        printf("TOC_EX unexpected bytes=%lu first=%u last=%u\n",got,data.FirstTrack,data.LastTrack);
    } else {
        DWORD e=GetLastError();
        printf("TOC_EX error=%lu\n",e);
        if (e==ERROR_MEDIA_CHANGED || e==ERROR_NO_MEDIA_IN_DRIVE) return 0;
    }
    if (!DeviceIoControl(drive,IOCTL_CDROM_READ_TOC,NULL,0,&data,sizeof data,&got,NULL)) {
        printf("READ_TOC error=%lu\n",GetLastError());
        return 0;
    }
    if (!parse_msf((unsigned char *)&data,got,d)) {
        printf("Invalid MSF table bytes=%lu\n",got);
        return 0;
    }
    puts("Using legacy MSF table");
    return 1;
}
static int sample(HANDLE drive,unsigned lba,unsigned char *out,unsigned char *scratch)
{
    for (unsigned batch=16;batch;batch/=2) {
        unsigned i=0;
        for (;i<16;i+=batch) {
            RAW_READ_INFO req={0};
            req.DiskOffset.QuadPart=raw_offset(lba+i);
            req.SectorCount=batch;
            req.TrackMode=CDDA;
            DWORD got=0;
            BOOL ok=DeviceIoControl(drive,IOCTL_CDROM_RAW_READ,&req,sizeof req,
                                    scratch,batch*2352,&got,NULL);
            if (!ok || !read_ok(batch,got)) {
                DWORD err=ok ? 0 : GetLastError();
                printf("read lba=%u sectors=%u bytes=%lu error=%lu\n",lba+i,batch,got,err);
                if (err==ERROR_MEDIA_CHANGED || err==ERROR_NOT_READY || err==ERROR_NO_MEDIA_IN_DRIVE) return 0;
                break;
            }
            memcpy(out+2352*i,scratch,got);
        }
        if (i==16) { printf("read ok batch=%u\n",batch); return 1; }
    }
    return 0;
}
#ifndef EXTRACT_CD
static void inspect(HANDLE drive)
{
    Disc before,after;
    if (!toc(drive,&before)) return;
    if (!reference_disc(&before)) {
        printf("non-reference layout tracks=%u, no audio read\n",before.last-before.first+1);
        return;
    }
    for (unsigned t=before.first;t<=before.last;t++)
        printf("track=%u type=%s lba=%u sectors=%u\n",t,before.control[t]&4?"data":"audio",
               before.lba[t],before.lba[t+1]-before.lba[t]);
    printf("leadout=%u\n",before.lba[before.last+1]);
    static unsigned char a[16*2352],b[16*2352];
    unsigned char *scratch=VirtualAlloc(NULL,sizeof a,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    if (!scratch) { puts("allocation failed"); return; }
    int matches=0;
    for (int t=2;t<=6;t++) {
        printf("sampling track=%d\n",t);
        if (!toc(drive,&after) || !same_disc(&before,&after)) { puts("TOC changed"); break; }
        unsigned lba=before.lba[t]+746;
        if (!sample(drive,lba,a,scratch) || !sample(drive,lba,b,scratch)) break;
        if (memcmp(a,b,sizeof a)) { puts("inconsistent reads"); break; }
        matches+=match(a,t);
    }
    if (toc(drive,&after) && same_disc(&before,&after)) printf("stable TOC matches=%d/5\n",matches);
    else puts("final TOC changed or unavailable");
    VirtualFree(scratch,0,MEM_RELEASE);
}
int main(void)
{
    setvbuf(stdout,NULL,_IONBF,0);
    puts("NeoPatch M3 - CD-DA probe");
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX);
    DWORD mask=GetLogicalDrives();
    unsigned drives=0;
    for (unsigned i=0;i<26;i++) {
        char root[]="A:\\",device[]="\\\\.\\A:";
        root[0]=device[4]=(char)('A'+i);
        if (!(mask&(1u<<i)) || GetDriveTypeA(root)!=DRIVE_CDROM) continue;
        drives++;
        printf("drive=%c\n",root[0]);
        HANDLE h=CreateFileA(device,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,
                             NULL,OPEN_EXISTING,0,NULL);
        if (h==INVALID_HANDLE_VALUE) { printf("open error=%lu\n",GetLastError()); continue; }
        inspect(h);
        CloseHandle(h);
    }
    printf("drives=%u complete\n",drives);
    return 0;
}
#else
#include "cd_extract.h"
#include "cd_image.h"
typedef struct { HANDLE h; unsigned char *scratch; } Reader;
static int raw(void *ctx,unsigned lba,unsigned n,unsigned char *out)
{
    Reader *r=ctx;
    RAW_READ_INFO req={0};
    req.DiskOffset.QuadPart=raw_offset(lba);
    req.SectorCount=n;
    req.TrackMode=CDDA;
    DWORD got=0;
    if (!DeviceIoControl(r->h,IOCTL_CDROM_RAW_READ,&req,sizeof req,r->scratch,n*2352,&got,NULL)) {
        DWORD e=GetLastError();
        printf("read error=%lu lba=%u sectors=%u\n",e,lba,n);
        return (e==ERROR_MEDIA_CHANGED || e==ERROR_NOT_READY || e==ERROR_NO_MEDIA_IN_DRIVE) ? -1 : 0;
    }
    if (!read_ok(n,got)) return 0;
    memcpy(out,r->scratch,got);
    return 1;
}
static int extract(Reader *r,Disc *d)
{
    Disc current;
    unsigned char a[16*2352],b[16*2352];
    int swap=-1;
    for (int t=2;t<=6;t++) {
        unsigned lba=d->lba[t]+746;
        int order;
        if (!sample(r->h,lba,a,r->scratch) || !sample(r->h,lba,b,r->scratch) ||
            memcmp(a,b,sizeof a) || !identify(a,t,&order) || (swap>=0 && order!=swap)) {
            printf("verification failed track=%d\n",t);
            return 0;
        }
        swap=order;
    }
    for (int t=2;t<=6;t++) {
        if (!toc(r->h,&current) || !same_disc(d,&current)) return 0;
        char path[32];
        snprintf(path,sizeof path,"track%02d.wav",t);
        printf("Extrayendo %s LBA=%u\n",path,d->lba[t]);
        FILE *f=fopen(path,"wbx");
        if (!f) { perror("WAV"); return 0; }
        int ok=write_track(f,raw,r,t,d->lba[t],d->lba[t+1],swap);
        if (fclose(f) || !ok) return 0;
    }
    return toc(r->h,&current) && same_disc(d,&current);
}
int main(int argc,char **argv)
{
    setvbuf(stdout,NULL,_IONBF,0);
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX);
    if (argc==3 && (!strcmp(argv[1],"--image") || !strcmp(argv[1],"--wav"))) {
        char err[300];
        int r=!strcmp(argv[1],"--image") ? extract_image(argv[2],".",err,sizeof err)
                                         : import_wav_dir(argv[2],".",err,sizeof err);
        if (r) printf("ERROR: %s\n",err);
        else puts("OK: cinco pistas verificadas");
        return r;
    }
    int check=argc==3 && !strcmp(argv[2],"--check");
    if ((!check && argc!=2) || strlen(argv[1])!=1 || argv[1][0]<'A' || argv[1][0]>'Z') return 2;
    char device[]="\\\\.\\A:",root[]="A:\\";
    root[0]=device[4]=argv[1][0];
    if (GetDriveTypeA(root)!=DRIVE_CDROM) return 3;
    HANDLE h=CreateFileA(device,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
    if (h==INVALID_HANDLE_VALUE) { printf("open error=%lu\n",GetLastError()); return 4; }
    Disc d;
    Reader r={h,VirtualAlloc(NULL,16*2352,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)};
    int ok=r.scratch && toc(h,&d);
    if (ok) {
        printf("TOC first=%u last=%u\n",d.first,d.last);
        if (d.first==1 && d.last==6) {
            for (int i=1;i<=7;i++) printf("entry=%d flags=%u lba=%u\n",i,d.control[i],d.lba[i]);
        }
        ok=reference_disc(&d);
    }
    if (ok) {
        printf("TOC compatible drive=%c\n",root[0]);
        if (!check) ok=extract(&r,&d);
    } else puts("TOC incompatible o no disponible");
    if (r.scratch) VirtualFree(r.scratch,0,MEM_RELEASE);
    CloseHandle(h);
    return ok ? 0 : 5;
}
#endif

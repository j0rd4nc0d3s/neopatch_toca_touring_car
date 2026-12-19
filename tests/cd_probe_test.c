#include <assert.h>
#include "../tools/cd_probe.h"
static void entry(unsigned char *p, unsigned id, unsigned lba)
{
    p[1]=id==1?0x14:0x10;
    p[2]=id;
    for(int j=7;j>=4;j--,lba>>=8) p[j]=(unsigned char)lba;
}
int main(void)
{
    unsigned char raw[60]={0,58,1,6};
    Disc disc, after;
    entry(raw+4,1,0);
    for(int i=0;i<6;i++) entry(raw+12+i*8,i==5?170:i+2,music_lba[i]);
    assert(parse_disc(raw,sizeof raw,&disc) && reference_disc(&disc));
    const unsigned physical[]={209368,223972,247893,270466,295787,319367};
    for (int i=0;i<6;i++) entry(raw+12+i*8,i==5?170:i+2,physical[i]);
    assert(parse_disc(raw,60,&after) && reference_disc(&after));
    assert(!same_disc(&disc,&after));
    raw[59]++;
    assert(parse_disc(raw,60,&after) && !reference_disc(&after));
    for (int i=0;i<6;i++) entry(raw+12+i*8,i==5?170:i+2,music_lba[i]);
    assert(!parse_disc(raw,59,&after));
    raw[59]++;
    assert(parse_disc(raw,60,&after) && !reference_disc(&after) && !same_disc(&disc,&after));
    raw[59]--;
    raw[13]=0x14;
    assert(parse_disc(raw,60,&after) && !reference_disc(&after));
    raw[13]=0x10;
    raw[54]=7;
    assert(!parse_disc(raw,60,&after));
    entry(raw+52,170,1);
    assert(!parse_disc(raw,60,&after));
    raw[1]=18; raw[3]=1;
    entry(raw+12,170,5000);
    assert(parse_disc(raw,20,&after) && !reference_disc(&after));
    assert(!parse_disc(raw,0,&after));
    assert(read_ok(8,18816) && !read_ok(8,18815) && !read_ok(0,0));
    unsigned char msf[20]={0,18,1,1,0,20,1,0,0,0,2,0,0,16,170,0,0,1,2,0};
    assert(parse_msf(msf,20,&after) && after.lba[1]==0 && after.lba[2]==4500);
    msf[11]=75;
    assert(!parse_msf(msf,20,&after));
    assert(!parse_msf(msf,19,&after));
    assert(raw_offset(180006)==368652288ULL);
}

#include <assert.h>
#include "../src/music_pcm.h"
int main(void)
{
    assert(track_ms(2)==2400080 && track_ms(3)-track_ms(2)==194720);
    assert(track_bytes(4)==53091696 && track_bytes(6)==55457808);
    for(int t=2;t<=6;t++) assert(track_range(track_ms(t),track_ms(t+1))==t);
    assert(!track_range(0,0) && !track_range(track_ms(2),track_ms(4)));
    assert(gain(-32768,127)==-32768 && gain(32767,0)==0 && gain(127,70)==70);
    unsigned char h[44]={0};
    assert(!valid_wav(h,0,2));
    memcpy(h,"RIFF",4);
    memcpy(h+8,pcm_format,32);
    unsigned len=track_bytes(2), riff=len+36;
    memcpy(h+4,&riff,4);
    memcpy(h+40,&len,4);
    assert(valid_wav(h,len+44,2));
    assert(!valid_wav(h,len+43,2));
    len=55460160; riff=len+36;
    memcpy(h+4,&riff,4);
    memcpy(h+40,&len,4);
    assert(valid_wav(h,len+44,6) && !valid_wav(h,len+44,5));
    assert(!valid_wav(h,len+44+2352,6));
    h[24]=0;
    assert(!valid_wav(h,len+44,2));
}

#ifndef TF_XIDI_POLICY_H
#define TF_XIDI_POLICY_H
#include <string.h>

static inline int xidi_enabled(const char *s) { return !strcmp(s,"1"); }
static inline int xidi_complete(int di,int caps,int pos) { return di && caps && pos; }
static inline int xidi_site(const unsigned char *p, unsigned char slot)
{
    const unsigned char expected[]={0xff,0x15,slot,0x64,0x63,0};
    return !memcmp(p,expected,sizeof expected);
}
#endif

#ifndef CD_MATCH_H
#define CD_MATCH_H
#include <stdio.h>
#include <string.h>
#include "../src/sha256.h"
/* Fingerprints of 128 bytes and eight sectors at INDEX 01 + 10 seconds. */
static const char *checks[5][2]={
    {"fb8f4768fe75d7348a7014e1535a99e73aa594ea9ea364118feb3587339a8f3f",
     "a8532c47bb2158ff0d7058a2fc6ed3331f766f8ac5753ed14c1b72ad7fd57215"},
    {"97f459d94240e6092cbfc3118a29799465b9a3573e5344763f838c791ed2f9e7",
     "c8ac9d921aa048dfa9261ba79813bce01bbc12e02036fa4eef46b89fa832b982"},
    {"1f923b7e406c845a0ff086f947a962e6cb2b4c5add1176c1b21c5749a85efdc1",
     "2267248c7737d638564aa55dd41324875a693cfdfd4514e071679b06805ef36b"},
    {"58c660e8d71b0a5a2c95582bf84365683a700b9923b793caba683fc983546df9",
     "15f05c00223d85f19ec9b625f9322771c0029f668957e473fa4f3ba94eaeacbf"},
    {"077cfd8da8fd3ed3c227a633cad55eeb132e8d6c71df8150b862b91dbc77c417",
     "ef31dfe8243aa4ab1b96deaab292636081117937d69b40d4fe4c6a2a6b768ca5"},
};
static void digest(const unsigned char *p,size_t n,char *hex)
{
    uint8_t hash[32];
    tf_sha256(p,n,hash);
    tf_hex(hash,hex);
}
/* frame (optional) receives the shift in stereo frames of the match, 0 when aligned. */
static int identify_at(unsigned char *p,int t,int *swapped,int *frame)
{
    char hex[65];
    digest(p+4*2352,8*2352,hex);
    printf("track=%d sha256=%s\n",t,hex);
    for (int swap=0;swap<2;swap++) {
        if (swap) for (int i=0;i<16*2352;i+=2) {
            unsigned char b=p[i]; p[i]=p[i+1]; p[i+1]=b;
        }
        for (int i=0;i<=8*2352;i+=4) {
            digest(p+i,128,hex);
            if (strcmp(hex,checks[t-2][0])) continue;
            digest(p+i,8*2352,hex);
            if (!strcmp(hex,checks[t-2][1])) {
                printf("match track=%d swap=%d relative_frame=%d\n",t,swap,(i-4*2352)/4);
                *swapped=swap;
                if (frame) *frame=(i-4*2352)/4;
                return 1;
            }
        }
    }
    printf("track=%d no reference match within +/-2352 stereo frames\n",t);
    return 0;
}
static int identify(unsigned char *p,int t,int *swapped) { return identify_at(p,t,swapped,NULL); }
static inline int match(unsigned char *p,int t)
{
    int swapped;
    return identify(p,t,&swapped);
}
#endif

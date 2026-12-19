/* Private integration test. No sample data is written to disk. */
#include "../tools/cd_match.h"
static const long offsets[]={369005088,403353696,459615888,512707584,572262576};
int main(int argc,char **argv)
{
    FILE *f=argc==2 ? fopen(argv[1],"rb") : NULL;
    if (!f) return 1;
    unsigned char buf[16*2352];
    for (int i=0;i<5;i++) {
        for (int shift=-667;shift<=667;shift+=667) {
            if (fseek(f,offsets[i]+746*2352+4*shift,SEEK_SET) ||
                fread(buf,1,sizeof buf,f)!=sizeof buf) return 2;
            if (shift>0) for (size_t j=0;j<sizeof buf;j+=2) {
                unsigned char b=buf[j]; buf[j]=buf[j+1]; buf[j+1]=b;
            }
            if (!match(buf,i+2)) return 3;
        }
    }
    memset(buf,0,sizeof buf);
    fclose(f);
    return match(buf,2) ? 4 : 0;
}

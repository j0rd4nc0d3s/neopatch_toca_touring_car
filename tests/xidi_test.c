#include <assert.h>
#include <stdio.h>
#include "../src/xidi_policy.h"
int main(void)
{
    assert(xidi_enabled("1"));
    assert(!xidi_enabled("") && !xidi_enabled("0") && !xidi_enabled("1abc"));
    for (unsigned i=0; i<8; ++i)
        assert(xidi_complete(i&1,i&2,i&4)==(i==7));
    unsigned char code[]={0xff,0x15,0xd4,0x64,0x63,0};
    assert(xidi_site(code,0xd4));
    assert(!xidi_site(code,0xd0));
    for (int i=0; i<6; ++i) {
        code[i]^=1;
        assert(!xidi_site(code,0xd4));
        code[i]^=1;
    }
    puts("Xidi policy OK");
}

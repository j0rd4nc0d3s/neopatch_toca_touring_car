#include <assert.h>
#include "../src/music_trace.h"
int main(void)
{
    uintptr_t actual[7]={1,2,3,4,5,6,7}, expected[7]={1,2,3,4,5,6,7};
    assert(music_matches(actual,expected));
    for (int i=0;i<7;i++) {
        actual[i]++;
        assert(!music_matches(actual,expected));
        actual[i] = expected[i] = 0;
        assert(!music_matches(actual,expected));
        actual[i] = expected[i] = i+1;
    }
    char line[128];
    music_line(line,sizeof line,42,"play",2000,3000,1);
    assert(!strcmp(line,"music 42 play 2000 3000 -> 1\r\n"));
}

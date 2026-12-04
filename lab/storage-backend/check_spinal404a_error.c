#include <assert.h>
#include <string.h>
#include "spinal404a_error_fixture.h"
int main(void)
{
    const unsigned char request[20]={5,0,0x4a,0x40,0x40,0,0,0x80,
                                    1,0x0f,1,0,0,0,0,0,0xf7,0xf7,0xf7,0xf7};
    const unsigned char expected[16]={1,0,0x4a,0x40,0x40,0,0,0x80,
                                     1,0xf0,0,0,0,0,0,0};
    unsigned char out[18],before[18],mutated[20];
    memset(out,0xa5,sizeof out);
    assert(!spinal_make_error(request,20,out+1));
    assert(!memcmp(out+1,expected,16) && out[0]==0xa5 && out[17]==0xa5);
    assert(!spinal_make_error(request,12,out+1));
    memcpy(before,out,sizeof out);
    for (unsigned n=0;n<25;n++) {
        if (n==12 || n==20) continue;
        assert(spinal_make_error(request,n,out+1)==-1);
        assert(!memcmp(out,before,sizeof out));
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request,20);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);
        int accepted=spinal_make_error(mutated,20,out+1)==0;
        if ((i>=4 && i<8) || i>=12) {
            assert(accepted && !memcmp(out+5,mutated+4,4));
            assert(!memcmp(out+9,expected+8,8));
        } else assert(!accepted && !memcmp(out,before,sizeof out));
    }
    assert(spinal_make_error(NULL,20,out+1)==-1);
    assert(spinal_make_error(request,20,NULL)==-1);
    const unsigned char request_b[20]={5,0,0x4b,0x40,0x52,0,0,0x80,
                                      0xff,0xff,0xff,0xff,0,0,0,0,0,0,0xf7,0xf7};
    const unsigned char expected_b[16]={1,0,0x4b,0x40,0x52,0,0,0x80,
                                       1,0xf0,0,0,0,0,0,0};
    assert(!spinal_make_error(request_b,14,out+1));
    assert(!memcmp(out+1,expected_b,16));
    assert(!spinal_make_error(request_b,20,out+1));
    memcpy(before,out,sizeof out);
    for (unsigned n=0;n<25;n++) {
        if(n==14 || n==20) continue;
        assert(spinal_make_error(request_b,n,out+1)==-1);
        assert(!memcmp(out,before,sizeof out));
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request_b,20);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);
        int accepted=spinal_make_error(mutated,20,out+1)==0;
        if ((i>=4 && i<8) || i>=14) {
            assert(accepted && !memcmp(out+5,mutated+4,4));
            assert(!memcmp(out+9,expected_b+8,8));
        } else assert(!accepted && !memcmp(out,before,sizeof out));
    }
    return 0;
}

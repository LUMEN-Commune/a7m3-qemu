#include <assert.h>
#include <string.h>
#include "ee401b_fixture.h"
int main(void)
{
    unsigned char request[20]={5,0,0x1b,0x40,0x17,0,0,0x80,0,0,1,0,1,0,0,0};
    unsigned char out[10],before[10],state[8],mutated[20];
    memset(out,0xa5,sizeof out);memset(state,0xff,8);
    assert(!ee401b_make_completion(request,20,out+1,state));
    assert(out[0]==0xa5 && out[9]==0xa5);
    assert(!memcmp(out+1,"\1\0\x1b\x40\x17\0\0\x80",8));
    assert(!memcmp(state,request+8,8));
    memcpy(before,out,sizeof out);
    for (unsigned capacity=0;capacity<24;capacity++) {
        memset(state,0xff,8);
        int result=ee401b_make_completion(request,capacity,out+1,state);
        assert((result==0)==(capacity==16 || capacity==20));
        assert(!memcmp(out,before,sizeof out));
        if (result) assert(!memcmp(state,"\xff\xff\xff\xff\xff\xff\xff\xff",8));
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request,20);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);memset(state,0xff,8);
        int result=ee401b_make_completion(mutated,20,out+1,state);
        if ((i>=4 && i<8) || i>=16) {
            assert(result==0 && !memcmp(out+5,mutated+4,4));
            assert(!memcmp(state,request+8,8));
        } else {
            assert(result==-1 && !memcmp(out,before,sizeof out));
            assert(!memcmp(state,"\xff\xff\xff\xff\xff\xff\xff\xff",8));
        }
    }
    assert(ee401b_make_completion(NULL,20,out+1,state)==-1);
    assert(ee401b_make_completion(request,20,NULL,state)==-1);
    assert(ee401b_make_completion(request,20,out+1,NULL)==-1);
    for (unsigned mode=0;mode<3;mode++) {
        request[11]=(unsigned char)mode;
        assert(!ee401b_make_completion(request,16,out+1,state));
        assert(!memcmp(state,request+8,8));
        assert(!ee401b_make_completion(request,20,out+1,state));
        assert(!memcmp(out+1,"\1\0\x1b\x40\x17\0\0\x80",8));
    }
    for (unsigned mode=3;mode<256;mode++) {
        request[11]=(unsigned char)mode;
        memset(state,0xff,8);memcpy(before,out,sizeof out);
        assert(ee401b_make_completion(request,20,out+1,state)==-1);
        assert(!memcmp(out,before,sizeof out));
        assert(!memcmp(state,"\xff\xff\xff\xff\xff\xff\xff\xff",8));
    }
    const unsigned char continuous[20] = {
        5,0,0x1b,0x40,0x30,2,0,0x80,1,0,0,0,0,0,0,0,0xf7,0xf7,0xf7,0xf7
    };
    for (unsigned capacity=0; capacity<24; ++capacity) {
        memset(out,0xa5,sizeof out);
        memset(state,0xff,sizeof state);
        int ok=ee401b_make_completion(continuous,capacity,out+1,state)==0;
        assert(ok==(capacity==16 || capacity==20));
        if (ok) {
            assert(!memcmp(out+1,"\1\0\x1b\x40\x30\2\0\x80",8));
            assert(out[0]==0xa5 && out[9]==0xa5 && !memcmp(state,continuous+8,8));
        } else {
            for (unsigned i=0;i<sizeof out;i++) assert(out[i]==0xa5);
            for (unsigned i=0;i<sizeof state;i++) assert(state[i]==0xff);
        }
    }
    for (unsigned i=8;i<16;++i) {
        memcpy(mutated,continuous,sizeof mutated);
        mutated[i] ^= 1;
        assert(ee401b_make_completion(mutated,sizeof mutated,out+1,state)==-1);
    }
    return 0;
}

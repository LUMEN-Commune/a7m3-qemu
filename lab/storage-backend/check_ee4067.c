#include <assert.h>
#include <stdio.h>
#include "ee4067_fixture.h"
int main(void){
    unsigned char request[20]={5,0,0x67,0x40,0x1b,0,0,0x80,0,0x56,0x29,1,0,0,0,0,0xf7,0xf7,0xf7,0xf7};
    unsigned char reply[12],mode=0xff;
    const unsigned char expected[12]={1,0,0x67,0x40,0x1b,0,0,0x80,0,0xf0,0,0};
    assert(!ee4067_make_completion(request,20,reply,&mode));
    assert(mode==0 && !memcmp(reply,expected,12));
    assert(!ee4067_make_completion(request,9,reply,&mode));
    memset(request+9,0xa5,11);
    assert(!ee4067_make_completion(request,20,reply,&mode));
    for(unsigned i=0;i<9;++i){
        request[i]^=0x40;mode=0xff;memset(reply,0x33,12);
        int rc=ee4067_make_completion(request,20,reply,&mode);
        if(i>=4 && i<8){assert(!rc && !memcmp(reply+4,request+4,4));}
        else{assert(rc==-1 && mode==0xff && reply[0]==0x33);}
        request[i]^=0x40;
    }
    for(unsigned n=0;n<9;++n)assert(ee4067_make_completion(request,n,reply,&mode)==-1);
    request[8]=0xff;assert(ee4067_make_completion(request,20,reply,&mode)==-1);
    assert(ee4067_make_completion(NULL,20,reply,&mode)==-1);
    puts("EE4067 captured9B setting/token/result/allocator tail/malformed checks PASS");
    return 0;
}

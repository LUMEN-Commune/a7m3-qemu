#include <assert.h>
#include <stdio.h>
#include "ee4090_fixture.h"
int main(void){
    unsigned char request[20]={5,0,0x90,0x40,0x19,0,0,0x80,1,0xca,0x2a,1,0,0,0,0,0x18,0xfd,0x30,0x24};
    unsigned char reply[8],mode=0;
    const unsigned char expected[8]={1,0,0x90,0x40,0x19,0,0,0x80};
    assert(!ee4090_make_completion(request,20,reply,&mode));
    assert(mode==1 && !memcmp(reply,expected,8));
    assert(!ee4090_make_completion(request,9,reply,&mode));
    memset(request+9,0x5a,11);
    assert(!ee4090_make_completion(request,20,reply,&mode));
    request[4]=0xed;request[7]=0x93;
    assert(!ee4090_make_completion(request,20,reply,&mode));
    assert(!memcmp(reply+4,request+4,4));
    for(unsigned i=0;i<4;++i){
        request[i]^=0x40;mode=0xff;memset(reply,0x33,8);
        assert(ee4090_make_completion(request,20,reply,&mode)==-1);
        assert(mode==0xff && reply[0]==0x33);request[i]^=0x40;
    }
    for(unsigned n=0;n<9;++n)assert(ee4090_make_completion(request,n,reply,&mode)==-1);
    request[8]=0;assert(ee4090_make_completion(request,20,reply,&mode)==-1);
    assert(ee4090_make_completion(NULL,20,reply,&mode)==-1);
    puts("EE4090 original9B request/token echo/allocator tail/malformed checks PASS");
    return 0;
}

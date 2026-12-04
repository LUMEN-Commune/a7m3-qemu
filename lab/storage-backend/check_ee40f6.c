#include <assert.h>
#include <stdio.h>
#include "ee40f6_fixture.h"
int main(void){
    unsigned char request[20]={5,0,0xf6,0x40,0x1a,0,0,0x80,0,0,0x2c,1,0,0,0,0,0xf7,0xf7,0xf7,0xf7};
    unsigned char reply[14],state[2]={0xff,0xff};
    memset(reply,0x33,14);
    assert(!ee40f6_make_completion(request,20,reply+1,state));
    assert(!memcmp(reply+1,"\1\0\xf6\x40\x1a\0\0\x80\0\xf0\0\0",12));
    assert(reply[0]==0x33 && reply[13]==0x33 && !state[0] && !state[1]);
    assert(!ee40f6_make_completion(request,10,reply+1,state));
    memset(request+10,0xa5,10);
    assert(!ee40f6_make_completion(request,20,reply+1,state));
    request[4]=0xbc;request[7]=0x93;
    assert(!ee40f6_make_completion(request,20,reply+1,state));
    assert(!memcmp(reply+5,request+4,4));
    const unsigned positions[]={0,1,2,3,8,9};
    for(unsigned i=0;i<sizeof positions/sizeof *positions;++i){
        unsigned at=positions[i];request[at]^=0x40;state[0]=0xff;reply[1]=0x33;
        assert(ee40f6_make_completion(request,20,reply+1,state)==-1);
        assert(state[0]==0xff && reply[1]==0x33);request[at]^=0x40;
    }
    for(unsigned n=0;n<10;++n)assert(ee40f6_make_completion(request,n,reply+1,state)==-1);
    assert(ee40f6_make_completion(NULL,20,reply+1,state)==-1);
    puts("EE40F6 captured10B setting/token/result/allocator tail/malformed checks PASS");
    return 0;
}

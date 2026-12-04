#include <assert.h>
#include <stdio.h>
#include "effect_getpin_fixture.h"
int main(void){
    unsigned char req[52]={0},out[32],bad[52];uint32_t dest=0;
    const unsigned char prefix[28]={0xed,0x60,0x35,0,0xa0,0xa0,0xa0,0xa0,
       1,0,40,0,20,0,0,0,40,0,0,0,0,0x10,0,0,20,0,2,0};
    memcpy(req,prefix,28);memset(req+40,0xf7,12);
    for(unsigned i=0;i<15;++i){
        memcpy(req+28,effect_getpin_native_replies[i]+8,12);
        assert(effect_getpin_reply(req,52,out,&dest)==32 && dest==0x3560ed);
        assert(!memcmp(out,effect_getpin_native_replies[i],32));
        assert(effect_u32(out+20)==1 && effect_u32(out+24)==0x5a0048 && effect_u32(out+28)==0);
    }
    memcpy(req+28,effect_getpin_native_replies[0]+8,12);
    for(unsigned length=0;length<40;++length)assert(!effect_getpin_reply(req,length,out,&dest));
    for(unsigned k=4;k<28;++k){memcpy(bad,req,52);bad[k]^=1;assert(!effect_getpin_reply(bad,52,out,&dest));}
    memcpy(bad,req,52);memset(bad,0,4);assert(!effect_getpin_reply(bad,52,out,&dest));
    memcpy(bad,req,52);bad[36]=7;assert(!effect_getpin_reply(bad,52,out,&dest));
    puts("effect GetPin: 15 CP-produced replies; malformed, truncated and undefined requests rejected");
    return 0;
}

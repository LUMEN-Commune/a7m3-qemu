#include <assert.h>
#include <string.h>
#include "spinal_native_fixture.h"
int main(void)
{
    const unsigned char requests[2][20]={
        {5,0,0x4a,0x40,0x40,0,0,0x80,1,0x0f,1,0,0,0,0,0,0xf7,0xf7,0xf7,0xf7},
        {5,0,0x4b,0x40,0x52,0,0,0x80,0xff,0xff,0xff,0xff,0,0,0,0,0,0,0xf7,0xf7}};
    for(unsigned which=0;which<2;which++){
        unsigned length=which?12:16,req_length=which?14:12,size=99;
        struct spinal_pc_state state={0,{9,9,9,9,9}},before_state;
        unsigned char out[18],before[18],mutated[20];
        memset(out,0xa5,sizeof out);
        assert(!spinal_native_completion(requests[which],20,out+1,&size,&state));
        assert(size==length && out[0]==0xa5 && out[length+1]==0xa5);
        assert(out[1]==1 && !out[2] && out[3]==(which?0x4b:0x4a) && out[4]==0x40);
        assert(!memcmp(out+5,requests[which]+4,4));
        assert(!memcmp(out+9,"\0\xf0\0\0",4));
        if(!which)assert(!memcmp(out+13,"\xff\xff\xff\xff",4));
        assert(state.ap_claimed==1 && state.control[0]==which && state.control[1]==which);
        assert(state.control[2]==9 && state.control[3]==9 && state.control[4]==which*16);
        assert(!spinal_native_completion(requests[which],req_length,out+1,&size,&state));
        memcpy(before,out,sizeof out);before_state=state;
        for(unsigned n=0;n<25;n++){
            if(n==req_length || n==20)continue;
            size=99;
            assert(spinal_native_completion(requests[which],n,out+1,&size,&state)==-1);
            assert(size==99 && !memcmp(out,before,sizeof out) && !memcmp(&state,&before_state,sizeof state));
        }
        for(unsigned i=0;i<20;i++){
            memcpy(mutated,requests[which],20);mutated[i]^=0xff;
            memcpy(out,before,sizeof out);state=before_state;size=99;
            int accepted=spinal_native_completion(mutated,20,out+1,&size,&state)==0;
            if((i>=4 && i<8) || i>=req_length){
                assert(accepted && size==length && !memcmp(out+5,mutated+4,4));
            }else assert(!accepted && size==99 && !memcmp(out,before,sizeof out) && !memcmp(&state,&before_state,sizeof state));
        }
        assert(spinal_native_completion(NULL,20,out+1,&size,&state)==-1);
        assert(spinal_native_completion(requests[which],20,NULL,&size,&state)==-1);
        assert(spinal_native_completion(requests[which],20,out+1,NULL,&state)==-1);
        assert(spinal_native_completion(requests[which],20,out+1,&size,NULL)==-1);
    }
    return 0;
}

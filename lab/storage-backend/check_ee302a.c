#include <assert.h>
#include <string.h>
#include "ee302a_fixture.h"
int main(void)
{
    unsigned char request[20]={0,0,0x2a,0x30,0x12,0,0,0x80,0};
    unsigned char out[14],before[14],state,mutated[20];
    memset(out,0xa5,sizeof out);state=0xff;
    assert(!ee302a_make_completion(request,20,out+1,&state));
    assert(state==0 && out[0]==0xa5 && out[13]==0xa5);
    assert(!memcmp(out+1,"\1\0\x2a\x30\x12\0\0\x80\0\xf0\0\0",12));
    memcpy(before,out,sizeof out);
    for (unsigned capacity=0;capacity<24;capacity++) {
        state=0xff;
        int result=ee302a_make_completion(request,capacity,out+1,&state);
        assert((result==0)==(capacity==9 || capacity==20));
        assert(!memcmp(out,before,sizeof out));
        assert(state==(result?0xff:0));
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request,20);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);state=0xff;
        int result=ee302a_make_completion(mutated,20,out+1,&state);
        if ((i>=4 && i<8) || i>=9) {
            assert(result==0 && state==0 && !memcmp(out+5,mutated+4,4));
        } else assert(result==-1 && state==0xff && !memcmp(out,before,sizeof out));
    }
    assert(ee302a_make_completion(NULL,20,out+1,&state)==-1);
    assert(ee302a_make_completion(request,20,NULL,&state)==-1);
    assert(ee302a_make_completion(request,20,out+1,NULL)==-1);
    return 0;
}

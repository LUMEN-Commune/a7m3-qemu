#include <assert.h>
#include <string.h>
#include "ee4036_fixture.h"
int main(void)
{
    unsigned char request[20]={5,0,0x36,0x40,0xd,0,0,0x80,0,2,1,0};
    unsigned char out[14],before[14],control[4],mutated[20];
    memset(out,0xa5,sizeof out);memset(control,0xff,4);
    assert(!ee4036_make_completion(request,20,out+1,control));
    assert(out[0]==0xa5 && out[13]==0xa5);
    assert(!memcmp(out+1,"\1\0\x36\x40\x0d\0\0\x80\0\xf0\0\0",12));
    assert(!memcmp(control,request+8,4));
    memcpy(before,out,sizeof out);
    for (unsigned capacity=0;capacity<24;capacity++) {
        memset(control,0xff,4);
        int result=ee4036_make_completion(request,capacity,out+1,control);
        assert((result==0)==(capacity==12 || capacity==20));
        assert(!memcmp(out,before,sizeof out));
        if (result) assert(!memcmp(control,"\xff\xff\xff\xff",4));
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request,20);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);memset(control,0xff,4);
        int result=ee4036_make_completion(mutated,20,out+1,control);
        if ((i>=4 && i<8) || i>=12) {
            assert(result==0 && !memcmp(out+5,mutated+4,4));
            assert(!memcmp(control,request+8,4));
        } else {
            assert(result==-1 && !memcmp(out,before,sizeof out));
            assert(!memcmp(control,"\xff\xff\xff\xff",4));
        }
    }
    assert(ee4036_make_completion(NULL,20,out+1,control)==-1);
    assert(ee4036_make_completion(request,20,NULL,control)==-1);
    assert(ee4036_make_completion(request,20,out+1,NULL)==-1);
    return 0;
}

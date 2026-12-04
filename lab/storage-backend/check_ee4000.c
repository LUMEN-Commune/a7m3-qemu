#include <assert.h>
#include <string.h>
#include "ee4000_fixture.h"
int main(void)
{
    unsigned char request[52]={5,0,0,0x40,0xc,0,0,0x80,0,0,0,2,6,1,0,1,2,0,2,0,3,0,0};
    unsigned char out[14],before[14],format[15],mutated[52],untouched[15];
    memset(out,0xa5,sizeof out);memset(untouched,0xff,15);
    assert(!ee4000_make_completion(request,52,out+1,format));
    assert(out[0]==0xa5 && out[13]==0xa5);
    assert(!memcmp(out+1,"\1\0\0\x40\x0c\0\0\x80\0\xf0\0\0",12));
    assert(!memcmp(format,request+8,15));
    memcpy(before,out,sizeof out);
    for (unsigned capacity=0;capacity<56;capacity++) {
        memcpy(format,untouched,15);
        int result=ee4000_make_completion(request,capacity,out+1,format);
        assert((result==0)==(capacity==23 || capacity==52));
        assert(!memcmp(out,before,sizeof out));
        if (result) assert(!memcmp(format,untouched,15));
    }
    for (unsigned i=0;i<52;i++) {
        memcpy(mutated,request,52);mutated[i]^=0xff;
        memcpy(out,before,sizeof out);memcpy(format,untouched,15);
        int result=ee4000_make_completion(mutated,52,out+1,format);
        if ((i>=4 && i<8) || i>=23) {
            assert(result==0 && !memcmp(out+5,mutated+4,4));
            assert(!memcmp(format,request+8,15));
        } else {
            assert(result==-1 && !memcmp(out,before,sizeof out));
            assert(!memcmp(format,untouched,15));
        }
    }
    assert(ee4000_make_completion(NULL,52,out+1,format)==-1);
    assert(ee4000_make_completion(request,52,NULL,format)==-1);
    assert(ee4000_make_completion(request,52,out+1,NULL)==-1);
    return 0;
}

#include <assert.h>
#include <string.h>
#include "release4049_fixture.h"
int main(void)
{
    unsigned char request[20] = {5,0,0x49,0x40,5,0,0,0x80,0,0x80,0,0,1};
    unsigned char output[14],before[14],mutated[20];
    unsigned mask=2;
    memset(output,0xa5,sizeof output);
    assert(!release4049_make_completion(request,20,output+1,&mask));
    assert(mask==0x8002 && output[0]==0xa5 && output[13]==0xa5);
    assert(!memcmp(output+1,"\1\0\x49\x40\5\0\0\x80\0\xf0\0\0",12));
    assert(!release4049_make_completion(request,13,output+1,&mask));
    memcpy(before,output,sizeof before);
    for (unsigned size=0;size<24;size++) {
        if (size==13 || size==20) continue;
        assert(release4049_make_completion(request,size,output+1,&mask)==-1);
        assert(!memcmp(output,before,sizeof output) && mask==0x8002);
    }
    for (unsigned i=0;i<20;i++) {
        memcpy(mutated,request,sizeof request);mutated[i]^=0xff;
        mask=2;memcpy(output,before,sizeof output);
        int accepted=release4049_make_completion(mutated,20,output+1,&mask)==0;
        if ((i>=4 && i<8) || i>=13) {
            assert(accepted && mask==0x8002);
            assert(!memcmp(output+5,mutated+4,4));
        } else {
            assert(!accepted && mask==2 && !memcmp(output,before,sizeof output));
        }
    }
    assert(release4049_make_completion(NULL,20,output+1,&mask)==-1);
    assert(release4049_make_completion(request,20,NULL,&mask)==-1);
    assert(release4049_make_completion(request,20,output+1,NULL)==-1);
    memcpy(mutated,request,20);mutated[12]=0;mask=0x8002;
    assert(!release4049_make_completion(mutated,13,output+1,&mask) && mask==2);
    assert(!release4049_make_completion(mutated,20,output+1,&mask) && mask==2);
    assert(!memcmp(output+1,"\1\0\x49\x40\5\0\0\x80\0\xf0\0\0",12));
    assert(!release4049_make_completion(request,20,output+1,&mask) && mask==0x8002);
    return 0;
}

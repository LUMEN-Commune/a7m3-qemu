#include <assert.h>
#include <stdio.h>
#include "ee3036_fixture.h"
int main(void){
    unsigned char request[52]={0,0,0x36,0x30,4,0,0,0x80};
    unsigned char out[10],before[10],mutated[52];
    memset(request+24,0xf7,28);memset(out,0xa5,sizeof out);
    assert(!ee3036_make_completion(request,52,out+1));
    assert(out[0]==0xa5 && out[9]==0xa5);
    assert(!memcmp(out+1,"\1\0\x36\x30\4\0\0\x80",8));
    assert(!ee3036_make_completion(request,24,out+1));
    memcpy(before,out,sizeof out);
    assert(ee3036_make_completion(request,23,out+1)==-1);
    assert(ee3036_make_completion(request,25,out+1)==-1);
    assert(ee3036_make_completion(NULL,52,out+1)==-1);
    for(unsigned i=0;i<24;i++){
        memcpy(mutated,request,52);mutated[i]^=1;
        if(i>=4 && i<8){assert(!ee3036_make_completion(mutated,52,out+1));assert(!memcmp(out+5,mutated+4,4));memcpy(out,before,10);}
        else {assert(ee3036_make_completion(mutated,52,out+1)==-1);assert(!memcmp(out,before,10));}
    }
    unsigned char registration[20]={5,0,0xec,0x40,2,0,0,0x80,1};
    assert(ee3036_record_only_registration(registration,20));
    registration[8]=0;assert(!ee3036_record_only_registration(registration,20));
    registration[2]=0xeb;assert(ee3036_record_only_registration(registration,9));
    registration[8]=1;assert(!ee3036_record_only_registration(registration,20));
    puts("EE3036 synthetic AP-token reply, strict24B wire/tail/bounds/registrations PASS");return 0;
}

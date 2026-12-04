#include <assert.h>
#include <string.h>
#include "release9_fixture.h"
int main(void)
{
    unsigned char press[20]={5,0,0x44,0x40,0x23,1,0,0x80,9};
    unsigned char release[20]={5,0,0x45,0x40,0x24,1,0,0x80,9};
    unsigned char mutated[20];struct release9_pc_state s={0};
    assert(release9_step(press,20,&s));
    assert(s.active==1 && s.paired_latch==0 && s.downstream_pending==1 && s.last_token==0x80000123);
    assert(release9_step(release,20,&s));
    assert(s.active==1 && s.paired_latch==1 && s.downstream_pending==1 && s.last_token==0x80000124);
    struct release9_pc_state before=s;
    for(unsigned n=0;n<24;n++)if(n!=20){assert(!release9_step(press,n,&s));assert(!memcmp(&s,&before,sizeof s));}
    for(unsigned i=0;i<20;i++){
        memcpy(mutated,press,20);mutated[i]^=0xff;s=before;
        int accepted=release9_step(mutated,20,&s);
        if((i>=4 && i<=7) || i>=9){assert(accepted);}
        else {assert(!accepted);assert(!memcmp(&s,&before,sizeof s));}
    }
    memcpy(mutated,press,20);mutated[2]=0x45;s=(struct release9_pc_state){0};
    assert(release9_step(mutated,20,&s) && !s.active && !s.paired_latch && s.downstream_pending==1);
    memcpy(mutated,press,20);mutated[2]=0x46;assert(!release9_step(mutated,20,&s));
    assert(!release9_step(0,20,&s) && !release9_step(press,20,0));
    return 0;
}

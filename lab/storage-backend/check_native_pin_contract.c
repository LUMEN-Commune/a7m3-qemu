#include <assert.h>
#include <stdio.h>
#include "native_pin_contract.h"
static void put16(unsigned char *p,uint16_t x){memcpy(p,&x,2);}
static void put32(unsigned char *p,uint32_t x){memcpy(p,&x,4);}
int main(void){
    unsigned checks=0;
    for(unsigned link=0;link<4;++link)for(unsigned step=0;step<3;++step){
        uint32_t owner=link<2?0x5a0048:0x50004;
        unsigned char req[84]={0};uint16_t cmd=step==0?1:(step==1?0x100:0x8100);
        unsigned n=step==2?44:40;uint32_t queue=step==1?0xb201aa:owner;
        uint32_t source=step==0?0x3560ec:(step==1?owner:0xb201aa);
        put32(req,step==0?source:0);
        put32(req+4,0xa0a0a0a0);put16(req+8,1);put16(req+10,20+n);
        put32(req+12,20);put32(req+16,20+n);put16(req+20,0x1000);
        put16(req+22,cmd);put16(req+24,n);put16(req+26,step==0?2:1);
        put32(req+32,link<2?1:2);put32(req+36,link==1?5:(link==3?3:0));put32(req+40,owner);
        put32(req+48,link<2?2:1);put32(req+52,link%2?3:0);put32(req+56,0xb201aa);
        uint16_t decoded=0;const unsigned char *body=NULL;
        assert(pc_pin_contract(queue,source,req,sizeof req,&decoded,&body));
        assert(decoded==cmd && body==req+20);++checks;
        assert(!pc_pin_contract(queue,source,req,20+n-1,&decoded,&body));++checks;
        assert(!pc_pin_contract(queue==owner?0xb201aa:owner,source,req,sizeof req,&decoded,&body));++checks;
        const unsigned offsets[]={4,8,10,12,16,20,22,24,26,28,32,36,40,44,48,52,56};
        for(unsigned i=0;i<sizeof offsets/sizeof *offsets;++i){
            unsigned at=offsets[i];req[at]^=0x40;
            assert(!pc_pin_contract(queue,source,req,sizeof req,&decoded,&body));++checks;
            req[at]^=0x40;
        }
        if(step){assert(!pc_pin_contract(queue,source+1,req,sizeof req,&decoded,&body));++checks;}
        if(step==2){req[60]=1;assert(!pc_pin_contract(queue,source,req,sizeof req,&decoded,&body));++checks;}
    }
    for(unsigned number=0;number<=3;number+=3){
        unsigned char req[52]={0};uint16_t decoded=0;const unsigned char *body=NULL;
        put32(req,0x3560ed);put32(req+4,0xa0a0a0a0);put16(req+8,1);
        put16(req+10,40);put32(req+12,20);put32(req+16,40);
        put16(req+20,0x1000);put16(req+22,2);put16(req+24,20);put16(req+26,2);
        put32(req+32,1);put32(req+36,number);
        assert(pc_pin_contract(0xb201aa,0x3560ed,req,sizeof req,&decoded,&body));
        assert(decoded==2);++checks;
        assert(!pc_pin_contract(0x5a0048,0x3560ed,req,sizeof req,&decoded,&body));++checks;
        put32(req+36,2);assert(!pc_pin_contract(0xb201aa,0x3560ed,req,sizeof req,&decoded,&body));++checks;
        put32(req+36,number);put16(req+24,19);
        assert(!pc_pin_contract(0xb201aa,0x3560ed,req,sizeof req,&decoded,&body));++checks;
    }
    printf("native pin contract: %u bounded checks PASS\n",checks);return 0;
}

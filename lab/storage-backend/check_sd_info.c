#include <assert.h>
#include "sd_info_fixture.h"
int main(void){
    const struct pc_sd_registers r={{0xaa,0x58,0x59,0x51,0x45,0x4d,0x55,0x21,0x01,0xde,0xad,0xbe,0xef,0,0x62,0x19},{0x00,0x26,0x00,0x32,0x5f,0x59,0xe1,0xff,0xff,0xff,0xdf,0xff,0x92,0x60,0,0x41},{0x02,0x25,0x80,0,0,0,0,0},1048576};
    unsigned char out[124];memset(out,0xa5,sizeof out);memset(out,0,4);
    assert(pc_sd_info104(&r,out));assert(out[88]==0xa5 && out[8]==0xaa && out[10]==0x59 && out[11]==0x58);
    assert(!memcmp(out+12,"QEMU!",5) && out[18]==1 && out[20]==0xef && out[23]==0xde);
    assert(out[62]==0x62 && out[63]==0 && out[56]==1 && out[60]==3 && out[48]==64);
    assert(out[68]==127 && out[69]==0 && out[72]==0 && out[80]==0);
    out[0]=1;unsigned char before[124];memcpy(before,out,sizeof out);assert(!pc_sd_info104(&r,out) && !memcmp(out,before,sizeof out));
    memset(out,0xa5,sizeof out);memset(out,0,8);assert(pc_sd_info10e(&r,out));
    assert(out[116]==0xa5 && out[8]==0 && out[9]==0xff && out[10]==0xff && out[11]==0x80);
    const unsigned char cid_cache[16]={0x62,0,0xef,0xbe,0xad,0xde,1,0x21,0x55,0x4d,0x45,0x51,0x59,0x58,0xaa,0};
    const unsigned char csd_cache[16]={0,0x60,0x92,0xff,0xdf,0xff,0xff,0xff,0xe1,0x59,0x5f,0x32,0,0x26,0,0};
    const unsigned char scr_cache[8]={0,0,0,0,0,0x80,0x25,2};
    assert(!memcmp(out+12,cid_cache,16) && !memcmp(out+28,csd_cache,16) && !memcmp(out+108,scr_cache,8));
    for(unsigned i=44;i<108;++i)assert(out[i]==0);
    struct pc_sd_registers r1=r;r1.sectors=2097152;memset(out,0,sizeof out);
    assert(pc_sd_info104(&r1,out));uint32_t geometry;
    memcpy(&geometry,out+36,4);assert(geometry==2097151);
    memcpy(&geometry,out+40,4);assert(geometry==1073741824);
    out[0]=1;memcpy(before,out,sizeof out);assert(!pc_sd_info10e(&r,out) && !memcmp(out,before,sizeof out));
    assert(!pc_sd_info104(0,out) && !pc_sd_info10e(&r,0));return 0;
}

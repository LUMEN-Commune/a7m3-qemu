#ifndef A7_SD_INFO_FIXTURE_H
#define A7_SD_INFO_FIXTURE_H
#include <stdint.h>
#include <string.h>
/* Isolated 512-MiB QEMU SD profile. Kernel-observed clock=24MHz, one-bit bus,
 * max_req_size=65535 bytes, hence a 127-sector advertised transfer limit.
 * Original-driver ABI: 0x104 wrapper88, 0x10E wrapper116. No format capability
 * is advertised; successful codec handling does not establish AP filesystem
 * mount or capture completion. */
static inline void pc_sd_u16(unsigned char *p,uint16_t v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);}
static inline void pc_sd_u32(unsigned char *p,uint32_t v){p[0]=(unsigned char)v;p[1]=(unsigned char)(v>>8);p[2]=(unsigned char)(v>>16);p[3]=(unsigned char)(v>>24);}
struct pc_sd_registers { unsigned char cid[16],csd[16],scr[8]; uint32_t sectors; };
static inline int pc_sd_info104(const struct pc_sd_registers *regs,void *argument){
    uint32_t status;if(!regs || !argument)return 0;memcpy(&status,argument,4);if(status)return 0;
    unsigned char out[88]={0},*p=out+8;const unsigned char *cid=regs->cid,*csd=regs->csd;
    p[0]=cid[0];pc_sd_u16(p+2,(uint16_t)((cid[1]<<8)|cid[2]));memcpy(p+4,cid+3,5);p[10]=cid[8];
    pc_sd_u32(p+12,((uint32_t)cid[9]<<24)|((uint32_t)cid[10]<<16)|((uint32_t)cid[11]<<8)|cid[12]);
    uint32_t sectors=regs->sectors?regs->sectors:UINT32_C(1048576);
    pc_sd_u32(p+28,sectors-1);pc_sd_u32(p+32,sectors*UINT32_C(512));pc_sd_u32(p+36,0);
    pc_sd_u32(p+40,64);pc_sd_u32(p+44,24000000);p[48]=1;
    p[49]=(csd[14]>>4)&1;p[50]=(csd[14]>>5)&1;p[52]=3;
    pc_sd_u16(p+54,(uint16_t)(((cid[13]&15)<<8)|cid[14]));
    pc_sd_u32(p+60,127);memcpy(argument,out,sizeof out);return 1;
}
static inline int pc_sd_info10e(const struct pc_sd_registers *regs,void *argument){
    if(!regs || !argument)return 0;
    unsigned char *arg=argument;uint32_t status;memcpy(&status,arg+4,4);
    if(arg[0] || status)return 0;
    unsigned char out[116]={0};memcpy(out,arg,4);unsigned char *p=out+8;
    pc_sd_u32(p,0x80ffff00);
    /* Sony caches the 120 R2 field bits without the CRC/end octet, shifted
     * down 8 into native little-endian words, with a zero high byte. */
    for(unsigned i=0;i<15;++i){p[4+i]=regs->cid[14-i];p[20+i]=regs->csd[14-i];}
    /* SCR/SSR use whole-buffer reversal after DMA in the original driver. */
    for(unsigned i=0;i<8;++i)p[100+i]=regs->scr[7-i];
    memcpy(argument,out,sizeof out);return 1;
}
#endif

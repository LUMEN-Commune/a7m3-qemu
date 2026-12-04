#ifndef PC_NATIVE_PIN_CONTRACT_H
#define PC_NATIVE_PIN_CONTRACT_H
#include <stdint.h>
#include <string.h>
static uint32_t pc_pin_u32(const void *p){uint32_t n;memcpy(&n,p,4);return n;}
static uint16_t pc_pin_u16(const void *p){uint16_t n;memcpy(&n,p,2);return n;}
/* Decode only four CP-executed VEF/InfraImaging-to-TCUB link contracts. */
static int pc_pin_contract(uint32_t queue,uint32_t source,const unsigned char *req,unsigned cap,
                           uint16_t *command,const unsigned char **body){
    if(!req || cap<40 || pc_pin_u32(req+4)!=0xa0a0a0a0u ||
       pc_pin_u16(req+8)!=1 || pc_pin_u32(req+12)!=20)return 0;
    const unsigned char *b=req+20;unsigned n=pc_pin_u16(b+4);
    uint16_t cmd=pc_pin_u16(b+2),version=pc_pin_u16(b+6);
    if(pc_pin_u16(b)==0x1000 && cmd==2 && n==20 && version==2 &&
       queue==0xb201aa && pc_pin_u32(req) && pc_pin_u16(req+10)==40 &&
       pc_pin_u32(req+16)==40 && pc_pin_u32(b+8)==0 && pc_pin_u32(b+12)==1 &&
       (pc_pin_u32(b+16)==0 || pc_pin_u32(b+16)==3)){
        *command=cmd;*body=b;return 1;
    }
    if(pc_pin_u16(b)!=0x1000 || !((n==40 && (cmd==1 || cmd==0x100)) ||
       (n==44 && cmd==0x8100)) || cap<20+n || pc_pin_u16(req+10)!=20+n ||
       pc_pin_u32(req+16)!=20+n)return 0;
    if(pc_pin_u32(b+8)!=0 || pc_pin_u32(b+24)!=0 || pc_pin_u32(b+36)!=0xb201aa)return 0;
    uint32_t owner=pc_pin_u32(b+20),a=pc_pin_u32(b+16),z=pc_pin_u32(b+32);
    if(owner==0x5a0048){
        if(pc_pin_u32(b+12)!=1 || pc_pin_u32(b+28)!=2 ||
           !((a==0 && z==0) || (a==5 && z==3)))return 0;
    }else if(owner==0x50004){
        if(pc_pin_u32(b+12)!=2 || pc_pin_u32(b+28)!=1 ||
           !((a==0 && z==0) || (a==3 && z==3)))return 0;
    }else return 0;
    if(cmd==1 && !(queue==owner && version==2 && pc_pin_u32(req)!=0))return 0;
    if(cmd==0x100 && !(queue==0xb201aa && version==1 && pc_pin_u32(req)==0 && source==owner))return 0;
    if(cmd==0x8100 && !(queue==owner && version==1 && pc_pin_u32(req)==0 && source==0xb201aa && pc_pin_u32(b+40)==0))return 0;
    *command=cmd;*body=b;return 1;
}
#endif

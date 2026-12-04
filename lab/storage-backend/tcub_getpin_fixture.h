#ifndef TCUB_GETPIN_FIXTURE_H
#define TCUB_GETPIN_FIXTURE_H
#include <stdint.h>
#include <string.h>
#include "tcub_getpin_native_table.h"
static uint16_t tcub_u16(const void *p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t tcub_u32(const void *p){uint32_t v;memcpy(&v,p,4);return v;}
/* Strict 40-byte native envelope + request. OSAL may expose excess capacity. */
static unsigned tcub_getpin_reply(const unsigned char *req,unsigned cap,
                                   unsigned char out[32],uint32_t *destination){
    if(!req || !out || !destination || cap<40 || !tcub_u32(req) ||
       tcub_u32(req+4)!=0xa0a0a0a0u || tcub_u16(req+8)!=1 ||
       tcub_u16(req+10)!=40 || tcub_u32(req+12)!=20 ||
       tcub_u32(req+16)!=40 || tcub_u16(req+20)!=0x1000 ||
       tcub_u16(req+22)!=0 || tcub_u16(req+24)!=20 ||
       tcub_u16(req+26)!=2)return 0;
    for(unsigned i=0;i<8;++i){
        if(!memcmp(req+28,tcub_getpin_native_replies[i]+8,12)){
            memcpy(out,tcub_getpin_native_replies[i],32);
            *destination=tcub_u32(req);return 32;
        }
    }
    return 0;
}
#endif

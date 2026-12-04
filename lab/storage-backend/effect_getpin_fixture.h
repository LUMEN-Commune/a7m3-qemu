#ifndef EFFECT_GETPIN_FIXTURE_H
#define EFFECT_GETPIN_FIXTURE_H
#include <stdint.h>
#include <string.h>
#include "effect_getpin_native_table.h"
static uint16_t effect_u16(const void *p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t effect_u32(const void *p){uint32_t v;memcpy(&v,p,4);return v;}
/* Strict 40-byte native envelope + request. OSAL may expose excess capacity. */
static unsigned effect_getpin_reply(const unsigned char *req,unsigned cap,
                                   unsigned char out[32],uint32_t *destination){
    if(!req || !out || !destination || cap<40 || !effect_u32(req) ||
       effect_u32(req+4)!=0xa0a0a0a0u || effect_u16(req+8)!=1 ||
       effect_u16(req+10)!=40 || effect_u32(req+12)!=20 ||
       effect_u32(req+16)!=40 || effect_u16(req+20)!=0x1000 ||
       effect_u16(req+22)!=0 || effect_u16(req+24)!=20 ||
       effect_u16(req+26)!=2)return 0;
    for(unsigned i=0;i<15;++i){
        if(!memcmp(req+28,effect_getpin_native_replies[i]+8,12)){
            memcpy(out,effect_getpin_native_replies[i],32);
            *destination=effect_u32(req);return 32;
        }
    }
    return 0;
}
#endif

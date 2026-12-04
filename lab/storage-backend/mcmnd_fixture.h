#ifndef A7_MCMND_FIXTURE_H
#define A7_MCMND_FIXTURE_H
#include <stdint.h>
#include <string.h>
#define MCMND_QUEUE 0x00d9016eu
#define MCMND_FRONT_NOTIFY_BYTES 7u
struct mcmnd_fixture {
    uint32_t notify_queue;
    unsigned present_mask;
    unsigned cached_insert_pending;
};
static int mcmnd_device_present(const struct mcmnd_fixture *state,uint32_t device_id){
    return state && device_id>=0x101 && device_id<=0x103 &&
           (state->present_mask & (1u<<(device_id-0x101)));
}
/*
 * Bounded synthetic form of the original seven-byte front-media record.
 * Only the statically established type, changed-port bits and inserted bits
 * are populated.  Reserved bytes and the unverified bit-0/high-nibble fields
 * stay zero rather than being guessed.
 */
static int mcmnd_validate_insert_snapshot(const unsigned char payload[MCMND_FRONT_NOTIFY_BYTES],unsigned present_mask){
    if(!payload || !present_mask || (present_mask&~7u))return 0;
    if(payload[0]!=2 || payload[1] || payload[2] || payload[3]!=(unsigned char)present_mask)return 0;
    for(unsigned port=0;port<3;++port)
        if(payload[4+port]!=(unsigned char)((present_mask&(1u<<port))?2u:0u))return 0;
    return 1;
}
static int mcmnd_build_insert_snapshot(unsigned present_mask,unsigned char payload[MCMND_FRONT_NOTIFY_BYTES]){
    if(!payload || !present_mask || (present_mask&~7u))return 0;
    memset(payload,0,MCMND_FRONT_NOTIFY_BYTES);
    payload[0]=2;payload[3]=(unsigned char)present_mask;
    for(unsigned port=0;port<3;++port)if(present_mask&(1u<<port))payload[4+port]=2;
    return mcmnd_validate_insert_snapshot(payload,present_mask)?(int)MCMND_FRONT_NOTIFY_BYTES:0;
}
static int mcmnd_cache_file_insert(struct mcmnd_fixture *state){
    unsigned char check[MCMND_FRONT_NOTIFY_BYTES];
    if(!state || !mcmnd_build_insert_snapshot(state->present_mask,check))return 0;
    state->cached_insert_pending=1;return 1;
}
/* Consumes the cold cached snapshot once, after command 3 registered a queue. */
static int mcmnd_take_cached_insert(struct mcmnd_fixture *state,unsigned char payload[MCMND_FRONT_NOTIFY_BYTES]){
    if(!state || !payload || !state->notify_queue || !state->cached_insert_pending)return 0;
    if(!mcmnd_build_insert_snapshot(state->present_mask,payload))return 0;
    state->cached_insert_pending=0;return (int)MCMND_FRONT_NOTIFY_BYTES;
}
/* Exact runtime MediaDetect / mcmn_drv ba016807 synchronous contracts. */
static unsigned mcmnd_reply(struct mcmnd_fixture *state,const void *request,unsigned capacity,unsigned char reply[32]){
    uint32_t h[8]={0};
    if(!state || !request || !reply || capacity<28)return 0;
    memcpy(h,request,28);
    unsigned cmd=h[0],bytes=cmd==3?28:cmd==2?32:0;
    if(!bytes || capacity<bytes || h[1]!=(0x00010000u*(bytes-24)+1) || !h[2] || h[2]==MCMND_QUEUE || h[3] || h[4] || h[5])return 0;
    if(cmd==3){
        if(!h[6] || h[6]==MCMND_QUEUE || h[6]==h[2] || (state->notify_queue && state->notify_queue!=h[6]))return 0;
        state->notify_queue=h[6];
    }else{
        memcpy(h+7,(const unsigned char *)request+28,4);
        if(!state->notify_queue || h[6]<0x101 || h[6]>0x103 || h[7])return 0;
        h[7]=mcmnd_device_present(state,h[6])?3:0;
    }
    memcpy(reply,h,bytes);return bytes;
}
#endif

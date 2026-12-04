#ifndef A7_TCUB_REGENE_FIXTURE_H
#define A7_TCUB_REGENE_FIXTURE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
static const unsigned char tcub_invalid_format_reply[12]={
    0x10,0x20,0x06,0x11,0x0c,0x00,0x01,0x00,0x06,0x00,0x00,0xf1};

/* All four media/device combinations were executed in the pinned original
 * processor from cold, same-key warm, and other-key warm states.  Each keeps
 * every registered slot byte unchanged and returns F1000006. */
static int tcub_proved_invalid_format_regene(const void *request,size_t capacity,
                                             unsigned char reply[12]) {
    static const unsigned char base[24]={
        0x10,0x20,0x06,0x01,0x18,0x00,0x01,0x00,
        0x00,0x10,0x00,0x00,0x00,0x00,0x00,0x00,
        0x00,0x20,0x00,0x00,0x00,0x00,0x00,0x00};
    if(!request || !reply || capacity<sizeof base)return -1;
    const unsigned char *wire=request;
    if(memcmp(wire,base,8) ||
       (wire[8]!=0x00 && wire[8]!=0x10) ||
       memcmp(wire+9,base+9,8) ||
       (wire[17]!=0x20 && wire[17]!=0x30) ||
       memcmp(wire+18,base+18,6))return -1;
    memcpy(reply,tcub_invalid_format_reply,sizeof tcub_invalid_format_reply);
    return 0;
}

/* The explicit cold, empty TCUB table remains empty for these invalid-format
 * requests. Original CP1538F0 returns F1000006 without activating a slot.
 * This narrow fixture does not implement successful registration or capture. */
static int tcub_empty_regene(const void *request,size_t capacity,unsigned char reply[12]) {
    return tcub_proved_invalid_format_regene(request,capacity,reply);
}
#endif

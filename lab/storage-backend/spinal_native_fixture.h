#ifndef A7_SPINAL_NATIVE_FIXTURE_H
#define A7_SPINAL_NATIVE_FIXTURE_H
#include <stddef.h>
#include <string.h>
struct spinal_pc_state { unsigned char ap_claimed, control[5]; };
/* Pinned CP31A1D8/31A110 for source20002; original reply builders31C450/
 * 31C4BC independently executed in check_spinal_reply_native.py. This models
 * their protocol replies and three4118 selector/value updates on a PC, not
 * their physical controls. Restrict to the two actually observed request bodies.
 * Byte1 is not written by the native builders; choose deterministic zero. */
static int spinal_native_completion(const void *request,size_t capacity,
                                     unsigned char reply[16],unsigned *bytes,
                                     struct spinal_pc_state *state)
{
    const unsigned char *p=request;
    const unsigned char body_a[4]={1,0x0f,1,0};
    const unsigned char body_b[6]={0xff,0xff,0xff,0xff,0,0};
    unsigned char result[16]={1,0,0,0x40,0,0,0,0,0,0xf0,0,0,0xff,0xff,0xff,0xff};
    unsigned size;
    if(!p || !reply || !bytes || !state ||
       (capacity!=12 && capacity!=14 && capacity!=20))return -1;
    if(p[0]!=5 || p[1] || p[3]!=0x40)return -1;
    if(p[2]==0x4a){
        if(capacity==14 || memcmp(p+8,body_a,4))return -1;
        size=16;
    }else if(p[2]==0x4b){
        if(capacity==12 || memcmp(p+8,body_b,6))return -1;
        size=12;
    }else return -1;
    result[2]=p[2];memcpy(result+4,p+4,4);
    memcpy(reply,result,size);*bytes=size;
    state->ap_claimed=1;
    state->control[0]=state->control[1]=(p[2]==0x4b);
    state->control[4]=(p[2]==0x4b)?16:0;
    return 0;
}
#endif

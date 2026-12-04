#ifndef A7_SPINAL404A_ERROR_FIXTURE_H
#define A7_SPINAL404A_ERROR_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* Explicit negative PC scenario, not CP success emulation. The exact observed
 * 12-byte404A and14-byte404B requests are from C5BB24/C5B9C6;
 * C5B518 propagates F001 as native failure and
 * does not consume/store the +12 success-state word on that branch. No model
 * readiness/state is written by this fixture. Unknown bodies get no reply. */
static int spinal_make_error(const void *request, size_t capacity,
                                 unsigned char reply[16])
{
    const unsigned char *p=request;
    const unsigned char body_a[4]={1,0x0f,1,0};
    const unsigned char body_b[6]={0xff,0xff,0xff,0xff,0,0};
    unsigned char result[16]={1,0,0x4a,0x40,0,0,0,0,1,0xf0,0,0,0,0,0,0};
    if (!p || !reply || (capacity!=12 && capacity!=14 && capacity!=20)) return -1;
    if (p[0]!=5 || p[1] || p[3]!=0x40) return -1;
    if (p[2]==0x4a) {
        if (capacity==14 || memcmp(p+8,body_a,4)) return -1;
    } else if (p[2]==0x4b) {
        if (capacity==12 || memcmp(p+8,body_b,6)) return -1;
    } else return -1;
    result[2]=p[2];
    memcpy(result+4,p+4,4);
    memcpy(reply,result,16);
    return 0;
}
#endif

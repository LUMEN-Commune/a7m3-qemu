#ifndef A7_RELEASE4049_FIXTURE_H
#define A7_RELEASE4049_FIXTURE_H
#include <stddef.h>
#include <string.h>
#define RELEASE4049_REQUEST_QUEUE 0x00040193u
#define RELEASE4049_REPLY_QUEUE 0x00020002u
/* PC-only AP-parser fixture, not recovered CP behavior. The native cold trace
 * run20261201-061233 sends exactly 13 visible bytes via Obj B10C84, destination
 * 40193/reply20002. SequenceSetReleaseLock A2329C..A232CE reads type1,4049 and
 * result+8. Only observed mask8000/C01D boolean values0,1 are modeled here;
 * image88 cold trace also observes the native13B clear operation. */
static int release4049_make_completion(const void *request, size_t capacity,
                                       unsigned char reply[12],
                                       unsigned *virtual_lock_mask)
{
    const unsigned char *p = request;
    const unsigned char header[4] = {5,0,0x49,0x40};
    const unsigned char body[4] = {0,0x80,0,0};
    unsigned char result[12] = {1,0,0x49,0x40,0,0,0,0,0,0xf0,0,0};
    if (!p || !reply || !virtual_lock_mask ||
        (capacity != 13 && capacity != 20)) return -1;
    if (memcmp(p,header,4) || memcmp(p+8,body,4) || p[12]>1) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    if (p[12]) *virtual_lock_mask |= 0x8000u;
    else *virtual_lock_mask &= ~0x8000u;
    return 0;
}
#endif

#ifndef A7_EE401B_FIXTURE_H
#define A7_EE401B_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only capture-mode fixture. A16588 sends16 visible bytes. A16560
 * matches type1/401B only; the common router also requires token+4.
 * No result field is consumed. Observed payloads include the startup/format
 * settings and the capture-mode request after selecting continuous Hi.
 * Image 121 ordinal 135 and image 123 ordinal 83 contain the latter body. */
static int ee401b_make_completion(const void *request, size_t capacity,
                                  unsigned char reply[8],
                                  unsigned char virtual_capmode[8])
{
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0x1b,0x40};
    const unsigned char setting[8]={0,0,1,0,1,0,0,0};
    const unsigned char continuous[8]={1,0,0,0,0,0,0,0};
    unsigned char result[8]={1,0,0x1b,0x40,0,0,0,0};
    if (!p || !reply || !virtual_capmode ||
        (capacity!=16 && capacity!=20)) return -1;
    if (memcmp(p,header,4)) return -1;
    int format_matches = !memcmp(p+8,setting,3) && p[11]<=2 &&
                         !memcmp(p+12,setting+4,4);
    if (!format_matches && memcmp(p+8,continuous,sizeof continuous)) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    memcpy(virtual_capmode,p+8,8);
    return 0;
}
#endif

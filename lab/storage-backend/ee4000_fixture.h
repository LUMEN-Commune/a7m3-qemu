#ifndef A7_EE4000_FIXTURE_H
#define A7_EE4000_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only movie-format setting fixture. AD81E0 sends 23 visible bytes;
 * capacity52 is not the body size. AD7BB8..AD815E consumes only header/type
 * and result+8 from the completion. This models the single cold-run062409
 * setting, not image capture, sensor timing, or recovered CP implementation. */
static int ee4000_make_completion(const void *request,size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char virtual_format[15])
{
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0,0x40};
    const unsigned char format[15]={0,0,0,2,6,1,0,1,2,0,2,0,3,0,0};
    unsigned char result[12]={1,0,0,0x40,0,0,0,0,0,0xf0,0,0};
    if (!p || !reply || !virtual_format ||
        (capacity!=23 && capacity!=52)) return -1;
    if (memcmp(p,header,4) || memcmp(p+8,format,15)) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    memcpy(virtual_format,format,15);
    return 0;
}
#endif

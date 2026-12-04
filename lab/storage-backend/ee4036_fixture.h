#ifndef A7_EE4036_FIXTURE_H
#define A7_EE4036_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only AP-parser fixture for original StillRec7540 -> EE4036.
 * AFD88C sends12 visible bytes; AFD68C..AFD83C consumes response header
 * type1/4036 and result+8 only. Model only the observed {0,2,1,0} setting. */
static int ee4036_make_completion(const void *request, size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char virtual_control[4])
{
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0x36,0x40};
    const unsigned char setting[4]={0,2,1,0};
    unsigned char result[12]={1,0,0x36,0x40,0,0,0,0,0,0xf0,0,0};
    if (!p || !reply || !virtual_control ||
        (capacity!=12 && capacity!=20)) return -1;
    if (memcmp(p,header,4) || memcmp(p+8,setting,4)) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    memcpy(virtual_control,setting,4);
    return 0;
}
#endif

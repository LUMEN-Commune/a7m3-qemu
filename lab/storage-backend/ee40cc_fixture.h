#ifndef A7_EE40CC_FIXTURE_H
#define A7_EE40CC_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only AP-parser contract, not CP implementation. Original C5CEDC sends
 * 12 bytes for SequenceSetCrankControlMode. C5CB50 consumes type1/40CC and
 * the result dword at +8; remaining model updates use the original ObjMsg.
 * Only cold run061834's observed setting {0,1,0,0} is modeled. */
static int ee40cc_make_completion(const void *request, size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char virtual_control[4])
{
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0xcc,0x40};
    const unsigned char setting[4]={0,1,0,0};
    unsigned char result[12]={1,0,0xcc,0x40,0,0,0,0,0,0xf0,0,0};
    if (!p || !reply || !virtual_control ||
        (capacity!=12 && capacity!=20)) return -1;
    if (memcmp(p,header,4) || memcmp(p+8,setting,4)) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    memcpy(virtual_control,setting,4);
    return 0;
}
#endif

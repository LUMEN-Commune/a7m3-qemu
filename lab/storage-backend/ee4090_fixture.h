#ifndef A7_EE4090_FIXTURE_H
#define A7_EE4090_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only AP-parser notification-mode fixture. AE46CC sends exactly9B;
 * AE4694 matches type1/4090, common routing echoes the opaque token.
 * No result field is consumed. Only the observed mode1 is supported. */
static int ee4090_make_completion(const void *request,size_t capacity,
                                  unsigned char reply[8],
                                  unsigned char *virtual_notify_mode){
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0x90,0x40};
    unsigned char result[8]={1,0,0x90,0x40,0,0,0,0};
    if(!p || !reply || !virtual_notify_mode ||
       (capacity!=9 && capacity!=20) || memcmp(p,header,4) || p[8]!=1)return -1;
    memcpy(result+4,p+4,4);memcpy(reply,result,8);*virtual_notify_mode=p[8];
    return 0;
}
#endif

#ifndef A7_EE40F6_FIXTURE_H
#define A7_EE40F6_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only AP-parser image-flip setting. AD8D9C sends10B; AD8BD0
 * consumes type1/40F6 and result+8. Model the observed zero/zero setting. */
static int ee40f6_make_completion(const void *request,size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char virtual_flip[2]){
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0xf6,0x40};
    unsigned char result[12]={1,0,0xf6,0x40,0,0,0,0,0,0xf0,0,0};
    if(!p || !reply || !virtual_flip || (capacity!=10 && capacity!=20) ||
       memcmp(p,header,4) || p[8] || p[9])return -1;
    memcpy(result+4,p+4,4);memcpy(reply,result,12);memcpy(virtual_flip,p+8,2);
    return 0;
}
#endif

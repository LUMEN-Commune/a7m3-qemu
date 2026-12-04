#ifndef A7_EE302A_FIXTURE_H
#define A7_EE302A_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only FE-lock fixture. A2B20C sends 9 visible bytes; allocator residue
 * after byte8 is not protocol. A2B010 reads type1/302A and result+8 only.
 * Model only the observed unlocked setting, never arbitrary requests. */
static int ee302a_make_completion(const void *request,size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char *virtual_felock)
{
    const unsigned char *p=request;
    const unsigned char header[4]={0,0,0x2a,0x30};
    unsigned char result[12]={1,0,0x2a,0x30,0,0,0,0,0,0xf0,0,0};
    if (!p || !reply || !virtual_felock ||
        (capacity!=9 && capacity!=20)) return -1;
    if (memcmp(p,header,4) || p[8]!=0) return -1;
    memcpy(result+4,p+4,4);
    memcpy(reply,result,sizeof result);
    *virtual_felock=0;
    return 0;
}
#endif

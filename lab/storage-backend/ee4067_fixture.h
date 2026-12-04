#ifndef A7_EE4067_FIXTURE_H
#define A7_EE4067_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* PC-only AP-parser SettingLoad fixture. C5F77C sends9B; C5F5B0 reads
 * type1/4067 and result+8. AC5124 permits full uint8; only observed00 is
 * modeled here, not an invented boolean domain or a physical load result. */
static int ee4067_make_completion(const void *request,size_t capacity,
                                  unsigned char reply[12],
                                  unsigned char *virtual_setting_load){
    const unsigned char *p=request;
    const unsigned char header[4]={5,0,0x67,0x40};
    unsigned char result[12]={1,0,0x67,0x40,0,0,0,0,0,0xf0,0,0};
    if(!p || !reply || !virtual_setting_load ||
       (capacity!=9 && capacity!=20) || memcmp(p,header,4) || p[8]!=0)return -1;
    memcpy(result+4,p+4,4);memcpy(reply,result,12);*virtual_setting_load=p[8];
    return 0;
}
#endif

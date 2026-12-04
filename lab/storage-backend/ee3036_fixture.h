#ifndef A7_EE3036_FIXTURE_H
#define A7_EE3036_FIXTURE_H
#include <stddef.h>
#include <string.h>
/* Synthetic AP-parser completion only; NOT recovered CP hardware behavior.
 * Original B127A4 sends24 bytes; B126DC ignores its matched response body.
 * The common receiver needs token+4..7. Allocator tail is never parsed. */
static int ee3036_make_completion(const void *request,size_t capacity,unsigned char reply[8]){
    const unsigned char *p=request;
    static const unsigned char tail[16]={0};
    unsigned char result[8]={1,0,0x36,0x30,0,0,0,0};
    if(!p || !reply || (capacity!=24 && capacity!=52))return -1;
    if(p[0] || p[1] || p[2]!=0x36 || p[3]!=0x30 || memcmp(p+8,tail,16))return -1;
    memcpy(result+4,p+4,4);memcpy(reply,result,8);return 0;
}
/* Observed fire-and-forget nine-byte registrations; retain record-only
 * behavior while permitting the following synchronous3036 to be serviced. */
static int ee3036_record_only_registration(const void *request,size_t capacity){
    const unsigned char *p=request;
    return p && (capacity==9 || capacity==20) && p[0]==5 && p[1]==0 &&
        p[3]==0x40 && ((p[2]==0xec && p[8]==1) || (p[2]==0xeb && p[8]==0));
}
#endif

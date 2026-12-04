#include <stddef.h>

/* The compiler may emit this for bounded local-state initialization. Keep it
 * hidden in this DSO so it cannot replace the firmware's libc implementation. */
__attribute__((visibility("hidden")))
void *memset(void *destination,int value,size_t count) {
    volatile unsigned char *bytes=(volatile unsigned char *)destination;
    for (size_t index=0;index<count;++index) bytes[index]=(unsigned char)value;
    return destination;
}

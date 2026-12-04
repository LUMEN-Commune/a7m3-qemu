/* PC fixture for the original 28-byte UPM boot-factor query only.
 * The six state words are explicit fixture inputs, never measured hardware. */
#ifndef A7_UPM_BOOT_QUERY_H
#define A7_UPM_BOOT_QUERY_H
#include <stdint.h>
#include <string.h>
#define UPM_BOOT_QUEUE 0x00924127u
#define UPM_BOOT_QUERY 0x00920111u
#define UPM_BOOT_BYTES 28u
static int upm_boot_query(void *message,uint32_t capacity,const uint32_t state[6])
{
    uint32_t command;
    if(!message || !state || capacity<UPM_BOOT_BYTES)return -1;
    memcpy(&command,message,4);
    if(command!=UPM_BOOT_QUERY)return -2;
    /* Original handler copies command plus six words from its current state.
       The query command itself is preserved; there is no invented status word. */
    memcpy((unsigned char *)message+4,state,24);
    return 0;
}
#endif

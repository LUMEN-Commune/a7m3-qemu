#include <assert.h>
#include <stdio.h>
#include "upm_boot_query.h"
int main(void)
{
    const uint32_t state[6]={0x11111111,0x22222222,0x33333333,0x44444444,0x55555555,0x66666666};
    uint32_t packet[9]={UPM_BOOT_QUERY,0,0,0,0,0,0,0xdeadbeef,0xcafebabe},before[9];
    assert(upm_boot_query(packet,28,state)==0);
    assert(packet[0]==UPM_BOOT_QUERY && !memcmp(packet+1,state,24));
    assert(packet[7]==0xdeadbeef && packet[8]==0xcafebabe);
    memcpy(before,packet,sizeof packet);
    assert(upm_boot_query(packet,27,state)==-1 && !memcmp(packet,before,sizeof packet));
    packet[0]=0x00920113;memcpy(before,packet,sizeof packet);
    assert(upm_boot_query(packet,sizeof packet,state)==-2 && !memcmp(packet,before,sizeof packet));
    assert(upm_boot_query(NULL,28,state)==-1);
    assert(upm_boot_query(packet,28,NULL)==-1);
    puts("UPM_CONTRACT_HOST cases=5 passed=5 command_preserved=1 tail_untouched=1 invalid_no_write=1");
    return 0;
}

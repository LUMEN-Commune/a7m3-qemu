#ifndef A7_SD_BLOCK_FIXTURE_H
#define A7_SD_BLOCK_FIXTURE_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* Original ARM mmc_drv/libInfraMediaCommon contract: 16-byte wrapper,
 * status, user pointer, start LBA, sector count. File-backed PC card only. */
typedef int (*pc_sd_transfer_fn)(void *,uint32_t,uint64_t,size_t,int);
static inline int pc_sd_block_transfer(void *arg,uint64_t sectors,int writing,
                                      pc_sd_transfer_fn transfer,void *opaque){
    uint32_t words[4];int32_t status=0;
    if(!arg || !transfer)return 0;
    memcpy(words,arg,sizeof words);
    uint64_t lba=words[2],count=words[3];
    if(lba>=sectors || count>sectors-lba)status=-3;
    else if(count && (!words[1] || count*512u>UINT64_C(0x100000000)-words[1]))status=-1;
    else{
        uint64_t done=0;
        while(done<count){
            size_t chunk=(size_t)(count-done>127?127:count-done);
            if(transfer(opaque,words[1]+(uint32_t)(done*512u),(lba+done)*512u,chunk*512u,writing)){
                status=-1;break;
            }
            done+=chunk;
        }
    }
    memcpy(arg,&status,sizeof status);return 1;
}
#endif

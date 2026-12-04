#ifndef A7_STORAGE_CONTROL_FIXTURE_H
#define A7_STORAGE_CONTROL_FIXTURE_H
#include <stdint.h>
#include <string.h>
/* Runtime InfraMediaCommon84fed + mmc_drv17f73 contracts. Explicit PC state,
 * not card-presence, filesystem-mount, or successful-capture claims. */
struct pc_storage_control { uint32_t trace_address,trace_size; unsigned controller_started,mounted,card_connected; };
static int pc_storage_control_step(struct pc_storage_control *state,unsigned long command,void *argument){
    if(!state || !argument)return 0;
    if(command==0x20120328){
        uint32_t result=0;state->mounted=0;memcpy(argument,&result,4);return 1;
    }
    if(command==5){
        if(!state->card_connected)return 0;
        *(unsigned char *)argument=state->mounted?3:4;return 1;
    }
    uint32_t status;memcpy(&status,argument,4);
    if(status)return 0; /* Support observed initial status=0 only. */
    if(command==1 && state->card_connected && state->controller_started){
        state->mounted=1;status=0;memcpy(argument,&status,4);return 1;
    }
    if(command==4){
        uint32_t data[3];memcpy(data,argument,sizeof data);
        if(data[2]&63u)return 0;
        state->trace_address=data[1];state->trace_size=data[2];
        /* Register the descriptor in the virtual controller; preserve the
         * native caller's descriptor and report acceptance in its status. */
        data[0]=0;memcpy(argument,data,sizeof data);return 1;
    }
    if(command==0xf5){
        state->mounted=0;status=0;memcpy(argument,&status,4);return 1;
    }
    if(command==0xfa){
        unsigned char mode=((unsigned char *)argument)[4];
        if(mode>1)return 0;
        state->controller_started=mode==0;
        /* Original FA copies eight bytes IN and does not copy a result OUT. */
        return 1;
    }
    return 0;
}
#endif

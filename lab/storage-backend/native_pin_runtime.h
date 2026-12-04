#ifndef PC_NATIVE_PIN_RUNTIME_H
#define PC_NATIVE_PIN_RUNTIME_H
/* PC-only original DataflowInfraPin instances, using CP-verified descriptors.
 * Restricted to four original AP mode-0 VEF/InfraImaging->TCUB links. */
#include <stdint.h>
#include <string.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include "native_pin_contract.h"
struct pc_pin_bank {
    uint64_t pins[15][8];
    unsigned count;
    uint32_t queue;
    int (*request)(void *,const void *,uint32_t);
    int (*connect)(void *,const void *);
    int (*disconnect_request)(void *,const void *,uint32_t);
    int (*complete)(void *,const void *);
    void (*state)(void *,uint32_t *);
};
static void *pc_pin_symbol(void *lib,const char *name){
    void *p=dlsym(lib,name);if(!p){fprintf(stderr,"PIN_NATIVE_FATAL symbol=%s\n",name);exit(81);}return p;
}
static void pc_pin_init(struct pc_pin_bank *bank,void *sender,uint32_t queue,
                        const unsigned char (*table)[32],unsigned count){
    void *lib=dlopen("dataflowInfraFramework.so",RTLD_LAZY|RTLD_LOCAL);
    if(!lib || !count || count>15)exit(81);
    void (*ctor)(void *,void *,void *)=pc_pin_symbol(lib,"_ZN16DataflowInfraPinC1EPN19DefDataflowInfraPin12PIN_PROPERTYEP19DataflowInfraSender");
    bank->request=pc_pin_symbol(lib,"_ZN16DataflowInfraPin14RequestConnectEPK24_MSG_PIN_REQUEST_CONNECTj");
    bank->disconnect_request=pc_pin_symbol(lib,"_ZN16DataflowInfraPin17RequestDisconnectEPK27_MSG_PIN_REQUEST_DISCONNECTj");
    bank->connect=pc_pin_symbol(lib,"_ZN16DataflowInfraPin7ConnectEPK16_MSG_PIN_CONNECT");
    bank->complete=pc_pin_symbol(lib,"_ZN16DataflowInfraPin11ConnectCompEPK21_MSG_PIN_CONNECT_COMP");
    bank->state=pc_pin_symbol(lib,"_ZN16DataflowInfraPin11GetPinStateEPN19DefDataflowInfraPin8PinStateE");
    bank->queue=queue;bank->count=count;
    for(unsigned i=0;i<count;++i){
        uint32_t descriptor[4];memcpy(descriptor,table[i]+8,12);descriptor[3]=queue;
        ctor(bank->pins[i],descriptor,sender);
        uint32_t state=0xff;
        bank->state(bank->pins[i],&state);
        if(state!=1 ||
           memcmp((unsigned char *)bank->pins[i]+24,descriptor,16))exit(82);
    }
    fprintf(stderr,"PIN_NATIVE_INIT queue=%08x count=%u original_framework=1 synthetic=1\n",queue,count);
}
static void *pc_pin_find(struct pc_pin_bank *bank,const void *tuple){
    for(unsigned i=0;i<bank->count;++i)
        if(!memcmp((unsigned char *)bank->pins[i]+24,tuple,12))return bank->pins[i];
    return NULL;
}
static int pc_pin_reply_state(struct pc_pin_bank *bank,unsigned char reply[32]){
    void *pin=pc_pin_find(bank,reply+8);uint32_t state=0xff;
    if(!pin)return 83;
    bank->state(pin,&state);
    memcpy(reply+20,&state,4);return 0;
}
static int pc_pin_handle(struct pc_pin_bank *bank,const unsigned char *req,unsigned cap,int *result){
    uint16_t command=0;const unsigned char *body=NULL;
    if(!pc_pin_contract(bank->queue,pc_pin_u32(req-4),req,cap,&command,&body))return 0;
    void *pin=pc_pin_find(bank,body+(command==0x100?24:8));
    if(!pin){*result=84;return 1;}
    uint32_t before=0xff,after=0xff;
    bank->state(pin,&before);
    *result=0;
    if(!*result){
        if(command==1)*result=bank->request(pin,body,pc_pin_u32(req));
        else if(command==2)*result=bank->disconnect_request(pin,body,pc_pin_u32(req));
        else if(command==0x100)*result=bank->connect(pin,body);
        else *result=bank->complete(pin,body);
    }
    bank->state(pin,&after);
    fprintf(stderr,"PIN_NATIVE_HANDSHAKE queue=%08x command=%04x pin=%u before=%u after=%u native_result=%d synthetic=1\n",
            bank->queue,command,pc_pin_u32(body+(command==0x100?32:16)),before,after,*result);
    /* Native CP also returns -26 for already-unconnected outputs. It sends
     * the actual 8002/-26 completion; AP mode-0 deliberately continues. */
    if(command==2 && before==1 && after==1 && *result==-26)*result=0;
    return 1;
}
#endif

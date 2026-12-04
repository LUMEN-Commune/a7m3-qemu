/* PC-only 00050004 GetPin defaults, produced by original CP initialization/handler.
 * Unknown commands are recorded without replies. No DMM endpoint ownership. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include "camera_pin_getpin_fixture.h"
#include "native_pin_runtime.h"
#define QUEUE 0x00050004u
static void *required(void *h,const char *n){
    void *v=dlsym(h,n);if(!v){fprintf(stderr,"CAMERA_PIN_TEST_FATAL symbol=%s error=%s\n",n,dlerror());exit(71);}return v;
}
int main(int argc,char **argv){
    if((argc!=2 && argc!=3) || strcmp(argv[1],"--synthetic-native-pin-defaults"))return 64;
    int connect=argc==3 && !strcmp(argv[2],"--synthetic-pin-connect");
    if(argc==3 && !connect)return 64;
    setvbuf(stderr,NULL,_IONBF,0);
    char line[4096]={0};FILE *f=fopen("/proc/cmdline","r");
    if(!f || !fgets(line,sizeof line,f))return 65;
    fclose(f);if(!strstr(line,"a7m3_capture_id_test=1"))return 65;
    void *ipc=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_GLOBAL);if(!ipc)return 70;
    int (*init)(void)=required(ipc,"u_osal_init");
    int (*receive)(uint32_t,void **,uint32_t)=required(ipc,"osal_rcv_msg_tmo");
    int (*release)(uint32_t,void *)=required(ipc,"osal_free_msg");
    uint32_t (*size)(void *)=required(ipc,"osal_msg_size");
    if(init())return 72;
    void *df=dlopen("dataflowInfraFramework.so",RTLD_LAZY|RTLD_LOCAL);if(!df)return 73;
    void (*construct)(void *)=required(df,"_ZN16DataflowInfraMsgC1Ev");
    void (*destroy)(void *)=required(df,"_ZN16DataflowInfraMsgD1Ev");
    void (*sender_construct)(void *)=required(df,"_ZN19DataflowInfraSenderC1Ev");
    int (*set_source)(void *,uint32_t)=required(df,"_ZN16DataflowInfraMsg8SetSrcIdEj");
    int (*set_reply)(void *,uint32_t)=required(df,"_ZN16DataflowInfraMsg10SetReplyIdEj");
    int (*set_message)(void *,void *,uint16_t)=required(df,"_ZN16DataflowInfraMsg14SetDataflowMsgEPvt");
    int (*send)(void *,uint32_t,void *)=required(df,"_ZN19DataflowInfraSender9SendASyncEjP16DataflowInfraMsg");
    uint64_t sender[16]={0};sender_construct(sender);
    struct pc_pin_bank pins={0};
    if(connect)pc_pin_init(&pins,sender,QUEUE,camera_pin_getpin_native_replies,5);
    fprintf(stderr,"CAMERA_PIN_TEST_INIT queue=%08x fixture=pc-native-pin-defaults native_cp_generated=1 physical_measurement=0\n",QUEUE);
    for(unsigned ordinal=1;ordinal<=128;++ordinal){
        unsigned char *req=NULL;int status=receive(QUEUE,(void **)&req,0xffffffffu);
        if(status || !req){fprintf(stderr,"CAMERA_PIN_TEST_FATAL receive=%d\n",status);return 74;}
        uint32_t cap=size(req),dest=0;unsigned char packet[32];
        if(connect && pc_pin_handle(&pins,req,cap,&status)){
            if(release(QUEUE,req) || status)return 84;
            continue;
        }
        unsigned bytes=camera_pin_getpin_reply(req,cap,packet,&dest);
        if(bytes && connect && pc_pin_reply_state(&pins,packet))return 83;
        char hex[193]={0};
        for(uint32_t k=0;k<cap && k<96;++k)snprintf(hex+2*k,3,"%02x",req[k]);
        fprintf(stderr,"CAMERA_PIN_TEST_REQUEST ordinal=%u reply=%08x capacity=%u accepted=%u hex=%s\n",ordinal,cap>=4?camera_pin_u32(req):0,cap,bytes,hex);
        if(!bytes){fprintf(stderr,"CAMERA_PIN_TEST_UNHANDLED ordinal=%u no_reply=1\n",ordinal);if(release(QUEUE,req))return 75;continue;}
        uint64_t message[64]={0};construct(message);
        status=set_source(message,QUEUE);if(!status)status=set_reply(message,0);if(!status)status=set_message(message,packet,32);
        const unsigned char *wire=(const unsigned char *)message+16;
        if(status || camera_pin_u16(wire+10)!=52 || camera_pin_u32(wire+12)!=20 || camera_pin_u32(wire+16)!=52 || memcmp(wire+20,packet,32)){
            fprintf(stderr,"CAMERA_PIN_TEST_FATAL native_envelope=%d\n",status);destroy(message);return 76;
        }
        status=send(sender,dest,message);destroy(message);
        fprintf(stderr,"CAMERA_PIN_TEST_REPLY ordinal=%u destination=%08x command=8000 bytes=32 type=%u dir=%u num=%u state=%u native_send=%d synthetic=1\n",
          ordinal,dest,camera_pin_u32(packet+8),camera_pin_u32(packet+12),camera_pin_u32(packet+16),camera_pin_u32(packet+20),status);
        if(release(QUEUE,req) || status)return 77;
    }
    return 78;
}

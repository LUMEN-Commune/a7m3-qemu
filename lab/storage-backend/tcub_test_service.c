/* PC-only audited TCUB fixtures, on the original raw UIPC path. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include "tcub_regene_fixture.h"
#include "tcub_format3_fixture.h"
#include "tcub_getpin_fixture.h"
#include "native_pin_runtime.h"
#define QUEUE 0x00b201aau
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*allocate_fn)(uint32_t,void **,uint32_t,uint32_t);
typedef int (*send_fn)(uint32_t,void *);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
static void *required(void *lib,const char *name){
    void *p=dlsym(lib,name);
    if(!p){fprintf(stderr,"TCUB_TEST_FATAL missing=%s\n",name);exit(70);}return p;
}
static int synthetic_register(void *opaque,const struct tcub_format3_forwarded_record *record){
    (void)opaque;
    fprintf(stderr,"TCUB_TEST_SYNTHETIC_REGISTER media=%08x format=%u native_platform=0\n",record->media_id,record->rec_format);
    return 0;
}
/* The normal service owns the stateful format-3 table.  Its fallback is the
 * exact 2x2 invalid-format media/device matrix proved against original CP in
 * cold, same-key warm, and other-key warm states.  Those error replies do not
 * modify registered records or the registration count. */
static int tcub_regene_dispatch(int format3,struct tcub_format3_fixture *fixture,
    const void *request,size_t capacity,unsigned char reply[12]){
    if(!format3)return tcub_empty_regene(request,capacity,reply);
    int rc=tcub_format3_fixture_handle(fixture,request,capacity,reply);
    if(rc)rc=tcub_proved_invalid_format_regene(request,capacity,reply);
    return rc;
}
struct tcub_dataflow {
    uint64_t sender[16];
    void (*construct)(void *);
    void (*destroy)(void *);
    int (*set_source)(void *,uint32_t);
    int (*set_reply)(void *,uint32_t);
    int (*set_message)(void *,void *,uint16_t);
    int (*send)(void *,uint32_t,void *);
};
static void tcub_dataflow_init(struct tcub_dataflow *api){
    void *df=dlopen("dataflowInfraFramework.so",RTLD_LAZY|RTLD_LOCAL);
    if(!df){fprintf(stderr,"TCUB_TEST_FATAL dataflow=%s\n",dlerror());exit(78);}
    api->construct=required(df,"_ZN16DataflowInfraMsgC1Ev");
    api->destroy=required(df,"_ZN16DataflowInfraMsgD1Ev");
    api->set_source=required(df,"_ZN16DataflowInfraMsg8SetSrcIdEj");
    api->set_reply=required(df,"_ZN16DataflowInfraMsg10SetReplyIdEj");
    api->set_message=required(df,"_ZN16DataflowInfraMsg14SetDataflowMsgEPvt");
    api->send=required(df,"_ZN19DataflowInfraSender9SendASyncEjP16DataflowInfraMsg");
    void (*constructor)(void *)=required(df,"_ZN19DataflowInfraSenderC1Ev");
    constructor(api->sender);
}
static int tcub_dataflow_reply(struct tcub_dataflow *api,uint32_t dest,unsigned char packet[32]){
    uint64_t message[64]={0};api->construct(message);
    int status=api->set_source(message,QUEUE);
    if(!status)status=api->set_reply(message,0);
    if(!status)status=api->set_message(message,packet,32);
    const unsigned char *wire=(const unsigned char *)message+16;
    if(status || tcub_u16(wire+10)!=52 || tcub_u32(wire+12)!=20 || tcub_u32(wire+16)!=52 || memcmp(wire+20,packet,32)){
        api->destroy(message);return 79;
    }
    status=api->send(api->sender,dest,message);api->destroy(message);return status;
}
int main(int argc,char **argv){
    if(argc<2 || argc>4)return 64;
    int getpin=argc>=3 && !strcmp(argv[2],"--synthetic-getpin-defaults");
    if(argc>=3 && !getpin)return 64;
    int connect=argc==4 && !strcmp(argv[3],"--synthetic-pin-connect");
    if(argc==4 && !connect)return 64;
    int format3=!strcmp(argv[1],"--synthetic-regene-format3");
    if(!format3 && strcmp(argv[1],"--synthetic-regene-empty"))return 64;
    struct tcub_format3_fixture fixture;
    tcub_format3_fixture_init(&fixture,synthetic_register,NULL);
    setvbuf(stderr,NULL,_IONBF,0);
    char cmdline[4096]={0};FILE *f=fopen("/proc/cmdline","r");
    if(!f || !fgets(cmdline,sizeof cmdline,f))return 65;
    fclose(f);if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_GLOBAL);
    if(!lib){fprintf(stderr,"TCUB_TEST_FATAL load=%s\n",dlerror());return 70;}
    init_fn init=(init_fn)required(lib,"u_osal_init");
    receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    allocate_fn allocate=(allocate_fn)required(lib,"osal_valloc_msg_wait");
    send_fn send=(send_fn)required(lib,"osal_snd_msg");
    free_fn release=(free_fn)required(lib,"osal_free_msg");
    size_fn size=(size_fn)required(lib,"osal_msg_size");
    int rc=init();
    fprintf(stderr,"TCUB_TEST_INIT queue=%08x rc=%d empty_table=1 supported=%s\n",QUEUE,rc,format3?"0106_format3_synthetic_registration":"0106_invalid_format");
    if(rc)return 71;
    struct tcub_dataflow dataflow={0};
    if(getpin)tcub_dataflow_init(&dataflow);
    struct pc_pin_bank pins={0};
    if(connect)pc_pin_init(&pins,dataflow.sender,QUEUE,tcub_getpin_native_replies,8);
    for(unsigned ordinal=1;ordinal<=64;++ordinal){
        unsigned char *request=NULL;
        rc=receive(QUEUE,(void **)&request,0xffffffffu);if(rc || !request)return 72;
        uint32_t capacity=size(request),destination=0;
        if(connect && pc_pin_handle(&pins,request,capacity,&rc)){
            if(release(QUEUE,request) || rc)return 84;
            continue;
        }
        unsigned char pin_reply[32];
        if(getpin && tcub_getpin_reply(request,capacity,pin_reply,&destination)){
            if(connect && pc_pin_reply_state(&pins,pin_reply))return 83;
            rc=tcub_dataflow_reply(&dataflow,destination,pin_reply);
            fprintf(stderr,"TCUB_TEST_GETPIN ordinal=%u destination=%08x type=%u dir=%u num=%u state=%u native_send=%d synthetic=1\n",
                ordinal,destination,tcub_u32(pin_reply+8),tcub_u32(pin_reply+12),tcub_u32(pin_reply+16),tcub_u32(pin_reply+20),rc);
            if(release(QUEUE,request) || rc)return 80;
            continue;
        }
        memcpy(&destination,request-4,4);
        unsigned char completion[12];
        int accepted=destination && destination!=QUEUE &&
            !tcub_regene_dispatch(format3,&fixture,request,capacity,completion);
        char hex[129]={0};unsigned bounded=capacity<64?capacity:64;
        for(unsigned i=0;i<bounded;++i)snprintf(hex+2*i,3,"%02x",request[i]);
        fprintf(stderr,"TCUB_TEST_REQUEST ordinal=%u reply=%08x capacity=%u accepted=%d hex=%s\n",ordinal,destination,capacity,accepted,hex);
        if(!accepted){
            /* Unknown command could change the table. Stop the narrow fixture
             * rather than continue pretending it is empty. */
            release(QUEUE,request);fprintf(stderr,"TCUB_TEST_UNSUPPORTED no_reply=1\n");return 73;
        }
        unsigned char *reply=NULL;
        rc=allocate(destination,(void **)&reply,sizeof completion,1000);
        if(rc || !reply){release(QUEUE,request);return 74;}
        memcpy(reply,completion,sizeof completion);memcpy(reply-4,&(uint32_t){QUEUE},4);
        __sync_synchronize();
        rc=send(destination,reply);
        uint32_t status=0;memcpy(&status,completion+8,4);
        fprintf(stderr,"TCUB_TEST_REPLY ordinal=%u destination=%08x status=%08x send=%d register_calls=%u\n",ordinal,destination,status,rc,fixture.total_register_count);
        if(rc){release(destination,reply);release(QUEUE,request);return 75;}
        if(release(QUEUE,request))return 76;
    }
    return 77;
}

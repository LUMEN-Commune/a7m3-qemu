/* PC-only query fixture. No recording, USB, backup-property or camera writes.
 * 32-byte completion is produced by original CP code in check_mic_adf_native.py.
 * Hardware inputs are explicitly synthetic: AVIO/AIP/ZNR capability words zero.
 * Native conversions produce unsupported 0x80/0x81 fields, not blanket success.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define QUEUE 0x0058003fu
#include "mic_query_fixture.h"
static void *required(void *h,const char *n) {
    void *v=dlsym(h,n);if(!v){fprintf(stderr,"MIC_QUERY_FATAL symbol=%s error=%s\n",n,dlerror());exit(71);}return v;
}
static uint16_t u16(const void *p){uint16_t v;memcpy(&v,p,2);return v;}
static uint32_t u32(const void *p){uint32_t v;memcpy(&v,p,4);return v;}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--synthetic-audio-capabilities-absent"))return 64;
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
    fprintf(stderr,"MIC_QUERY_INIT queue=%08x fixture=pc-audio-capabilities-absent native_cp_generated=1 physical_measurement=0\n",QUEUE);
    for(unsigned ordinal=1;ordinal<=128;++ordinal){
        unsigned char *req=NULL;int status=receive(QUEUE,(void **)&req,0xffffffffu);
        if(status || !req){fprintf(stderr,"MIC_QUERY_FATAL receive=%d\n",status);return 74;}
        uint32_t cap=size(req),dest=0,offset=0,total=0;int valid=0;
        if(cap>=28){dest=u32(req);total=u16(req+10);offset=u32(req+12);
            valid=dest && u32(req+4)==0xa0a0a0a0u && u16(req+8)==1 && offset==20 && total==28 && total==u32(req+16) &&
                u16(req+20)==0x2004 && u16(req+22)==0x0128 && u16(req+24)==8 && u16(req+26)==1;}
        fprintf(stderr,"MIC_QUERY_REQUEST ordinal=%u reply=%08x capacity=%u total=%u offset=%u accepted=%d data=",ordinal,dest,cap,total,offset,valid);
        for(uint32_t k=0;k<cap && k<64;++k)fprintf(stderr,"%02x",req[k]);
        fputc('\n',stderr);
        if(!valid){fprintf(stderr,"MIC_QUERY_UNHANDLED ordinal=%u no_reply=1\n",ordinal);if(release(QUEUE,req))return 75;continue;}
        uint64_t message[64]={0};unsigned char packet[32];memcpy(packet,mic_query_fixture,32);construct(message);
        status=set_source(message,QUEUE);if(!status)status=set_reply(message,0);if(!status)status=set_message(message,packet,32);
        const unsigned char *wire=(const unsigned char *)message+16;
        if(status || u16(wire+10)!=52 || u32(wire+12)!=20 || u32(wire+16)!=52 || memcmp(wire+20,packet,32)){
            fprintf(stderr,"MIC_QUERY_FATAL native_envelope=%d\n",status);destroy(message);return 76;}
        status=send(sender,dest,message);destroy(message);
        fprintf(stderr,"MIC_QUERY_REPLY ordinal=%u destination=%08x command=8128 bytes=32 native_send=%d synthetic=1\n",ordinal,dest,status);
        if(release(QUEUE,req) || status)return 77;
    }
    return 78;
}

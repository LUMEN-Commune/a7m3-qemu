/* Explicit file-backed PC card presence fixture, not capture success. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/fs.h>
#include "mcmnd_fixture.h"
#include "virtual_sd_backing.h"
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*allocate_fn)(uint32_t,void **,uint32_t,uint32_t);
typedef int (*send_fn)(uint32_t,void *);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
static void *required(void *lib,const char *name){void *p=dlsym(lib,name);if(!p){fprintf(stderr,"MCMND_TEST_FATAL missing=%s\n",name);exit(70);}return p;}
static int mcmnd_build_dual_empty_edge(unsigned char payload[MCMND_FRONT_NOTIFY_BYTES]){
    if(!payload)return 0;
    /* Observed front-media wire shape: both physical ports changed (0x03),
     * neither marked inserted.  It is an edge, not a present-mask snapshot. */
    memset(payload,0,MCMND_FRONT_NOTIFY_BYTES);
    payload[0]=2;payload[3]=3;
    return (int)MCMND_FRONT_NOTIFY_BYTES;
}
static int mcmnd_build_dual_seated_ports(unsigned char payload[MCMND_FRONT_NOTIFY_BYTES],unsigned a,unsigned b){
    if(!payload)return 0;
    if(a!=3u || (b!=0u && b!=3u))return 0;
    memset(payload,0,MCMND_FRONT_NOTIFY_BYTES);
    payload[0]=2;payload[3]=3;payload[4]=(unsigned char)a;payload[5]=(unsigned char)b;
    return payload[0]==2 && payload[1]==0 && payload[2]==0 && payload[3]==3 &&
           payload[4]==a && payload[5]==b && payload[6]==0?(int)MCMND_FRONT_NOTIFY_BYTES:0;
}
static int mcmnd_build_dual_seated_insert(unsigned char payload[MCMND_FRONT_NOTIFY_BYTES]){
    return mcmnd_build_dual_seated_ports(payload,3u,3u);
}
static int mcmnd_send_front_notify(allocate_fn allocate,send_fn send,free_fn release,uint32_t destination,
                                   const unsigned char payload[MCMND_FRONT_NOTIFY_BYTES],int bytes){
    unsigned char *notify=NULL;int rc;
    if(!payload || bytes!=(int)MCMND_FRONT_NOTIFY_BYTES || !destination)return -1;
    rc=allocate(destination,(void **)&notify,(uint32_t)bytes,1);
    if(rc || !notify)return rc?rc:-1;
    memcpy(notify,payload,(size_t)bytes);rc=send(destination,notify);
    if(rc)release(destination,notify);
    return rc;
}
int main(int argc,char **argv){
    int register_only=argc==2 && !strcmp(argv[1],"--register-only");
    int dual_sd=argc==2 && !strcmp(argv[1],"--dual-sd");
    int dual_sd_hot_insert=argc==2 && !strcmp(argv[1],"--dual-sd-hot-insert");
    int dual_sd_insert_edge=argc==2 && !strcmp(argv[1],"--dual-sd-insert-edge");
    int card_b=argc==2 && !strncmp(argv[1],"--virtual-sd-b=",15);
    int card_a=argc==2 && !strncmp(argv[1],"--virtual-sd-a=",15);
    int card_present=card_a || card_b || dual_sd || dual_sd_hot_insert || dual_sd_insert_edge;
    uint32_t device_id=0;
    if(card_a || card_b){char *end=NULL;unsigned long parsed=strtoul(argv[1]+15,&end,0);if(!end || *end || parsed<0x101 || parsed>0x103)return 64;device_id=(uint32_t)parsed;}
    if(!register_only && !card_present)return 64;
    setvbuf(stderr,NULL,_IONBF,0);
    char text[4096];FILE *f=fopen("/proc/cmdline","r");if(!f || !fgets(text,sizeof text,f))return 65;fclose(f);
    if(!strstr(text,"a7m3_capture_id_test=1"))return 65;
    f=fopen("/proc/modules","r");if(!f)return 65;
    while(fgets(text,sizeof text,f)){
        if(!strncmp(text,"mcmn_drv ",9)){fclose(f);return 65;}
    }
    fclose(f);
    if((card_a || card_b) && !pc_verify_virtual_sd(card_a?"/dev/mmca":"/dev/mmcb")){fprintf(stderr,"MCMND_TEST_FATAL backing_card_invalid\n");return 66;}
    if((dual_sd || dual_sd_hot_insert || dual_sd_insert_edge) &&
       (!pc_verify_virtual_sd_bytes("/dev/mmca",UINT64_C(536870912)) ||
        !pc_verify_virtual_sd_bytes("/dev/mmcb",UINT64_C(1073741824)))){
        fprintf(stderr,"MCMND_TEST_FATAL dual_backing_cards_invalid\n");return 66;
    }
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_LOCAL);if(!lib)return 70;
    init_fn init=(init_fn)required(lib,"u_osal_init");receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    allocate_fn allocate=(allocate_fn)required(lib,"osal_valloc_msg_wait");send_fn send=(send_fn)required(lib,"osal_snd_msg");
    free_fn release=(free_fn)required(lib,"osal_free_msg");size_fn size=(size_fn)required(lib,"osal_msg_size");
    /* Hot-insert starts with the proven 512 MiB / device 0x101 cold query;
     * the 1 GiB device is announced only after that reply has actually sent. */
    unsigned present_mask=dual_sd?3u:dual_sd_hot_insert?1u:dual_sd_insert_edge?0u:(card_a||card_b)?1u<<(device_id-0x101):0u;
    int hot_insert_pending=dual_sd_hot_insert;
    int hot_insert_sent=0;
    int insert_edge_sent=0;
    int rc=init();if(rc)return 71;struct mcmnd_fixture state={0,present_mask,0};
    if(dual_sd && !mcmnd_cache_file_insert(&state)){fprintf(stderr,"MCMND_TEST_FATAL cached_insert_invalid\n");return 71;}
    fprintf(stderr,"MCMND_TEST_INIT queue=%08x register_only=%d dual_sd=%d dual_sd_hot_insert=%d dual_sd_insert_edge=%d sd_a=%d sd_b=%d backing_verified=%d present_mask=%x device_id=%03x\n",MCMND_QUEUE,register_only,dual_sd,dual_sd_hot_insert,dual_sd_insert_edge,card_a,card_b,card_present,present_mask,device_id);
    for(unsigned ordinal=1;ordinal<=128;++ordinal){
        unsigned char *request=NULL;rc=receive(MCMND_QUEUE,(void **)&request,0xffffffffu);if(rc || !request)return 72;
        unsigned capacity=size(request);unsigned char reply[32]={0};uint32_t cmd=0,destination=0;
        uint32_t query_device=0;
        if(capacity>=12){memcpy(&cmd,request,4);memcpy(&destination,request+8,4);}
        if(cmd==2 && capacity>=32)memcpy(&query_device,request+24,4);
        unsigned bytes=mcmnd_reply(&state,request,capacity,reply);
        char hex[129]={0};for(unsigned i=0;i<capacity && i<64;++i)snprintf(hex+2*i,3,"%02x",request[i]);
        fprintf(stderr,"MCMND_TEST_REQUEST ordinal=%u capacity=%u cmd=%u destination=%08x accepted=%u hex=%s\n",ordinal,capacity,cmd,destination,bytes,hex);
        if(!bytes){release(MCMND_QUEUE,request);fprintf(stderr,"MCMND_TEST_UNSUPPORTED no_reply=1\n");return 73;}
        if(register_only && cmd==2){release(MCMND_QUEUE,request);fprintf(stderr,"MCMND_TEST_QUERY_PROBE no_reply=1\n");continue;}
        unsigned char notify_payload[MCMND_FRONT_NOTIFY_BYTES];
        /* The legacy --dual-sd cached ordering stays byte-for-byte intact;
         * both experimental paths deliberately suppress it. */
        int notify_bytes=(cmd==3 && !dual_sd_hot_insert && !dual_sd_insert_edge)?mcmnd_take_cached_insert(&state,notify_payload):0;
        if(notify_bytes){
            unsigned char *notify=NULL;rc=allocate(state.notify_queue,(void **)&notify,(uint32_t)notify_bytes,1);
            if(rc || !notify){release(MCMND_QUEUE,request);return 74;}
            memcpy(notify,notify_payload,(size_t)notify_bytes);rc=send(state.notify_queue,notify);
            fprintf(stderr,"MCMND_TEST_NOTIFY ordinal=%u bytes=%d destination=%08x hex=%02x%02x%02x%02x%02x%02x%02x send=%d before_reply=1\n",
                    ordinal,notify_bytes,state.notify_queue,notify_payload[0],notify_payload[1],notify_payload[2],
                    notify_payload[3],notify_payload[4],notify_payload[5],notify_payload[6],rc);
            if(rc){release(state.notify_queue,notify);release(MCMND_QUEUE,request);return 75;}
        }
        if(dual_sd_insert_edge && !insert_edge_sent && cmd==3){
            int edge_bytes=mcmnd_build_dual_empty_edge(notify_payload);
            if(!edge_bytes){release(MCMND_QUEUE,request);return 75;}
            unsigned char *edge_notify=NULL;
            rc=allocate(state.notify_queue,(void **)&edge_notify,(uint32_t)edge_bytes,1);
            if(rc || !edge_notify){release(MCMND_QUEUE,request);return 74;}
            memcpy(edge_notify,notify_payload,(size_t)edge_bytes);rc=send(state.notify_queue,edge_notify);
            fprintf(stderr,"MCMND_TEST_INSERT_EDGE_EMPTY ordinal=%u before_register_reply=1 bytes=%d destination=%08x present_mask=%x hex=%02x%02x%02x%02x%02x%02x%02x send=%d\n",
                    ordinal,edge_bytes,state.notify_queue,state.present_mask,
                    notify_payload[0],notify_payload[1],notify_payload[2],notify_payload[3],notify_payload[4],notify_payload[5],notify_payload[6],rc);
            if(rc){release(state.notify_queue,edge_notify);release(MCMND_QUEUE,request);return 75;}
        }
        unsigned char *out=NULL;rc=allocate(destination,(void **)&out,bytes,1);if(rc || !out){release(MCMND_QUEUE,request);return 74;}
        memcpy(out,reply,bytes);rc=send(destination,out);
        uint32_t payload;memcpy(&payload,reply+bytes-4,4);
        fprintf(stderr,"MCMND_TEST_REPLY ordinal=%u cmd=%u bytes=%u destination=%08x result=0 payload=%08x send=%d\n",ordinal,cmd,bytes,destination,payload,rc);
        if(rc){release(destination,out);release(MCMND_QUEUE,request);return 75;}
        if(dual_sd_insert_edge && !insert_edge_sent && cmd==3){
            /* The original cmd3 reply has sent; now publish both verified
             * backing cards as inserted, once, without touching readiness. */
            unsigned char edge_insert[MCMND_FRONT_NOTIFY_BYTES];
            state.present_mask=3u;
            int edge_bytes=mcmnd_build_dual_seated_insert(edge_insert);
            if(!edge_bytes){release(MCMND_QUEUE,request);return 75;}
            unsigned char *edge_notify=NULL;
            rc=allocate(state.notify_queue,(void **)&edge_notify,(uint32_t)edge_bytes,1);
            if(rc || !edge_notify){release(MCMND_QUEUE,request);return 74;}
            memcpy(edge_notify,edge_insert,(size_t)edge_bytes);rc=send(state.notify_queue,edge_notify);
            fprintf(stderr,"MCMND_TEST_INSERT_EDGE_FULL ordinal=%u after_register_reply=1 bytes=%d destination=%08x present_mask=%x hex=%02x%02x%02x%02x%02x%02x%02x send=%d\n",
                    ordinal,edge_bytes,state.notify_queue,state.present_mask,
                    edge_insert[0],edge_insert[1],edge_insert[2],edge_insert[3],edge_insert[4],edge_insert[5],edge_insert[6],rc);
            if(rc){release(state.notify_queue,edge_notify);release(MCMND_QUEUE,request);return 75;}
            insert_edge_sent=1;
        }
        if(hot_insert_pending && !hot_insert_sent && cmd==2 && query_device==0x101){
            /* No cold 7B is sent: preserve the proven 133 0x101 query path.
             * Only after its reply send succeeds do the two seated edges fire. */
            unsigned char hot_a_only[MCMND_FRONT_NOTIFY_BYTES];
            unsigned char hot_full[MCMND_FRONT_NOTIFY_BYTES];
            int hot_bytes=mcmnd_build_dual_seated_ports(hot_a_only,3u,0u);
            if(!hot_bytes){release(MCMND_QUEUE,request);return 75;}
            rc=mcmnd_send_front_notify(allocate,send,release,state.notify_queue,hot_a_only,hot_bytes);
            fprintf(stderr,"MCMND_TEST_HOT_A_ONLY ordinal=%u after_cmd2_device=%03x bytes=%d destination=%08x hex=%02x%02x%02x%02x%02x%02x%02x send=%d\n",
                    ordinal,query_device,hot_bytes,state.notify_queue,
                    hot_a_only[0],hot_a_only[1],hot_a_only[2],hot_a_only[3],hot_a_only[4],hot_a_only[5],hot_a_only[6],rc);
            if(rc){release(MCMND_QUEUE,request);return 75;}
            state.present_mask=3u;
            hot_bytes=mcmnd_build_dual_seated_insert(hot_full);
            if(!hot_bytes){release(MCMND_QUEUE,request);return 75;}
            rc=mcmnd_send_front_notify(allocate,send,release,state.notify_queue,hot_full,hot_bytes);
            fprintf(stderr,"MCMND_TEST_HOT_INSERT ordinal=%u after_cmd2_device=%03x bytes=%d destination=%08x present_mask=%x hex=%02x%02x%02x%02x%02x%02x%02x send=%d\n",
                    ordinal,query_device,hot_bytes,state.notify_queue,state.present_mask,
                    hot_full[0],hot_full[1],hot_full[2],hot_full[3],hot_full[4],hot_full[5],hot_full[6],rc);
            if(rc){release(MCMND_QUEUE,request);return 75;}
            hot_insert_sent=1;
        }
        if(release(MCMND_QUEUE,request))return 76;
    }
    return 77;
}

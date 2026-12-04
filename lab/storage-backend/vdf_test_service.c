/* Isolated PC display endpoint. Uses original Dataflow constructors and sender.
 * Panel state is an explicit synthetic fixture, not physical display evidence. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "vdf_completion_contract.h"
#define QUEUE 0x59000Eu
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
typedef void (*constructor_fn)(void *);
typedef int (*set_id_fn)(void *,uint32_t);
typedef int (*set_msg_fn)(void *,void *,uint16_t);
typedef int (*send_async_fn)(void *,uint32_t,void *);
static void *required(void *lib,const char *name) {
    void *p=dlsym(lib,name);
    if(!p) { fprintf(stderr,"VDF_TEST_FATAL missing=%s error=%s\n",name,dlerror());exit(71); }
    return p;
}
static uint16_t u16(const void *p) { uint16_t v;memcpy(&v,p,2);return v; }
static uint32_t u32(const void *p) { uint32_t v;memcpy(&v,p,4);return v; }
static void put16(void *p,uint16_t v) { memcpy(p,&v,2); }
/* CP17F66C stores this 16-byte descriptor; SubsystemAccessor6F6626 retains
 * its converted pointer. This pending-frame backend retains the opaque raw
 * pointer and never frees the AP-owned allocation or claims it was drawn. */
static unsigned char pc_focus_info[16];
static unsigned pc_focus_info_generation;
#include "vdf_yuv_layout.h"
int main(int argc,char **argv) {
    const char *prefix="--synthetic-panel-state=";
    if(argc<2 || argc>7 || strncmp(argv[1],prefix,strlen(prefix)))return 64;
    const char *input=argv[1]+strlen(prefix);
    if(strlen(input)!=5 || strspn(input,"01")!=5)return 64;
    unsigned char panel[5];for(unsigned i=0;i<5;++i)panel[i]=(unsigned char)(input[i]-'0');
    const char *aspect=NULL,*aspect_prefix="--synthetic-panel-aspect=";
    int black_frame=0,focus_idle=0,focus_pending=0,face_frame=0;
    unsigned face_output_state[3]={0,0,0};
    unsigned focus_state=0,focus_memory_type=0;
    unsigned request_limit=256;
    int limit_set=0;
    for(int arg=2;arg<argc;++arg) {
        if(!strncmp(argv[arg],"--request-limit=",16)) {
            const char *value=argv[arg]+16;
            if(limit_set || !*value || strspn(value,"0123456789")!=strlen(value) || strlen(value)>5)return 64;
            unsigned long parsed=strtoul(value,NULL,10);
            if(parsed<256 || parsed>65536)return 64;
            request_limit=(unsigned)parsed;limit_set=1;
        } else if(!strcmp(argv[arg],"--synthetic-face-frame=immediate-state")) {
            if(face_frame)return 64;
            face_frame=1;
        } else if(!strcmp(argv[arg],"--synthetic-black-frame=full640x480")) {
            if(black_frame)return 64;
            black_frame=1;
        } else if(!strcmp(argv[arg],"--synthetic-focus-drawing=idle-stop-only")) {
            if(focus_idle)return 64;
            focus_idle=1;
        } else if(!strcmp(argv[arg],"--synthetic-focus-drawing=pending-frame")) {
            if(focus_pending || focus_idle)return 64;
            focus_idle=1;focus_pending=1;
        } else {
            if(aspect || strncmp(argv[arg],aspect_prefix,strlen(aspect_prefix)))return 64;
            aspect=argv[arg]+strlen(aspect_prefix);
            if(strlen(aspect)!=2 || strspn(aspect,"012")!=2)return 64;
        }
    }
    setvbuf(stderr,NULL,_IONBF,0);
    char cmdline[4096]={0};
    FILE *cmd=fopen("/proc/cmdline","r");
    if(!cmd || !fgets(cmdline,sizeof cmdline,cmd))return 65;
    fclose(cmd);
    if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    void *ipc=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_GLOBAL);
    if(!ipc) { fprintf(stderr,"VDF_TEST_FATAL dlopen_ipc=%s\n",dlerror());return 70; }
    init_fn init=(init_fn)required(ipc,"u_osal_init");
    receive_fn receive=(receive_fn)required(ipc,"osal_rcv_msg_tmo");
    free_fn release=(free_fn)required(ipc,"osal_free_msg");
    size_fn size=(size_fn)required(ipc,"osal_msg_size");
    int status=init();
    if(status) { fprintf(stderr,"VDF_TEST_FATAL ipc_init=%d\n",status);return 72; }
    /* The original framework also imports address converters whose provider is
       absent from the extracted user-space tree. We use the private-queue path,
       which the native instruction test shows does not call those converters.
       Resolve only called PLT entries, retaining hard failures for every API
       this service needs; no replacement converter or ready flag is supplied. */
    void *df=dlopen("dataflowInfraFramework.so",RTLD_LAZY|RTLD_LOCAL);
    if(!df) { fprintf(stderr,"VDF_TEST_FATAL dlopen_dataflow=%s\n",dlerror());return 73; }
    constructor_fn construct=(constructor_fn)required(df,"_ZN16DataflowInfraMsgC1Ev");
    constructor_fn destroy=(constructor_fn)required(df,"_ZN16DataflowInfraMsgD1Ev");
    constructor_fn sender_construct=(constructor_fn)required(df,"_ZN19DataflowInfraSenderC1Ev");
    set_id_fn set_source=(set_id_fn)required(df,"_ZN16DataflowInfraMsg8SetSrcIdEj");
    set_id_fn set_reply=(set_id_fn)required(df,"_ZN16DataflowInfraMsg10SetReplyIdEj");
    set_msg_fn set_message=(set_msg_fn)required(df,"_ZN16DataflowInfraMsg14SetDataflowMsgEPvt");
    send_async_fn send=(send_async_fn)required(df,"_ZN19DataflowInfraSender9SendASyncEjP16DataflowInfraMsg");
    uint64_t sender[16]={0};sender_construct(sender);
    fprintf(stderr,"VDF_TEST_INIT queue=%08x synthetic_panel=%s synthetic_aspect=%s native_codec=1 request_limit=%u\n",QUEUE,input,aspect?aspect:"disabled",request_limit);
    for(unsigned ordinal=1;ordinal<=request_limit;++ordinal) {
        unsigned char *request=NULL;
        status=receive(QUEUE,(void **)&request,0xffffffffu);
        if(status || !request) { fprintf(stderr,"VDF_TEST_FATAL receive=%d\n",status);return 74; }
        uint32_t capacity=size(request),destination=0,total=0,offset=0;
        uint16_t kind=0,command=0,bytes=0,version=0;
        int envelope=0;
        if(capacity>=28) {
            destination=u32(request);total=u16(request+10);offset=u32(request+12);
            envelope=u32(request+4)==0xa0a0a0a0u && u16(request+8)==1 && offset==20 &&
                total==u32(request+16) && total>=28 && total<=capacity;
            if(envelope) {
                kind=u16(request+offset);command=u16(request+offset+2);
                bytes=u16(request+offset+4);version=u16(request+offset+6);
                envelope=bytes==total-offset;
            }
        }
        fprintf(stderr,"VDF_TEST_REQUEST ordinal=%u reply=%08x envelope=%d kind=%04x command=%04x bytes=%u\n",
                ordinal,destination,envelope,kind,command,bytes);
        if(envelope && bytes>8) {
            char body_hex[65]={0};
            for(unsigned i=8;i<bytes && i<40;++i)snprintf(body_hex+(i-8)*2,3,"%02x",request[offset+i]);
            fprintf(stderr,"VDF_TEST_BODY ordinal=%u hex=%s\n",ordinal,body_hex);
        }
        int is_aspect=command==0x010a && aspect!=NULL;
        int is_yuv=command==0x030b && bytes==16;
        int is_black=envelope && black_frame && command==0x0310 && bytes==12 &&
            (request[offset+8]==1 || request[offset+8]==4) &&
            !request[offset+9] && !request[offset+10] && !request[offset+11];
        int is_focus_stop=envelope && focus_idle && (focus_state==0 || (focus_pending && focus_state==1)) && command==0x0210 && bytes==12 &&
            !u32(request+offset+8);
        int is_focus_start=envelope && focus_pending && focus_state<=1 && command==0x0210 && bytes==12 &&
            u32(request+offset+8)==1;
        int is_focus=is_focus_stop || is_focus_start;
        int is_focus_memory=envelope && focus_pending && focus_state==0 && command==0x0215 && bytes==12 &&
            (request[offset+8]==1 || request[offset+8]==2) &&
            !request[offset+9] && !request[offset+10] && !request[offset+11];
        int is_focus_info=envelope && focus_pending && command==0x0211 && bytes==24 &&
            (request[offset+8]==0 || (request[offset+8]==1 &&
             u32(request+offset+12)==0x2d1 && u16(request+offset+16)!=0 &&
             u16(request+offset+16)!=0xffff && u32(request+offset+20)!=0));
        /* CP6EF306/6F4328 stores the three output states before replying.
         * Restrict this fixture to the observed immediate all-output form.
         * Other activation/correlation lifecycles are not implemented here. */
        int is_face=envelope && face_frame && command==0x0200 && bytes==20 &&
            request[offset+8]==7 && request[offset+9]<=1 &&
            !u16(request+offset+10) && !u32(request+offset+12) && !u32(request+offset+16);
        if(!(envelope && destination && kind==0x2001 && version==1 &&
            (((command==0x010b || is_aspect) && bytes==8) || is_yuv || is_black || is_focus || is_focus_memory || is_focus_info || is_face))) {
            fprintf(stderr,"VDF_TEST_UNHANDLED ordinal=%u no_success_reply=1\n",ordinal);
            if(release(QUEUE,request))return 75;
            continue;
        }
        unsigned char completion[24]={0};
        uint16_t reply_command=is_focus_info?0x1211:(is_focus_memory?0x1215:(is_focus?0x1210:(is_black?0x1310:(is_yuv?0x130b:(is_aspect?0x110a:0x110b)))));
        uint16_t completion_size=is_focus_info?16:((is_focus_memory || is_focus)?12:(is_black?24:(is_yuv?12:(is_aspect?16:20))));
        if(is_face) { reply_command=0x1200;completion_size=12; }
        uint32_t wire_size=20u+completion_size;
        put16(completion,VDF_CP_COMPLETION_KIND);
        put16(completion+2,reply_command);
        put16(completion+4,completion_size);
        put16(completion+6,VDF_CP_COMPLETION_VERSION);
        if(is_face) {
            for(unsigned i=0;i<3;++i)face_output_state[i]=request[offset+9];
            fprintf(stderr,"VDF_TEST_FACE_FRAME ordinal=%u panel=%u evf=%u line=%u mode=0 state_acceptance=1 drawing_complete=0\n",
                    ordinal,face_output_state[0],face_output_state[1],face_output_state[2]);
        } else if(is_focus_info) {
            if(request[offset+8]==0)memset(pc_focus_info,0,sizeof pc_focus_info);
            else memcpy(pc_focus_info,request+offset+8,sizeof pc_focus_info);
            ++pc_focus_info_generation;
            put16(completion+12,u16(pc_focus_info+8));
            fprintf(stderr,"VDF_TEST_FOCUS_INFO ordinal=%u generation=%u enabled=%u unit=%x handle=%x raw_pointer=%08x borrowed=1 drawing_complete=0\n",
                    ordinal,pc_focus_info_generation,pc_focus_info[0],u32(pc_focus_info+4),u16(pc_focus_info+8),u32(pc_focus_info+12));
        } else if(is_focus_memory) {
            /* Original CP6EFB28 setterAFC and reply6E74AC, accepted only
             * while idle here. Active renderer replacement remains unsupported. */
            focus_memory_type=request[offset+8];
            fprintf(stderr,"VDF_TEST_FOCUS_MEMORY ordinal=%u type=%u draw_state=%u\n",ordinal,focus_memory_type,focus_state);
        } else if(is_focus_start) {
            /* CP1817BC executes6F0BF4 (state0->1) and6F0E96 reply BEFORE
             * hardware allocation/drawing. Repeated START in state1 also
             * replies via native Guard. This fixture retains pending state1;
             * no focus-frame completion or camera-ready event is generated. */
            unsigned old=focus_state;focus_state=1;
            fprintf(stderr,"VDF_TEST_FOCUS_ACCEPT ordinal=%u old=%u state=%u drawing_complete=0 native_prefix=181aac:181890:1817bc:6f0bf4:6f0e96\n",ordinal,old,focus_state);
        } else if(is_focus_stop) {
            if(focus_state==1) {
                /* Only this fixture owns zero draw buffers/tasks. Original
                 * STOP sets cancel, then scheduling23/2/2c follows states
                 * 1->6->7->6->0 before replaying STOP and replying. Native
                 * check_native_focus_pending_stop.py executes every phase.
                 * Drain is local and immediate because no work was started. */
                fprintf(stderr,"VDF_TEST_FOCUS_CANCEL ordinal=%u states=1:6:7:6:0 owned_buffers=0 owned_tasks=0\n",ordinal);
                focus_state=0;
            }
            /* Explicit virtual draw-manager state0 and STOP0 only. Original
             * CP181AAC -> guard181890 -> reply6F0E96 returns status0 without
             * starting or stopping hardware. Start1 remains unhandled.
             * check_native_focus_idle.py executes this complete CP branch. */
            fprintf(stderr,"VDF_TEST_FOCUS_IDLE_STOP ordinal=%u native_branch=181aac:181890:6f0e96\n",ordinal);
        } else if(is_black) {
            /* CP16BCD4 emits top, bottom, right, left border lengths.
             * The active 640x480 panel fills the display, so all four
             * fields in the zero-initialized reply remain zero. */
            completion[8]=request[offset+8];
        } else if(is_yuv) {
            uint32_t yuv_status=(uint32_t)consume_yuv_layout(u16(request+offset+8),u32(request+offset+12));
            memcpy(completion+8,&yuv_status,4);
        } else if(is_aspect) {
            /* CP159424 maps two native enums to protocol bytes; CLI supplies
               explicit synthetic protocol values, not measured panel state.
               Body+2/+3 are unspecified by CP; keep deterministic zero. */
            completion[8]=(unsigned char)(aspect[0]-'0');
            completion[9]=(unsigned char)(aspect[1]-'0');
        } else { memcpy(completion+8,panel,4);completion[16]=panel[4]; }
        /* CP handler explicitly writes status0. Trailing3bytes are unspecified
           in CP source; this fixture zeros them deterministically. */
        uint64_t message[64]={0};construct(message);
        status=set_source(message,QUEUE);
        if(!status)status=set_reply(message,0);
        if(!status)status=set_message(message,completion,completion_size);
        if(status) { fprintf(stderr,"VDF_TEST_FATAL native_build=%d\n",status);destroy(message);return 76; }
        const unsigned char *wire=(const unsigned char *)message+16;
        if(u32(wire+4)!=0xa0a0a0a0u || u16(wire+8)!=1 || u16(wire+10)!=wire_size ||
           u32(wire+12)!=20 || u32(wire+16)!=wire_size || memcmp(wire+20,completion,completion_size)) {
            fprintf(stderr,"VDF_TEST_FATAL native_envelope_mismatch\n");destroy(message);return 77;
        }
        status=send(sender,destination,message);
        fprintf(stderr,"VDF_TEST_REPLY ordinal=%u destination=%08x command=%04x bytes=%u native_send=%d synthetic=1 panel=%u%u%u%u%u aspect=%s\n",
                ordinal,destination,reply_command,completion_size,status,panel[0],panel[1],panel[2],panel[3],panel[4],aspect?aspect:"disabled");
        destroy(message);
        if(release(QUEUE,request) || status)return 78;
    }
    fprintf(stderr,"VDF_TEST_LIMIT request_count=%u\n",request_limit);return 79;
}

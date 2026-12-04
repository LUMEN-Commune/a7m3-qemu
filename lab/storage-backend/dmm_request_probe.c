/* PC-only DMM request capture. Never sends an allocation completion. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define QUEUE 0x61003cu
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
static void *required(void *lib,const char *name) {
    void *p=dlsym(lib,name);
    if(!p){fprintf(stderr,"DMM_PROBE_FATAL symbol=%s error=%s\n",name,dlerror());exit(71);}
    return p;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--record-only-no-replies"))return 64;
    char cmdline[4096]={0};FILE *f=fopen("/proc/cmdline","r");
    if(!f || !fgets(cmdline,sizeof cmdline,f))return 65;
    fclose(f);if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    setvbuf(stderr,NULL,_IONBF,0);
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_GLOBAL);
    if(!lib){fprintf(stderr,"DMM_PROBE_FATAL dlopen=%s\n",dlerror());return 70;}
    init_fn init=(init_fn)required(lib,"u_osal_init");
    receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    size_fn size=(size_fn)required(lib,"osal_msg_size");
    free_fn release=(free_fn)required(lib,"osal_free_msg");
    if(init())return 72;
    fprintf(stderr,"DMM_PROBE_INIT queue=%08x no_replies=1\n",QUEUE);
    for(unsigned ordinal=1;ordinal<=128;++ordinal) {
        unsigned char *message=NULL;
        int status=receive(QUEUE,(void **)&message,0xffffffffu);
        if(status || !message){fprintf(stderr,"DMM_PROBE_FATAL receive=%d\n",status);return 73;}
        uint32_t bytes=size(message);char hex[129];unsigned shown=bytes<64?bytes:64;
        for(unsigned i=0;i<shown;++i)snprintf(hex+2*i,3,"%02x",message[i]);
        hex[2*shown]=0;
        fprintf(stderr,"DMM_PROBE_REQUEST ordinal=%u bytes=%u shown=%u payload=%s no_reply=1\n",ordinal,bytes,shown,hex);
        if(release(QUEUE,message))return 74;
    }
    fprintf(stderr,"DMM_PROBE_LIMIT requests=128 no_replies=1\n");return 75;
}

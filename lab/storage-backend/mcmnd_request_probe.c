/* Explicit isolated-guest MCMND peer observation. Never sends completions. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define QUEUE 0x00d9016eu
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
static void *required(void *lib,const char *name) {
    void *p=dlsym(lib,name);
    if(!p){fprintf(stderr,"MCMND_PROBE_FATAL missing=%s\n",name);exit(70);}
    return p;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--record-only-no-replies"))return 64;
    setvbuf(stderr,NULL,_IONBF,0);
    char cmdline[4096]={0};FILE *f=fopen("/proc/cmdline","r");
    if(!f || !fgets(cmdline,sizeof cmdline,f))return 65;
    fclose(f);
    if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_LOCAL);
    if(!lib){fprintf(stderr,"MCMND_PROBE_FATAL load=%s\n",dlerror());return 70;}
    init_fn init=(init_fn)required(lib,"u_osal_init");
    receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    free_fn release=(free_fn)required(lib,"osal_free_msg");
    size_fn size=(size_fn)required(lib,"osal_msg_size");
    int rc=init();
    fprintf(stderr,"MCMND_PROBE_INIT queue=%08x rc=%d record_only=1 no_replies=1\n",QUEUE,rc);
    if(rc)return 71;
    for(unsigned ordinal=1;ordinal<=64;++ordinal){
        unsigned char *request=NULL;
        rc=receive(QUEUE,(void **)&request,0xffffffffu);
        if(rc || !request)return 72;
        uint32_t bytes=size(request),reply=0;
        memcpy(&reply,request-4,4); /* Record raw UIPC metadata; semantic reply route still under audit. */
        char hex[513]={0};unsigned bounded=bytes<256?bytes:256;
        for(unsigned i=0;i<bounded;++i)snprintf(hex+2*i,3,"%02x",request[i]);
        fprintf(stderr,"MCMND_PROBE_REQUEST ordinal=%u reply=%08x bytes=%u bounded=%u hex=%s no_reply=1\n",ordinal,reply,bytes,bounded,hex);
        rc=release(QUEUE,request);
        if(rc){fprintf(stderr,"MCMND_PROBE_FATAL free=%d\n",rc);return 73;}
    }
    fprintf(stderr,"MCMND_PROBE_LIMIT requests=64 no_replies=1\n");return 74;
}


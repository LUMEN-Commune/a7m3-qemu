/* PC-only request recorder for the observed effect infrastructure endpoint. No success replies. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define QUEUE 0x005a0048u
typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t,void **,uint32_t);
typedef int (*free_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
static void *required(void *lib,const char *name) {
    void *p=dlsym(lib,name);
    if(!p) { fprintf(stderr,"EFFECT_PROBE_FATAL missing=%s\n",name);exit(71); }
    return p;
}
int main(int argc,char **argv) {
    if(argc!=2 || strcmp(argv[1],"--record-only-no-replies"))return 64;
    setvbuf(stderr,NULL,_IONBF,0);
    char cmdline[4096]={0};
    FILE *cmd=fopen("/proc/cmdline","r");
    if(!cmd || !fgets(cmdline,sizeof cmdline,cmd))return 65;
    fclose(cmd);
    if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_LOCAL);
    if(!lib)return 70;
    init_fn init=(init_fn)required(lib,"u_osal_init");
    receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    free_fn release=(free_fn)required(lib,"osal_free_msg");
    size_fn size=(size_fn)required(lib,"osal_msg_size");
    int status=init();
    fprintf(stderr,"EFFECT_PROBE_INIT queue=%08x status=%d no_replies=1\n",QUEUE,status);
    if(status)return 72;
    for(unsigned n=0;n<64;++n) {
        uint32_t *request=NULL;
        status=receive(QUEUE,(void **)&request,0xffffffffu);
        if(status || !request)return 73;
        uint32_t allocated=size(request);
        /* Existing native allocator reports its allocation size, not payload
           length. Only inspect the first eight payload bytes of this endpoint. */
        if(allocated<8) { release(QUEUE,request);return 74; }
        char line[512];
        int used=snprintf(line,sizeof line,"EFFECT_PROBE_REQUEST ordinal=%u allocation=%u first_words=%08x,%08x no_reply=1 hex=",
            n+1,allocated,request[0],request[1]);
        /* The stock ReceiveASync also copies osal_msg_size() bytes. Bound this
           diagnostic to 64 bytes of the reported payload capacity. */
        unsigned count=allocated<64 ? allocated:64;
        for(unsigned i=0;i<count;++i)
            used+=snprintf(line+used,sizeof line-(unsigned)used,"%02x",((unsigned char *)request)[i]);
        fprintf(stderr,"%s\n",line);
        status=release(QUEUE,request);
        if(status)return 75;
    }
    return 76;
}

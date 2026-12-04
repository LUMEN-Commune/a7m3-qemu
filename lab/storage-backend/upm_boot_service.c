/* PC-only UPM boot query endpoint, using original kernel UIPC sync callbacks.
 * Does not implement power control, modify AP guards, or change camera backups. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "upm_boot_query.h"
typedef int (*init_fn)(void);
typedef void (*callback_fn)(void *,void *);
typedef int (*register_fn)(uint32_t,void **,callback_fn,void *);
typedef int (*unregister_fn)(uint32_t,void *);
typedef uint32_t (*size_fn)(void *);
typedef int (*allocate_fn)(uint32_t,void **,uint32_t,uint32_t);
typedef int (*send_fn)(uint32_t,void *);
typedef int (*release_fn)(uint32_t,void *);
static uint32_t fixture[6];
static size_fn message_size;
static volatile sig_atomic_t stopping;
static unsigned request_count;
static void *required(void *library,const char *name)
{
    void *p=dlsym(library,name);
    if(!p){fprintf(stderr,"UPM_TEST_FATAL missing=%s error=%s\n",name,dlerror());exit(70);}
    return p;
}
static void stop_handler(int number){(void)number;stopping=1;}
static void query_callback(void *message,void *context)
{
    (void)context;
    uint32_t bytes=message_size(message),command=0;
    if(bytes>=4)memcpy(&command,message,4);
    int status=upm_boot_query(message,bytes,fixture);
    fprintf(stderr,"UPM_TEST_QUERY ordinal=%u command=%08x bytes=%u contract=%d synthetic=1\n",
            __sync_add_and_fetch(&request_count,1),command,bytes,status);
    if(status){fprintf(stderr,"UPM_TEST_UNSUPPORTED no_success_reply=1\n");_exit(74);}
}
static int parse_fixture(const char *argument)
{
    const char *prefix="--synthetic-boot-words=";
    if(strncmp(argument,prefix,strlen(prefix)))return -1;
    const char *p=argument+strlen(prefix);
    for(unsigned i=0;i<6;++i){
        char *end;errno=0;
        if(!*p || *p=='-' || *p=='+')return -1;
        unsigned long value=strtoul(p,&end,0);
        if(errno || end==p || value>UINT32_MAX || (i<5?*end!=',':*end!=0))return -1;
        fixture[i]=(uint32_t)value;p=end+1;
    }
    return 0;
}
int main(int argc,char **argv)
{
    if(argc!=3 || parse_fixture(argv[2]) ||
       (strcmp(argv[1],"--service") && strcmp(argv[1],"--client-test")))return 64;
    setvbuf(stderr,NULL,_IONBF,0);
    char cmdline[4096]={0};FILE *input=fopen("/proc/cmdline","r");
    if(!input || !fgets(cmdline,sizeof cmdline,input))return 65;
    fclose(input);
    if(!strstr(cmdline,"a7m3_capture_id_test=1"))return 65;
    void *library=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_LOCAL);
    if(!library){fprintf(stderr,"UPM_TEST_FATAL dlopen=%s\n",dlerror());return 70;}
    init_fn init=(init_fn)required(library,"u_osal_init");
    message_size=(size_fn)required(library,"osal_msg_size");
    int status=init();
    if(status){fprintf(stderr,"UPM_TEST_FATAL init=%d\n",status);return 71;}
    if(!strcmp(argv[1],"--client-test")){
        allocate_fn allocate=(allocate_fn)required(library,"osal_valloc_msg_wait");
        send_fn send=(send_fn)required(library,"osal_snd_sync_msg");
        release_fn release=(release_fn)required(library,"osal_free_msg");
        uint32_t *message=NULL;
        status=allocate(UPM_BOOT_QUEUE,(void **)&message,UPM_BOOT_BYTES,1);
        if(status || !message){fprintf(stderr,"UPM_TEST_CLIENT allocate=%d\n",status);return 75;}
        message[0]=UPM_BOOT_QUERY;
        for(unsigned i=1;i<7;++i)message[i]=0xa55a0000u+i;
        status=send(UPM_BOOT_QUEUE,message);
        int matches=!status && message[0]==UPM_BOOT_QUERY && !memcmp(message+1,fixture,24);
        int freed=release(UPM_BOOT_QUEUE,message);
        fprintf(stderr,"UPM_TEST_CLIENT send=%d exact_words=%d free=%d cross_process=1\n",status,matches,freed);
        return matches && !freed?0:76;
    }
    register_fn reg=(register_fn)required(library,"osal_reg_sync_msg_queue_cb");
    unregister_fn unreg=(unregister_fn)required(library,"osal_unreg_msg_queue_cb");
    void *handle=NULL;
    status=reg(UPM_BOOT_QUEUE,&handle,query_callback,NULL);
    fprintf(stderr,"UPM_TEST_INIT register=%d queue=%08x handle=%p words=%u,%u,%u,%u,%u,%u synthetic=1\n",
            status,UPM_BOOT_QUEUE,handle,fixture[0],fixture[1],fixture[2],fixture[3],fixture[4],fixture[5]);
    if(status || !handle)return 72;
    signal(SIGINT,stop_handler);signal(SIGTERM,stop_handler);
    FILE *ready=fopen("/tmp/a7-upm-query.ready","wx");
    if(!ready){unreg(UPM_BOOT_QUEUE,handle);return 73;}
    fprintf(ready,"%ld\n",(long)getpid());fclose(ready);
    while(!stopping)pause();
    status=unreg(UPM_BOOT_QUEUE,handle);
    fprintf(stderr,"UPM_TEST_STOP unregister=%d requests=%u\n",status,request_count);
    if(!status)unlink("/tmp/a7-upm-query.ready");
    return status?77:0;
}

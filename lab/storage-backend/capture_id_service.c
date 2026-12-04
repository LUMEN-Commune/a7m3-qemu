/* PC-only synthetic Capture ID Table startup service.
 * Uses original IPC allocation/receive/send APIs. Does not alter AP guards,
 * function bytes, or ready flags. GetTblAddr, exclusive Start/StopAccess, and
 * the one-way Init End event are supported. Unknown messages terminate this
 * test service without a success response.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "capture_id_protocol.h"

#define REQUEST_QUEUE 0x4015Eu
#define TEST_PHYSICAL 0x50000000u
#define TABLE_BYTES 0x4014u

typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t, void **, uint32_t);
typedef int (*allocate_fn)(uint32_t, void **, uint32_t, uint32_t);
typedef int (*send_fn)(uint32_t, void *);
typedef int (*free_fn)(uint32_t, void *);
typedef uint32_t (*size_fn)(void *);

static void *required(void *lib, const char *name) {
    void *p = dlsym(lib, name);
    if (!p) { fprintf(stderr,"CP_TEST_FATAL missing=%s error=%s\n",name,dlerror()); exit(71); }
    return p;
}

int main(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "--synthetic-table-service")) {
        fprintf(stderr,"PC test fixture requires --synthetic-table-service\n");
        return 64;
    }
    setvbuf(stderr, NULL, _IONBF, 0);
    char cmdline[4096]={0};
    FILE *cmd=fopen("/proc/cmdline","r");
    if (!cmd || !fgets(cmdline,sizeof cmdline,cmd)) return 65;
    fclose(cmd);
    if (!strstr(cmdline,"a7m3_capture_id_test=1")) {
        fprintf(stderr,"CP_TEST_FATAL explicit_guest_test_flag_missing\n"); return 65;
    }
    int fd = open("/dev/mem", O_RDWR|O_SYNC);
    if (fd < 0) { perror("CP_TEST open /dev/mem"); return 72; }
    volatile uint32_t *table = mmap(NULL, 0x10000, PROT_READ|PROT_WRITE,
                                     MAP_SHARED, fd, TEST_PHYSICAL);
    if (table == MAP_FAILED) { perror("CP_TEST mmap table"); return 72; }
    /* Only run with the dedicated opt-in QEMU RAM region. Check backing RAM
     * before serving requests; an unimplemented MMIO region must fail here. */
    table[0xFFFC/4] = 0x43505453u;
    __sync_synchronize();
    if (table[0xFFFC/4] != 0x43505453u) {
        fprintf(stderr,"CP_TEST_FATAL test_RAM_absent\n"); return 73;
    }
    memset((void *)table,0,TABLE_BYTES);
    /* Original CP initializer file+0x318EA4 sets capacity to 1024.
     * The remainder being zero is an explicit synthetic empty-table choice. */
    table[0]=0x400;
    __sync_synchronize();
    void *lib=dlopen("libosal_uipc.so",RTLD_NOW|RTLD_LOCAL);
    if (!lib) { fprintf(stderr,"CP_TEST_FATAL dlopen=%s\n",dlerror()); return 74; }
    init_fn init=(init_fn)required(lib,"u_osal_init");
    receive_fn receive=(receive_fn)required(lib,"osal_rcv_msg_tmo");
    allocate_fn allocate=(allocate_fn)required(lib,"osal_valloc_msg_wait");
    send_fn send=(send_fn)required(lib,"osal_snd_msg");
    free_fn release=(free_fn)required(lib,"osal_free_msg");
    size_fn size=(size_fn)required(lib,"osal_msg_size");
    int status=init();
    fprintf(stderr,"CP_TEST_INIT synthetic=1 init=%d queue=%08x physical=%08x bytes=%u supported=1000,1001,1002,1003\n",
            status,REQUEST_QUEUE,TEST_PHYSICAL,TABLE_BYTES);
    if (status != 0) return 75;
    struct cp_test_state state={0};
    for (unsigned n=0;n<128;++n) {
        uint32_t *request=NULL;
        status=receive(REQUEST_QUEUE,(void **)&request,0xFFFFFFFFu);
        if (status || !request) {
            fprintf(stderr,"CP_TEST_FATAL receive=%d pointer=%p\n",status,(void *)request); return 76;
        }
        uint32_t bytes=size(request), reply_queue=request[-1];
        if (bytes < 16) {
            fprintf(stderr,"CP_TEST_FATAL short_request=%u\n",bytes);
            release(REQUEST_QUEUE,request); return 77;
        }
        fprintf(stderr,"CP_TEST_REQUEST ordinal=%u source=%08x bytes=%u kind=%08x command=%08x\n",
                n+1,reply_queue,bytes,request[0],request[1]);
        struct cp_test_reply answers[2];
        int count=request[0]==0 ? cp_test_step(&state,request[1],reply_queue,table[1],answers) : -1;
        if (count<0) {
            fprintf(stderr,"CP_TEST_UNSUPPORTED no_success_reply=1\n");
            release(REQUEST_QUEUE,request); return 77;
        }
        if(!count) {
            if(request[1]==0x1003) {
                fprintf(stderr,"CP_TEST_INIT_END source=%08x initialized=%u no_ap_reply=1 held=%u pending=%u\n",
                        reply_queue,state.initialized,state.held,state.count);
            } else {
                fprintf(stderr,"CP_TEST_DEFER destination=%08x pending=%u\n",reply_queue,state.count);
            }
        }
        for(int i=0;i<count;++i) {
        uint32_t *reply=NULL;uint32_t destination=answers[i].destination;
        status=allocate(destination,(void **)&reply,24,1000);
        if (status || !reply) {
            fprintf(stderr,"CP_TEST_FATAL allocate=%d\n",status); return 78;
        }
        memcpy(reply,answers[i].words,24);
        reply[-1]=REQUEST_QUEUE;
        __sync_synchronize();
        status=send(destination,reply);
        fprintf(stderr,"CP_TEST_REPLY ordinal=%u destination=%08x command=%04x status=%d synthetic=1\n",n+1,destination,answers[i].words[1],status);
        if (status) { release(destination,reply); return 79; }
        }
        status=release(REQUEST_QUEUE,request);
        if (status) { fprintf(stderr,"CP_TEST_FATAL release=%d\n",status); return 80; }
        fprintf(stderr,"CP_TEST_TABLE header=%08x,%08x,%08x,%08x,%08x\n",
                table[0],table[1],table[2],table[3],table[4]);
    }
    fprintf(stderr,"CP_TEST_LIMIT request_limit=128\n");
    return 81;
}

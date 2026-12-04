/* Bounded PC-only 40193 release-lock fixture/recorder. Not camera firmware. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "release4049_fixture.h"
#include "spinal404a_error_fixture.h"
#include "spinal_native_fixture.h"
#include "release9_fixture.h"

typedef int (*init_fn)(void);
typedef int (*receive_fn)(uint32_t, void **, uint32_t);
typedef int (*allocate_fn)(uint32_t, void **, uint32_t, uint32_t);
typedef int (*send_fn)(uint32_t, void *);
typedef int (*free_fn)(uint32_t, void *);
typedef uint32_t (*size_fn)(void *);

static void *required(void *library, const char *name)
{
    void *symbol = dlsym(library, name);
    if (!symbol) {
        fprintf(stderr, "RELEASE4049_TEST_FATAL missing=%s\n", name);
        exit(70);
    }
    return symbol;
}

static int has_test_marker(void)
{
    char cmdline[4096] = {0};
    FILE *file = fopen("/proc/cmdline", "r");
    if (!file || !fgets(cmdline, sizeof cmdline, file)) {
        if (file)
            fclose(file);
        return 0;
    }
    fclose(file);
    return strstr(cmdline, "a7m3_capture_id_test=1") != NULL;
}

static void log_request(unsigned ordinal, const unsigned char *request,
                        uint32_t capacity, int reply_enabled, int accepted)
{
    char hex[129] = {0};
    unsigned bounded = capacity < 64u ? capacity : 64u;
    unsigned i;
    for (i = 0; i < bounded; ++i)
        (void)snprintf(hex + 2u * i, 3u, "%02x", request[i]);
    fprintf(stderr,
            "RELEASE4049_TEST_REQUEST ordinal=%u queue=%08x capacity=%u "
            "bounded=%u mode=%s accepted=%d hex=%s\n",
            ordinal, RELEASE4049_REQUEST_QUEUE, capacity, bounded,
            reply_enabled ? "synthetic" : "record-only", accepted, hex);
}

int main(int argc, char **argv)
{
    int reply_enabled;
    int spinal_error_enabled;
    int spinal_native_enabled;
    struct spinal_pc_state spinal_state={0,{0,0,0,0,0}};
    struct release9_pc_state release9_state={0,0,0,0};
    unsigned virtual_lock_mask=0;
    void *library;
    init_fn init;
    receive_fn receive;
    allocate_fn allocate;
    send_fn send;
    free_fn release;
    size_fn size;
    int status;
    unsigned ordinal;

    if (argc != 2)
        return 64;
    spinal_error_enabled = strcmp(argv[1], "--synthetic-release-4049-spinal-error") == 0;
    spinal_native_enabled = strcmp(argv[1], "--synthetic-release-4049-spinal-native") == 0;
    reply_enabled = spinal_native_enabled || spinal_error_enabled || strcmp(argv[1], "--synthetic-release-4049") == 0;
    if (!reply_enabled && strcmp(argv[1], "--record-only-no-replies") != 0)
        return 64;
    if (!has_test_marker())
        return 65;
    setvbuf(stderr, NULL, _IONBF, 0);
    library = dlopen("libosal_uipc.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        fprintf(stderr, "RELEASE4049_TEST_FATAL load=%s\n", dlerror());
        return 70;
    }
    init = (init_fn)required(library, "u_osal_init");
    receive = (receive_fn)required(library, "osal_rcv_msg_tmo");
    allocate = (allocate_fn)required(library, "osal_valloc_msg_wait");
    send = (send_fn)required(library, "osal_snd_msg");
    release = (free_fn)required(library, "osal_free_msg");
    size = (size_fn)required(library, "osal_msg_size");
    status = init();
    fprintf(stderr, "RELEASE4049_TEST_INIT queue=%08x receiver=%08x mode=%s rc=%d\n",
            RELEASE4049_REQUEST_QUEUE, RELEASE4049_REPLY_QUEUE,
            reply_enabled ? "synthetic" : "record-only", status);
    if (status)
        return 71;
    if (spinal_error_enabled)
        fprintf(stderr,"SPINAL_PC_SCENARIO commands=404A,404B deliberate_failure=F001 success_state_unmodeled=1\n");

    if (spinal_native_enabled)
        fprintf(stderr,"SPINAL_PC_SCENARIO commands=404A,404B native_CP_reply_contract=1\n");
    const unsigned request_limit=(spinal_error_enabled || spinal_native_enabled)?512u:64u;
    for (ordinal = 1; ordinal <= request_limit; ++ordinal) {
        unsigned char *request = NULL;
        unsigned char completion[16];
        uint32_t capacity;
        uint32_t completion_bytes=12;
        int accepted;
        int accepted_no_reply=0;
        status = receive(RELEASE4049_REQUEST_QUEUE, (void **)&request, 0xffffffffu);
        if (status || !request)
            return 72;
        capacity = size(request);
        accepted = release4049_make_completion(request,capacity,completion,
                                               &virtual_lock_mask) == 0;
        if (!accepted && spinal_native_enabled)
            accepted=spinal_native_completion(request,capacity,completion,
                                               &completion_bytes,&spinal_state)==0;
        if (!accepted && spinal_native_enabled)
            accepted_no_reply=release9_step(request,capacity,&release9_state);
        if (!accepted && spinal_error_enabled) {
            accepted=spinal_make_error(request,capacity,completion)==0;
            if (accepted) completion_bytes=16;
        }
        log_request(ordinal, request, capacity, reply_enabled, accepted || accepted_no_reply);
        if (!reply_enabled) {
            if (release(RELEASE4049_REQUEST_QUEUE, request))
                return 76;
            continue;
        }
        if (accepted_no_reply) {
            uint16_t eid=0;memcpy(&eid,request+2,2);
            fprintf(stderr,"RELEASE9_PC_CONTROL eid=%04x input=9 active=%u paired_latch=%u downstream_pending=%u native_sync_reply=0 no_sensor_output=1\n",
                    eid,release9_state.active,release9_state.paired_latch,release9_state.downstream_pending);
            if (release(RELEASE4049_REQUEST_QUEUE, request)) return 76;
            continue;
        }
        if (!accepted) {
            if (release(RELEASE4049_REQUEST_QUEUE, request)) return 76;
            /* Unknown requests are recorded, released, and never answered. */
            fprintf(stderr, "RELEASE4049_TEST_UNHANDLED recorded_no_reply=1\n");
            continue;
        }
        {
            unsigned char *reply = NULL;
            status = allocate(RELEASE4049_REPLY_QUEUE, (void **)&reply,
                              completion_bytes, 1000u);
            if (status || !reply) {
                (void)release(RELEASE4049_REQUEST_QUEUE, request);
                return 74;
            }
            memcpy(reply, completion, completion_bytes);
            __sync_synchronize();
            status = send(RELEASE4049_REPLY_QUEUE, reply);
            fprintf(stderr,
                    "RELEASE4049_TEST_REPLY ordinal=%u queue=%08x bytes=%u "
                    "eid=%02x%02x synthetic_AP_completion=1 send=%d\n",
                    ordinal, RELEASE4049_REPLY_QUEUE, completion_bytes,completion[3],completion[2],status);
            fprintf(stderr,"RELEASE4049_TEST_STATE virtual_lock_mask=%08x\n",virtual_lock_mask);
            if (spinal_error_enabled && (completion[2]==0x4a || completion[2]==0x4b))
                fprintf(stderr,"SPINAL_PC_ERROR eid=40%02x result=F001 no_success_state=1\n",completion[2]);
            if (spinal_native_enabled && (completion[2]==0x4a || completion[2]==0x4b))
                fprintf(stderr,"SPINAL_PC_NATIVE eid=40%02x ap_claimed=%u selector0=%u selector1=%u selector4=%u\n",
                        completion[2],spinal_state.ap_claimed,spinal_state.control[0],spinal_state.control[1],spinal_state.control[4]);
            if (status) {
                (void)release(RELEASE4049_REPLY_QUEUE, reply);
                (void)release(RELEASE4049_REQUEST_QUEUE, request);
                return 75;
            }
        }
        if (release(RELEASE4049_REQUEST_QUEUE, request))
            return 76;
    }
    fprintf(stderr,"RELEASE4049_TEST_LIMIT_EXHAUSTED limit=%u\n",request_limit);
    return 77;
}

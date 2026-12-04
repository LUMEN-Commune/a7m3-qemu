/* Bounded PC-only EE 0x3003 responder/recorder. Not camera firmware. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ee_fixture.h"
#include "ee3036_fixture.h"
#include "ee40cc_fixture.h"
#include "ee4000_fixture.h"
#include "ee4036_fixture.h"
#include "ee302a_fixture.h"
#include "ee401b_fixture.h"
#include "ee4090_fixture.h"
#include "ee40f6_fixture.h"
#include "ee4067_fixture.h"
#include "ee4029_fixture.h"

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
        fprintf(stderr, "EE3003_TEST_FATAL missing=%s\n", name);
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
            "EE3003_TEST_REQUEST ordinal=%u queue=%08x capacity=%u "
            "bounded=%u mode=%s accepted=%d hex=%s\n",
            ordinal, EE3003_REQUEST_QUEUE, capacity, bounded,
            reply_enabled ? "synthetic" : "record-only", accepted, hex);
}

int main(int argc, char **argv)
{
    int reply_enabled,mode3036,mode_startup;
    unsigned char virtual_control[4]={0},virtual_format[15]={0},virtual_stillrec[4]={0},virtual_felock=0xff;
    unsigned char virtual_capmode[8]={0};
    unsigned char virtual_notify_mode=0;
    unsigned char virtual_flip[2]={0};
    unsigned char virtual_setting_load=0xff;
    int virtual_af_mode = -1;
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
    mode_startup = strcmp(argv[1], "--synthetic-ee-startup") == 0;
    mode3036 = mode_startup || strcmp(argv[1], "--synthetic-ee-3036") == 0;
    reply_enabled = mode3036 || strcmp(argv[1], "--synthetic-ee-start") == 0;
    if (!reply_enabled && strcmp(argv[1], "--record-only-no-replies") != 0)
        return 64;
    if (!has_test_marker())
        return 65;
    setvbuf(stderr, NULL, _IONBF, 0);
    library = dlopen("libosal_uipc.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) {
        fprintf(stderr, "EE3003_TEST_FATAL load=%s\n", dlerror());
        return 70;
    }
    init = (init_fn)required(library, "u_osal_init");
    receive = (receive_fn)required(library, "osal_rcv_msg_tmo");
    allocate = (allocate_fn)required(library, "osal_valloc_msg_wait");
    send = (send_fn)required(library, "osal_snd_msg");
    release = (free_fn)required(library, "osal_free_msg");
    size = (size_fn)required(library, "osal_msg_size");
    status = init();
    fprintf(stderr, "EE3003_TEST_INIT queue=%08x receiver=%08x mode=%s rc=%d\n",
            EE3003_REQUEST_QUEUE, EE3003_REPLY_QUEUE,
            reply_enabled ? "synthetic" : "record-only", status);
    if (status)
        return 71;

    const unsigned request_limit=mode_startup?512u:64u;
    for (ordinal = 1; ordinal <= request_limit; ++ordinal) {
        unsigned char *request = NULL;
        unsigned char completion[EE201A_STATUS_BYTES > EE3003_VISIBLE_BYTES ?
                                 EE201A_STATUS_BYTES : EE3003_VISIBLE_BYTES];
        uint32_t capacity;
        uint32_t completion_bytes=mode3036?8u:EE3003_VISIBLE_BYTES;
        int accepted;
        int af_status = 0;
        status = receive(EE3003_REQUEST_QUEUE, (void **)&request, 0xffffffffu);
        if (status || !request)
            return 72;
        capacity = size(request);
        accepted = (mode3036?ee3036_make_completion(request,capacity,completion):
                    ee3003_make_completion(request, capacity, completion)) == 0;
        if (mode_startup && !accepted) {
            accepted = ee3003_make_completion(request,capacity,completion) == 0;
            if (accepted) completion_bytes=EE3003_VISIBLE_BYTES;
        }
        if (mode_startup && !accepted) {
            accepted = ee40cc_make_completion(request,capacity,completion,
                                             virtual_control) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted) {
            accepted = ee4000_make_completion(request,capacity,completion,
                                             virtual_format) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted) {
            accepted = ee4036_make_completion(request,capacity,completion,
                                             virtual_stillrec) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted) {
            accepted = ee302a_make_completion(request,capacity,completion,
                                             &virtual_felock) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted) {
            accepted = ee401b_make_completion(request,capacity,completion,
                                             virtual_capmode) == 0;
            if (accepted) completion_bytes=8;
        }
        if (mode_startup && !accepted) {
            accepted = ee4090_make_completion(request,capacity,completion,
                                             &virtual_notify_mode) == 0;
            if (accepted) completion_bytes=8;
        }
        if (mode_startup && !accepted) {
            accepted = ee40f6_make_completion(request,capacity,completion,
                                             virtual_flip) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted) {
            accepted = ee4067_make_completion(request,capacity,completion,
                                             &virtual_setting_load) == 0;
            if (accepted) completion_bytes=12;
        }
        if (mode_startup && !accepted && ee4029_make_status(request, capacity, completion) == 0) {
            accepted = 1;
            af_status = 1;
            completion_bytes = EE201A_STATUS_BYTES;
        }
        log_request(ordinal, request, capacity, reply_enabled, accepted);
        if (!reply_enabled) {
            if (release(EE3003_REQUEST_QUEUE, request))
                return 76;
            continue;
        }
        if (!accepted) {
            if(mode3036 && ee3036_record_only_registration(request,capacity)){
                fprintf(stderr,"EE3036_TEST_REGISTRATION record_only=1 bytes=9 eid=%02x%02x\n",request[3],request[2]);
                if(release(EE3003_REQUEST_QUEUE,request))return 76;
                continue;
            }
            if (release(EE3003_REQUEST_QUEUE, request)) return 76;
            /* Keep the bounded recorder alive for later requests. An unknown
             * message receives no invented response; it is evidence of an
             * unimplemented backend operation, not a reason to lose the rest
             * of the stream after (for example) registration 0x4003. */
            fprintf(stderr, "EE3003_TEST_UNHANDLED recorded_no_reply=1\n");
            continue;
        }
        {
            unsigned char *reply = NULL;
            status = allocate(EE3003_REPLY_QUEUE, (void **)&reply,
                              completion_bytes, 1000u);
            if (status || !reply) {
                (void)release(EE3003_REQUEST_QUEUE, request);
                return 74;
            }
            memcpy(reply, completion, completion_bytes);
            __sync_synchronize();
            status = send(EE3003_REPLY_QUEUE, reply);
            if (af_status) {
                fprintf(stderr, "EE4029_TEST_STATUS ordinal=%u queue=%08x bytes=%u "
                        "eid=201a previous=%d mode=%u size=%u tracking=%u send=%d\n", ordinal,
                        EE3003_REPLY_QUEUE, completion_bytes, virtual_af_mode,
                        completion[8], completion[0x16], completion[0x17], status);
                if (status == 0)
                    virtual_af_mode = completion[8];
            } else {
                fprintf(stderr,
                    "EE3003_TEST_REPLY ordinal=%u queue=%08x bytes=%u "
                    "eid=%02x%02x synthetic_AP_completion=1 send=%d\n",
                    ordinal, EE3003_REPLY_QUEUE, completion_bytes,completion[3],completion[2],status);
            }
            if (status) {
                (void)release(EE3003_REPLY_QUEUE, reply);
                (void)release(EE3003_REQUEST_QUEUE, request);
                return 75;
            }
        }
        if (release(EE3003_REQUEST_QUEUE, request))
            return 76;
    }
    fprintf(stderr,"EE3003_TEST_LIMIT requests=%u no_more_replies=1\n",request_limit);
    return 77;
}

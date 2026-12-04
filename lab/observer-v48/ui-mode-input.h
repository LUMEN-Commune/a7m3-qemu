#ifndef A7M3_PC_MODE_INPUT_H
#define A7M3_PC_MODE_INPUT_H

static int pc_mode_snapshot_pending;

/* Read the same parameter lists as getRecViewFromDial(true) and the stock
 * CameraExposureMode ACT accessor, on the original draw thread. */
static void pc_mode_snapshot(void)
{
    if (!__sync_lock_test_and_set(&pc_mode_snapshot_pending, 0)) return;
    int (*backup_read)(int,void *) = dlsym(RTLD_DEFAULT,"_ZN13BackupManager9Bkup_ReadEiPv");
    unsigned char backup = 0;
    if (backup_read && !backup_read(0x010708bf,&backup))
        record("input.mode.application_backup",backup);
    void (*init)(void *,unsigned) = dlsym(RTLD_DEFAULT,"_ZN9ParamListC1Ej");
    void (*destroy)(void *) = dlsym(RTLD_DEFAULT,"_ZN9ParamListD1Ev");
    void (*add)(void *,unsigned,void *) = dlsym(RTLD_DEFAULT,"_ZN9ParamList3addEmP9ParamBase");
    void *(*get)(void *,unsigned,unsigned) = dlsym(RTLD_DEFAULT,"_ZNK9ParamList3getEmm");
    void *(*allocate)(unsigned) = dlsym(RTLD_DEFAULT,"_Znwj");
    int (*query)(void *,const void *) = dlsym(RTLD_DEFAULT,"_ZN12InputService19getInputEventStatusEP9ParamListPKS0_");
    int (*model)(const char *,int,void *,const void *) = dlsym(RTLD_DEFAULT,"_ZN21CmnViewModelIfWrapper12getModelInfoEPKciP9ParamListPKS2_");
    if (!views_base || !init || !destroy || !add || !get || !allocate || !query || !model) {
        record("input.mode.model_api_missing",1);
        return;
    }
    void (*int_param_init)(void *,int) = (void (*)(void *,int))(views_base+0x1617cd);
    uint32_t request[5], response[5];
    init(request,0);
    init(response,0);
    uint32_t ids[] = {0x17005003,0x1700500c};
    int values[] = {0x15070050,8};
    for (unsigned i=0;i<2;++i) {
        void *parameter=allocate(20);
        int_param_init(parameter,values[i]);
        add(request,ids[i],parameter);
    }
    int ok=query(response,request);
    record("input.mode.logical_reply",ok);
    if (ok) {
        /* Native mode status method reads exactly these type-checked slots. */
        void *valid=get(response,0x17005004,5);
        void *value=get(response,0x17005006,1);
        if (valid) record("input.mode.logical_valid",*((const uint8_t *)valid+16));
        if (value) record("input.mode.logical_position",ui_u32((const uint8_t *)value+16));
    }
    destroy(response);
    destroy(request);
    init(response,0);
    ok=model("@M00B",15,response,NULL);
    record("input.mode.exposure_reply",ok);
    if (ok) {
        void *value=get(response,0x12c,1);
        if (value) record("input.mode.exposure_actual",ui_u32((const uint8_t *)value+16));
    }
    destroy(response);
}

/* Send one normal four-word InfraInput physical record. */
static int pc_physical_input(uint32_t key, int position)
{
    const uint32_t queue = UINT32_C(0x007a0020);
    uint32_t physical[4] = {key, 0, (uint32_t)position, 0};
    int (*allocate)(uint32_t, void **, uint32_t, uint32_t) = dlsym(RTLD_NEXT, "osal_valloc_msg_wait");
    int (*send)(uint32_t, void *) = dlsym(RTLD_NEXT, "osal_snd_msg");
    int (*free_message)(uint32_t, void *) = dlsym(RTLD_NEXT, "osal_free_msg");
    if (!allocate || !send || !free_message) {
        record("input.physical.transport_unavailable", queue);
        return 0;
    }
    void *message = NULL;
    int status = allocate(queue, &message, 16, 1);
    if (status || !message) {
        record("input.physical.allocate_failed", (uint32_t)status);
        return 0;
    }
    /* Receiver 8860c6 treats a self-addressed message as a shutdown. */
    if (((const uint32_t *)message)[-1] == queue) {
        free_message(queue, message);
        record("input.physical.sender_rejected", queue);
        return 0;
    }
    memcpy(message, physical, 16);
    status = send(queue, message);
    if (status) {
        free_message(queue, message);
        record("input.physical.send_failed", (uint32_t)status);
        return 0;
    }
    return 1;
}

static void pc_rear_wheel(int step, int alternate)
{
    int keys[2] = {0x10000019,0x1000001a};
    void *(*acquire)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput11GetInstanceEv");
    void (*release)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput15ReleaseInstanceEv");
    int (*read_key)(void *, int, void *) = dlsym(RTLD_NEXT, "_ZN10InfraInput20GetPhyKeyStatusCacheEiP21_InfraInputPhyKeyData");
    int (*inhibited)(void *, int) = dlsym(RTLD_NEXT, "_ZN10InfraInput9GetKeyInhEi");
    if (!acquire || !release || !read_key || !inhibited) {
        record("input.wheel.unavailable",0);
        return;
    }
    void *infra=acquire();
    if (!infra) { record("input.wheel.unavailable",0); return; }
    unsigned found=0;
    for (unsigned i=0;i<2;++i) {
        /* GetPhyKeyStatusCache only copies these four words for an entry in
         * the live physical-key table. Its return value alone is ambiguous
         * until the first event when an installed key can still be unknown. */
        uint32_t raw[4]={UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
        read_key(infra,keys[i],raw);
        if (raw[0]!=UINT32_MAX) found|=1u<<i;
    }
    record("input.wheel.registered",found);
    if (found && (!alternate || (found & 2u))) {
        int key=keys[alternate || !(found & 1u)];
        if (inhibited(infra,key)) record("input.wheel.inhibited",key);
        else if (pc_physical_input(key,step)) record("input.wheel.submitted",key);
    }
    release();
}

/* The stock physical-input producer at libObj:88ccc4 sends four native
 * words to the same OSAL queue consumed at 88606c. Its receiver updates
 * physical key status and distributes the registered mode-dial event. */
static void pc_mode_input(const ui_input_command *command)
{
    const int key = 0x7025;
    void *(*acquire)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput11GetInstanceEv");
    void (*release)(void) = dlsym(RTLD_NEXT, "_ZN10InfraInput15ReleaseInstanceEv");
    int (*read_key)(void *, int, void *) = dlsym(RTLD_NEXT, "_ZN10InfraInput20GetPhyKeyStatusCacheEiP21_InfraInputPhyKeyData");
    int (*inhibited)(void *, int) = dlsym(RTLD_NEXT, "_ZN10InfraInput9GetKeyInhEi");
    if (!acquire || !release || !read_key || !inhibited) {
        record("input.mode.unavailable", key);
        return;
    }
    void *infra = acquire();
    if (!infra) {
        record("input.mode.unavailable", key);
        return;
    }
    int position = read_key(infra, key, NULL);
    record("input.mode.readback", (uint32_t)position);
    if (command->kind == UI_COMMAND_MODE_STATUS) goto done;
    if (inhibited(infra, key)) {
        record("input.mode.inhibited", key);
        goto done;
    }
    if (position == command->mode) {
        record("input.mode.current", (uint32_t)position);
        goto done;
    }

    if (!pc_physical_input((uint32_t)key,command->mode)) goto done;
    record("input.mode.submitted", command->mode);
    /* This is the UART worker. Leave draw and input processing free while
     * the physical-input thread handles the new position. */
    for (unsigned attempt = 0; attempt < 12; ++attempt) {
        position = read_key(infra, key, NULL);
        if (position == command->mode) break;
        if (attempt < 11) usleep(50000);
    }
    record("input.mode.readback", (uint32_t)position);
    record("input.mode.matched", position == command->mode);
done:
    release();
    __sync_lock_test_and_set(&pc_mode_snapshot_pending,1);
    headless_request_capture();
}

#endif

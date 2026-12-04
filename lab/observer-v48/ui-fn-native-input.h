#ifndef A7M3_PC_UI_FN_NATIVE_INPUT_H
#define A7M3_PC_UI_FN_NATIVE_INPUT_H

/* PC observer fixture. Caller supplies the low 32 bits of monotonic ms.
 * Worker APIs never inspect firmware UI objects. drain() is UI-thread only. */
#define UI_FN_NATIVE_TIMEOUT_MS UINT32_C(5000)
#define UI_FN_PHASE_IDLE 0u
#define UI_FN_PHASE_QUEUED 1u
#define UI_FN_PHASE_PENDING 2u
#define UI_FN_PHASE_ARMING 3u
#define UI_FN_PHASE_SEND 4u

struct ui_fn_native_views {
    uintptr_t fn, quick, finder, dialog;
    uint32_t fn_id, quick_id, finder_id, dialog_id;
    unsigned duplicate;
};

static struct {
    uintptr_t view4_base, view6_base;
    unsigned phase, sequence;
    uint32_t deadline_ms;
} ui_fn_native_state;

static int ui_fn_native_exact(void *symbol, uintptr_t base, uintptr_t bias)
{
    Dl_info info;
    uintptr_t address;
    if (symbol == NULL || base == 0 || !dladdr(symbol, &info) ||
        (uintptr_t)info.dli_fbase != base) return 0;
    address = (uintptr_t)symbol & ~(uintptr_t)1;
    return address >= base && address - base == bias;
}

static void ui_fn_native_note_module(const char *path, void *handle)
{
    Dl_info a_info, b_info;
    void *a;
    void *b;
    uintptr_t base;
    if (path == NULL || handle == NULL) return;
    if (strstr(path, "viewUnified4.so") != NULL) {
        a = dlsym(handle, "ViewFnMenuToInstance");
        b = dlsym(handle, "ViewQuickNaviToInstance");
        if (a == NULL || b == NULL || !dladdr(a, &a_info) ||
            !dladdr(b, &b_info) || a_info.dli_fbase == NULL ||
            a_info.dli_fbase != b_info.dli_fbase) return;
        base = (uintptr_t)a_info.dli_fbase;
        if (!ui_fn_native_exact(a, base, UINT32_C(0x197ad4)) ||
            !ui_fn_native_exact(b, base, UINT32_C(0x1d5a1c))) return;
        ui_fn_native_state.view4_base = base;
        record("native.fninput.view4.base", base);
    } else if (strstr(path, "viewUnified6.so") != NULL) {
        a = dlsym(handle, "ViewExecuteConfirmDlgToInstance");
        if (a == NULL || !dladdr(a, &a_info) || a_info.dli_fbase == NULL)
            return;
        base = (uintptr_t)a_info.dli_fbase;
        if (!ui_fn_native_exact(a, base, UINT32_C(0x4391e))) return;
        ui_fn_native_state.view6_base = base;
        record("native.fninput.view6.base", base);
    }
}

static int ui_fn_native_resolve_loaded_view4(void)
{
    Dl_info a_info, b_info;
    void *a;
    void *b;
    uintptr_t base;
    if (ui_fn_native_state.view4_base != 0) return 1;
    a = dlsym(RTLD_NEXT, "ViewFnMenuToInstance");
    b = dlsym(RTLD_NEXT, "ViewQuickNaviToInstance");
    if (a == NULL || b == NULL || !dladdr(a, &a_info) ||
        !dladdr(b, &b_info) || a_info.dli_fbase == NULL ||
        a_info.dli_fbase != b_info.dli_fbase) return 0;
    base = (uintptr_t)a_info.dli_fbase;
    if (!ui_fn_native_exact(a, base, UINT32_C(0x197ad4)) ||
        !ui_fn_native_exact(b, base, UINT32_C(0x1d5a1c))) return 0;
    ui_fn_native_state.view4_base = base;
    return 1;
}

static int ui_fn_native_scan(struct ui_fn_native_views *out)
{
    uintptr_t manager, slots;
    unsigned count, index;
    if (out == NULL || object_base == 0 || views_base == 0) return 0;
    memset(out, 0, sizeof *out);
    manager = ui_u32((void *)(object_base + UINT32_C(0x13289f4)));
    if (manager < 4096 || manager > UINT32_MAX - 36) return 0;
    count = ui_u32((void *)manager);
    slots = ui_u32((void *)(manager + 32));
    if (count == 0 || count > 256 || slots < 4096 ||
        slots > UINT32_MAX - count * 16) return 0;
    for (index = 0; index < count; ++index) {
        uintptr_t view = ui_u32((void *)(slots + index * 16 + 4));
        uintptr_t vptr;
        uint32_t id;
        uintptr_t *target = NULL;
        uint32_t *target_id = NULL;
        if (view < 4096 || view > UINT32_MAX - UINT32_C(0x124)) continue;
        vptr = ui_u32((void *)view);
        id = ui_u32((void *)(slots + index * 16 + 8));
        if (ui_fn_native_state.view4_base != 0 &&
            vptr == ui_fn_native_state.view4_base + UINT32_C(0x292190)) {
            target = &out->fn; target_id = &out->fn_id;
        } else if (ui_fn_native_state.view4_base != 0 &&
                   vptr == ui_fn_native_state.view4_base + UINT32_C(0x2951c8)) {
            target = &out->quick; target_id = &out->quick_id;
        } else if (ui_fn_native_state.view4_base != 0 &&
                   vptr == ui_fn_native_state.view4_base + UINT32_C(0x290ec0)) {
            target = &out->finder; target_id = &out->finder_id;
        } else if (ui_fn_native_state.view6_base != 0 &&
                   vptr == ui_fn_native_state.view6_base + UINT32_C(0x839c0)) {
            target = &out->dialog; target_id = &out->dialog_id;
        }
        if (target != NULL) {
            if (*target != 0) out->duplicate = 1;
            *target = view; *target_id = id;
        }
    }
    return 1;
}

static void ui_fn_native_result(const char *status, const char *family,
                                uintptr_t view, uint32_t id)
{
    char line[288];
    int length = snprintf(line, sizeof line,
        "UI_FN_NATIVE {\"sequence\":%u,\"status\":\"%s\","
        "\"family\":\"%s\",\"view\":\"0x%08lx\","
        "\"manager_id\":\"0x%08x\",\"input_base\":\"0x15010120\","
        "\"candidate\":true,\"direct_open\":false,"
        "\"retry\":false}\n", ui_fn_native_state.sequence, status,
        family, (unsigned long)view, id);
    if (length > 0 && length < (int)sizeof line)
        write(2, line, (size_t)length);
}

/* Worker-safe: atomics only; no firmware object access. */
static int ui_fn_native_queue(void)
{
    /* One physical Fn input from the exact live RootSelector trigger table.
     * UI validation precedes worker dispatch. No direct application event. */
    if (!__sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                      UI_FN_PHASE_IDLE,
                                      UI_FN_PHASE_ARMING)) return 0;
    __sync_add_and_fetch(&ui_fn_native_state.sequence, 1);
    __sync_lock_test_and_set(&ui_fn_native_state.phase, UI_FN_PHASE_QUEUED);
    return 1;
}

/* Worker-safe monotonic timeout. UI objects are never read here. */
static int ui_fn_native_worker_poll(uint32_t monotonic_ms)
{
    if (__sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                      UI_FN_PHASE_SEND,
                                      UI_FN_PHASE_ARMING)) {
        void (*callback)(int, uint32_t *);
        uint32_t event[6] = {UINT32_C(0x15010120),0,0,0,0,0};
        callback = dlsym(RTLD_NEXT,
            "_ZN12InputService16callback_convertEiP16_InfraInputEvent");
        if (callback == NULL) {
            __sync_lock_test_and_set(&ui_fn_native_state.phase,UI_FN_PHASE_IDLE);
            ui_fn_native_result("unsupported", "none", 0, 0);
            return 1;
        }
        ui_fn_native_state.deadline_ms = monotonic_ms + UI_FN_NATIVE_TIMEOUT_MS;
        callback(0,event);
        record("input.fn.candidate.press",UINT32_C(0x15010121));
        usleep(50000);
        event[2]=1;
        callback(0,event);
        record("input.fn.candidate.release",UINT32_C(0x15010122));
        __sync_lock_test_and_set(&ui_fn_native_state.phase,UI_FN_PHASE_PENDING);
        return 1;
    }
    if (__sync_val_compare_and_swap(&ui_fn_native_state.phase, 0, 0) !=
        UI_FN_PHASE_PENDING) return 0;
    if ((int32_t)(monotonic_ms - ui_fn_native_state.deadline_ms) < 0) return 0;
    if (!__sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                      UI_FN_PHASE_PENDING,
                                      UI_FN_PHASE_IDLE)) return 0;
    ui_fn_native_result("timeout", "none", 0, 0);
    return 1;
}

/* UI-thread only. Validate the current page, then authorize one worker input. */
static void ui_fn_native_drain(uintptr_t shooting_page, int normal_menu_open,
                               uint32_t monotonic_ms)
{
    struct ui_fn_native_views views;
    unsigned phase = __sync_val_compare_and_swap(&ui_fn_native_state.phase, 0, 0);
    int scan_ok;
    if (phase == UI_FN_PHASE_IDLE) return;
    (void)ui_fn_native_resolve_loaded_view4();
    scan_ok = ui_fn_native_scan(&views);
    if (phase == UI_FN_PHASE_PENDING) {
        const char *family = NULL;
        uintptr_t view = 0;
        uint32_t id = 0;
        const char *failure = NULL;
        if (!scan_ok || views.duplicate) failure = "invalid-manager";
        else if (views.dialog != 0) failure = "modal";
        else if (views.finder != 0) failure = "finder";
        else if (views.fn != 0) { family = "fn"; view = views.fn; id = views.fn_id; }
        else if (views.quick != 0) failure = "unexpected-quick";
        if ((failure != NULL || family != NULL) &&
            __sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                         UI_FN_PHASE_PENDING,
                                         UI_FN_PHASE_IDLE))
            ui_fn_native_result(failure != NULL ? failure : "observed",
                                family != NULL ? family : "none", view, id);
        return;
    }
    if (phase != UI_FN_PHASE_QUEUED) return;
    /* View4 is normally loaded lazily by the stock Fn event itself. */
    if (!scan_ok || views.duplicate ||
        shooting_page < 4096 ||
        ui_u32((void *)shooting_page) != views_base + UINT32_C(0x878328) ||
        normal_menu_open || views.fn != 0 || views.quick != 0 ||
        views.finder != 0 || views.dialog != 0) {
        if (__sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                         UI_FN_PHASE_QUEUED,
                                         UI_FN_PHASE_IDLE))
            ui_fn_native_result("rejected", "none", 0, 0);
        return;
    }
    (void)monotonic_ms;
    if (!__sync_bool_compare_and_swap(&ui_fn_native_state.phase,
                                      UI_FN_PHASE_QUEUED,
                                      UI_FN_PHASE_SEND)) return;
    ui_fn_native_result("candidate-ready", "unknown", shooting_page, 0);
}

#endif

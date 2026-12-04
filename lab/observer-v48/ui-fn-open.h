#ifndef A7M3_PC_UI_FN_OPEN_H
#define A7M3_PC_UI_FN_OPEN_H

/*
 * PC-observer-only @V041 acceptance fixture.
 *
 * Integration assumptions supplied by ui-observe.c:
 *   object_base, views_base, ui_u32(), record(), write(), dlsym(), dladdr().
 * The command worker may only queue a request.  ui_fn_open_drain() must be
 * called by try_original_menu() on the original draw/UI thread.
 */

#define UI_FN_OPEN_MAX_PENDING_FRAMES 120u

struct ui_fn_view_snapshot {
    uintptr_t fn;
    uintptr_t quick;
    uintptr_t dialog;
    uint32_t fn_id;
    uint32_t quick_id;
    uint32_t dialog_id;
    unsigned duplicate;
};

static struct {
    uintptr_t view4_base;
    uintptr_t view6_base;
    unsigned requested;
    unsigned pending;
    unsigned pending_frames;
    unsigned sequence;
} ui_fn_open_state;

static int ui_fn_exact_symbol(void *symbol, uintptr_t base, uintptr_t bias)
{
    Dl_info info;
    uintptr_t address;
    if (symbol == NULL || base == 0 || !dladdr(symbol, &info) ||
        (uintptr_t)info.dli_fbase != base)
        return 0;
    address = (uintptr_t)symbol & ~(uintptr_t)1;
    return address >= base && address - base == bias;
}

/* Resolve only symbols from an already-loaded module.  RTLD_NEXT does not
 * load viewUnified4.so and this helper must never manufacture a loader side
 * effect merely to service the observer command. */
static int ui_fn_resolve_loaded_view4(void)
{
    Dl_info first_info, second_info;
    void *first;
    void *second;
    uintptr_t base;
    if (ui_fn_open_state.view4_base != 0) return 1;
    first = dlsym(RTLD_NEXT, "ViewFnMenuToInstance");
    second = dlsym(RTLD_NEXT, "ViewQuickNaviToInstance");
    if (first == NULL || second == NULL || !dladdr(first, &first_info) ||
        !dladdr(second, &second_info) || first_info.dli_fbase == NULL ||
        first_info.dli_fbase != second_info.dli_fbase)
        return 0;
    base = (uintptr_t)first_info.dli_fbase;
    if (!ui_fn_exact_symbol(first, base, UINT32_C(0x197ad4)) ||
        !ui_fn_exact_symbol(second, base, UINT32_C(0x1d5a1c)))
        return 0;
    ui_fn_open_state.view4_base = base;
    record("native.fnquick.view4.base", base);
    return 1;
}

static void ui_fn_note_module(const char *path, void *handle)
{
    Dl_info first_info, second_info;
    void *first;
    void *second;
    uintptr_t base;
    if (path == NULL || handle == NULL) return;
    if (strstr(path, "viewUnified4.so") != NULL) {
        first = dlsym(handle, "ViewFnMenuToInstance");
        second = dlsym(handle, "ViewQuickNaviToInstance");
        if (first == NULL || second == NULL || !dladdr(first, &first_info) ||
            !dladdr(second, &second_info) || first_info.dli_fbase == NULL ||
            first_info.dli_fbase != second_info.dli_fbase)
            return;
        base = (uintptr_t)first_info.dli_fbase;
        if (!ui_fn_exact_symbol(first, base, UINT32_C(0x197ad4)) ||
            !ui_fn_exact_symbol(second, base, UINT32_C(0x1d5a1c)))
            return;
        ui_fn_open_state.view4_base = base;
        record("native.fnquick.view4.base", base);
    } else if (strstr(path, "viewUnified6.so") != NULL) {
        first = dlsym(handle, "ViewExecuteConfirmDlgToInstance");
        if (first == NULL || !dladdr(first, &first_info) ||
            first_info.dli_fbase == NULL)
            return;
        base = (uintptr_t)first_info.dli_fbase;
        if (!ui_fn_exact_symbol(first, base, UINT32_C(0x4391e))) return;
        ui_fn_open_state.view6_base = base;
        record("native.fnquick.view6.base", base);
    }
}

static int ui_fn_scan_views(struct ui_fn_view_snapshot *out)
{
    uintptr_t manager;
    uintptr_t slots;
    unsigned count;
    unsigned index;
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
        if (ui_fn_open_state.view4_base != 0 &&
            vptr == ui_fn_open_state.view4_base + UINT32_C(0x292190)) {
            target = &out->fn;
            target_id = &out->fn_id;
        } else if (ui_fn_open_state.view4_base != 0 &&
                   vptr == ui_fn_open_state.view4_base + UINT32_C(0x2951c8)) {
            target = &out->quick;
            target_id = &out->quick_id;
        } else if (ui_fn_open_state.view6_base != 0 &&
                   vptr == ui_fn_open_state.view6_base + UINT32_C(0x839c0)) {
            target = &out->dialog;
            target_id = &out->dialog_id;
        }
        if (target != NULL) {
            if (*target != 0) out->duplicate = 1;
            *target = view;
            *target_id = id;
        }
    }
    return out->duplicate == 0;
}

static int ui_fn_dual_mode(unsigned *mode)
{
    unsigned (*get_mode)(void);
    if (mode == NULL) return 0;
    get_mode = dlsym(RTLD_NEXT,
        "_ZN12InputService22getCurrentDualFuncModeEv");
    if (!ui_fn_exact_symbol((void *)get_mode, object_base,
                            UINT32_C(0x11495c)))
        return 0;
    *mode = get_mode();
    return 1;
}

static void ui_fn_write_result(const char *status, const char *family,
                               uintptr_t view, uint32_t id,
                               int display_known, int display,
                               int dual_known, unsigned dual_mode)
{
    char line[384];
    int length = snprintf(line, sizeof line,
        "UI_FN_OPEN {\"sequence\":%u,\"status\":\"%s\","
        "\"family\":\"%s\",\"view\":\"0x%08lx\","
        "\"manager_id\":\"0x%08x\",\"display_known\":%s,"
        "\"display\":%d,\"dual_mode_known\":%s,\"dual_mode\":%u,"
        "\"route\":\"@V041\",\"physical_key_claim\":false}\n",
        ui_fn_open_state.sequence, status, family,
        (unsigned long)view, id, display_known ? "true" : "false", display,
        dual_known ? "true" : "false", dual_mode);
    if (length > 0 && length < (int)sizeof line) write(2, line, (size_t)length);
}

static int ui_fn_open_queue(void)
{
    if (ui_fn_open_state.requested || ui_fn_open_state.pending) return 0;
    __sync_lock_test_and_set(&ui_fn_open_state.requested, 1);
    return 1;
}

static void ui_fn_open_drain(uintptr_t shooting_page, int normal_menu_open)
{
    struct ui_fn_view_snapshot views;
    uintptr_t selected = 0;
    uint32_t selected_id = 0;
    const char *family = "none";
    int display = -1;
    int display_known = 0;
    unsigned dual_mode = 0;
    int dual_known;
    int scan_ok;

    /* The draw hook is hot.  Do not resolve symbols, scan the manager or call
     * stock state APIs unless a bounded request is queued or being observed. */
    if (!ui_fn_open_state.pending &&
        __sync_val_compare_and_swap(&ui_fn_open_state.requested, 0, 0) == 0)
        return;

    (void)ui_fn_resolve_loaded_view4();
    dual_known = ui_fn_dual_mode(&dual_mode);
    scan_ok = ui_fn_scan_views(&views);

    if (scan_ok) {
        if (views.fn != 0) {
            selected = views.fn;
            selected_id = views.fn_id;
            family = "fn";
        } else if (views.quick != 0) {
            selected = views.quick;
            selected_id = views.quick_id;
            family = "quick";
        }
    }
    /* ViewFnMenu/ViewQuickNavi are ViewBase instances, not
     * LayoutableWidgetBase.  Display remains explicitly unknown until a
     * separately proved exact child widget is available. */

    if (ui_fn_open_state.pending) {
        if (!scan_ok || views.dialog != 0) {
            ui_fn_write_result("blocked", "none", 0, 0, 0, -1,
                               dual_known, dual_mode);
            ui_fn_open_state.pending = 0;
        } else if (selected != 0) {
            ui_fn_write_result("observed", family, selected, selected_id,
                               display_known, display, dual_known, dual_mode);
            ui_fn_open_state.pending = 0;
        } else if (++ui_fn_open_state.pending_frames >=
                   UI_FN_OPEN_MAX_PENDING_FRAMES) {
            ui_fn_write_result("timeout", "none", 0, 0, 0, -1,
                               dual_known, dual_mode);
            ui_fn_open_state.pending = 0;
        }
    }

    if (!__sync_lock_test_and_set(&ui_fn_open_state.requested, 0)) return;
    ++ui_fn_open_state.sequence;
    if (!scan_ok || shooting_page < 4096 ||
        ui_u32((void *)shooting_page) != views_base + UINT32_C(0x878328) ||
        normal_menu_open || views.dialog != 0 || selected != 0) {
        ui_fn_write_result("rejected", "none", 0, 0, 0, -1,
                           dual_known, dual_mode);
        return;
    }
    {
        void (*open_view)(void *, const char *, int, int);
        open_view = dlsym(RTLD_NEXT, "_ZN8ViewBase8openViewEPKcib");
        if (!ui_fn_exact_symbol((void *)open_view, object_base,
                                UINT32_C(0x12fea8))) {
            ui_fn_write_result("unsupported", "none", 0, 0, 0, -1,
                               dual_known, dual_mode);
            return;
        }
        ui_fn_write_result("requested", "unknown", shooting_page, 0,
                           0, -1, dual_known, dual_mode);
        open_view((void *)shooting_page, "@V041", 0, 0);
        ui_fn_open_state.pending = 1;
        ui_fn_open_state.pending_frames = 0;
    }
}

#endif

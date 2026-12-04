#include "fnq_component.h"
#include "fnq_kind_adapter.h"

#define a7m3_fnq_fn_entry a7m3_fnq_core_fn_entry
#define a7m3_fnq_fn_exit a7m3_fnq_core_fn_exit
#define a7m3_fnq_quick_entry a7m3_fnq_core_quick_entry
#define a7m3_fnq_quick_exit a7m3_fnq_core_quick_exit
#define a7m3_fnq_dialog_entry a7m3_fnq_core_dialog_entry
#define a7m3_fnq_dialog_exit a7m3_fnq_core_dialog_exit
#define a7m3_fnq_get_status a7m3_fnq_core_get_status
#include "fn_quick_receiver.c"
#undef a7m3_fnq_fn_entry
#undef a7m3_fnq_fn_exit
#undef a7m3_fnq_quick_entry
#undef a7m3_fnq_quick_exit
#undef a7m3_fnq_dialog_entry
#undef a7m3_fnq_dialog_exit
#undef a7m3_fnq_get_status

#if !defined(FN_QUICK_HOST_TEST)
#define a7m3_fnq_detail_tick a7m3_fnq_detail_tick_core
#define a7m3_fnq_detail_has_pending a7m3_fnq_detail_has_pending_core
#include "../detail_pointer.c"
#undef a7m3_fnq_detail_tick
#undef a7m3_fnq_detail_has_pending
#include "../mymenu_pointer.c"

A7M3_FNQ_EXPORT void a7m3_fnq_detail_tick(void) {
    a7m3_fnq_detail_tick_core();
    mymenu_tick();
}
A7M3_FNQ_EXPORT int a7m3_fnq_detail_has_pending(void) {
    return a7m3_fnq_detail_has_pending_core() || mymenu_wait.active;
}
#include "../scale_pointer.c"

static int iso_limit_native_horizontal_allowed(void *view,uintptr_t view_module_base) {
    /* The original mode-1 resolver uses predicate 4 for both horizontal releases. */
    typedef int (*stock_predicate)(void *);
    const stock_predicate predicate=(stock_predicate)(view_module_base+UINT32_C(0x1b80d1));
    return predicate(view)!=0;
}

#include "../iso_limits_pointer.c"
#include "../wb_pointer.c"
#include "../style_pointer.c"
#include "../horizontal_belt.h"
#include "../caution_pointer.c"

extern void stock_set_mode(void *, unsigned char)
    __asm__("_ZN2ux6wgtsys6Widget7setModeENS0_10WidgetModeE");

static fnq_mode_manager component_modes;
static uint32_t component_modes_initialized;

static uint32_t component_current_generation(enum fnq_mode_kind kind,
                                              void *view) {
    a7m3_fnq_status status;
    if (!a7m3_fnq_core_get_status(&status,sizeof status)) return 0;
    return fnq_generation_from_core(&status,kind,view,native_tid());
}

static int prepare_component_modes(void) {
    fnq_mode_ops ops;
    if (component_modes_initialized) return 1;
    zero_bytes(&ops, sizeof ops);
    ops.get_widget = stock_get_widget;
    ops.get_parent = stock_widget_parent;
    ops.get_display = stock_get_display;
    ops.set_mode = stock_set_mode;
    ops.current_tid = native_tid;
    ops.current_generation = component_current_generation;
    ops.fn_view_vtable = &stock_fn_vtable;
    ops.quick_view_vtable = &stock_quick_vtable;
    ops.dialog_view_vtable = &stock_dialog_vtable;
    ops.fn_button_vtable = &stock_fn_button_vtable;
    ops.quick_button_vtable = &stock_quick_button_vtable;
    ops.dialog_button_vtable = &stock_dialog_button_vtable;
    if (!fnq_mode_init(&component_modes, &ops)) return 0;
    component_modes_initialized = 1;
    return 1;
}

static void enter_modes(enum fnq_mode_kind kind, void *view) {
    a7m3_fnq_status status;
    if (!prepare_component_modes()) return;
    if (!a7m3_fnq_core_get_status(&status, sizeof status)) return;
    if (status.ui_tid != native_tid()) return;
    if (kind==FNQ_MODE_FN || kind==FNQ_MODE_QUICK)
        __atomic_store_n(&detail_tid,status.ui_tid,__ATOMIC_RELEASE);
    detail_reset();
    mymenu_reset();
    horizontal_belt_cancel();
    popup_reset();
    date_reset();
    scale_reset();
    iso_limit_reset();
    caution_reset();
    (void)fnq_mode_enter(&component_modes, kind, view, status.ui_tid);
}

static void exit_modes(enum fnq_mode_kind kind, void *view) {
    if (!component_modes_initialized) return;
    mymenu_reset();
    (void)fnq_mode_exit(&component_modes, kind, view);
}

static void refresh_active_modes(void) {
    a7m3_fnq_status status;
    enum fnq_mode_kind kind;
    if (!component_modes_initialized ||
        !a7m3_fnq_core_get_status(&status,sizeof status) ||
        status.ui_tid != native_tid() || status.dialog_view != 0) return;
    kind = fnq_mode_from_core(status.active_kind);
    if (kind != FNQ_MODE_FN && kind != FNQ_MODE_QUICK) return;
    (void)fnq_mode_refresh(&component_modes,kind,
                           (void *)(uintptr_t)status.base_view);
}
#else
static void enter_modes(enum fnq_mode_kind kind, void *view) {
    (void)kind; (void)view;
}
static void exit_modes(enum fnq_mode_kind kind, void *view) {
    (void)kind; (void)view;
}
#endif

A7M3_FNQ_EXPORT void a7m3_fnq_fn_entry(void *view) {
    a7m3_fnq_core_fn_entry(view);
    enter_modes(FNQ_MODE_FN, view);
}

A7M3_FNQ_EXPORT void a7m3_fnq_fn_exit(void *view) {
    exit_modes(FNQ_MODE_FN, view);
    a7m3_fnq_core_fn_exit(view);
}

A7M3_FNQ_EXPORT void a7m3_fnq_quick_entry(void *view) {
    a7m3_fnq_core_quick_entry(view);
    enter_modes(FNQ_MODE_QUICK, view);
}

A7M3_FNQ_EXPORT void a7m3_fnq_quick_exit(void *view) {
    exit_modes(FNQ_MODE_QUICK, view);
    a7m3_fnq_core_quick_exit(view);
}

A7M3_FNQ_EXPORT void a7m3_fnq_dialog_entry(void *view) {
    a7m3_fnq_core_dialog_entry(view);
    enter_modes(FNQ_MODE_DIALOG, view);
}

A7M3_FNQ_EXPORT void a7m3_fnq_dialog_exit(void *view) {
    exit_modes(FNQ_MODE_DIALOG, view);
    a7m3_fnq_core_dialog_exit(view);
}

A7M3_FNQ_EXPORT int a7m3_fnq_get_status(a7m3_fnq_status *out,
                                        size_t out_size) {
    return a7m3_fnq_core_get_status(out, out_size);
}

A7M3_FNQ_EXPORT int a7m3_fnq_component_get_status(
    a7m3_fnq_component_status *out, size_t out_size) {
    if (out == NULL || out_size < sizeof *out) return 0;
    zero_bytes(out, sizeof *out);
    out->version = A7M3_FNQ_COMPONENT_STATUS_VERSION;
    out->bytes = (uint32_t)sizeof *out;
    out->deployable = 0;
    out->mode_contract_live_verified = 0;
    if (!a7m3_fnq_core_get_status(&out->receiver,
                                  sizeof out->receiver)) return 0;
    #if !defined(FN_QUICK_HOST_TEST)
    if (!component_modes_initialized) {
        out->mode.version = FNQ_MODE_STATUS_VERSION;
        out->mode.bytes = (uint32_t)sizeof out->mode;
        out->mode.deployable = 0;
        out->mode.policy_mode2_to_0 = 1;
        return 1;
    }
    return fnq_mode_get_status(&component_modes, &out->mode,
                               sizeof out->mode);
    #else
    out->mode.version = FNQ_MODE_STATUS_VERSION;
    out->mode.bytes = (uint32_t)sizeof out->mode;
    out->mode.deployable = 0;
    out->mode.policy_mode2_to_0 = 1;
    return 1;
    #endif
}

typedef struct fnq_pointer_vec2 { float x, y; } fnq_pointer_vec2;

/* This resolver deliberately does not require WidgetSystem::findHit to name
 * our button: the stock global walk can omit a visible embedded child before
 * Widget::isHit is evaluated.  It retains all view/model/identity checks. */
static int resolve_pointer_target(void *owner, uint32_t receiver32,
                                  int32_t x, int32_t y, tap_target *target) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind);
    void *receiver = (void *)(uintptr_t)receiver32;
    uint32_t slot = 0, mapped = 0, item = 0;
    void *node;
    (void)x; (void)y;
    if (owner != &state || target == NULL ||
        !target_eligible(kind, view, receiver)) return 0;
    if (kind == FNQ_FN) {
        if (!fn_slot_for(view, receiver, &slot, 1)) return 0;
        item = read_u32(view, UINT32_C(0x158) + slot * 4);
    } else if (kind == FNQ_QUICK) {
        if (!quick_slot_for(view, receiver, &slot, &mapped)) return 0;
        node = state.ops.quick_item_at(view, mapped);
        if (!pointer_ok(node)) return 0;
        item = state.ops.quick_item_key(view, node);
        if (item == UINT32_MAX) return 0;
    } else return 0;
    target->view = (uint32_t)kind;
    target->owner = (uint32_t)(uintptr_t)view;
    target->widget = receiver32;
    target->item = item;
    target->revision = revision_for(kind, view, receiver);
    target->slot = slot;
    return 1;
}

static int pointer_contains(void *candidate, void *hit) {
    uint32_t depth;
    for (depth = 0; pointer_ok(hit) && depth < 32; ++depth) {
        if (hit == candidate) return 1;
        hit = state.ops.widget_parent(hit);
    }
    return 0;
}

/* Commit-time reinspection mirrors inspect_target but intentionally does not
 * consult the global hit walker: the direct pointer API carries the actual
 * framebuffer coordinates and has already proved Widget::isHit locally. */
static int pointer_inspect(void *ui, const tap_target *requested,
                           tap_target *actual, uint32_t *selected_item,
                           int *has_selection, uint32_t *selected_slot) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind);
    if (ui != &state || requested == NULL || actual == NULL ||
        selected_item == NULL || has_selection == NULL || selected_slot == NULL ||
        requested->view != (uint32_t)kind ||
        requested->owner != (uint32_t)(uintptr_t)view ||
        !resolve_pointer_target(&state, requested->widget,
                                state.tap.x, state.tap.y, actual)) return 0;
    if (kind == FNQ_FN) *has_selection = selected_fn(view, selected_item, selected_slot);
    else if (kind == FNQ_QUICK) *has_selection = selected_quick(view, selected_item, selected_slot);
    else return 0;
    return 1;
}

static void *pointer_unique_target(int32_t x, int32_t y) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind), *only = NULL, *foreign = NULL, *system;
    const uint32_t *ids;
    uint32_t count, i, j;
    fnq_pointer_vec2 point;
    if ((kind != FNQ_FN && kind != FNQ_QUICK) || !pointer_ok(view) ||
        !on_owner_thread() || state.ops.widget_is_hit == NULL) return NULL;
    if (kind != FNQ_DIALOG && modal_blocks_base()) return NULL;
    system = state.ops.widget_system();
    if (!pointer_ok(system)) return NULL;
    point.x = (float)x; point.y = (float)y;
    /* A non-owned topmost stock hit retains priority.  NULL does not veto the
     * per-widget check because the original global walker has extra gates. */
    foreign = state.ops.find_hit(system, point.x, point.y, 0);
    ids = kind == FNQ_FN ? fn_ids : quick_ids;
    count = kind == FNQ_FN ? 12u : 42u;
    for (i = 0; i < count; ++i) {
        void *candidate = state.ops.get_widget(view, ids[i]);
        int duplicate = 0;
        if (!pointer_ok(candidate)) continue;
        for (j = 0; j < i; ++j)
            if (state.ops.get_widget(view, ids[j]) == candidate) duplicate = 1;
        if (duplicate || !target_eligible(kind, view, candidate) ||
            state.ops.widget_is_hit(candidate, &point) == 0) continue;
        if (foreign != NULL && !pointer_contains(candidate, foreign)) return NULL;
        if (only != NULL && only != candidate) return NULL;
        only = candidate;
    }
    return only;
}

#if !defined(FN_QUICK_HOST_TEST)
static void *current_drag_view(void) {
    uint32_t page=0;
    void *view=NULL;
    if (state.active_kind!=FNQ_DIALOG && !modal_blocks_base()) {
        void *system=state.ops.widget_system();
        if (pointer_ok(system) && !state.ops.get_capture(system,0))
            view=detail_scan_view(&page,0);
    }
    if (view && (named(view,"10ViewFnMenu") || named(view,"13ViewQuickNavi")) &&
        view!=view_for_kind(state.active_kind)) view=NULL;
    return view;
}
#endif

/* A native down may tentatively claim a supported horizontal belt; the
 * queued bridge defers the stock tap-versus-drag decision until movement. */
A7M3_FNQ_EXPORT int a7m3_fnq_drag_pointer(uint32_t phase,int32_t x,int32_t y) {
#if defined(FN_QUICK_HOST_TEST)
    (void)phase; (void)x; (void)y; return 0;
#else
    const int32_t owner=detail_owner();
    if (!prepare_state() || owner<=0 || native_tid()!=owner) return 0;
    if (phase==4) return horizontal_belt_pointer(NULL,state.generation,4,x,y);
    return horizontal_belt_pointer(current_drag_view(),state.generation,phase,x,y);
#endif
}

/* Read-only geometry/generation check before a deferred belt tap is replayed
 * to the native widget receiver. Phase 3 validates without committing. */
A7M3_FNQ_EXPORT int a7m3_fnq_drag_replay_safe(int32_t x,int32_t y) {
#if defined(FN_QUICK_HOST_TEST)
    (void)x; (void)y; return 0;
#else
    const int32_t owner=detail_owner();
    if (!prepare_state() || owner<=0 || native_tid()!=owner) return 0;
    return horizontal_belt_replay_safe(current_drag_view(),state.generation,x,y);
#endif
}

#if !defined(FN_QUICK_HOST_TEST)
#define FNQ_MY_MENU_NATIVE 1
#include "../detail_dispatch.h"
#endif
#if !defined(FN_QUICK_HOST_TEST) || defined(FNQ_TEST_EXECUTE_CONFIRM)
#include "execute_confirm_pointer.inc"
#endif

A7M3_FNQ_EXPORT int a7m3_fnq_pointer(uint32_t phase, int32_t x, int32_t y) {
    void *receiver, *system, *existing;
    enum tap_event event;
    enum tap_result result;
    uint32_t was_active, generation;
    tap_target hit;
    tap_menu_ops ops;
    if (!prepare_state()) return 0;
#if !defined(FN_QUICK_HOST_TEST) || defined(FNQ_TEST_EXECUTE_CONFIRM)
    if (execute_confirm_pointer(phase,x,y)) return 1;
#endif
#if !defined(FN_QUICK_HOST_TEST)
    if ((phase==1u || phase==4u) && native_tid()==detail_owner()) drive_reset();
    if (component_detail_pointer(phase,x,y)) return 1;
#endif
    if (!on_owner_thread()) return 0;
    if (phase == 4u) {
        if (state.tap.active == 0) return 0;
        cancel_gesture();
        return 1;
    }
    if (phase == 1u) event = TAP_DOWN;
    else if (phase == 2u) event = TAP_UP;
    else if (phase == 3u) event = TAP_MOVE;
    else return 0;
    system = state.ops.widget_system();
    if (!pointer_ok(system)) return 0;
    if (event == TAP_DOWN) {
        if (state.tap.active != 0) { cancel_gesture(); return 0; }
        receiver = pointer_unique_target(x, y);
        if (!pointer_ok(receiver)) return 0;
    } else {
        receiver = (void *)(uintptr_t)state.tap.target.widget;
        if (state.tap.active == 0 || !pointer_ok(receiver)) return 0;
        /* Leaving the only target cancels an owned gesture; no confirmation. */
        if (pointer_unique_target(x, y) != receiver) {
            cancel_gesture();
            return 1;
        }
    }
    existing = state.ops.get_capture(system, 0);
    if (existing != NULL && existing != receiver && existing != state.captured) return 0;
    was_active = state.tap.active;
    generation = state.generation;
    if (!resolve_pointer_target(&state, (uint32_t)(uintptr_t)receiver, x, y, &hit)) {
        if (was_active != 0) { cancel_gesture(); return 1; }
        return 0;
    }
    ops = state.menu_ops;
    ops.inspect = pointer_inspect;
    state.busy = 1;
    result = tap_handle(&state.tap, event, 0, x, y, 0, &hit, TAP_SLOP,
                        tap_commit_current, &ops);
    state.busy = 0;
    if (state.generation != generation) return 1;
    if (was_active == 0 && state.tap.active != 0 && result == TAP_TRACKING) {
        state.captured = receiver;
        state.captured_mouse = 0;
        state.capture_owned = 0;
        if (existing == NULL) {
            state.ops.set_capture(receiver, 0, 1);
            if (state.ops.get_capture(system, 0) == receiver) state.capture_owned = 1;
            else { cancel_gesture(); return 0; }
        }
    }
    if (was_active != 0 && state.tap.active == 0) release_capture();
    return result != TAP_PASS;
}

/* Native queued WidgetSystem input reaches this entry before the stock
 * press dispatcher. The global stock walker can omit visible Fn/Quick
 * buttons. Use the same strict, view-scoped pointer resolver and suppress
 * the stock press/release pair only when this entry owns the contact. */
A7M3_FNQ_EXPORT int a7m3_fnq_detail_pointer(uint32_t phase,
                                             int32_t x, int32_t y) {
#if !defined(FN_QUICK_HOST_TEST)
    if (!prepare_state()) return 0;
    if (phase == 1u) refresh_active_modes();
#endif
    return a7m3_fnq_pointer(phase,x,y);
}

#include "owner_binding.h"
#include "menu_tap_contract.h"

_Static_assert(TAP_FN==5 && TAP_QUICK==6 && TAP_DIALOG==7,
               "FnQ core wire-kind contract changed");

static A7OwnerApi api;
static uint32_t ready,menu_tid,fn_tid;
static uintptr_t menu_view;
static A7OwnerTelemetry telemetry;
static A7FnTraceV10 fn_trace;
extern int32_t a7_detail_poll_owner_tid(void);
static void reject(uint32_t reason) {
    __atomic_store_n(&telemetry.last_reject,reason,__ATOMIC_RELAXED);
}

int a7_owner_init(const A7OwnerApi *source) {
    if(!source||__atomic_load_n(&ready,__ATOMIC_ACQUIRE)||
       !source->setting_entry||!source->setting_exit||
       !source->fn_entry||!source->quick_entry||
       !source->menu_status||!source->fn_status||!source->fn_component_status||
       !source->gettid||!source->bind_poll)return 0;
    api=*source;
    __atomic_store_n(&ready,1u,__ATOMIC_RELEASE);
    return 1;
}
static int menu_snapshot(a7m3_menu_receiver_status *out) {
    return api.menu_status(out,sizeof *out)&&
        out->version==A7M3_MENU_RECEIVER_STATUS_VERSION&&
        out->bytes==sizeof *out&&out->initialized;
}
static int fn_snapshot(a7m3_fnq_status *out) {
    return api.fn_status(out,sizeof *out)&&
        out->version==A7M3_FNQ_STATUS_VERSION&&
        out->bytes==sizeof *out&&out->initialized;
}
void a7_owner_setting_entry(void *view) {
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE))return;
    api.setting_entry(view);
    a7m3_menu_receiver_status current;
    int32_t tid=api.gettid();
    if(tid>0&&menu_snapshot(&current)&&current.view==(uintptr_t)view&&
       current.ui_tid==tid) {
        __atomic_store_n(&menu_view,(uintptr_t)view,__ATOMIC_RELEASE);
        __atomic_store_n(&menu_tid,(uint32_t)tid,__ATOMIC_RELEASE);
    }
}
void a7_owner_setting_exit(void *view) {
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE))return;
    a7m3_menu_receiver_status before;
    int matched=menu_snapshot(&before)&&before.view==(uintptr_t)view&&
        before.ui_tid==api.gettid();
    api.setting_exit(view);
    if(matched) {
        __atomic_store_n(&menu_tid,0,__ATOMIC_RELEASE);
        __atomic_store_n(&menu_view,0,__ATOMIC_RELEASE);
    }
}
void a7_owner_observe_refresh(void *list,uint32_t family) {
    __atomic_add_fetch(&telemetry.refresh_observations,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.observed_list,(uintptr_t)list,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.last_family,family,__ATOMIC_RELAXED);
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE)) {reject(A7_OWNER_NOT_READY);return;}
    a7m3_menu_receiver_status current;
    int32_t tid=api.gettid();
    uint32_t candidate=__atomic_load_n(&menu_tid,__ATOMIC_ACQUIRE);
    uintptr_t expected_view=__atomic_load_n(&menu_view,__ATOMIC_ACQUIRE);
    __atomic_store_n(&telemetry.observed_tid,tid,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.cached_menu_tid,candidate,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.cached_menu_view,expected_view,__ATOMIC_RELAXED);
    if(tid<=0||!candidate||candidate!=(uint32_t)tid) {reject(A7_OWNER_THREAD);return;}
    if(family!=1&&family!=3) {reject(A7_OWNER_FAMILY);return;}
    if(!menu_snapshot(&current)) {reject(A7_OWNER_STATUS);return;}
    __atomic_store_n(&telemetry.receiver_active,current.active,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.receiver_list,current.list,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.receiver_view,current.view,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.receiver_ui_tid,current.ui_tid,__ATOMIC_RELAXED);
    if(!current.active) {reject(A7_OWNER_INACTIVE);return;}
    if(!expected_view||current.view!=expected_view) {reject(A7_OWNER_VIEW);return;}
    if(current.list!=(uintptr_t)list) {reject(A7_OWNER_LIST);return;}
    if(current.ui_tid!=tid) {reject(A7_OWNER_UI_THREAD);return;}
    __atomic_add_fetch(&telemetry.bind_attempts,1u,__ATOMIC_RELAXED);
    if(!api.bind_poll(tid)) {reject(A7_OWNER_BIND_FAILED);return;}
    __atomic_add_fetch(&telemetry.bind_success,1u,__ATOMIC_RELAXED);
    reject(A7_OWNER_ACCEPT);
}
static void bind_fn(void *view,uint32_t kind) {
    a7m3_fnq_status current;
    int32_t tid=api.gettid();
    a7m3_fnq_component_status component;
    int status_ok=fn_snapshot(&current);
    int mode_ok=api.fn_component_status(&component,sizeof component)&&
        component.version==A7M3_FNQ_COMPONENT_STATUS_VERSION&&
        component.bytes==sizeof component;
    __atomic_store_n(&fn_trace.post_status_ok,status_ok,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.post_mode_status_ok,mode_ok,__ATOMIC_RELAXED);
    if(status_ok) {
        __atomic_store_n(&fn_trace.post_base_view,current.base_view,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_ui_tid,current.ui_tid,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_base_kind,current.base_kind,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_active_kind,current.active_kind,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_generation,current.generation,__ATOMIC_RELAXED);
    }
    if(mode_ok) {
        __atomic_store_n(&fn_trace.post_visible_widgets,component.mode.visible_widgets,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_hidden_widgets,component.mode.hidden_widgets,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_changed_mode2_to_0,component.mode.changed_mode2_to_0,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_mode_enter_ok,component.mode.enter_ok,__ATOMIC_RELAXED);
        __atomic_store_n(&fn_trace.post_mode_last_error,component.mode.last_error,__ATOMIC_RELAXED);
    }
    uint32_t menu_owner=__atomic_load_n(&menu_tid,__ATOMIC_ACQUIRE);
    uint32_t reject=0;
    if(tid<=0)reject=1;
    else if(menu_owner&&menu_owner!=(uint32_t)tid)reject=2;
    else if(!status_ok)reject=3;
    else if(current.base_view!=(uintptr_t)view)reject=4;
    else if(current.base_kind!=kind||current.active_kind!=kind)reject=5;
    else if(current.ui_tid!=tid)reject=6;
    else if(!api.bind_poll(tid))reject=7;
    else {
        __atomic_store_n(&fn_tid,(uint32_t)tid,__ATOMIC_RELEASE);
        __atomic_add_fetch(&fn_trace.bind_success,1u,__ATOMIC_RELAXED);
    }
    __atomic_store_n(&fn_trace.bind_reject,reject,__ATOMIC_RELAXED);
}
void a7_owner_fn_entry(void *view) {
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE))return;
    __atomic_add_fetch(&fn_trace.fn_entry_calls,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.passed_view,(uintptr_t)view,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.wrapper_tid,api.gettid(),__ATOMIC_RELAXED);
    api.fn_entry(view);
    bind_fn(view,TAP_FN);
}
void a7_owner_quick_entry(void *view) {
    if(!__atomic_load_n(&ready,__ATOMIC_ACQUIRE))return;
    __atomic_add_fetch(&fn_trace.quick_entry_calls,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.passed_view,(uintptr_t)view,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.wrapper_tid,api.gettid(),__ATOMIC_RELAXED);
    api.quick_entry(view);
    bind_fn(view,TAP_QUICK);
}
uint32_t a7_owner_fn_tid(void) {return __atomic_load_n(&fn_tid,__ATOMIC_ACQUIRE);}
void a7_owner_route_trace(unsigned slot,uintptr_t selected,int use_new) {
    if(slot!=11u&&slot!=13u)return;
    __atomic_add_fetch(slot==11u?&fn_trace.slot11_hits:&fn_trace.slot13_hits,1u,__ATOMIC_RELAXED);
    if(use_new)__atomic_add_fetch(slot==11u?&fn_trace.slot11_new:&fn_trace.slot13_new,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.last_slot,slot,__ATOMIC_RELAXED);
    __atomic_store_n(&fn_trace.last_selected_target,selected,__ATOMIC_RELAXED);
}
int a7_owner_fntrace(A7FnTraceV10 *out,uint32_t bytes) {
    if(!out||bytes<sizeof *out)return 0;
#define FT(field) out->field=__atomic_load_n(&fn_trace.field,__ATOMIC_RELAXED)
    FT(slot11_hits);FT(slot11_new);FT(slot13_hits);FT(slot13_new);
    FT(last_slot);FT(last_selected_target);FT(fn_entry_calls);FT(quick_entry_calls);
    FT(passed_view);FT(post_base_view);FT(wrapper_tid);FT(post_ui_tid);
    FT(post_status_ok);FT(post_base_kind);FT(post_active_kind);FT(post_generation);
    FT(post_mode_status_ok);FT(post_visible_widgets);FT(post_hidden_widgets);
    FT(post_changed_mode2_to_0);FT(post_mode_enter_ok);FT(post_mode_last_error);
    FT(bind_reject);FT(bind_success);
#undef FT
    out->fn_owner_tid=__atomic_load_n(&fn_tid,__ATOMIC_ACQUIRE);
    return 1;
}
int a7_owner_telemetry(A7OwnerTelemetry *out,uint32_t bytes) {
    if(!out||bytes<sizeof *out)return 0;
#define READ(field) out->field=__atomic_load_n(&telemetry.field,__ATOMIC_RELAXED)
    READ(refresh_observations);READ(bind_attempts);READ(bind_success);
    READ(last_reject);READ(last_family);READ(cached_menu_tid);
    READ(observed_tid);READ(receiver_ui_tid);READ(observed_list);
    READ(receiver_list);READ(receiver_view);READ(receiver_active);
    READ(cached_menu_view);
#undef READ
    out->poll_owner_tid=(uint32_t)a7_detail_poll_owner_tid();
    return 1;
}

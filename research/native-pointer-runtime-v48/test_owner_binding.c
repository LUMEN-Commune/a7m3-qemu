#include "owner_binding.h"
#include "menu_refresh_bridge.h"
#include "menu_tap_contract.h"

static int32_t tid=101;
static unsigned setting_entries,setting_exits,fn_entries,quick_entries,binds;
static a7m3_menu_receiver_status menu;
static a7m3_fnq_status fn;
static int32_t last_bound;
static int32_t immutable_poll_owner;
static uint32_t legacy_kind_override;
static unsigned stock_refreshes,mode_refreshes;
int a7native_route_committed_v7(void) {return 1;}
int32_t a7_detail_poll_owner_tid(void) {return immutable_poll_owner;}
static void stock_refresh(void *list) {(void)list;++stock_refreshes;}
static int mode_refresh(void *list,uint32_t family) {
    (void)list;(void)family;++mode_refreshes;return 0;
}

static int32_t gettid(void) {return tid;}
static int bind_poll(int32_t candidate) {
    ++binds;last_bound=candidate;
    if(candidate!=tid)return 0;
    if(!immutable_poll_owner)immutable_poll_owner=candidate;
    return immutable_poll_owner==candidate;
}
static void setting_entry(void *view) {
    ++setting_entries;
    menu.version=A7M3_MENU_RECEIVER_STATUS_VERSION;
    menu.bytes=sizeof menu;menu.initialized=1;
    menu.view=(uintptr_t)view;menu.ui_tid=tid;menu.active=0;
}
static void setting_exit(void *view) {(void)view;++setting_exits;menu.view=0;menu.active=0;}
static void fn_entry(void *view) {
    ++fn_entries;
    fn.version=A7M3_FNQ_STATUS_VERSION;fn.bytes=sizeof fn;fn.initialized=1;
    fn.base_view=(uintptr_t)view;fn.base_kind=legacy_kind_override?legacy_kind_override:TAP_FN;
    fn.active_kind=fn.base_kind;fn.ui_tid=tid;
}
static void quick_entry(void *view) {
    ++quick_entries;
    fn.version=A7M3_FNQ_STATUS_VERSION;fn.bytes=sizeof fn;fn.initialized=1;
    fn.base_view=(uintptr_t)view;fn.base_kind=legacy_kind_override?legacy_kind_override:TAP_QUICK;
    fn.active_kind=fn.base_kind;fn.ui_tid=tid;
}
static int menu_status(a7m3_menu_receiver_status *out,size_t size) {
    if(size!=sizeof *out)return 0;*out=menu;return 1;
}
static int fn_status(a7m3_fnq_status *out,size_t size) {
    if(size!=sizeof *out)return 0;*out=fn;return 1;
}
static int fn_component_status(a7m3_fnq_component_status *out,size_t size) {
    if(size!=sizeof *out)return 0;
    *out=(a7m3_fnq_component_status){0};
    out->version=A7M3_FNQ_COMPONENT_STATUS_VERSION;out->bytes=sizeof *out;
    out->mode.visible_widgets=3;out->mode.enter_ok=1;
    return 1;
}
#define REQUIRE(condition,number) do{if(!(condition))return (number);}while(0)
int main(void) {
    const A7OwnerApi api={setting_entry,setting_exit,fn_entry,quick_entry,
                          menu_status,fn_status,fn_component_status,gettid,bind_poll};
    REQUIRE(a7_owner_init(&api),1);
    REQUIRE(!a7_owner_init(&api),2);
    void *view=(void *)(uintptr_t)0x1110u;
    void *list=(void *)(uintptr_t)0x2220u;
    a7_owner_setting_entry(view);
    REQUIRE(setting_entries==1&&binds==0,3);
    menu.active=1;menu.list=(uintptr_t)list;
    REQUIRE(a7_menu_refresh_init(stock_refresh,stock_refresh,mode_refresh,
                                 a7_owner_observe_refresh),15);
    a7_menu_refresh_enable(1);
    a7_owner_observe_refresh((void *)(uintptr_t)0x2230u,1);
    REQUIRE(binds==0,4);
    a7_owner_observe_refresh(list,2);
    REQUIRE(binds==0,5);
    menu.view=(uintptr_t)0x9990u;
    a7_owner_observe_refresh(list,1);
    A7OwnerTelemetry rejected_stats;
    REQUIRE(binds==0&&a7_owner_telemetry(&rejected_stats,sizeof rejected_stats)&&
            rejected_stats.last_reject==A7_OWNER_VIEW,18);
    menu.view=(uintptr_t)view;
    a7_menu_refresh_tab(list);
    REQUIRE(stock_refreshes==1&&mode_refreshes==1&&binds==1&&last_bound==101,6);
    A7MenuRefreshTelemetry refresh_stats;
    A7OwnerTelemetry owner_stats;
    REQUIRE(a7_menu_refresh_telemetry(&refresh_stats,sizeof refresh_stats)&&
            refresh_stats.mode_failure==1&&refresh_stats.observer_calls==1,16);
    REQUIRE(a7_owner_telemetry(&owner_stats,sizeof owner_stats)&&
            owner_stats.last_reject==A7_OWNER_ACCEPT&&owner_stats.bind_success==1&&
            owner_stats.poll_owner_tid==101,17);

    /* A verified Settings owner on another TID refuses Fn binding. */
    tid=202;
    void *fn_view=(void *)(uintptr_t)0x3330u;
    a7_owner_fn_entry(fn_view);
    REQUIRE(fn_entries==1&&binds==1&&a7_owner_fn_tid()==0,7);
    A7FnTraceV10 trace;
    a7_owner_route_trace(11u,(uintptr_t)0x5511u,1);
    a7_owner_route_trace(13u,(uintptr_t)0x6611u,0);
    REQUIRE(a7_owner_fntrace(&trace,sizeof trace)&&
            trace.slot11_hits==1&&trace.slot11_new==1&&
            trace.slot13_hits==1&&trace.slot13_new==0&&
            trace.last_selected_target==0x6611u&&trace.last_slot==13u&&
            trace.fn_entry_calls==1&&trace.passed_view==(uintptr_t)fn_view&&
            trace.wrapper_tid==202&&trace.post_status_ok==1&&
            trace.post_base_kind==TAP_FN&&trace.post_ui_tid==202&&
            trace.post_mode_status_ok==1&&trace.post_visible_widgets==3&&
            trace.bind_reject==2,19);
    tid=101;
    a7_owner_setting_exit(view);
    REQUIRE(setting_exits==1,8);
    a7_owner_observe_refresh(list,1);
    REQUIRE(binds==1,9);

    /* Private mode IDs 1/2 must never pass the core wire-kind gate. */
    legacy_kind_override=1;
    a7_owner_fn_entry(fn_view);
    REQUIRE(fn_entries==2&&binds==1&&a7_owner_fn_tid()==0&&
            a7_owner_fntrace(&trace,sizeof trace)&&trace.bind_reject==5,21);
    legacy_kind_override=2;
    a7_owner_quick_entry((void *)(uintptr_t)0x4440u);
    REQUIRE(quick_entries==1&&binds==1&&a7_owner_fn_tid()==0&&
            a7_owner_fntrace(&trace,sizeof trace)&&trace.bind_reject==5,22);
    legacy_kind_override=0;

    /* After matching Fn entry returns, poll owner is bound before touch. */
    a7_owner_fn_entry(fn_view);
    REQUIRE(fn_entries==3&&binds==2&&last_bound==101&&a7_owner_fn_tid()==101,10);
    REQUIRE(a7_owner_fntrace(&trace,sizeof trace)&&trace.bind_reject==0&&
            trace.bind_success==1&&trace.fn_owner_tid==101,20);
    void *quick_view=(void *)(uintptr_t)0x4440u;
    a7_owner_quick_entry(quick_view);
    REQUIRE(quick_entries==2&&binds==3&&last_bound==101,11);
    /* A canceled first owner leaves the bridge bound to its old TID. A new
     * thread cannot silently take over; only the original source callback
     * executes and input/poll owner gates keep new-TID behavior stock-only. */
    tid=202;
    a7_owner_fn_entry(fn_view);
    REQUIRE(fn_entries==4&&binds==4&&last_bound==202&&
            immutable_poll_owner==101&&a7_owner_fn_tid()==101,12);
    a7_owner_setting_entry((void *)(uintptr_t)0x5550u);
    REQUIRE(setting_entries==2&&binds==4,13);
    a7_owner_fn_entry(fn_view);
    REQUIRE(fn_entries==5&&binds==5&&last_bound==202&&
            immutable_poll_owner==101&&a7_owner_fn_tid()==101,14);
    return 0;
}

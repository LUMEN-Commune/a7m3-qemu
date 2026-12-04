#ifndef A7_POINTER_OWNER_BINDING_H
#define A7_POINTER_OWNER_BINDING_H
#include <stdint.h>
#include <stddef.h>
#include "menu_receiver_status.h"
#include "fnq_receiver_status.h"
#include "fnq_component.h"
#include "fntrace_v10.h"

typedef struct {
    void (*setting_entry)(void *),(*setting_exit)(void *);
    void (*fn_entry)(void *),(*quick_entry)(void *);
    int (*menu_status)(a7m3_menu_receiver_status *,size_t);
    int (*fn_status)(a7m3_fnq_status *,size_t);
    int (*fn_component_status)(a7m3_fnq_component_status *,size_t);
    int32_t (*gettid)(void);
    int (*bind_poll)(int32_t);
} A7OwnerApi;
enum { A7_OWNER_ACCEPT=0, A7_OWNER_NOT_READY=1, A7_OWNER_THREAD=2,
       A7_OWNER_FAMILY=3, A7_OWNER_STATUS=4, A7_OWNER_INACTIVE=5,
       A7_OWNER_LIST=6, A7_OWNER_UI_THREAD=7, A7_OWNER_BIND_FAILED=8,
       A7_OWNER_VIEW=9 };
typedef struct {
    uint32_t refresh_observations, bind_attempts, bind_success;
    uint32_t last_reject, last_family, cached_menu_tid, poll_owner_tid;
    int32_t observed_tid, receiver_ui_tid;
    uintptr_t observed_list, receiver_list, receiver_view, cached_menu_view;
    uint32_t receiver_active;
} A7OwnerTelemetry;

int a7_owner_init(const A7OwnerApi *api);
void a7_owner_setting_entry(void *view);
void a7_owner_setting_exit(void *view);
void a7_owner_observe_refresh(void *list,uint32_t family);
void a7_owner_fn_entry(void *view);
void a7_owner_quick_entry(void *view);
uint32_t a7_owner_fn_tid(void);
int a7_owner_telemetry(A7OwnerTelemetry *out,uint32_t bytes);
void a7_owner_route_trace(unsigned slot,uintptr_t selected,int use_new);
int a7_owner_fntrace(A7FnTraceV10 *out,uint32_t bytes);
#endif

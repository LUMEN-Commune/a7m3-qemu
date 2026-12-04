#include "menu_refresh_bridge.h"

static a7_menu_stock_refresh original_tab, original_categorized;
static a7_menu_mode_refresh after_refresh;
static a7_menu_owner_observer observe_owner;
static unsigned ready, active;
static A7MenuRefreshTelemetry telemetry;
extern int a7native_route_committed_v7(void);

int a7_menu_refresh_init(a7_menu_stock_refresh tab,
                         a7_menu_stock_refresh categorized,
                         a7_menu_mode_refresh mode_refresh,
                         a7_menu_owner_observer owner_observer) {
    if (__atomic_load_n(&ready, __ATOMIC_ACQUIRE) || !tab || !categorized ||
        !mode_refresh || !owner_observer) return 0;
    original_tab = tab;
    original_categorized = categorized;
    after_refresh = mode_refresh;
    observe_owner = owner_observer;
    __atomic_store_n(&ready, 1u, __ATOMIC_RELEASE);
    return 1;
}

void a7_menu_refresh_enable(int enabled) {
    unsigned value = enabled && __atomic_load_n(&ready, __ATOMIC_ACQUIRE);
    __atomic_store_n(&active, value, __ATOMIC_RELEASE);
}

static void refresh(void *list, a7_menu_stock_refresh original, uint32_t family) {
    original(list);
    __atomic_add_fetch(&telemetry.refresh_calls,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.last_list,(uintptr_t)list,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.last_family,family,__ATOMIC_RELAXED);
    if (!__atomic_load_n(&active, __ATOMIC_ACQUIRE) ||
        !a7native_route_committed_v7()) return;
    int result=after_refresh(list,family);
    __atomic_store_n(&telemetry.last_mode_result,(uint32_t)result,__ATOMIC_RELAXED);
    __atomic_add_fetch(result?&telemetry.mode_success:&telemetry.mode_failure,1u,__ATOMIC_RELAXED);
    observe_owner(list,family);
    __atomic_add_fetch(&telemetry.observer_calls,1u,__ATOMIC_RELAXED);
}

int a7_menu_refresh_telemetry(A7MenuRefreshTelemetry *out,uint32_t bytes) {
    if(!out||bytes<sizeof *out)return 0;
    out->refresh_calls=__atomic_load_n(&telemetry.refresh_calls,__ATOMIC_RELAXED);
    out->mode_success=__atomic_load_n(&telemetry.mode_success,__ATOMIC_RELAXED);
    out->mode_failure=__atomic_load_n(&telemetry.mode_failure,__ATOMIC_RELAXED);
    out->observer_calls=__atomic_load_n(&telemetry.observer_calls,__ATOMIC_RELAXED);
    out->last_list=__atomic_load_n(&telemetry.last_list,__ATOMIC_RELAXED);
    out->last_family=__atomic_load_n(&telemetry.last_family,__ATOMIC_RELAXED);
    out->last_mode_result=__atomic_load_n(&telemetry.last_mode_result,__ATOMIC_RELAXED);
    return 1;
}

void a7_menu_refresh_tab(void *list) {
    if (__atomic_load_n(&ready, __ATOMIC_ACQUIRE)) refresh(list, original_tab, 1);
}

void a7_menu_refresh_categorized(void *list) {
    if (__atomic_load_n(&ready, __ATOMIC_ACQUIRE))
        refresh(list, original_categorized, 3);
}

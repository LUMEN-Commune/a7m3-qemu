#define main run_receiver_fixture
#include "test_receiver.c"
#undef main
#include "../../native-pointer-runtime-v48/menu_refresh_bridge.h"

static int routes_committed, observations, active_observations;

int a7native_route_committed_v7(void) { return routes_committed; }

static int verified_mode_refresh(void *list, uint32_t family) {
    a7m3_menu_receiver_status pending;
    if (refresh_tab_calls == 0 ||
        !a7m3_menu_receiver_get_status(&pending, sizeof pending)) return 0;
    (void)menu_receiver_activate_after_refresh((void *)pending.view, list,
                                             family, pending.generation);
    return 1;
}

static void observe_receiver(void *list, uint32_t family) {
    a7m3_menu_receiver_status current;
    ++observations;
    if (family == 1 &&
        a7m3_menu_receiver_get_status(&current, sizeof current) &&
        current.active && current.list == (uintptr_t)list &&
        current.view == (uintptr_t)fake_view && current.ui_tid == receiver_host_tid)
        ++active_observations;
}

int main(void) {
    uint32_t gen = fixture_pending_refresh();
    CHECK(a7_menu_refresh_init(fake_refresh_tab, fake_refresh_categorized,
                               verified_mode_refresh, observe_receiver));
    a7_menu_refresh_enable(1);
    a7_menu_refresh_tab(fake_list);
    CHECK(refresh_tab_calls == 1 && observations == 0 &&
          state.pending && !state.attached && state.generation == gen);

    routes_committed = 1;
    caution_on_refresh = 1;
    a7_menu_refresh_tab(fake_list);
    CHECK(refresh_tab_calls == 2 && observations == 1 &&
          active_observations == 0 && state.pending && !state.list);

    caution_on_refresh = 0;
    caution_active = 0;
    a7_menu_refresh_tab(fake_list);
    CHECK(refresh_tab_calls == 3 && observations == 2 &&
          active_observations == 1 && state.generation == gen + 1);
    CHECK(select_calls == 0 && capture_set_calls == 0 && event_push_calls == 0);
    puts("native v9 refresh order: stock, strict activation, active owner observation");
    return 0;
}

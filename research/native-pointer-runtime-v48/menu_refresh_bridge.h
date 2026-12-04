#ifndef A7_MENU_REFRESH_BRIDGE_H
#define A7_MENU_REFRESH_BRIDGE_H

#include <stdint.h>

typedef void (*a7_menu_stock_refresh)(void *list);
typedef int (*a7_menu_mode_refresh)(void *list, uint32_t family);
typedef void (*a7_menu_owner_observer)(void *list, uint32_t family);
typedef struct {
    uint32_t refresh_calls, mode_success, mode_failure, observer_calls;
    uintptr_t last_list;
    uint32_t last_family, last_mode_result;
} A7MenuRefreshTelemetry;

/* Bind verified stock targets before publishing either callback slot.
 * Disabling custom mode refresh still forwards the original callback. */
int a7_menu_refresh_init(a7_menu_stock_refresh tab,
                         a7_menu_stock_refresh categorized,
                         a7_menu_mode_refresh mode_refresh,
                         a7_menu_owner_observer owner_observer);
void a7_menu_refresh_enable(int enabled);
void a7_menu_refresh_tab(void *list);
void a7_menu_refresh_categorized(void *list);
int a7_menu_refresh_telemetry(A7MenuRefreshTelemetry *out, uint32_t bytes);

#endif

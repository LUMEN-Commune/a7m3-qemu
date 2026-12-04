#ifndef A7_NATIVE_TELEMETRY_V9_H
#define A7_NATIVE_TELEMETRY_V9_H
#include <stdint.h>
#include "menu_refresh_bridge.h"
#include "owner_binding.h"
#include "detail_poll_bridge.h"

/* Read-only diagnostic snapshot. Individual counters are atomic, but fields
 * are sampled one by one and are not a transactional snapshot. */
typedef struct {
    uint32_t version, bytes, phase, route_committed;
    A7MenuRefreshTelemetry refresh;
    A7OwnerTelemetry owner;
    A7PollTelemetry poll;
} A7NativeTelemetryV9;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(A7MenuRefreshTelemetry)==28,"refresh telemetry ABI");
_Static_assert(sizeof(A7OwnerTelemetry)==56,"owner telemetry ABI");
_Static_assert(sizeof(A7PollTelemetry)==88,"poll telemetry ABI");
_Static_assert(sizeof(A7NativeTelemetryV9)==188,"v9 telemetry ABI");
#endif

int a7native_telemetry_v9(void *destination,uint32_t capacity);
#endif

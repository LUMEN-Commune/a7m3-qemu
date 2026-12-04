#ifndef A7_DETAIL_POLL_BRIDGE_H
#define A7_DETAIL_POLL_BRIDGE_H

#include <stdint.h>

struct pollfd;
typedef int (*a7_poll_stock_fn)(struct pollfd *, unsigned long, int);
typedef int32_t (*a7_poll_gettid_fn)(void);
typedef int *(*a7_poll_errno_location_fn)(void);
typedef int (*a7_poll_bind_detail_fn)(int32_t);
typedef int (*a7_poll_detail_pending_fn)(void);
typedef void (*a7_poll_detail_tick_fn)(void);
typedef struct {
    uint32_t calls, exact_site_hits, foreign_site, foreign_thread;
    uint32_t route_reject, disabled, unbound, reentrant, errno_unavailable;
    uint32_t pending_before, pending_after, tick_count, capped_count;
    uint32_t poll_failures, owner_bind_success;
    uintptr_t last_return_address;
    int32_t owner_tid, call_tid, timeout_input, timeout_applied, poll_result;
    uint32_t cap_enabled;
} A7PollTelemetry;

int a7_detail_poll_init(uintptr_t verified_return_address, a7_poll_stock_fn original,
                        a7_poll_gettid_fn gettid, a7_poll_errno_location_fn errno_location,
                        a7_poll_bind_detail_fn bind_detail, a7_poll_detail_pending_fn pending,
                        a7_poll_detail_tick_fn tick);
/* Call from an independently verified lifecycle callback on its owner thread. */
int a7_detail_poll_bind_owner(int32_t verified_tid);
void a7_detail_poll_enable(int enabled);
/* Leave timeout capping off until the real wait-loop contract is verified. */
void a7_detail_poll_cap_timeout(int enabled);
/* Immutable after the first validated lifecycle bind; never cleared while
 * callbacks can remain published. Native input uses this as its first gate. */
int32_t a7_detail_poll_owner_tid(void);
int a7_detail_poll_telemetry(A7PollTelemetry *out,uint32_t bytes);

#if defined(A7_POLL_TEST)
int a7_detail_poll_test_call(uintptr_t return_address, struct pollfd *fds,
                             unsigned long count, int timeout);
#else
int a7_detail_poll(struct pollfd *fds, unsigned long count, int timeout);
#endif

#endif

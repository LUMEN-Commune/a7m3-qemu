#include "detail_poll_bridge.h"
extern int a7native_route_committed_v7(void);

static struct {
    uintptr_t return_address;
    a7_poll_stock_fn original;
    a7_poll_gettid_fn gettid;
    a7_poll_errno_location_fn errno_location;
    a7_poll_bind_detail_fn bind_detail;
    a7_poll_detail_pending_fn pending;
    a7_poll_detail_tick_fn tick;
    int32_t owner;
    unsigned ready, enabled, cap_timeout, ticking;
} bridge;
static A7PollTelemetry telemetry;

enum { DETAIL_POLL_LIMIT_MS = 16 };

int a7_detail_poll_init(uintptr_t verified_return_address, a7_poll_stock_fn original,
                        a7_poll_gettid_fn gettid, a7_poll_errno_location_fn errno_location,
                        a7_poll_bind_detail_fn bind_detail, a7_poll_detail_pending_fn pending,
                        a7_poll_detail_tick_fn tick) {
    if (__atomic_load_n(&bridge.ready, __ATOMIC_ACQUIRE) ||
        !(verified_return_address & 1u) || !original || !gettid || !errno_location ||
        !bind_detail || !pending || !tick) return 0;
    bridge.return_address=verified_return_address;
    bridge.original=original;
    bridge.gettid=gettid;
    bridge.errno_location=errno_location;
    bridge.bind_detail=bind_detail;
    bridge.pending=pending;
    bridge.tick=tick;
    __atomic_store_n(&bridge.ready,1u,__ATOMIC_RELEASE);
    return 1;
}

int a7_detail_poll_bind_owner(int32_t verified_tid) {
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE) || verified_tid<=0 ||
        bridge.gettid()!=verified_tid) return 0;
    int32_t owner=__atomic_load_n(&bridge.owner,__ATOMIC_ACQUIRE);
    if (owner) {
        if(owner!=verified_tid)return 0;
        __atomic_store_n(&bridge.cap_timeout,1u,__ATOMIC_RELEASE);
        __atomic_add_fetch(&telemetry.owner_bind_success,1u,__ATOMIC_RELAXED);
        return 1;
    }
    if (!bridge.bind_detail(verified_tid)) return 0;
    int bound=__atomic_compare_exchange_n(&bridge.owner,&owner,verified_tid,0,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE) ||
        owner==verified_tid;
    if(bound) {
        __atomic_store_n(&bridge.cap_timeout,1u,__ATOMIC_RELEASE);
        __atomic_add_fetch(&telemetry.owner_bind_success,1u,__ATOMIC_RELAXED);
    }
    return bound;
}

void a7_detail_poll_enable(int enabled) {
    unsigned value=enabled && __atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE);
    __atomic_store_n(&bridge.enabled,value,__ATOMIC_RELEASE);
}

void a7_detail_poll_cap_timeout(int enabled) {
    unsigned value=enabled && __atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE);
    __atomic_store_n(&bridge.cap_timeout,value,__ATOMIC_RELEASE);
}

int32_t a7_detail_poll_owner_tid(void) {
    return __atomic_load_n(&bridge.owner,__ATOMIC_ACQUIRE);
}

static int poll_at_site(uintptr_t return_address, struct pollfd *fds,
                        unsigned long count, int timeout) {
    /* A publishing caller must bind the real original before it makes the
     * wrapper reachable, and keep it mapped until all calls have returned. */
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE)) return -1;
    __atomic_add_fetch(&telemetry.calls,1u,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.last_return_address,return_address,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.timeout_input,timeout,__ATOMIC_RELAXED);
    __atomic_store_n(&telemetry.timeout_applied,timeout,__ATOMIC_RELAXED);
    if (return_address!=bridge.return_address ||
        !a7native_route_committed_v7() ||
        !__atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE)) {
        if(return_address!=bridge.return_address)
            __atomic_add_fetch(&telemetry.foreign_site,1u,__ATOMIC_RELAXED);
        else if(!a7native_route_committed_v7())
            __atomic_add_fetch(&telemetry.route_reject,1u,__ATOMIC_RELAXED);
        else __atomic_add_fetch(&telemetry.disabled,1u,__ATOMIC_RELAXED);
        return bridge.original(fds,count,timeout);
    }
    __atomic_add_fetch(&telemetry.exact_site_hits,1u,__ATOMIC_RELAXED);
    int32_t owner=__atomic_load_n(&bridge.owner,__ATOMIC_ACQUIRE);
    if (!owner) {
        __atomic_add_fetch(&telemetry.unbound,1u,__ATOMIC_RELAXED);
        return bridge.original(fds,count,timeout);
    }
    int *error=bridge.errno_location();
    if (!error) {
        __atomic_add_fetch(&telemetry.errno_unavailable,1u,__ATOMIC_RELAXED);
        return bridge.original(fds,count,timeout);
    }
    const int before=*error;
    int32_t call_tid=bridge.gettid();
    __atomic_store_n(&telemetry.call_tid,call_tid,__ATOMIC_RELAXED);
    const int owns_call=call_tid==owner && !bridge.ticking;
    if(call_tid!=owner)__atomic_add_fetch(&telemetry.foreign_thread,1u,__ATOMIC_RELAXED);
    else if(bridge.ticking)__atomic_add_fetch(&telemetry.reentrant,1u,__ATOMIC_RELAXED);
    int pending_before=owns_call && bridge.pending();
    if(pending_before)__atomic_add_fetch(&telemetry.pending_before,1u,__ATOMIC_RELAXED);
    if (pending_before && __atomic_load_n(&bridge.cap_timeout,__ATOMIC_ACQUIRE) &&
        (timeout<0 || timeout>DETAIL_POLL_LIMIT_MS)) {
        timeout=DETAIL_POLL_LIMIT_MS;
        __atomic_add_fetch(&telemetry.capped_count,1u,__ATOMIC_RELAXED);
    }
    __atomic_store_n(&telemetry.timeout_applied,timeout,__ATOMIC_RELAXED);
    *error=before;
    const int result=bridge.original(fds,count,timeout);
    __atomic_store_n(&telemetry.poll_result,result,__ATOMIC_RELAXED);
    if(result<0)__atomic_add_fetch(&telemetry.poll_failures,1u,__ATOMIC_RELAXED);
    if (owns_call && result>=0 && __atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE)) {
        const int after=*error;
        if (bridge.pending()) {
            __atomic_add_fetch(&telemetry.pending_after,1u,__ATOMIC_RELAXED);
            bridge.ticking=1;
            bridge.tick();
            bridge.ticking=0;
            __atomic_add_fetch(&telemetry.tick_count,1u,__ATOMIC_RELAXED);
        }
        *error=after;
    }
    return result;
}

int a7_detail_poll_telemetry(A7PollTelemetry *out,uint32_t bytes) {
    if(!out||bytes<sizeof *out)return 0;
#define READ(field) out->field=__atomic_load_n(&telemetry.field,__ATOMIC_RELAXED)
    READ(calls);READ(exact_site_hits);READ(foreign_site);READ(foreign_thread);
    READ(route_reject);READ(disabled);READ(unbound);READ(reentrant);
    READ(errno_unavailable);READ(pending_before);READ(pending_after);
    READ(tick_count);READ(capped_count);
    READ(poll_failures);READ(owner_bind_success);READ(last_return_address);
    READ(call_tid);READ(timeout_input);READ(timeout_applied);READ(poll_result);
#undef READ
    out->owner_tid=__atomic_load_n(&bridge.owner,__ATOMIC_ACQUIRE);
    out->cap_enabled=__atomic_load_n(&bridge.cap_timeout,__ATOMIC_ACQUIRE);
    return 1;
}

#if defined(A7_POLL_TEST)
int a7_detail_poll_test_call(uintptr_t return_address, struct pollfd *fds,
                             unsigned long count, int timeout) {
    return poll_at_site(return_address,fds,count,timeout);
}
#elif defined(__arm__) && defined(__thumb__)
__attribute__((noinline))
int a7_detail_poll(struct pollfd *fds, unsigned long count, int timeout) {
    uintptr_t address=(uintptr_t)__builtin_extract_return_addr(__builtin_return_address(0));
    return poll_at_site(address,fds,count,timeout);
}
#else
#error ARM Thumb or the host fixture is required
#endif

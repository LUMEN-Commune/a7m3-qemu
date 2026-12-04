#include <stdint.h>
#include "detail_poll_bridge.h"

#define API __attribute__((visibility("default")))
static a7_poll_stock_fn actual_poll;
static uint32_t routed,forced_block,pending_count,tick_count,proxy_count;
static int last_timeout;

int a7native_route_committed_v7(void) {return __atomic_load_n(&routed,__ATOMIC_ACQUIRE)!=0;}
static int32_t fake_gettid(void) {return 123;}
static int fake_bind(int32_t tid) {return tid==123;}
static int fake_pending(void) {++pending_count;return 1;}
static void fake_tick(void) {++tick_count;}
static int proxy_poll(struct pollfd *fds,unsigned long count,int timeout) {
    ++proxy_count;last_timeout=timeout;
    return actual_poll(fds,count,forced_block?-1:timeout);
}

API int a7poll_fixture_seed(a7_poll_stock_fn poll_fn,int *(*errno_fn)(void),
                            int bind_owner,int cap,int block) {
    if(!poll_fn||!errno_fn)return 0;
    actual_poll=poll_fn;forced_block=(uint32_t)block;
    if(!a7_detail_poll_init(0x1001u,proxy_poll,fake_gettid,errno_fn,
                            fake_bind,fake_pending,fake_tick))return 0;
    if(bind_owner&&!a7_detail_poll_bind_owner(123))return 0;
    __atomic_store_n(&routed,1u,__ATOMIC_RELEASE);
    a7_detail_poll_enable(1);
    a7_detail_poll_cap_timeout(cap);
    return 1;
}
API int a7poll_fixture_call(struct pollfd *fds,unsigned long count,int timeout) {
    return a7_detail_poll_test_call(0x1001u,fds,count,timeout);
}
API int a7poll_fixture_other_site(struct pollfd *fds,unsigned long count,int timeout) {
    return a7_detail_poll_test_call(0x2001u,fds,count,timeout);
}
API int a7poll_fixture_last_timeout(void) {return last_timeout;}
API unsigned a7poll_fixture_proxy_count(void) {return proxy_count;}
API unsigned a7poll_fixture_pending_count(void) {return pending_count;}
API unsigned a7poll_fixture_tick_count(void) {return tick_count;}

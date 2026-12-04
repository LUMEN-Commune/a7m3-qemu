#include <stdint.h>
#define API __attribute__((visibility("default")))
static uintptr_t old_target,new_target;
static uint32_t active;
extern void a7_slot_0(void);

__attribute__((visibility("hidden"))) uintptr_t a7_route_select_v7(unsigned index) {
    if(index!=0)return 0;
    return __atomic_load_n(&active,__ATOMIC_ACQUIRE)?new_target:old_target;
}
API void a7_router_fixture_seed(uintptr_t old_fn,uintptr_t new_fn) {
    old_target=old_fn;new_target=new_fn;
    __atomic_store_n(&active,0,__ATOMIC_RELEASE);
}
API void a7_router_fixture_commit(unsigned enabled) {
    __atomic_store_n(&active,enabled?1u:0u,__ATOMIC_RELEASE);
}
API uintptr_t a7_router_fixture_entry(void) {return (uintptr_t)&a7_slot_0;}

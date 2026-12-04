#ifndef A7_NATIVE_FNTRACE_V10_H
#define A7_NATIVE_FNTRACE_V10_H
#include <stdint.h>

/* Read-only, individually sampled diagnostics; no transactional guarantee. */
typedef struct {
    uint32_t version,bytes,phase,route_committed;
    uint32_t slot11_hits,slot11_new,slot13_hits,slot13_new;
    uint32_t last_slot,last_selected_target;
    uint32_t fn_entry_calls,quick_entry_calls;
    uintptr_t passed_view,post_base_view;
    int32_t wrapper_tid,post_ui_tid;
    uint32_t post_status_ok,post_base_kind,post_active_kind,post_generation;
    uint32_t post_mode_status_ok,post_visible_widgets,post_hidden_widgets;
    uint32_t post_changed_mode2_to_0,post_mode_enter_ok,post_mode_last_error;
    uint32_t bind_reject,bind_success,fn_owner_tid;
} A7FnTraceV10;
#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(A7FnTraceV10)==116,"Fn trace ABI");
#endif
int a7native_fntrace_v10(void *destination,uint32_t capacity);
#endif

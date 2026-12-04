#ifndef A7M3_FNQ_COMPONENT_H
#define A7M3_FNQ_COMPONENT_H

#include "fn_quick_receiver.h"
#include "fnq_mode_manager.h"

#define A7M3_FNQ_COMPONENT_STATUS_VERSION UINT32_C(1)

typedef struct a7m3_fnq_component_status {
    uint32_t version;
    uint32_t bytes;
    uint32_t deployable;
    uint32_t mode_contract_live_verified;
    a7m3_fnq_status receiver;
    fnq_mode_status mode;
} a7m3_fnq_component_status;

A7M3_FNQ_EXPORT int a7m3_fnq_component_get_status(
    a7m3_fnq_component_status *out, size_t out_size);

A7M3_FNQ_EXPORT int a7m3_fnq_drag_pointer(uint32_t phase, int32_t x, int32_t y);
A7M3_FNQ_EXPORT int a7m3_fnq_drag_replay_safe(int32_t x, int32_t y);
A7M3_FNQ_EXPORT int a7m3_fnq_pointer(uint32_t phase, int32_t x, int32_t y);
A7M3_FNQ_EXPORT int a7m3_fnq_detail_pointer(uint32_t phase, int32_t x, int32_t y);
/* The caller establishes owner identity from a stock lifecycle callback. */
A7M3_FNQ_EXPORT int a7m3_fnq_detail_bind_ui(int32_t verified_tid);
A7M3_FNQ_EXPORT int a7m3_fnq_detail_has_pending(void);

#endif

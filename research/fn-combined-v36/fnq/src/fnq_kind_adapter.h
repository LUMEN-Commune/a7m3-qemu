#ifndef A7_FNQ_KIND_ADAPTER_H
#define A7_FNQ_KIND_ADAPTER_H

#include "fn_quick_receiver.h"
#include "fnq_mode_manager.h"
#include "../vendor-src/menu-build/menu_tap.h"

/* The core wire status uses TAP_* (5/6/7). The mode manager's private
 * enumeration uses 1/2/3. Preserve both contracts and translate explicitly. */
static inline uint32_t fnq_core_kind(enum fnq_mode_kind kind) {
    switch (kind) {
    case FNQ_MODE_FN: return TAP_FN;
    case FNQ_MODE_QUICK: return TAP_QUICK;
    case FNQ_MODE_DIALOG: return TAP_DIALOG;
    default: return 0;
    }
}

static inline enum fnq_mode_kind fnq_mode_from_core(uint32_t kind) {
    switch (kind) {
    case TAP_FN: return FNQ_MODE_FN;
    case TAP_QUICK: return FNQ_MODE_QUICK;
    case TAP_DIALOG: return FNQ_MODE_DIALOG;
    default: return FNQ_MODE_NONE;
    }
}

static inline uint32_t fnq_generation_from_core(const a7m3_fnq_status *status,
        enum fnq_mode_kind kind, void *view, int32_t tid) {
    uint32_t core = fnq_core_kind(kind);
    if (!status || !core || !view || tid <= 0 ||
        status->version != A7M3_FNQ_STATUS_VERSION ||
        status->bytes != sizeof *status || !status->initialized ||
        status->ui_tid != tid || status->active_kind != core ||
        !status->generation) return 0;
    if (kind == FNQ_MODE_DIALOG)
        return status->dialog_view == (uintptr_t)view ? status->generation : 0;
    return status->base_kind == core && status->base_view == (uintptr_t)view ?
           status->generation : 0;
}
#endif

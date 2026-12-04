#include "menu_event.h"

/* Implemented by the build-time WidgetSystem binding. */
uint32_t menu_native_kind(const void *event);
uint32_t menu_native_mouse(const void *event);
uint32_t menu_native_button(const void *event);

/* Keep the callback address local to this translation unit.  Old ARM loaders
 * do not need a dynamic R_ARM_RELATIVE GOT entry for a hidden cross-object
 * function address when the local wrapper is materialized PC-relatively. */
static int commit_current_local(void *context, const tap_target *target) {
    return tap_commit_current(context, target);
}

enum tap_result menu_event_404(tap_state *state, const tap_menu_ops *ops,
                               menu_event_resolve resolve, menu_event_position position,
                               uint32_t receiver, const void *record, size_t record_bytes,
                               int native_handled, uint32_t threshold) {
    if (!state) return TAP_PASS;
    if (!record || record_bytes < 12 || !ops || !resolve || !position) {
        tap_reset(state);
        return TAP_PASS;
    }

    uint32_t mouse = menu_native_mouse(record);
    if (mouse >= 4) return TAP_PASS;
    uint32_t kind = menu_native_kind(record);
    enum tap_event phase;
    switch (kind) {
    case 1: /* Leave may be the last event delivered to an uncaptured widget. */
        if (state->active && state->id == mouse && state->target.widget == receiver)
            tap_reset(state);
        return TAP_PASS;
    case 2: phase = TAP_MOVE; break;
    case 5: phase = TAP_DOWN; break;
    case 6: phase = TAP_UP; break;
    default: return TAP_PASS; /* enter and auxiliary drag notifications */
    }
    if (phase != TAP_MOVE && menu_native_button(record) != 0) return TAP_PASS;
    if (native_handled) {
        if (state->active && state->id == mouse) tap_reset(state);
        return TAP_PASS;
    }
    if (phase != TAP_DOWN && (!state->active || state->id != mouse)) return TAP_PASS;
    int32_t x = 0, y = 0;
    tap_target hit;
    int located = position(ops->ui, mouse, &x, &y) && !(x == 32767 && y == 32767);
    int valid = located && receiver && resolve(ops->ui, receiver, x, y, &hit)
                && hit.widget == receiver;
    return tap_handle(state, phase, mouse, x, y, 0, valid ? &hit : NULL,
                      threshold, commit_current_local, (void *)ops);
}

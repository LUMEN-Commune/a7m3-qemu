#include "menu_swipe.h"

/* Imported from the existing, evidence-backed WidgetSystem adapter. */
uint32_t menu_native_kind(const void *event);
uint32_t menu_native_mouse(const void *event);
uint32_t menu_native_button(const void *event);

static uint32_t axis_distance(int32_t first, int32_t second) {
    return first >= second ? (uint32_t)first - (uint32_t)second :
        (uint32_t)second - (uint32_t)first;
}

static int valid_context(const menu_swipe_context *context) {
    if (context == NULL || context->owner == (uintptr_t)0 || context->modal != 0)
        return 0;
    if (context->scope == MENU_SWIPE_ORDINARY) return 1;
    return context->scope == MENU_SWIPE_POPUP;
}

static int same_context(const menu_swipe_context *first,
                        const menu_swipe_context *second) {
    return first->owner == second->owner &&
        first->revision == second->revision &&
        first->scope == second->scope && first->family == second->family &&
        first->page_top == second->page_top && second->modal == 0;
}

static void clear_state(menu_swipe_state *state) {
    state->active = 0;
    state->captured = 0;
    state->capture_owner = (uintptr_t)0;
    state->touch_id = 0;
    state->beyond_tap_slop = 0;
    state->axis = MENU_SWIPE_AXIS_NONE;
    ++state->epoch;
}

static void release_owned(menu_swipe_state *state, const menu_swipe_ops *ops) {
    uintptr_t receiver;
    uint32_t touch_id;
    if (state == NULL || ops == NULL || state->captured == 0) return;
    receiver = state->capture_owner;
    touch_id = state->touch_id;
    state->captured = 0;
    state->capture_owner = (uintptr_t)0;
    if (ops->set_capture != NULL && receiver != (uintptr_t)0)
        (void)ops->set_capture(ops->ui, receiver, touch_id, 0);
}

static enum menu_swipe_result finish(menu_swipe_state *state,
                                     const menu_swipe_ops *ops,
                                     enum menu_swipe_result result) {
    release_owned(state, ops);
    if (state != NULL) clear_state(state);
    return result;
}

void menu_swipe_reset(menu_swipe_state *state) {
    if (state == NULL) return;
    *state = (menu_swipe_state){0};
    state->epoch = 1U;
}

enum menu_swipe_result menu_swipe_cancel(menu_swipe_state *state,
                                         const menu_swipe_ops *ops) {
    if (state == NULL || state->active == 0) return MENU_SWIPE_PASS;
    if (state->captured != 0 && (ops == NULL || ops->capture_is_owned == NULL ||
        ops->capture_is_owned(ops->ui, state->capture_owner,
                              state->touch_id) == 0)) {
        /* A lifecycle notification can arrive after native capture moved. */
        clear_state(state);
        return MENU_SWIPE_CANCELLED;
    }
    return finish(state, ops, MENU_SWIPE_CANCELLED);
}

static int capture_still_owned(const menu_swipe_state *state,
                               const menu_swipe_ops *ops) {
    if (state->captured == 0) return 1;
    return ops != NULL && ops->capture_is_owned != NULL &&
        ops->capture_is_owned(ops->ui, state->capture_owner, state->touch_id) != 0;
}

static void classify_drag(menu_swipe_state *state, int32_t x, int32_t y) {
    uint32_t dx = axis_distance(state->start_x, x);
    uint32_t dy = axis_distance(state->start_y, y);
    uint64_t distance_squared = (uint64_t)dx * (uint64_t)dx +
        (uint64_t)dy * (uint64_t)dy;
    uint64_t minimum_squared = (uint64_t)A7M3_MENU_SWIPE_MIN_DISTANCE *
        (uint64_t)A7M3_MENU_SWIPE_MIN_DISTANCE;
    /* Navigation is decided at release from the current displacement. Keep
     * beyond_tap_slop latched, but never retain a previous MOVE's axis when
     * the finger returns near its start or ends on an ambiguous diagonal. */
    state->axis = MENU_SWIPE_AXIS_NONE;
    if (distance_squared < minimum_squared) return;
    state->beyond_tap_slop = 1;
    if ((uint64_t)dx * A7M3_MENU_SWIPE_DOMINANCE_DEN >=
        (uint64_t)dy * A7M3_MENU_SWIPE_DOMINANCE_NUM)
        state->axis = MENU_SWIPE_AXIS_HORIZONTAL;
    else if ((uint64_t)dy * A7M3_MENU_SWIPE_DOMINANCE_DEN >=
             (uint64_t)dx * A7M3_MENU_SWIPE_DOMINANCE_NUM)
        state->axis = MENU_SWIPE_AXIS_VERTICAL;
}

static enum menu_swipe_direction direction_for(const menu_swipe_state *state,
                                                int32_t x, int32_t y) {
    if (state->axis == MENU_SWIPE_AXIS_HORIZONTAL)
        return x < state->start_x ? MENU_SWIPE_NEXT : MENU_SWIPE_PREVIOUS;
    return y < state->start_y ? MENU_SWIPE_NEXT : MENU_SWIPE_PREVIOUS;
}

static int navigation_allowed(const menu_swipe_state *state) {
    if (state->context.scope == MENU_SWIPE_ORDINARY)
        return state->axis == MENU_SWIPE_AXIS_HORIZONTAL ||
            state->axis == MENU_SWIPE_AXIS_VERTICAL;
    /* Popup movement is deliberately vertical only: only its full-view
     * previous/next navigation method is evidenced at this boundary. */
    return state->context.scope == MENU_SWIPE_POPUP &&
        state->axis == MENU_SWIPE_AXIS_VERTICAL;
}

enum menu_swipe_result menu_swipe_handle(menu_swipe_state *state,
                                         const menu_swipe_ops *ops,
                                         enum menu_swipe_phase phase,
                                         uintptr_t receiver,
                                         uint32_t touch_id,
                                         int32_t x, int32_t y,
                                         int native_handled,
                                         const menu_swipe_context *current) {
    menu_swipe_navigation request;
    uint32_t epoch;
    int acquired;
    if (state == NULL || ops == NULL || receiver == (uintptr_t)0) return MENU_SWIPE_PASS;
    if (state->busy != 0) return MENU_SWIPE_REJECTED;
    if (phase == MENU_SWIPE_DOWN) {
        if (state->active != 0 || native_handled != 0 || !valid_context(current) ||
            ops->set_capture == NULL || ops->capture_is_owned == NULL) return MENU_SWIPE_PASS;
        state->context = *current;
        state->capture_owner = receiver;
        state->touch_id = touch_id;
        state->start_x = x;
        state->start_y = y;
        state->axis = MENU_SWIPE_AXIS_NONE;
        state->beyond_tap_slop = 0;
        state->active = 1;
        state->captured = 0;
        ++state->epoch;
        epoch = state->epoch;
        state->busy = 1;
        acquired = ops->set_capture(ops->ui, receiver, touch_id, 1);
        state->busy = 0;
        if (state->active == 0 || state->epoch != epoch) {
            if (acquired != 0) (void)ops->set_capture(ops->ui, receiver, touch_id, 0);
            return MENU_SWIPE_CANCELLED;
        }
        if (acquired == 0 || ops->capture_is_owned(ops->ui, receiver, touch_id) == 0) {
            clear_state(state);
            return MENU_SWIPE_PASS;
        }
        state->captured = 1;
        return MENU_SWIPE_TRACKING;
    }

    if (state->active == 0 || state->touch_id != touch_id ||
        state->capture_owner != receiver) return MENU_SWIPE_PASS;
    if (phase == MENU_SWIPE_CANCEL || native_handled != 0 || !valid_context(current) ||
        !same_context(&state->context, current))
        return finish(state, ops, MENU_SWIPE_CANCELLED);
    if (!capture_still_owned(state, ops)) {
        /* Capture belongs elsewhere now.  Clearing it locally prevents a later
         * lifecycle path from releasing a foreign owner's capture. */
        clear_state(state);
        return MENU_SWIPE_CANCELLED;
    }
    if (phase != MENU_SWIPE_MOVE && phase != MENU_SWIPE_UP)
        return MENU_SWIPE_REJECTED;
    classify_drag(state, x, y);
    if (phase == MENU_SWIPE_MOVE)
        return state->beyond_tap_slop != 0 ? MENU_SWIPE_DRAGGING : MENU_SWIPE_TRACKING;
    if (state->beyond_tap_slop == 0) return finish(state, ops, MENU_SWIPE_PASS);
    if (!navigation_allowed(state)) return finish(state, ops, MENU_SWIPE_CANCELLED);

    request.owner = state->context.owner;
    request.revision = state->context.revision;
    request.scope = state->context.scope;
    request.family = state->context.family;
    request.page_top = state->context.page_top;
    request.axis = state->axis;
    request.direction = direction_for(state, x, y);
    /* Release before external navigation.  That callback may synchronously
     * rebuild/exit the view; old state is already inert and cannot be reused. */
    (void)finish(state, ops, MENU_SWIPE_CANCELLED);
    state->busy = 1;
    acquired = ops->navigate != NULL ? ops->navigate(ops->ui, &request) : 0;
    state->busy = 0;
    return acquired != 0 ? MENU_SWIPE_NAVIGATED : MENU_SWIPE_CANCELLED;
}

int menu_swipe_blocks_tap(enum menu_swipe_result result) {
    return result == MENU_SWIPE_DRAGGING || result == MENU_SWIPE_NAVIGATED ||
        result == MENU_SWIPE_CANCELLED || result == MENU_SWIPE_REJECTED;
}

enum menu_swipe_result menu_swipe_native_event_404(
    menu_swipe_state *state, const menu_swipe_native_ops *ops,
    uintptr_t receiver, const void *record, size_t record_bytes,
    int native_handled) {
    uint32_t kind, touch_id;
    enum menu_swipe_phase phase;
    int32_t x, y;
    menu_swipe_context context;
    if (state == NULL || ops == NULL || record == NULL || record_bytes < 12U ||
        ops->position == NULL || ops->resolve == NULL) return MENU_SWIPE_PASS;
    kind = menu_native_kind(record);
    touch_id = menu_native_mouse(record);
    if (touch_id >= 4U) return MENU_SWIPE_PASS;
    if (kind == 1U) {
        /* Image62 proves LEAVE is delivered when a captured drag crosses a
         * row boundary. It is not capture loss. Revalidate the menu, position
         * and exact capture below; only UP may perform navigation. */
        if (state->active == 0 || state->touch_id != touch_id ||
            state->capture_owner != receiver) return MENU_SWIPE_PASS;
        phase = MENU_SWIPE_MOVE;
    } else if (kind == 2U) phase = MENU_SWIPE_MOVE;
    else if (kind == 5U) phase = MENU_SWIPE_DOWN;
    else if (kind == 6U) phase = MENU_SWIPE_UP;
    else return MENU_SWIPE_PASS;
    if (phase != MENU_SWIPE_MOVE && menu_native_button(record) != 0U)
        return MENU_SWIPE_PASS;
    if (native_handled != 0 && state->active != 0 &&
        state->touch_id == touch_id && state->capture_owner == receiver)
        return menu_swipe_cancel(state, &ops->gesture);
    if (ops->position(ops->gesture.ui, touch_id, &x, &y) == 0 ||
        (x == 32767 && y == 32767)) {
        if (state->active != 0 && state->touch_id == touch_id &&
            state->capture_owner == receiver)
            return menu_swipe_cancel(state, &ops->gesture);
        return MENU_SWIPE_PASS;
    }
    if (ops->resolve(ops->gesture.ui, receiver, touch_id, x, y, &context) == 0) {
        if (state->active != 0 && state->touch_id == touch_id &&
            state->capture_owner == receiver)
            return menu_swipe_cancel(state, &ops->gesture);
        return MENU_SWIPE_PASS;
    }
    return menu_swipe_handle(state, &ops->gesture, phase, receiver, touch_id,
                             x, y, native_handled, &context);
}

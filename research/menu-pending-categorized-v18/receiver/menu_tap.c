#include "menu_tap.h"

void tap_reset(tap_state *state) {
    if (state) state->active = 0;
}

static int allowed(const tap_target *t) {
    if (!t || !t->owner || !t->widget) return 0;
    switch (t->view) {
    case TAP_TAB:
    case TAP_GLOBAL: return t->slot < 6;
    case TAP_CATEGORIZED: return t->slot < 7;
    case TAP_FN: return t->slot < 12;
    case TAP_QUICK: return t->slot < 42;
    case TAP_POPUP:
    case TAP_DIALOG: return 1;
    default: return 0;
    }
}

static int same(const tap_target *a, const tap_target *b) {
    return a->view == b->view && a->owner == b->owner && a->widget == b->widget &&
           a->item == b->item && a->revision == b->revision && a->slot == b->slot;
}

static uint32_t distance_axis(int32_t a, int32_t b) {
    return a >= b ? (uint32_t)a - (uint32_t)b : (uint32_t)b - (uint32_t)a;
}

static int inside_slop(const tap_state *s, int32_t x, int32_t y, uint32_t limit) {
    uint64_t dx = distance_axis(x, s->x), dy = distance_axis(y, s->y);
    if (dx > limit || dy > limit) return 0;
    return dx * dx <= (uint64_t)limit * limit - dy * dy;
}

enum tap_result tap_handle(tap_state *s, enum tap_event event,
                           uint32_t id, int32_t x, int32_t y, int consumed,
                           const tap_target *hit, uint32_t threshold,
                           tap_commit commit, void *ctx) {
    if (!s) return TAP_PASS;
    if (event == TAP_DOWN) {
        if (s->active || consumed || !allowed(hit)) return TAP_PASS;
        s->id = id;
        s->x = x;
        s->y = y;
        s->target = *hit;
        s->active = 1;
        return TAP_TRACKING;
    }
    if (!s->active || s->id != id) return TAP_PASS;
    if (event != TAP_MOVE && event != TAP_UP && event != TAP_CANCEL) return TAP_PASS;
    if (event == TAP_CANCEL || consumed || !allowed(hit) ||
        !same(&s->target, hit) || !inside_slop(s, x, y, threshold)) {
        tap_reset(s);
        return TAP_PASS;
    }
    if (event == TAP_MOVE) return TAP_TRACKING;

    /* A synchronous native confirmation can replace the view and reenter. */
    tap_target current = s->target;
    tap_reset(s);
    return commit && commit(ctx, &current) ? TAP_CONFIRMED : TAP_REJECTED;
}

int tap_404_row_slot(enum tap_view view, uint32_t list, uint32_t button,
                     uint32_t *slot) {
    uint32_t first;
    if (!list || button < list || !slot) return 0;
    switch (view) {
    case TAP_TAB: first = 0x9298; break;
    case TAP_CATEGORIZED: first = 0x3118; break;
    default: return 0;
    }
    uint32_t offset = button - list;
    uint32_t limit = view == TAP_CATEGORIZED ? 7U : 6U;
    for (uint32_t i = 0; i < limit; i++) {
        if (offset == first + i * 0x10a8) {
            *slot = i;
            return 1;
        }
    }
    return 0;
}

int tap_commit_current(void *context, const tap_target *target) {
    const tap_menu_ops *ops = context;
    tap_target actual;
    uint32_t selected = 0, selected_slot = UINT32_MAX;
    int has_selection = 0;
    if (!allowed(target) || !ops || !ops->inspect || !ops->select_item ||
        !ops->confirm_current) return 0;
    if (!ops->inspect(ops->ui, target, &actual, &selected, &has_selection, &selected_slot) ||
        !same(target, &actual)) return 0;
    if (!has_selection || selected != target->item || selected_slot != target->slot) {
        if (!ops->select_item(ops->ui, &actual)) return 0;
        if (!ops->inspect(ops->ui, target, &actual, &selected, &has_selection, &selected_slot) ||
            !same(target, &actual) || !has_selection || selected != target->item ||
            selected_slot != target->slot) return 0;
    }
    return ops->confirm_current(ops->ui, &actual);
}

int tap_404_select_row(const tap_404_list_ops *ops, const tap_target *target,
                       uint32_t active_owner, uint32_t list, uint32_t mode) {
    uint32_t slot;
    if (!ops || !ops->is_current || !ops->refresh || !allowed(target) || target->owner != active_owner ||
        !tap_404_row_slot((enum tap_view)target->view, list, target->widget, &slot) ||
        target->slot != slot || !ops->is_current(ops->ui, active_owner, list)) return 0;
    if (mode == 2 && target->view == TAP_TAB && ops->set_tab) {
        ops->set_tab(ops->ui, list, slot + 1);
    } else if (mode == 4 && target->view == TAP_CATEGORIZED && ops->set_categorized) {
        ops->set_categorized(ops->ui, list, slot);
    } else {
        return 0;
    }
    if (!ops->is_current(ops->ui, active_owner, list)) return 0;
    ops->refresh(ops->ui, active_owner);
    return 1;
}

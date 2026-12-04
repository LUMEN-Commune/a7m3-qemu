#ifndef MENU_TAP_H
#define MENU_TAP_H

#include <stdint.h>

enum tap_view { TAP_TAB = 1, TAP_CATEGORIZED, TAP_POPUP, TAP_GLOBAL, TAP_FN, TAP_QUICK, TAP_DIALOG };
enum tap_event { TAP_DOWN = 1, TAP_MOVE, TAP_UP, TAP_CANCEL };
enum tap_result { TAP_PASS, TAP_TRACKING, TAP_CONFIRMED, TAP_REJECTED };

/* owner and widget identify current UI instances. item is the model key, not
 * the screen row. revision changes on scroll, modal, model or layout changes.
 * slot is zero based, including for Quick Navi where widget IDs can repeat. */
typedef struct tap_target {
    uint32_t view, owner, widget, item, revision, slot;
} tap_target;

typedef struct tap_state {
    tap_target target;
    uint32_t id, active;
    int32_t x, y;
} tap_state;

/* Zero-initialize the state or call tap_reset before the first input. Call on
 * the UI thread after native hit testing. NULL hit means no enabled,
 * visible target in the topmost view. consumed marks an event handled by the
 * native UI. The caller invalidates the state on view exit/scroll/modal
 * replacement and uses the native UI's motion threshold in logical units.
 * commit must recheck the current target, select its model item and invoke
 * the current view's confirmation exactly once on success. */
typedef int (*tap_commit)(void *ctx, const tap_target *target);
void tap_reset(tap_state *state);
enum tap_result tap_handle(tap_state *state, enum tap_event event,
                           uint32_t id, int32_t x, int32_t y, int consumed,
                           const tap_target *hit, uint32_t threshold,
                           tap_commit commit, void *ctx);

/* Resolve the topmost row button returned by the existing hit tester to a
 * slot in the two stock 4.04 list templates. */
int tap_404_row_slot(enum tap_view view, uint32_t list, uint32_t button,
                     uint32_t *slot);

/* inspect resolves the topmost target again from the view model, rejects
 * hidden/disabled items and returns both the selected model item and its
 * selected slot (the same item can appear more than once).
 * On a visible target with no selection, return 1 and set has_selection=0.
 * Selection may trigger a synchronous rebuild, hence the second inspection. */
typedef struct tap_menu_ops {
    void *ui;
    int (*inspect)(void *ui, const tap_target *requested, tap_target *actual,
                   uint32_t *selected_item, int *has_selection, uint32_t *selected_slot);
    int (*select_item)(void *ui, const tap_target *actual);
    int (*confirm_current)(void *ui, const tap_target *actual);
} tap_menu_ops;
int tap_commit_current(void *ops, const tap_target *target);

/* Use from select_item after inspecting the active, unclipped target and
 * looking up its current model node. The first two callbacks model the two
 * stock highlight setters. refresh reads the selection from the live view.
 * Limited to list modes 2 and 4. Modes 1 and 3 require model navigation. */
typedef struct tap_404_list_ops {
    void *ui;
    int (*is_current)(void *ui, uint32_t owner, uint32_t list);
    void (*set_tab)(void *ui, uint32_t list, uint32_t one_based);
    void (*set_categorized)(void *ui, uint32_t list, uint32_t zero_based);
    void (*refresh)(void *ui, uint32_t owner);
} tap_404_list_ops;
int tap_404_select_row(const tap_404_list_ops *ops, const tap_target *target,
                       uint32_t active_owner, uint32_t list, uint32_t mode);
#endif

#ifndef A7M3_HEADER_ADAPTER_H
#define A7M3_HEADER_ADAPTER_H

#include <stdint.h>
#include <stddef.h>

#define A7M3_HEADER_TABS 6U
#define A7M3_HEADER_ICON_A 0x00000b80U
#define A7M3_HEADER_ICON_B 0x00001a60U
#define A7M3_HEADER_STRIDE 0x00000220U
#define A7M3_HEADER_DRAG_SLOP 24U
/* Safety ceiling for stock page transitions, not a claimed page count. */
#define A7M3_HEADER_MAX_NAV_STEPS 128U

enum a7_header_event { A7_HEADER_MOVE=2, A7_HEADER_DOWN=5, A7_HEADER_UP=6, A7_HEADER_LEAVE=1 };
enum a7_header_result { A7_HEADER_PASS, A7_HEADER_TRACKING, A7_HEADER_HANDLED, A7_HEADER_CANCELLED };

typedef struct a7_header_snapshot {
    uintptr_t view, list, root, parent;
    uint32_t revision, category_count, category, page;
    uint32_t modal;
} a7_header_snapshot;

typedef struct a7_header_ops {
    void *ui;
    int (*snapshot)(void *, a7_header_snapshot *); /* validates current Tab view */
    int (*widget_active)(void *, uintptr_t widget); /* exact current vptr/parent/display/mode */
    int (*widget_is_hit)(void *, uintptr_t widget, float x, float y); /* stock Widget::isHit */
    int (*position)(void *, uint32_t touch, float *x, float *y);
    int (*capture)(void *, uintptr_t receiver, uint32_t touch, int acquire);
    int (*capture_owned)(void *, uintptr_t receiver, uint32_t touch);
    /* Must call one original full-view wrapper, then reread root/category/page.
     * Return nonzero only with `after` from the same still-current view. */
    int (*navigate_once)(void *, const a7_header_snapshot *before,
                         uint32_t target_category, a7_header_snapshot *after);
} a7_header_ops;

typedef struct a7_header_state {
    a7_header_snapshot before;
    uintptr_t receiver;
    uint32_t touch, target, active, captured;
    float x, y;
} a7_header_state;

void a7_header_reset(a7_header_state *state);
enum a7_header_result a7_header_cancel(a7_header_state *state, const a7_header_ops *ops);
enum a7_header_result a7_header_event_404(a7_header_state *state,
    const a7_header_ops *ops, uintptr_t receiver, uint32_t kind, uint32_t touch);

#endif

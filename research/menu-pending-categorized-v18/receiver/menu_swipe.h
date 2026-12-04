#ifndef A7M3_MENU_SWIPE_H
#define A7M3_MENU_SWIPE_H

#include <stddef.h>
#include <stdint.h>

/* These are logical framebuffer units.  48 is deliberately larger than the
 * established 24-unit tap slop: a gesture that reaches swipe recognition has
 * already ceased to be a tap.  Axis selection requires 3:2 dominance; a
 * diagonal drag is consumed but has no navigation side effect. */
#define A7M3_MENU_SWIPE_MIN_DISTANCE UINT32_C(48)
#define A7M3_MENU_SWIPE_DOMINANCE_NUM UINT32_C(3)
#define A7M3_MENU_SWIPE_DOMINANCE_DEN UINT32_C(2)

enum menu_swipe_scope {
    MENU_SWIPE_ORDINARY = 1,
    MENU_SWIPE_POPUP = 2
};

enum menu_swipe_axis {
    MENU_SWIPE_AXIS_NONE = 0,
    MENU_SWIPE_AXIS_HORIZONTAL = 1,
    MENU_SWIPE_AXIS_VERTICAL = 2
};

enum menu_swipe_direction {
    MENU_SWIPE_PREVIOUS = -1,
    MENU_SWIPE_NEXT = 1
};

enum menu_swipe_result {
    MENU_SWIPE_PASS = 0,
    MENU_SWIPE_TRACKING,
    MENU_SWIPE_DRAGGING,
    MENU_SWIPE_NAVIGATED,
    MENU_SWIPE_CANCELLED,
    MENU_SWIPE_REJECTED
};

enum menu_swipe_phase {
    MENU_SWIPE_DOWN = 1,
    MENU_SWIPE_MOVE,
    MENU_SWIPE_UP,
    MENU_SWIPE_CANCEL
};

/* `owner` is the current full menu view identity, never a visible row.  A
 * popup `page_top` is its live absolute first item; it is intentionally not a
 * visible-row index.  `family` is passed through for the host to choose the
 * Tab versus Categorized stock full-view navigation routine. */
typedef struct menu_swipe_context {
    uintptr_t owner;
    uint32_t revision;
    uint32_t scope;
    uint32_t family;
    uint32_t page_top;
    uint32_t modal;
} menu_swipe_context;

typedef struct menu_swipe_navigation {
    uintptr_t owner;
    uint32_t revision;
    uint32_t scope;
    uint32_t family;
    uint32_t page_top;
    enum menu_swipe_axis axis;
    enum menu_swipe_direction direction;
} menu_swipe_navigation;

typedef struct menu_swipe_state {
    menu_swipe_context context;
    uintptr_t capture_owner;
    uint32_t touch_id;
    uint32_t active;
    uint32_t captured;
    uint32_t beyond_tap_slop;
    uint32_t epoch;
    uint32_t busy;
    enum menu_swipe_axis axis;
    int32_t start_x;
    int32_t start_y;
} menu_swipe_state;

typedef int (*menu_swipe_capture)(void *ui, uintptr_t receiver,
                                  uint32_t touch_id, int acquire);
typedef int (*menu_swipe_capture_owned)(void *ui, uintptr_t receiver,
                                        uint32_t touch_id);
typedef int (*menu_swipe_navigate)(void *ui,
                                   const menu_swipe_navigation *request);

typedef struct menu_swipe_ops {
    void *ui;
    menu_swipe_capture set_capture;
    menu_swipe_capture_owned capture_is_owned;
    menu_swipe_navigate navigate;
} menu_swipe_ops;

/* Use reset only for zero/known-inert initialization.  Lifecycle cancellation
 * must use menu_swipe_cancel, which releases only capture this state acquired
 * and never clears a capture transferred to another control. */
void menu_swipe_reset(menu_swipe_state *state);
enum menu_swipe_result menu_swipe_cancel(menu_swipe_state *state,
                                         const menu_swipe_ops *ops);

/* Normalized UI-thread input.  `current` must be independently re-read on
 * every event from the current menu/view and include modal state. */
enum menu_swipe_result menu_swipe_handle(menu_swipe_state *state,
                                         const menu_swipe_ops *ops,
                                         enum menu_swipe_phase phase,
                                         uintptr_t receiver,
                                         uint32_t touch_id,
                                         int32_t x, int32_t y,
                                         int native_handled,
                                         const menu_swipe_context *current);

/* A `DRAGGING`, `NAVIGATED`, or `CANCELLED` result must suppress the parallel
 * row-tap recognizer.  Tracking alone still permits it to track until this
 * recognizer crosses the explicit drag boundary. */
int menu_swipe_blocks_tap(enum menu_swipe_result result);

typedef int (*menu_swipe_position)(void *ui, uint32_t touch_id,
                                   int32_t *x, int32_t *y);
typedef int (*menu_swipe_resolve)(void *ui, uintptr_t receiver,
                                  uint32_t touch_id, int32_t x, int32_t y,
                                  menu_swipe_context *out);

typedef struct menu_swipe_native_ops {
    menu_swipe_ops gesture;
    menu_swipe_position position;
    menu_swipe_resolve resolve;
} menu_swipe_native_ops;

/* Native 4.04 MouseEvent adapter.  It calls the proven existing getters
 * (`menu_native_kind`, `menu_native_mouse`, `menu_native_button`) rather than
 * decoding record bytes.  record_bytes remains an ABI guard matching the
 * existing menu_event adapter. */
enum menu_swipe_result menu_swipe_native_event_404(
    menu_swipe_state *state, const menu_swipe_native_ops *ops,
    uintptr_t receiver, const void *record, size_t record_bytes,
    int native_handled);

#endif

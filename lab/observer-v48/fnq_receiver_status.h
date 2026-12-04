#ifndef A7M3_FN_QUICK_RECEIVER_H
#define A7M3_FN_QUICK_RECEIVER_H

#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__)
#define A7M3_FNQ_EXPORT __attribute__((visibility("default")))
#else
#define A7M3_FNQ_EXPORT
#endif

/* Offline adapter source only.  Native-PC and physical-camera acceptance are
 * deliberately left to the parent integration task. */
#define A7M3_FNQ_DEPLOYABLE 0
#define A7M3_FNQ_STATUS_VERSION UINT32_C(1)

A7M3_FNQ_EXPORT void a7m3_fnq_fn_entry(void *view);
A7M3_FNQ_EXPORT void a7m3_fnq_fn_exit(void *view);
A7M3_FNQ_EXPORT void a7m3_fnq_quick_entry(void *view);
A7M3_FNQ_EXPORT void a7m3_fnq_quick_exit(void *view);
A7M3_FNQ_EXPORT void a7m3_fnq_dialog_entry(void *view);
A7M3_FNQ_EXPORT void a7m3_fnq_dialog_exit(void *view);

/* These are normal class-vtable +0x68 receivers.  Every non-owned object is
 * forwarded exactly once to stock WidgetBase::onMouseEvent. */
A7M3_FNQ_EXPORT void a7m3_fnq_fn_on_mouse(void *receiver, const void *event);
A7M3_FNQ_EXPORT void a7m3_fnq_quick_on_mouse(void *receiver, const void *event);
A7M3_FNQ_EXPORT void a7m3_fnq_dialog_on_mouse(void *receiver, const void *event);

typedef struct a7m3_fnq_status {
    uint32_t version;
    uint32_t bytes;
    uint32_t initialized;
    uint32_t deployable;
    uint32_t generation;
    uint32_t base_kind;
    uint32_t active_kind;
    int32_t ui_tid;
    uintptr_t base_view;
    uintptr_t dialog_view;
    uintptr_t captured;
    uint32_t receiver_events;
    uint32_t receiver_rejects;
    uint32_t select_count;
    uint32_t confirm_count;
    uint32_t confirm_ok;
    uint32_t fallback_count;
} a7m3_fnq_status;

A7M3_FNQ_EXPORT int a7m3_fnq_get_status(a7m3_fnq_status *out, size_t out_size);
/* Normal UI-thread pointer gateway. phase: 1 down, 2 up, 3 move, 4 cancel.
 * A return of 1 means this library owns the current gesture; 0 leaves it to
 * the native controller. */
A7M3_FNQ_EXPORT int a7m3_fnq_pointer(uint32_t phase, int32_t x, int32_t y);
extern A7M3_FNQ_EXPORT const uint32_t a7m3_fnq_deployable;

#if defined(FN_QUICK_HOST_TEST)
typedef struct a7m3_fnq_host_api {
    void (*fn_entry)(void *);
    void (*fn_exit)(void *);
    void (*quick_entry)(void *);
    void (*quick_exit)(void *);
    void (*dialog_entry)(void *);
    void (*dialog_exit)(void *);
    void *(*get_widget)(void *, uint32_t);
    int (*get_display)(void *);
    unsigned (*caution_active)(void);
    unsigned char (*feedback_caution_active)(void);
    void *(*widget_system)(void);
    void *(*find_hit)(void *, float, float, uint32_t);
    int (*widget_is_hit)(void *, const void *);
    void *(*widget_parent)(const void *);
    void *(*get_capture)(const void *, unsigned char);
    void (*set_capture)(void *, unsigned char, int);
    void (*push_event)(void *, uint32_t, void *);
    void (*stock_mouse)(void *, const void *);
    void (*fn_next)(void *);
    void (*quick_make_pos)(void *, uint32_t, uint32_t);
    uint32_t (*quick_map)(void *, const void *);
    void (*quick_select)(void *, const void *);
    void (*quick_copy_pos)(void *, const void *);
    int (*quick_pos_valid)(const void *);
    void *(*quick_current_item)(void *);
    uint32_t (*quick_item_key)(void *, void *);
    void *(*quick_item_at)(void *, uint32_t);
    int (*dialog_index_to_event)(void *, uint32_t, uint32_t *);
    int32_t (*current_tid)(void);
    const void *fn_vtable;
    const void *quick_vtable;
    const void *dialog_vtable;
    const void *fn_button_vtable;
    const void *quick_button_vtable;
    const void *dialog_button_vtable;
} a7m3_fnq_host_api;

int a7m3_fnq_host_init(const a7m3_fnq_host_api *api);
#endif

#endif

#include "fn_quick_receiver.h"
#include "../vendor-src/menu-event/menu_event.h"

#include <stddef.h>
#include <stdint.h>

#define FNQ_MAGIC UINT32_C(0x514e464d)
#define FRAMEWORK_CONFIRM UINT32_C(0x15010062)
#define FN_EMPTY UINT32_C(0xffffff1f)
#define QUICK_NONE UINT32_C(0xff)
#define TAP_SLOP UINT32_C(24)

enum fnq_kind {
    FNQ_NONE = 0,
    FNQ_FN = TAP_FN,
    FNQ_QUICK = TAP_QUICK,
    FNQ_DIALOG = TAP_DIALOG
};

typedef struct quick_pos {
    uint32_t x;
    uint32_t y;
    uint8_t tail[4];
} quick_pos;

typedef struct native_ops {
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
} native_ops;

typedef struct fnq_state {
    uint32_t magic;
    native_ops ops;
    tap_menu_ops menu_ops;
    tap_state tap;
    void *base_view;
    void *dialog_view;
    void *captured;
    enum fnq_kind base_kind;
    enum fnq_kind active_kind;
    uint32_t generation;
    uint32_t captured_mouse;
    uint32_t capture_owned;
    uint32_t busy;
    int32_t ui_tid;
    uint32_t receiver_events;
    uint32_t receiver_rejects;
    uint32_t select_count;
    uint32_t confirm_count;
    uint32_t confirm_ok;
    uint32_t fallback_count;
} fnq_state;

static fnq_state state;
static void initialize_menu_ops(void);

const uint32_t a7m3_fnq_deployable = A7M3_FNQ_DEPLOYABLE;

static const uint32_t fn_ids[12] = {
    UINT32_C(0xa50e7508), UINT32_C(0x0267006d), UINT32_C(0x5fbf8bd2),
    UINT32_C(0xbd181737), UINT32_C(0x2fac4774), UINT32_C(0x8d04d2d9),
    UINT32_C(0xea5d5e3e), UINT32_C(0x47b5e9a3), UINT32_C(0xba4a19e0),
    UINT32_C(0x17a2a545), UINT32_C(0xb8b7006d), UINT32_C(0x441c006d)
};

static const uint32_t quick_ids[42] = {
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a861e81),UINT32_C(0x4a871e81),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a851e81),UINT32_C(0x4a8e1e81),
    UINT32_C(0x4a8a1e80),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a841e81),UINT32_C(0x4a8d1e81),
    UINT32_C(0x4a891e80),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a831e81),UINT32_C(0x4a861e80),
    UINT32_C(0x4a881e80),UINT32_C(0x4a871e80),UINT32_C(0x4a8e1e80),UINT32_C(0x4a8d1e80),UINT32_C(0x4a8a1e81),UINT32_C(0x4a851e80),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a891e81),UINT32_C(0x4a841e80),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a881e81),UINT32_C(0x4a831e80)
};

static const uint32_t dialog_ids[2] = {
    UINT32_C(0x9b9fd79f), UINT32_C(0x9b9fd7a0)
};

uint32_t menu_native_kind(const void *event);
uint32_t menu_native_mouse(const void *event);

static uint8_t read_u8(const void *base, uint32_t offset) {
    return *((const volatile uint8_t *)base + offset);
}

static uint32_t read_u32(const void *base, uint32_t offset) {
    return *(const volatile uint32_t *)((const uint8_t *)base + offset);
}

static void *read_ptr(const void *base, uint32_t offset) {
    return *(void *const volatile *)((const uint8_t *)base + offset);
}

static void zero_bytes(void *base, size_t bytes) {
    uint8_t *p = (uint8_t *)base;
    while (bytes != 0) {
        *p++ = 0;
        --bytes;
    }
}

static int pointer_ok(const void *pointer) {
    return pointer != NULL && (uintptr_t)pointer <= UINT32_MAX;
}

static uint32_t hash_word(uint32_t hash, uint32_t word) {
    hash ^= word;
    return hash * UINT32_C(16777619);
}

static uint32_t next_generation(void) {
    ++state.generation;
    if (state.generation == 0) ++state.generation;
    return state.generation;
}

#if !defined(FN_QUICK_HOST_TEST)
extern void stock_fn_entry(void *) __asm__("a7m3_view_fn_entry_original");
extern void stock_fn_exit(void *) __asm__("a7m3_view_fn_exit_original");
extern void stock_quick_entry(void *) __asm__("a7m3_view_quick_entry_original");
extern void stock_quick_exit(void *) __asm__("a7m3_view_quick_exit_original");
extern void stock_dialog_entry(void *) __asm__("a7m3_view_dialog_entry_original");
extern void stock_dialog_exit(void *) __asm__("a7m3_view_dialog_exit_original");
extern void stock_fn_next(void *) __asm__("a7m3_view_fn_next");
extern void stock_quick_make_pos(void *, uint32_t, uint32_t) __asm__("a7m3_view_quick_make_pos");
extern uint32_t stock_quick_map(void *, const void *) __asm__("a7m3_view_quick_map");
extern void stock_quick_select(void *, const void *) __asm__("a7m3_view_quick_select");
extern void stock_quick_copy_pos(void *, const void *) __asm__("a7m3_view_quick_copy_pos");
extern int stock_quick_pos_valid(const void *) __asm__("a7m3_view_quick_pos_valid");
extern void *stock_quick_current_item(void *) __asm__("a7m3_view_quick_current_item");
extern uint32_t stock_quick_item_key(void *, void *) __asm__("a7m3_view_quick_item_key");
extern int stock_dialog_index_to_event(void *, uint32_t, uint32_t *) __asm__("a7m3_view_dialog_index_to_event");
extern const unsigned char stock_fn_vtable __asm__("a7m3_view_vtable_fn");
extern const unsigned char stock_quick_vtable __asm__("a7m3_view_vtable_quick");
extern const unsigned char stock_dialog_vtable __asm__("a7m3_view_vtable_dialog");
extern const unsigned char stock_fn_button_vtable __asm__("a7m3_view_vtable_fn_button");
extern const unsigned char stock_quick_button_vtable __asm__("a7m3_view_vtable_quick_button");
extern const unsigned char stock_dialog_button_vtable __asm__("a7m3_view_vtable_dialog_button");
extern void *stock_get_widget(void *, uint32_t) __asm__("_ZN8ViewBase9getWidgetEj");
extern int stock_get_display(void *) __asm__("_ZN20LayoutableWidgetBase12getDispStateEv");
extern unsigned stock_caution_active(void) __asm__("_ZN27CmnForUseMultipleViewStatus20getCautionModeStatusEv");
extern unsigned char stock_feedback_caution_active(void) __asm__("_ZN27CmnForUseMultipleViewStatus28getUserFeedBackCautionStatusEv");
extern void *stock_widget_system(void) __asm__("_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
extern void *stock_find_hit(void *, float, float, uint32_t) __asm__("a7m3_obj_find_hit");
extern int stock_widget_is_hit(void *, const void *)
    __asm__("_ZN2ux6wgtsys6Widget5isHitERKNS_4core7Vector2E");
extern void *stock_widget_parent(const void *) __asm__("_ZNK2ux6wgtsys6Widget9getParentEv");
extern void *stock_get_capture(const void *, unsigned char) __asm__("a7m3_obj_get_mouse_capture");
extern void stock_set_capture(void *, unsigned char, int) __asm__("_ZN2ux6wgtsys10WidgetBase15setMouseCaptureEhb");
extern void stock_push_event(void *, uint32_t, void *) __asm__("_ZN13AppWidgetBase9pushEventEmP9ParamList");
extern void stock_widgetbase_on_mouse(void *, const void *) __asm__("_ZN2ux6wgtsys10WidgetBase12onMouseEventERKNS0_10MouseEventE");

static int32_t native_tid(void) {
    register int32_t result __asm__("r0");
    register int32_t number __asm__("r7") = 224;
    __asm__ volatile("svc 0" : "=r"(result) : "r"(number) : "memory", "cc");
    return result;
}

static void *native_quick_item_at(void *view, uint32_t index) {
    void *manager = read_ptr(view, UINT32_C(0x148));
    void *item = NULL;
    void **vtable;
    typedef void (*lookup_fn)(void *, uint32_t, void **);
    if (!pointer_ok(manager)) return NULL;
    vtable = *(void ***)manager;
    if (!pointer_ok(vtable) || vtable[UINT32_C(0x20) / sizeof(void *)] == NULL)
        return NULL;
    ((lookup_fn)vtable[UINT32_C(0x20) / sizeof(void *)])(manager, index, &item);
    return pointer_ok(item) ? item : NULL;
}
#endif

static int prepare_state(void) {
    if (state.magic == FNQ_MAGIC) return 1;
#if defined(FN_QUICK_HOST_TEST)
    return 0;
#else
    zero_bytes(&state, sizeof(state));
    state.ops.fn_entry = stock_fn_entry;
    state.ops.fn_exit = stock_fn_exit;
    state.ops.quick_entry = stock_quick_entry;
    state.ops.quick_exit = stock_quick_exit;
    state.ops.dialog_entry = stock_dialog_entry;
    state.ops.dialog_exit = stock_dialog_exit;
    state.ops.get_widget = stock_get_widget;
    state.ops.get_display = stock_get_display;
    state.ops.caution_active = stock_caution_active;
    state.ops.feedback_caution_active = stock_feedback_caution_active;
    state.ops.widget_system = stock_widget_system;
    state.ops.find_hit = stock_find_hit;
    state.ops.widget_is_hit = stock_widget_is_hit;
    state.ops.widget_parent = stock_widget_parent;
    state.ops.get_capture = stock_get_capture;
    state.ops.set_capture = stock_set_capture;
    state.ops.push_event = stock_push_event;
    state.ops.stock_mouse = stock_widgetbase_on_mouse;
    state.ops.fn_next = stock_fn_next;
    state.ops.quick_make_pos = stock_quick_make_pos;
    state.ops.quick_map = stock_quick_map;
    state.ops.quick_select = stock_quick_select;
    state.ops.quick_copy_pos = stock_quick_copy_pos;
    state.ops.quick_pos_valid = stock_quick_pos_valid;
    state.ops.quick_current_item = stock_quick_current_item;
    state.ops.quick_item_key = stock_quick_item_key;
    state.ops.quick_item_at = native_quick_item_at;
    state.ops.dialog_index_to_event = stock_dialog_index_to_event;
    state.ops.current_tid = native_tid;
    state.ops.fn_vtable = &stock_fn_vtable;
    state.ops.quick_vtable = &stock_quick_vtable;
    state.ops.dialog_vtable = &stock_dialog_vtable;
    state.ops.fn_button_vtable = &stock_fn_button_vtable;
    state.ops.quick_button_vtable = &stock_quick_button_vtable;
    state.ops.dialog_button_vtable = &stock_dialog_button_vtable;
    initialize_menu_ops();
    state.generation = 1;
    __sync_synchronize();
    state.magic = FNQ_MAGIC;
    return 1;
#endif
}

static void *view_for_kind(enum fnq_kind kind) {
    if (kind == FNQ_DIALOG) return state.dialog_view;
    if (kind == state.base_kind) return state.base_view;
    return NULL;
}

static const void *view_vtable_for_kind(enum fnq_kind kind) {
    if (kind == FNQ_FN) return state.ops.fn_vtable;
    if (kind == FNQ_QUICK) return state.ops.quick_vtable;
    if (kind == FNQ_DIALOG) return state.ops.dialog_vtable;
    return NULL;
}

static const void *button_vtable_for_kind(enum fnq_kind kind) {
    if (kind == FNQ_FN) return state.ops.fn_button_vtable;
    if (kind == FNQ_QUICK) return state.ops.quick_button_vtable;
    if (kind == FNQ_DIALOG) return state.ops.dialog_button_vtable;
    return NULL;
}

static int on_owner_thread(void) {
    return state.ui_tid > 0 && state.ops.current_tid != NULL &&
        state.ops.current_tid() == state.ui_tid;
}

static int modal_blocks_base(void) {
    return state.ops.caution_active == NULL ||
        state.ops.feedback_caution_active == NULL ||
        state.ops.caution_active() != 0 ||
        state.ops.feedback_caution_active() != 0;
}

static void release_capture(void) {
    void *system;
    if (state.capture_owned != 0 && pointer_ok(state.captured) &&
        state.captured_mouse < 4 && on_owner_thread()) {
        system = state.ops.widget_system();
        if (pointer_ok(system) &&
            state.ops.get_capture(system, (unsigned char)state.captured_mouse) == state.captured)
            state.ops.set_capture(state.captured,
                                  (unsigned char)state.captured_mouse, 0);
    }
    state.captured = NULL;
    state.captured_mouse = 0;
    state.capture_owned = 0;
}

static void cancel_gesture(void) {
    release_capture();
    tap_reset(&state.tap);
}

static int exact_widget_shape(enum fnq_kind kind, void *receiver) {
    return pointer_ok(receiver) &&
        read_ptr(receiver, 0) == button_vtable_for_kind(kind) &&
        read_ptr(receiver, UINT32_C(0x1c)) == receiver;
}

static int fn_slot_for(void *view, void *receiver, uint32_t *slot,
                       int require_nonempty) {
    uint32_t index;
    if (!pointer_ok(view) || !exact_widget_shape(FNQ_FN, receiver) || slot == NULL)
        return 0;
    for (index = 0; index < 12; ++index) {
        if (state.ops.get_widget(view, fn_ids[index]) == receiver) {
            if (require_nonempty != 0 &&
                read_u32(view, UINT32_C(0x298) + index * 8) == FN_EMPTY)
                return 0;
            *slot = index;
            return 1;
        }
    }
    return 0;
}

static int quick_receiver_owned(void *view, void *receiver) {
    uint32_t index;
    if (!pointer_ok(view) || !exact_widget_shape(FNQ_QUICK, receiver)) return 0;
    for (index = 0; index < 42; ++index)
        if (state.ops.get_widget(view, quick_ids[index]) == receiver) return 1;
    return 0;
}

static int quick_slot_for(void *view, void *receiver, uint32_t *slot,
                          uint32_t *mapped_index) {
    uint32_t index;
    uint32_t found = 0;
    uint32_t found_slot = 0;
    uint32_t found_map = QUICK_NONE;
    if (!quick_receiver_owned(view, receiver) || slot == NULL ||
        mapped_index == NULL) return 0;
    for (index = 0; index < 42; ++index) {
        quick_pos position;
        uint32_t map;
        if (state.ops.get_widget(view, quick_ids[index]) != receiver) continue;
        zero_bytes(&position, sizeof(position));
        state.ops.quick_make_pos(&position, index % 6, index / 6);
        map = state.ops.quick_map((uint8_t *)view + UINT32_C(0x348), &position);
        if (map == QUICK_NONE) continue;
        ++found;
        found_slot = index;
        found_map = map;
    }
    /* 0x4a2e1e99 is reused in eighteen cells.  The live mapping, not the ID,
     * must identify exactly one active position in the current layout. */
    if (found != 1) return 0;
    *slot = found_slot;
    *mapped_index = found_map;
    return 1;
}

static int dialog_slot_for(void *view, void *receiver, uint32_t *slot) {
    uint32_t index;
    if (!pointer_ok(view) || !exact_widget_shape(FNQ_DIALOG, receiver) ||
        slot == NULL) return 0;
    for (index = 0; index < 2; ++index) {
        if (state.ops.get_widget(view, dialog_ids[index]) == receiver) {
            *slot = index;
            return 1;
        }
    }
    return 0;
}

static int receiver_owned(enum fnq_kind kind, void *receiver) {
    uint32_t slot;
    void *view = view_for_kind(kind);
    if (kind == FNQ_FN) return fn_slot_for(view, receiver, &slot, 0);
    if (kind == FNQ_QUICK) return quick_receiver_owned(view, receiver);
    if (kind == FNQ_DIALOG) return dialog_slot_for(view, receiver, &slot);
    return 0;
}

static int topmost_belongs_to(void *receiver, int32_t x, int32_t y) {
    void *system;
    void *widget;
    uint32_t depth;
    if (!pointer_ok(receiver)) return 0;
    system = state.ops.widget_system();
    if (!pointer_ok(system)) return 0;
    widget = state.ops.find_hit(system, (float)x, (float)y, 0);
    for (depth = 0; pointer_ok(widget) && depth < 32; ++depth) {
        if (widget == receiver) return 1;
        widget = state.ops.widget_parent(widget);
    }
    return 0;
}

static uint32_t revision_for(enum fnq_kind kind, void *view, void *receiver) {
    uint32_t hash = UINT32_C(2166136261);
    uint32_t index;
    hash = hash_word(hash, state.generation);
    hash = hash_word(hash, (uint32_t)(uintptr_t)view);
    hash = hash_word(hash, (uint32_t)(uintptr_t)receiver);
    hash = hash_word(hash, read_u32(view, 4));
    if (kind == FNQ_FN) {
        hash = hash_word(hash, (uint32_t)(uintptr_t)read_ptr(view, UINT32_C(0x130)));
        for (index = 0; index < 12; ++index) {
            hash = hash_word(hash, (uint32_t)(uintptr_t)state.ops.get_widget(view, fn_ids[index]));
            hash = hash_word(hash, read_u32(view, UINT32_C(0x158) + index * 4));
            hash = hash_word(hash, read_u32(view, UINT32_C(0x298) + index * 8));
        }
    } else if (kind == FNQ_QUICK) {
        hash = hash_word(hash, (uint32_t)(uintptr_t)read_ptr(view, UINT32_C(0x148)));
        hash = hash_word(hash, (uint32_t)(uintptr_t)read_ptr(view, UINT32_C(0x344)));
        hash = hash_word(hash, (uint32_t)(uintptr_t)read_ptr(view, UINT32_C(0x350)));
        for (index = 0; index < 42; ++index)
            hash = hash_word(hash, (uint32_t)(uintptr_t)state.ops.get_widget(view, quick_ids[index]));
    } else if (kind == FNQ_DIALOG) {
        hash = hash_word(hash, read_u32(view, UINT32_C(0x124)));
        for (index = 0; index < 2; ++index)
            hash = hash_word(hash, (uint32_t)(uintptr_t)state.ops.get_widget(view, dialog_ids[index]));
    }
    return hash == 0 ? 1 : hash;
}

static int target_eligible(enum fnq_kind kind, void *view, void *receiver) {
    uint32_t app_state;
    if (kind != state.active_kind || !pointer_ok(view) ||
        read_ptr(view, 0) != view_vtable_for_kind(kind) || !on_owner_thread() ||
        read_u8(receiver, UINT32_C(0x21)) != 0 ||
        state.ops.get_display(receiver) != 1) return 0;
    if (kind != FNQ_DIALOG && modal_blocks_base()) return 0;
    app_state = read_u32(view, 4);
    if (kind == FNQ_FN && app_state != 2) return 0;
    if (kind == FNQ_QUICK && app_state != 1 && app_state != 2) return 0;
    return 1;
}

static int resolve_target(void *ui, uint32_t receiver32, int32_t x, int32_t y,
                          tap_target *target) {
    fnq_state *owner = (fnq_state *)ui;
    enum fnq_kind kind;
    void *view;
    void *receiver = (void *)(uintptr_t)receiver32;
    uint32_t slot = 0;
    uint32_t mapped = 0;
    uint32_t item = 0;
    void *node;
    if (owner != &state || target == NULL) return 0;
    kind = state.active_kind;
    view = view_for_kind(kind);
    if (!target_eligible(kind, view, receiver) ||
        !topmost_belongs_to(receiver, x, y)) return 0;
    if (kind == FNQ_FN) {
        if (!fn_slot_for(view, receiver, &slot, 1)) return 0;
        item = read_u32(view, UINT32_C(0x158) + slot * 4);
    } else if (kind == FNQ_QUICK) {
        if (!quick_slot_for(view, receiver, &slot, &mapped)) return 0;
        node = state.ops.quick_item_at(view, mapped);
        if (!pointer_ok(node)) return 0;
        item = state.ops.quick_item_key(view, node);
        if (item == UINT32_MAX) return 0;
    } else if (kind == FNQ_DIALOG) {
        if (!dialog_slot_for(view, receiver, &slot) ||
            state.ops.dialog_index_to_event(view, slot, &item) != 1 ||
            (slot == 0 && item != 2) || (slot == 1 && item != 1)) return 0;
    } else {
        return 0;
    }
    target->view = (uint32_t)kind;
    target->owner = (uint32_t)(uintptr_t)view;
    target->widget = receiver32;
    target->item = item;
    target->revision = revision_for(kind, view, receiver);
    target->slot = slot;
    return 1;
}

static int selected_fn(void *view, uint32_t *item, uint32_t *slot) {
    uint32_t index = read_u32(view, UINT32_C(0x14c));
    if (index >= 12 ||
        read_u32(view, UINT32_C(0x298) + index * 8) == FN_EMPTY) return 0;
    *slot = index;
    *item = read_u32(view, UINT32_C(0x158) + index * 4);
    return 1;
}

static int selected_quick(void *view, uint32_t *item, uint32_t *slot) {
    quick_pos position;
    void *cursor = read_ptr(view, UINT32_C(0x344));
    uint32_t mapped;
    void *node;
    zero_bytes(&position, sizeof(position));
    if (!pointer_ok(cursor)) return 0;
    state.ops.quick_copy_pos(&position, cursor);
    if (position.x >= 6 || position.y >= 7 ||
        state.ops.quick_pos_valid(&position) == 0) return 0;
    mapped = state.ops.quick_map((uint8_t *)view + UINT32_C(0x348), &position);
    if (mapped == QUICK_NONE) return 0;
    /* Resolve the selected cursor through the same raw map -> node identity
     * used for the tapped target.  The stock current-item helper applies
     * context-dependent substitutions and is not an identity readback. */
    node = state.ops.quick_item_at(view, mapped);
    if (!pointer_ok(node)) return 0;
    *item = state.ops.quick_item_key(view, node);
    if (*item == UINT32_MAX) return 0;
    *slot = position.x + 6 * position.y;
    return 1;
}

static int inspect_target(void *ui, const tap_target *requested,
                          tap_target *actual, uint32_t *selected_item,
                          int *has_selection, uint32_t *selected_slot) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind);
    if (ui != &state || requested == NULL || actual == NULL ||
        selected_item == NULL || has_selection == NULL ||
        selected_slot == NULL || requested->view != (uint32_t)kind ||
        requested->owner != (uint32_t)(uintptr_t)view ||
        !resolve_target(&state, requested->widget, state.tap.x, state.tap.y, actual))
        return 0;
    if (kind == FNQ_FN)
        *has_selection = selected_fn(view, selected_item, selected_slot);
    else if (kind == FNQ_QUICK)
        *has_selection = selected_quick(view, selected_item, selected_slot);
    else {
        *has_selection = 1;
        *selected_item = actual->item;
        *selected_slot = actual->slot;
    }
    return 1;
}

static int select_target(void *ui, const tap_target *target) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind);
    uint32_t count;
    uint32_t before;
    uint32_t generation = state.generation;
    if (ui != &state || target == NULL ||
        target->owner != (uint32_t)(uintptr_t)view) return 0;
    ++state.select_count;
    if (kind == FNQ_FN) {
        for (count = 0; count < 12; ++count) {
            before = read_u32(view, UINT32_C(0x14c));
            if (before == target->slot) return 1;
            state.ops.fn_next(view);
            if (state.generation != generation || state.active_kind != kind ||
                read_u32(view, UINT32_C(0x14c)) >= 12 ||
                read_u32(view, UINT32_C(0x14c)) == before) return 0;
        }
        return read_u32(view, UINT32_C(0x14c)) == target->slot;
    }
    if (kind == FNQ_QUICK) {
        /* ViewQuickNavi 4.04 actions 1..4 move the live cursor. Its separate
         * SetHighlightPos helper only paints the supplied position. */
        typedef void (*quick_action)(void *, uint32_t);
        uint8_t visited[42] = {0};
        uint32_t current, key, action;
        quick_action move;
        if (target->slot >= 42 || read_ptr(view, 0) != state.ops.quick_vtable)
            return 0;
        move = (quick_action)read_ptr(state.ops.quick_vtable, UINT32_C(0xf8));
        if (move == NULL) return 0;
        while (state.generation == generation && state.active_kind == kind &&
               read_u32(view, 4) == 1 && !modal_blocks_base() &&
               selected_quick(view, &key, &current)) {
            if (current == target->slot) return key == target->item;
            if (visited[current]) return 0;
            visited[current] = 1;
            quick_pos corner;
            state.ops.quick_make_pos(&corner, target->slot % 6, current / 6);
            uint32_t cross = state.ops.quick_map((uint8_t *)view + UINT32_C(0x348), &corner);
            if (current % 6 != target->slot % 6 &&
                (current / 6 == target->slot / 6 || cross != QUICK_NONE))
                action = current % 6 < target->slot % 6 ? 4u : 3u;
            else
                action = current / 6 < target->slot / 6 ? 2u : 1u;
            move(view, action);
        }
        return 0;
    }
    return kind == FNQ_DIALOG;
}

static int confirm_target(void *ui, const tap_target *target) {
    enum fnq_kind kind = state.active_kind;
    void *view = view_for_kind(kind);
    void *receiver;
    uint32_t event = 0;
    if (ui != &state || target == NULL ||
        target->owner != (uint32_t)(uintptr_t)view) return 0;
    receiver = (void *)(uintptr_t)target->widget;
    ++state.confirm_count;
    if (!target_eligible(kind, view, receiver) ||
        !receiver_owned(kind, receiver)) return 0;
    if (kind == FNQ_FN || kind == FNQ_QUICK) {
        if (kind == FNQ_QUICK) {
            void *node = state.ops.quick_current_item(view);
            if (!pointer_ok(node) || state.ops.quick_item_key(view, node) != target->item)
                return 0;
        }
        /* The common framework confirmation is intentionally converted by
         * the active stock page: Fn -> local 5, Quick states 1/2 -> local 4. */
        event = FRAMEWORK_CONFIRM;
    } else if (kind == FNQ_DIALOG) {
        if (state.ops.dialog_index_to_event(view, target->slot, &event) != 1 ||
            event != target->item ||
            (target->slot == 0 && event != 2) ||
            (target->slot == 1 && event != 1)) return 0;
    } else {
        return 0;
    }
    state.ops.push_event(receiver, event, NULL);
    ++state.confirm_ok;
    return 1;
}

static void initialize_menu_ops(void) {
    state.menu_ops.ui = &state;
    state.menu_ops.inspect = inspect_target;
    state.menu_ops.select_item = select_target;
    state.menu_ops.confirm_current = confirm_target;
}

static int validate_view(enum fnq_kind kind, void *view, int32_t *tid) {
    int32_t current;
    if (!pointer_ok(view) || tid == NULL ||
        read_ptr(view, 0) != view_vtable_for_kind(kind) ||
        state.ops.current_tid == NULL) return 0;
    current = state.ops.current_tid();
    if (current <= 0) return 0;
    *tid = current;
    return 1;
}

static void register_base(enum fnq_kind kind, void *view) {
    int32_t tid = 0;
    cancel_gesture();
    state.base_view = NULL;
    state.base_kind = FNQ_NONE;
    if (!validate_view(kind, view, &tid)) {
        if (state.dialog_view == NULL) state.active_kind = FNQ_NONE;
        next_generation();
        return;
    }
    state.base_view = view;
    state.base_kind = kind;
    state.ui_tid = tid;
    if (state.dialog_view == NULL) state.active_kind = kind;
    next_generation();
}

static void leave_base(enum fnq_kind kind, void *view) {
    if (state.base_kind != kind || state.base_view != view) return;
    cancel_gesture();
    state.base_view = NULL;
    state.base_kind = FNQ_NONE;
    if (state.dialog_view == NULL) {
        state.active_kind = FNQ_NONE;
        state.ui_tid = 0;
    }
    next_generation();
}

void a7m3_fnq_fn_entry(void *view) {
    if (!prepare_state()) return;
    state.ops.fn_entry(view);
    register_base(FNQ_FN, view);
}

void a7m3_fnq_fn_exit(void *view) {
    if (!prepare_state()) return;
    leave_base(FNQ_FN, view);
    state.ops.fn_exit(view);
}

void a7m3_fnq_quick_entry(void *view) {
    if (!prepare_state()) return;
    state.ops.quick_entry(view);
    register_base(FNQ_QUICK, view);
}

void a7m3_fnq_quick_exit(void *view) {
    if (!prepare_state()) return;
    leave_base(FNQ_QUICK, view);
    state.ops.quick_exit(view);
}

void a7m3_fnq_dialog_entry(void *view) {
    int32_t tid = 0;
    if (!prepare_state()) return;
    state.ops.dialog_entry(view);
    cancel_gesture();
    state.dialog_view = NULL;
    if (validate_view(FNQ_DIALOG, view, &tid)) {
        state.dialog_view = view;
        state.active_kind = FNQ_DIALOG;
        state.ui_tid = tid;
    }
    next_generation();
}

void a7m3_fnq_dialog_exit(void *view) {
    if (!prepare_state()) return;
    if (state.dialog_view == view) {
        cancel_gesture();
        state.dialog_view = NULL;
        state.active_kind = state.base_kind;
        if (state.base_view == NULL) state.ui_tid = 0;
        next_generation();
    }
    state.ops.dialog_exit(view);
}

static int receiver_event(enum fnq_kind kind, void *receiver,
                          const void *event) {
    uint32_t event_kind;
    uint32_t mouse;
    uint32_t was_active;
    uint32_t generation;
    void *system;
    void *existing;
    enum tap_result result;
    if (!receiver_owned(kind, receiver)) return 0;
    if (event == NULL || !on_owner_thread()) {
        ++state.receiver_rejects;
        return 1;
    }
    event_kind = menu_native_kind(event);
    mouse = menu_native_mouse(event);
    if (mouse >= 4 ||
        (event_kind != 1 && event_kind != 2 && event_kind != 5 && event_kind != 6))
        return 0;
    if (kind != state.active_kind || (kind != FNQ_DIALOG && modal_blocks_base())) {
        cancel_gesture();
        ++state.receiver_rejects;
        return 1;
    }
    if (state.busy != 0) {
        ++state.receiver_rejects;
        return 1;
    }
    system = state.ops.widget_system();
    if (!pointer_ok(system)) {
        cancel_gesture();
        ++state.receiver_rejects;
        return 1;
    }
    existing = state.ops.get_capture(system, (unsigned char)mouse);
    if (state.tap.active != 0) {
        if ((void *)(uintptr_t)state.tap.target.widget != receiver ||
            (state.captured != NULL && existing != state.captured)) {
            if (existing != state.captured) state.capture_owned = 0;
            cancel_gesture();
            ++state.receiver_rejects;
            return 1;
        }
    } else if (existing != NULL && existing != receiver) {
        ++state.receiver_rejects;
        return 1;
    }
    ++state.receiver_events;
    was_active = state.tap.active;
    generation = state.generation;
    state.busy = 1;
    result = menu_widget_event_404(&state.tap, &state.menu_ops,
                                   resolve_target,
                                   (uint32_t)(uintptr_t)receiver,
                                   event, 12, 0, TAP_SLOP);
    state.busy = 0;
    if (state.generation != generation) return 1;
    if (was_active == 0 && state.tap.active != 0 && result == TAP_TRACKING) {
        state.captured = receiver;
        state.captured_mouse = mouse;
        state.capture_owned = 0;
        if (existing == NULL) {
            state.ops.set_capture(receiver, (unsigned char)mouse, 1);
            if (state.ops.get_capture(system, (unsigned char)mouse) != receiver) {
                tap_reset(&state.tap);
                state.captured = NULL;
                ++state.receiver_rejects;
            } else {
                state.capture_owned = 1;
            }
        }
    }
    if (was_active != 0 && state.tap.active == 0) release_capture();
    if (result == TAP_REJECTED) ++state.receiver_rejects;
    return 1;
}

static void forward_or_claim(enum fnq_kind kind, void *receiver,
                             const void *event) {
    if (!prepare_state() || receiver_event(kind, receiver, event) != 1) {
        ++state.fallback_count;
        if (state.ops.stock_mouse != NULL) state.ops.stock_mouse(receiver, event);
    }
}

void a7m3_fnq_fn_on_mouse(void *receiver, const void *event) {
    forward_or_claim(FNQ_FN, receiver, event);
}

void a7m3_fnq_quick_on_mouse(void *receiver, const void *event) {
    forward_or_claim(FNQ_QUICK, receiver, event);
}

void a7m3_fnq_dialog_on_mouse(void *receiver, const void *event) {
    forward_or_claim(FNQ_DIALOG, receiver, event);
}

int a7m3_fnq_get_status(a7m3_fnq_status *out, size_t out_size) {
    if (out == NULL || out_size < sizeof(*out)) return 0;
    out->version = A7M3_FNQ_STATUS_VERSION;
    out->bytes = (uint32_t)sizeof(*out);
    out->initialized = state.magic == FNQ_MAGIC;
    out->deployable = A7M3_FNQ_DEPLOYABLE;
    out->generation = state.generation;
    out->base_kind = (uint32_t)state.base_kind;
    out->active_kind = (uint32_t)state.active_kind;
    out->ui_tid = state.ui_tid;
    out->base_view = (uintptr_t)state.base_view;
    out->dialog_view = (uintptr_t)state.dialog_view;
    out->captured = (uintptr_t)state.captured;
    out->receiver_events = state.receiver_events;
    out->receiver_rejects = state.receiver_rejects;
    out->select_count = state.select_count;
    out->confirm_count = state.confirm_count;
    out->confirm_ok = state.confirm_ok;
    out->fallback_count = state.fallback_count;
    return 1;
}

#if defined(FN_QUICK_HOST_TEST)
int a7m3_fnq_host_init(const a7m3_fnq_host_api *api) {
    if (api == NULL) return 0;
    zero_bytes(&state, sizeof(state));
    state.ops.fn_entry = api->fn_entry;
    state.ops.fn_exit = api->fn_exit;
    state.ops.quick_entry = api->quick_entry;
    state.ops.quick_exit = api->quick_exit;
    state.ops.dialog_entry = api->dialog_entry;
    state.ops.dialog_exit = api->dialog_exit;
    state.ops.get_widget = api->get_widget;
    state.ops.get_display = api->get_display;
    state.ops.caution_active = api->caution_active;
    state.ops.feedback_caution_active = api->feedback_caution_active;
    state.ops.widget_system = api->widget_system;
    state.ops.find_hit = api->find_hit;
    state.ops.widget_is_hit = api->widget_is_hit;
    state.ops.widget_parent = api->widget_parent;
    state.ops.get_capture = api->get_capture;
    state.ops.set_capture = api->set_capture;
    state.ops.push_event = api->push_event;
    state.ops.stock_mouse = api->stock_mouse;
    state.ops.fn_next = api->fn_next;
    state.ops.quick_make_pos = api->quick_make_pos;
    state.ops.quick_map = api->quick_map;
    state.ops.quick_select = api->quick_select;
    state.ops.quick_copy_pos = api->quick_copy_pos;
    state.ops.quick_pos_valid = api->quick_pos_valid;
    state.ops.quick_current_item = api->quick_current_item;
    state.ops.quick_item_key = api->quick_item_key;
    state.ops.quick_item_at = api->quick_item_at;
    state.ops.dialog_index_to_event = api->dialog_index_to_event;
    state.ops.current_tid = api->current_tid;
    state.ops.fn_vtable = api->fn_vtable;
    state.ops.quick_vtable = api->quick_vtable;
    state.ops.dialog_vtable = api->dialog_vtable;
    state.ops.fn_button_vtable = api->fn_button_vtable;
    state.ops.quick_button_vtable = api->quick_button_vtable;
    state.ops.dialog_button_vtable = api->dialog_button_vtable;
    state.generation = 1;
    initialize_menu_ops();
    state.magic = FNQ_MAGIC;
    return 1;
}
#endif

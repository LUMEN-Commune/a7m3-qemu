#include "receiver.h"
#include "menu_event.h"
#include "menu_swipe.h"
#include "header_adapter.h"

#include <stddef.h>
#include <stdint.h>

#define RECEIVER_MAGIC UINT32_C(0x3452444d)

#define SETTING_WIDGET_ID UINT32_C(0xa056f604)
#define CATEGORIZED_WIDGET_ID UINT32_C(0xdabd8bcb)

#define TAB_ROOT_OFFSET UINT32_C(0x000181ac)
#define CATEGORIZED_ROOT_OFFSET UINT32_C(0x000124a8)
#define TAB_ROW_OFFSET UINT32_C(0x00009298)
#define CATEGORIZED_GROUP_OFFSET UINT32_C(0x00002bc0)
#define CATEGORIZED_ROW_OFFSET UINT32_C(0x00003118)
#define ROW_STRIDE UINT32_C(0x000010a8)
#define POPUP_OFFSET UINT32_C(0x0000f7c8)
#define CATEGORIZED_POPUP_OFFSET UINT32_C(0x0000baa8)
#define POPUP_STATE_OFFSET UINT32_C(0x00006300)
#define POPUP_LABEL_OFFSET UINT32_C(0x00001050)
#define POPUP_LABEL_STRIDE UINT32_C(0x00000370)
#define POPUP_ICON_OFFSET UINT32_C(0x00003578)
#define POPUP_ICON_STRIDE UINT32_C(0x00000220)

#define TAB_VISIBLE_ROWS UINT32_C(6)
#define CATEGORIZED_VISIBLE_ROWS UINT32_C(7)
#define POPUP_VISIBLE_ROWS UINT32_C(6)
#define ENTER_EVENT UINT32_C(0x15010062)
#define TAP_SLOP UINT32_C(24)

/* Exported stock methods use their real ARM C++ names.  Only stripped/local
 * routines and vtables use the explicit offline aliases listed in
 * receiver_aliases.json.  There is no runtime address discovery here. */
#if !defined(MENU_RECEIVER_HOST_TEST)
extern void stock_setting_entry(void *)
    __asm__("a7m3_view_setting_entry_original");
extern void stock_setting_exit(void *)
    __asm__("a7m3_view_setting_exit_original");
extern void stock_refresh_tab(void *)
    __asm__("a7m3_view_refresh_tab");
extern void stock_refresh_categorized(void *)
    __asm__("a7m3_view_refresh_categorized");
extern void stock_popup_tab_previous(void *)
    __asm__("a7m3_view_popup_tab_previous");
extern void stock_popup_tab_next(void *)
    __asm__("a7m3_view_popup_tab_next");
extern void stock_popup_categorized_previous(void *)
    __asm__("a7m3_view_popup_categorized_previous");
extern void stock_popup_categorized_next(void *)
    __asm__("a7m3_view_popup_categorized_next");
extern void stock_ordinary_left(void *)
    __asm__("a7m3_view_ordinary_left");
extern void stock_ordinary_right(void *)
    __asm__("a7m3_view_ordinary_right");
extern void stock_ordinary_up(void *)
    __asm__("a7m3_view_ordinary_up");
extern void stock_ordinary_down(void *)
    __asm__("a7m3_view_ordinary_down");
extern int stock_widget_is_hit(void *, const float *)
    __asm__("_ZN2ux6wgtsys6Widget5isHitERKNS_4core7Vector2E");
extern void *stock_widget_parent(const void *)
    __asm__("_ZNK2ux6wgtsys6Widget9getParentEv");
extern const unsigned char stock_vtable_setting
    __asm__("a7m3_view_vtable_setting");
extern const unsigned char stock_vtable_tab_list
    __asm__("a7m3_view_vtable_tab_list");
extern const unsigned char stock_vtable_categorized_list
    __asm__("a7m3_view_vtable_categorized_list");
extern const unsigned char stock_vtable_ordinary_row_container
    __asm__("a7m3_view_vtable_ordinary_row_container");
extern const unsigned char stock_vtable_popup_label
    __asm__("a7m3_obj_vtable_popup_label");
extern const unsigned char stock_vtable_popup_icon
    __asm__("a7m3_obj_vtable_popup_icon");
extern const unsigned char stock_vtable_header_icon
    __asm__("a7m3_obj_vtable_header_icon");
extern void stock_widgetbase_on_mouse(void *, const void *)
    __asm__("_ZN2ux6wgtsys10WidgetBase12onMouseEventERKNS0_10MouseEventE");

extern void *stock_get_widget(void *, uint32_t)
    __asm__("_ZN8ViewBase9getWidgetEj");
extern void *stock_cast_tab(void *)
    __asm__("_ZN15PAS_MenuListTab4castEPN2ux6wgtsys6WidgetE");
extern void *stock_cast_categorized(void *)
    __asm__("_ZN27PAS_MenuListCategorizedItem4castEPN2ux6wgtsys6WidgetE");
extern int stock_get_display(void *)
    __asm__("_ZN20LayoutableWidgetBase12getDispStateEv");
extern unsigned stock_caution_active(void)
    __asm__("_ZN27CmnForUseMultipleViewStatus20getCautionModeStatusEv");
extern unsigned char stock_feedback_caution_active(void)
    __asm__("_ZN27CmnForUseMultipleViewStatus28getUserFeedBackCautionStatusEv");

extern int stock_node_count(void *, uint32_t *)
    __asm__("_ZN18CmnViewSettingNode18getCountSelectableERi");
extern void stock_node_child(void *, uint32_t, void **)
    __asm__("_ZN18CmnViewSettingNode17getSubItemBySRNumEiPPS_");
extern void stock_node_selected(void *, uint32_t *)
    __asm__("_ZN18CmnViewSettingNode20getSRNumSelectedItemERi");
extern void stock_node_select(void *, uint32_t)
    __asm__("_ZN18CmnViewSettingNode22setItemSelectedBySRNumEi");
extern int stock_node_grayout(void *, unsigned char *)
    __asm__("_ZN18CmnViewSettingNode13isItemGrayoutEPb");

extern void *stock_widget_system(void)
    __asm__("_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
extern void *stock_get_mouse_capture(const void *, unsigned char)
    __asm__("a7m3_obj_get_mouse_capture");
extern void stock_set_mouse_capture(void *, unsigned char, int)
    __asm__("_ZN2ux6wgtsys10WidgetBase15setMouseCaptureEhb");
extern void *stock_event_factory(uint32_t, unsigned char)
    __asm__("a7m3_obj_event_factory");
extern void stock_event_push(void *)
    __asm__("a7m3_obj_event_push");
extern const unsigned char stock_vtable_widget_node
    __asm__("a7m3_obj_vtable_header_group");
extern const unsigned char stock_vtable_popup_list
    __asm__("a7m3_view_vtable_popup");
#endif

/* Supplied by the normally linked event/accessor objects. */
uint32_t menu_native_kind(const void *event);
uint32_t menu_native_mouse(const void *event);
uint32_t menu_native_button(const void *event);
/* This is injected by the owning WidgetSystem binding.  No event bytes are
 * decoded here: a missing binding disables swipe while retaining tap. */
#if defined(__GNUC__)
extern int menu_receiver_mouse_position(void *ui, uint32_t mouse,
                                        int32_t *x, int32_t *y)
    __attribute__((weak));
#else
int menu_receiver_mouse_position(void *ui, uint32_t mouse,
                                 int32_t *x, int32_t *y);
#endif

/* The implementation is normally linked from mode/mouse_position.c.  Taking
 * its hidden cross-object address directly creates a dynamic RELATIVE GOT
 * relocation with modern LLD.  A local wrapper preserves the call contract
 * while allowing a PC-relative function address in this object. */
static int receiver_mouse_position_local(void *ui, uint32_t mouse,
                                         int32_t *x, int32_t *y) {
    return menu_receiver_mouse_position(ui, mouse, x, y);
}
void a7m3_menu_popup_refresh(void *view);

typedef struct native_ops {
    void (*entry)(void *);
    void (*exit)(void *);
    void *(*get_widget)(void *, uint32_t);
    void *(*cast_tab)(void *);
    void *(*cast_categorized)(void *);
    int (*get_display)(void *);
    unsigned (*caution_active)(void);
    unsigned char (*feedback_caution_active)(void);
    int (*node_count)(void *, uint32_t *);
    void (*node_child)(void *, uint32_t, void **);
    void (*node_selected)(void *, uint32_t *);
    void (*node_select)(void *, uint32_t);
    int (*node_grayout)(void *, unsigned char *);
    void (*refresh_tab)(void *);
    void (*refresh_categorized)(void *);
    void (*popup_tab_previous)(void *);
    void (*popup_tab_next)(void *);
    void (*popup_categorized_previous)(void *);
    void (*popup_categorized_next)(void *);
    void (*ordinary_left)(void *);
    void (*ordinary_right)(void *);
    void (*ordinary_up)(void *);
    void (*ordinary_down)(void *);
    int (*widget_is_hit)(void *, const float *);
    void *(*widget_parent)(const void *);
    void *(*widget_system)(void);
    void *(*get_mouse_capture)(const void *, unsigned char);
    void (*set_mouse_capture)(void *, unsigned char, int);
    void *(*event_factory)(uint32_t, unsigned char);
    void (*event_push)(void *);
    int (*mouse_position)(void *, uint32_t, int32_t *, int32_t *);
    void (*stock_container_event)(void *, const void *);
    const void *vtable_setting;
    const void *vtable_tab_list;
    const void *vtable_categorized_list;
    const void *vtable_ordinary_row_container;
    const void *vtable_widget_node;
    const void *vtable_row_button;
    const void *vtable_popup_list;
    const void *vtable_popup_label;
    const void *vtable_popup_icon;
    const void *vtable_header_icon;
} native_ops;

typedef struct menu_context {
    void *view;
    void *list;
    void *root;
    void *parent;
    void *popup;
    void *popup_node;
    uint32_t family;
    uint32_t app_state;
    uint32_t item_count;
    uint32_t selected;
    uint32_t popup_count;
    uint32_t popup_top;
    uint32_t popup_capacity;
    uint32_t popup_highlight;
    uint32_t menu_highlight;
    uint32_t revision;
    int categorized;
    int popup_open;
} menu_context;

typedef struct receiver_state {
    uint32_t magic;
    native_ops ops;
    tap_menu_ops menu_ops;
    tap_state tap;
    menu_swipe_state swipe;
    a7_header_state header;
    void *view;
    void *list;
    void *captured;
    uint32_t generation;
    uint32_t captured_mouse;
    uint32_t capture_owned;
    uint32_t pending;
    uint32_t attached;
    uint32_t busy;
    void *dispatch_receiver;
    int32_t ui_tid;
    uint32_t entry_count;
    uint32_t exit_count;
    uint32_t receiver_event_count;
    uint32_t receiver_reject_count;
    uint32_t mouse_down_count;
    uint32_t mouse_up_count;
    uint32_t select_count;
    uint32_t select_ok_count;
    uint32_t commit_count;
    uint32_t commit_ok_count;
    uint32_t commit_reject_count;
    uint32_t last_tap_result;
    uint32_t swipe_navigation_count;
    uint32_t swipe_cancel_count;
} receiver_state;

static receiver_state state;
static void category_cancel(void);
static int category_foreground(void);

#if defined(MENU_RECEIVER_HOST_TEST)
static int32_t receiver_host_tid = 1;
#endif

const uint32_t a7m3_menu_receiver_deployable =
    A7M3_MENU_RECEIVER_DEPLOYABLE;

#if UINTPTR_MAX == UINT32_MAX
_Static_assert(sizeof(a7m3_menu_receiver_status) == 100,
               "ARM receiver status ABI must remain 100 bytes");
#endif

static uint8_t read_u8(const void *base, uint32_t offset) {
    return *((const volatile uint8_t *)base + offset);
}

static uint32_t read_u32(const void *base, uint32_t offset) {
    return *(const volatile uint32_t *)((const uint8_t *)base + offset);
}

static void *read_ptr(const void *base, uint32_t offset) {
    return *(void *const volatile *)((const uint8_t *)base + offset);
}

static int32_t current_tid(void) {
#if defined(MENU_RECEIVER_HOST_TEST)
    return receiver_host_tid;
#else
    register int32_t result __asm__("r0");
    register int32_t number __asm__("r7") = 224;
    __asm__ volatile("svc 0" : "=r"(result) : "r"(number) : "memory", "cc");
    return result;
#endif
}

static uint32_t hash_word(uint32_t hash, uint32_t word) {
    hash ^= word;
    return hash * UINT32_C(16777619);
}

static int pointer_is_target(const void *pointer) {
    return pointer != NULL && (uintptr_t)pointer <= UINT32_MAX;
}

static int count_selectable(void *node, uint32_t *count) {
    uint32_t value = 0;
    if (!pointer_is_target(node) || count == NULL ||
        state.ops.node_count(node, &value) != 1 || value == 0 ||
        value > UINT32_C(0x0000ffff)) return 0;
    *count = value;
    return 1;
}

static int selected_srnum(void *node, uint32_t count, uint32_t *selected) {
    uint32_t value = 0;
    if (!pointer_is_target(node) || selected == NULL) return 0;
    state.ops.node_selected(node, &value);
    if (value == 0 || value > count) return 0;
    *selected = value;
    return 1;
}

static uint32_t ordinary_visible_rows(const menu_context *context) {
    return context->categorized ? CATEGORIZED_VISIBLE_ROWS : TAB_VISIBLE_ROWS;
}

static int child_by_srnum(void *node, uint32_t srnum, void **child) {
    void *value = NULL;
    if (!pointer_is_target(node) || srnum == 0 || child == NULL) return 0;
    state.ops.node_child(node, srnum, &value);
    if (!pointer_is_target(value)) return 0;
    *child = value;
    return 1;
}

static int enabled_child(void *node, uint32_t srnum, void **child) {
    unsigned char grayout = 1;
    void *value = NULL;
    if (!child_by_srnum(node, srnum, &value)) return 0;
    /* Original 682d0a returns the item's restriction class (states 3..6),
     * not API success. It always writes the separate visual-gray byte.
     * Ordinary enabled states 1/2 return 0 and write gray=0. A missing
     * output retains our initialized 1 and remains ineligible. The stock
     * confirmation path still performs its own execution/restriction checks. */
    (void)state.ops.node_grayout(value, &grayout);
    if (grayout != 0) return 0;
    *child = value;
    return 1;
}

static uint32_t context_revision(menu_context *context) {
    uint32_t hash = UINT32_C(2166136261);
    uint32_t visible, index;
    void *child = NULL;
    hash = hash_word(hash, state.generation);
    hash = hash_word(hash, (uint32_t)(uintptr_t)context->view);
    hash = hash_word(hash, (uint32_t)(uintptr_t)context->list);
    hash = hash_word(hash, (uint32_t)(uintptr_t)context->root);
    hash = hash_word(hash, (uint32_t)(uintptr_t)context->parent);
    hash = hash_word(hash, context->family);
    hash = hash_word(hash, context->app_state);
    hash = hash_word(hash, context->item_count);
    if (context->popup_open) {
        hash = hash_word(hash, (uint32_t)(uintptr_t)context->popup_node);
        hash = hash_word(hash, context->popup_count);
        hash = hash_word(hash, context->popup_capacity);
        /* pageTop/highlight and the widgets occupying visible slots are
         * navigation state.  The stable popup target is revalidated by
         * absolute SRNum and child identity after each stock navigation step. */
    } else {
        visible = context->item_count < ordinary_visible_rows(context) ?
            context->item_count : ordinary_visible_rows(context);
        for (index = 0; index < visible; ++index) {
            if (!child_by_srnum(context->parent, index + 1, &child)) return 0;
            hash = hash_word(hash, (uint32_t)(uintptr_t)child);
        }
    }
    return hash == 0 ? 1 : hash;
}

static int native_caution_blocks(void) {
    return state.ops.caution_active == NULL ||
        state.ops.feedback_caution_active == NULL ||
        state.ops.caution_active() != 0 ||
        state.ops.feedback_caution_active() != 0;
}

static int menu_input_foreground(void) {
    return !native_caution_blocks() && category_foreground();
}

static int load_list_context(void *bound_list, void *expected_list, menu_context *out) {
    void *widget, *list, *first = NULL, *second = NULL, *row_node = NULL;
    uint32_t count, selected, expected_mode, widget_id, root_offset;
    uint32_t mode_offset, view_root_offset, open;
    if (out == NULL || (state.attached == 0 && state.pending == 0) ||
        state.view == NULL || bound_list == NULL ||
        current_tid() != state.ui_tid ||
        !menu_input_foreground() ||
        read_ptr(state.view, 0) != state.ops.vtable_setting) return 0;

    out->view = state.view;
    out->family = read_u32(out->view, 0x130);
    out->app_state = read_u32(out->view, 4);
    if (out->family < 1 || out->family > 4) return 0;
    out->categorized = out->family >= 3;
    if ((!out->categorized && out->app_state != 1) ||
        (out->categorized && out->app_state != 5)) return 0;

    widget_id = out->categorized ? CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID;
    widget = state.ops.get_widget(out->view, widget_id);
    list = out->categorized ? state.ops.cast_categorized(widget) :
                              state.ops.cast_tab(widget);
    if (list == NULL || list != widget || list != bound_list ||
        (expected_list != NULL && list != expected_list) ||
        read_ptr(list, 0x1c) != list || state.ops.get_display(list) != 1 ||
        read_ptr(list, 0) != (out->categorized ?
            state.ops.vtable_categorized_list : state.ops.vtable_tab_list)) return 0;
    out->list = list;

    root_offset = out->categorized ? CATEGORIZED_ROOT_OFFSET : TAB_ROOT_OFFSET;
    mode_offset = out->categorized ? 0x1c0 : 0x1c4;
    view_root_offset = out->categorized ? 0x188 : 0x184;
    expected_mode = out->categorized ? out->family - 2 : out->family + 1;
    out->root = read_ptr(list, root_offset);
    if (out->root == NULL || out->root != read_ptr(out->view, view_root_offset) ||
        read_u32(list, mode_offset) != expected_mode ||
        !count_selectable(out->root, &count) ||
        !selected_srnum(out->root, count, &selected) ||
        !child_by_srnum(out->root, selected, &first) ||
        !count_selectable(first, &count) ||
        !selected_srnum(first, count, &selected)) return 0;

    if (out->categorized) {
        out->parent = first;
    } else {
        if (!child_by_srnum(first, selected, &second) ||
            !count_selectable(second, &count) ||
            !selected_srnum(second, count, &selected)) return 0;
        out->parent = second;
    }
    out->item_count = count;
    out->selected = selected;

    out->popup = (uint8_t *)list +
        (out->categorized ? CATEGORIZED_POPUP_OFFSET : POPUP_OFFSET);
    open = read_u8(out->popup, POPUP_STATE_OFFSET + 0x0e);
    out->popup_open = out->family == 2 || out->family == 4;
    if (open != (uint32_t)out->popup_open) return 0;
    out->popup_node = NULL;
    out->popup_count = 0;
    out->popup_top = 0;
    out->popup_capacity = 0;
    out->popup_highlight = 0;
    out->menu_highlight = 0;
    if (out->popup_open) {
        if (!child_by_srnum(out->parent, out->selected, &row_node)) return 0;
        out->popup_node = read_ptr(out->popup, POPUP_STATE_OFFSET + 0x10);
        if (out->popup_node != row_node ||
            !count_selectable(out->popup_node, &out->popup_count)) return 0;
        out->popup_top = read_u8(out->popup, POPUP_STATE_OFFSET + 0x0c);
        out->popup_capacity = read_u8(out->popup, POPUP_STATE_OFFSET);
        out->popup_highlight = read_u8(out->popup, POPUP_STATE_OFFSET + 0x0d);
        out->menu_highlight = read_u32(out->list,
            out->categorized ? 0x1d4 : 0x1e0);
        if (out->popup_capacity == 0 || out->popup_capacity > POPUP_VISIBLE_ROWS ||
            out->popup_top >= out->popup_count ||
            out->popup_highlight >= out->popup_capacity ||
            out->popup_top + out->popup_highlight >= out->popup_count ||
            out->menu_highlight != out->popup_top + out->popup_highlight ||
            read_u32(out->view, 0x140) != out->menu_highlight) return 0;
    }
    out->revision = context_revision(out);
    return out->revision != 0;
}

static int load_context(void *expected_list,menu_context *out) {
    return load_list_context(state.list,expected_list,out);
}

static void make_target(const menu_context *context, uint32_t slot,
                        void *receiver, void *item, tap_target *target) {
    target->view = context->popup_open ? TAP_POPUP :
        (context->categorized ? TAP_CATEGORIZED : TAP_TAB);
    target->owner = (uint32_t)(uintptr_t)context->view;
    target->widget = (uint32_t)(uintptr_t)receiver;
    target->item = (uint32_t)(uintptr_t)item;
    target->revision = context->revision;
    target->slot = context->popup_open ? context->popup_top + slot : slot;
}

static int target_for_slot(menu_context *context, uint32_t slot,
                           void *receiver, tap_target *target) {
    void *item = NULL;
    uint32_t srnum;
    if (slot >= (context->popup_open ? POPUP_VISIBLE_ROWS :
                 ordinary_visible_rows(context))) return 0;
    srnum = context->popup_open ? context->popup_top + slot + 1 : slot + 1;
    if (context->popup_open) {
        if (srnum > context->popup_count ||
            !enabled_child(context->popup_node, srnum, &item)) return 0;
    } else if (srnum > context->item_count ||
               !enabled_child(context->parent, srnum, &item)) return 0;
    make_target(context, slot, receiver, item, target);
    return 1;
}

static int receiver_slot(const menu_context *context, void *receiver,
                         uint32_t *slot) {
    uint32_t index, visible;
    void *container;
    if (!pointer_is_target(receiver) || slot == NULL) return 0;
    if (context->popup_open) {
        visible = context->popup_count - context->popup_top;
        if (visible > context->popup_capacity) visible = context->popup_capacity;
        for (index = 0; index < visible; ++index) {
            void *label = (uint8_t *)context->popup + POPUP_LABEL_OFFSET +
                index * POPUP_LABEL_STRIDE;
            void *icon = (uint8_t *)context->popup + POPUP_ICON_OFFSET +
                index * POPUP_ICON_STRIDE;
            const void *expected = receiver == label ? state.ops.vtable_popup_label :
                (receiver == icon ? state.ops.vtable_popup_icon : NULL);
            /* GEN_Label/Icon are not LayoutableWidgetBase. The original hit
             * receiver, exact slot, live popup capacity and input mode jointly
             * guard visibility; do not call Layoutable accessors on them. */
            if (expected != NULL && read_ptr(receiver, 0) == expected &&
                read_ptr(receiver, 0x1c) == receiver && read_u8(receiver, 0x21) == 0) {
                *slot = index;
                return 1;
            }
        }
        return 0;
    }
    visible = context->item_count < ordinary_visible_rows(context) ?
        context->item_count : ordinary_visible_rows(context);
    for (index = 0; index < visible; ++index) {
        container = (uint8_t *)context->list +
            (context->categorized ? CATEGORIZED_ROW_OFFSET : TAB_ROW_OFFSET) +
            index * ROW_STRIDE;
        /* The observed dispatcher receiver is PAS_BtnPopup itself.  It is a
         * Layoutable row container, so its display state is valid to query.
         * Its embedded GEN_Button remains stock mode 2 and is never touched. */
        if (receiver == container &&
            read_ptr(container, 0) == state.ops.vtable_ordinary_row_container &&
            read_ptr(container, 0x1c) == container &&
            read_u8(container, 0x21) == 0 &&
            state.ops.get_display(container) == 1) {
            *slot = index;
            return 1;
        }
    }
    return 0;
}

/* Ownership is deliberately weaker than action eligibility.  It proves that
 * row is one of this exact owner/list's ordinary PAS_BtnPopup containers,
 * but does not consult list mode, popup/modal state, row display or grayout.
 * Once this succeeds the generic class bridge must claim the event, even when
 * the later action checks reject it, so stock cannot activate a background
 * ordinary row through a popup or modal state. */
static int owned_container_slot(void *owner, void *row, void **list_out,
                                uint32_t *slot_out) {
    void *widget, *list, *container;
    uint32_t family, index, widget_id, row_offset, row_count;
    int categorized;
    if (!pointer_is_target(owner) || !pointer_is_target(row) ||
        list_out == NULL || slot_out == NULL || owner != state.view ||
        read_ptr(owner, 0) != state.ops.vtable_setting) return 0;
    family = read_u32(owner, 0x130);
    if (family < 1 || family > 4) return 0;
    categorized = family >= 3;
    row_count = categorized ? CATEGORIZED_VISIBLE_ROWS : TAB_VISIBLE_ROWS;
    widget_id = categorized ? CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID;
    widget = state.ops.get_widget(owner, widget_id);
    list = categorized ? state.ops.cast_categorized(widget) :
                         state.ops.cast_tab(widget);
    if (!pointer_is_target(list) || list != widget ||
        read_ptr(list, 0x1c) != list ||
        read_ptr(list, 0) != (categorized ?
            state.ops.vtable_categorized_list : state.ops.vtable_tab_list))
        return 0;
    row_offset = categorized ? CATEGORIZED_ROW_OFFSET : TAB_ROW_OFFSET;
    for (index = 0; index < row_count; ++index) {
        container = (uint8_t *)list + row_offset + index * ROW_STRIDE;
        if (row == container &&
            read_ptr(container, 0) == state.ops.vtable_ordinary_row_container &&
            read_ptr(container, 0x1c) == container) {
            *list_out = list;
            *slot_out = index;
            return 1;
        }
    }
    return 0;
}

/* Weak popup ownership is independent of open/gray/caution state, so an
 * exact owned background instance is consumed even when action is blocked. */
static int owned_popup_slot(void *owner, void *receiver, uint32_t kind,
                            void **list_out, uint32_t *slot_out) {
    uint32_t family, index;
    void *widget, *list, *popup;
    const void *expected = kind == 1 ? state.ops.vtable_popup_label :
        (kind == 2 ? state.ops.vtable_popup_icon : NULL);
    if (!pointer_is_target(owner) || !pointer_is_target(receiver) ||
        owner != state.view || expected == NULL || list_out == NULL ||
        slot_out == NULL || read_ptr(owner, 0) != state.ops.vtable_setting)
        return 0;
    family = read_u32(owner, 0x130);
    if (family < 1 || family > 4) return 0;
    widget = state.ops.get_widget(owner, family >= 3 ?
        CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID);
    list = family >= 3 ? state.ops.cast_categorized(widget) : state.ops.cast_tab(widget);
    if (!pointer_is_target(list) || list != widget || read_ptr(list, 0x1c) != list ||
        read_ptr(list, 0) != (family >= 3 ? state.ops.vtable_categorized_list :
        state.ops.vtable_tab_list)) return 0;
    popup = (uint8_t *)list + (family >= 3 ? CATEGORIZED_POPUP_OFFSET : POPUP_OFFSET);
    for (index = 0; index < POPUP_VISIBLE_ROWS; ++index) {
        void *candidate = (uint8_t *)popup + (kind == 1 ? POPUP_LABEL_OFFSET :
            POPUP_ICON_OFFSET) + index * (kind == 1 ? POPUP_LABEL_STRIDE : POPUP_ICON_STRIDE);
        if (receiver == candidate && read_ptr(receiver, 0) == expected &&
            read_ptr(receiver, 0x1c) == receiver) {
            *list_out = list;
            *slot_out = index;
            return 1;
        }
    }
    return 0;
}

/* x/y are retained only for the screenshot core's slop calculation.  Native
 * hit dispatch supplied receiver; this resolver never performs another hit
 * test and never substitutes a parent list receiver. */
static int resolve_receiver(void *ui, uint32_t receiver_value, int32_t x,
                            int32_t y, tap_target *resolved) {
    menu_context context;
    uint32_t slot;
    void *receiver = (void *)(uintptr_t)receiver_value;
    (void)ui;
    (void)x;
    (void)y;
    if (resolved == NULL || !load_context(state.list, &context) ||
        !receiver_slot(&context, receiver, &slot)) return 0;
    return target_for_slot(&context, slot, receiver, resolved);
}

/* The swipe recognizer shares the row/popup receiver's one native capture.
 * It never steals a capture and it verifies ownership after every setter. */
static int swipe_set_capture(void *ui, uintptr_t receiver, uint32_t mouse,
                             int acquire) {
    void *system, *current;
    (void)ui;
    if (receiver == 0 || mouse >= 4) return 0;
    system = state.ops.widget_system();
    if (system == NULL) return 0;
    current = state.ops.get_mouse_capture(system, (unsigned char)mouse);
    if (acquire != 0) {
        if (current != NULL && current != (void *)receiver) return 0;
        if (current == NULL)
            state.ops.set_mouse_capture((void *)receiver, (unsigned char)mouse, 1);
        return state.ops.get_mouse_capture(system, (unsigned char)mouse) ==
            (void *)receiver;
    }
    if (current != (void *)receiver) return 0;
    state.ops.set_mouse_capture((void *)receiver, (unsigned char)mouse, 0);
    return state.ops.get_mouse_capture(system, (unsigned char)mouse) == NULL;
}

static int swipe_capture_owned(void *ui, uintptr_t receiver, uint32_t mouse) {
    void *system;
    (void)ui;
    if (receiver == 0 || mouse >= 4) return 0;
    system = state.ops.widget_system();
    return system != NULL && state.ops.get_mouse_capture(system,
        (unsigned char)mouse) == (void *)receiver;
}

static int swipe_resolve(void *ui, uintptr_t receiver, uint32_t mouse,
                         int32_t x, int32_t y, menu_swipe_context *out) {
    menu_context context;
    uint32_t slot;
    float point[2] = { (float)x, (float)y };
    (void)ui;
    (void)mouse;
    if (out == NULL || !load_context(state.list, &context) ||
        !receiver_slot(&context, (void *)receiver, &slot) ||
        state.ops.widget_is_hit == NULL ||
        !state.ops.widget_is_hit(context.list, point) ||
        (!context.popup_open && read_u8((void *)receiver, 0x21) != 0)) return 0;
    out->owner = (uintptr_t)context.view;
    out->revision = context.revision;
    out->scope = context.popup_open ? MENU_SWIPE_POPUP : MENU_SWIPE_ORDINARY;
    out->family = context.family;
    out->page_top = context.popup_open ? context.popup_top : 0;
    out->modal = menu_input_foreground() ? 0U : 1U;
    return 1;
}

static int swipe_navigate(void *ui, const menu_swipe_navigation *request) {
    menu_context before, after;
    (void)ui;
    if (request == NULL || !load_context(state.list, &before) ||
        request->owner != (uintptr_t)before.view ||
        request->revision != before.revision || request->family != before.family ||
        request->scope != (before.popup_open ? MENU_SWIPE_POPUP : MENU_SWIPE_ORDINARY) ||
        (before.popup_open && request->page_top != before.popup_top)) return 0;
    if (request->scope == MENU_SWIPE_POPUP) {
        if (request->axis != MENU_SWIPE_AXIS_VERTICAL) return 0;
        if (before.categorized) {
            if (request->direction == MENU_SWIPE_NEXT)
                state.ops.popup_categorized_next(before.view);
            else state.ops.popup_categorized_previous(before.view);
        } else if (request->direction == MENU_SWIPE_NEXT) {
            state.ops.popup_tab_next(before.view);
        } else state.ops.popup_tab_previous(before.view);
        if (!menu_input_foreground()) return 0;
        a7m3_menu_popup_refresh(before.view);
    } else if (request->scope == MENU_SWIPE_ORDINARY) {
        if (request->axis == MENU_SWIPE_AXIS_VERTICAL) {
            /* Swipe up is stock down; swipe down is stock up. Native Image61
             * proves nav8/action2/direction1 and nav7/action3/direction0. */
            if (request->direction == MENU_SWIPE_NEXT)
                state.ops.ordinary_down(before.view);
            else state.ops.ordinary_up(before.view);
        } else if (request->axis == MENU_SWIPE_AXIS_HORIZONTAL) {
            /* Exact original release-key wrappers: native Image61 proves
             * nav9/action4/direction3 and nava/action5/direction2. */
            if (request->direction == MENU_SWIPE_NEXT)
                state.ops.ordinary_right(before.view);
            else state.ops.ordinary_left(before.view);
        } else return 0;
    } else return 0;
    if (!load_context(state.list, &after) || after.view != before.view ||
        after.list != before.list || after.family != before.family ||
        (request->scope == MENU_SWIPE_POPUP ?
            after.menu_highlight == before.menu_highlight :
            (after.parent == before.parent &&
             after.selected == before.selected))) return 0;
    ++state.swipe_navigation_count;
    return 1;
}

/* The header adapter intentionally consumes only an exact PAS_MenuListTab
 * receiver.  It uses the live stock hit routine for the paired child
 * instances; it never interprets cached rectangles or writes header state. */
static int header_model_snapshot(const menu_context *context,
                                 a7_header_snapshot *out) {
    uint32_t count, category, page, revision, model_count, model_category, pages;
    void *category_node = NULL, *page_node = NULL;
    if (context->family != 1 || context->app_state != 1 || context->popup_open ||
        read_u8(context->view, 0x194) != 0) return 0;
    count = read_u32(context->list, 0x1c8);
    category = read_u32(context->list, 0x1d4);
    /* Stock caches a one-based selected SRNum; only the adapter uses an
     * array index. Never rewrite the stock cache to perform this conversion. */
    if (count == 0 || count > A7M3_HEADER_TABS ||
        category == 0 || category > count) return 0;
    /* Native Image60 proves view+140 stays UINT32_MAX across ordinary pages.
     * The original category model's selected SRNum is the page identity. */
    if (!count_selectable(context->root, &model_count) || model_count != count ||
        !selected_srnum(context->root, model_count, &model_category) ||
        model_category != category ||
        !child_by_srnum(context->root, category, &category_node) ||
        !count_selectable(category_node, &pages) ||
        !selected_srnum(category_node, pages, &page) ||
        !child_by_srnum(category_node, page, &page_node) ||
        page_node != context->parent) return 0;
    revision = context->revision;
    revision = hash_word(revision, count);
    revision = hash_word(revision, category);
    revision = hash_word(revision, page);
    *out = (a7_header_snapshot){
        .view = (uintptr_t)context->view, .list = (uintptr_t)context->list,
        .root = (uintptr_t)context->root, .parent = (uintptr_t)context->parent,
        .revision = revision == 0 ? 1 : revision, .category_count = count,
        .category = category - 1, .page = page,
        .modal = (uint32_t)(menu_input_foreground() == 0)
    };
    return out->modal == 0;
}

static int header_snapshot(void *ui, a7_header_snapshot *out) {
    menu_context context;
    (void)ui;
    return out != NULL && load_context(state.list, &context) &&
        header_model_snapshot(&context, out);
}

static int header_widget_active(void *ui, uintptr_t widget_value) {
    a7_header_snapshot snapshot;
    uintptr_t first, second, widget = widget_value;
    uint32_t index;
    (void)ui;
    if (!header_snapshot(NULL, &snapshot) || widget == 0 ||
        state.ops.widget_parent == NULL || state.ops.get_display == NULL ||
        state.ops.vtable_header_icon == NULL ||
        read_ptr((void *)widget, 0) != state.ops.vtable_header_icon ||
        read_ptr((void *)widget, 0x1c) != (void *)widget ||
        read_u8((void *)widget, 0x21) != 0 ||
        state.ops.widget_parent((void *)widget) !=
            (void *)(snapshot.list + 0x628)) return 0;
    for (index = 0; index < snapshot.category_count; ++index) {
        first = snapshot.list + A7M3_HEADER_ICON_A +
            index * A7M3_HEADER_STRIDE;
        second = snapshot.list + A7M3_HEADER_ICON_B +
            index * A7M3_HEADER_STRIDE;
        if (widget == first || widget == second) return 1;
    }
    return 0;
}

static int header_widget_is_hit(void *ui, uintptr_t widget, float x, float y) {
    float point[2] = { x, y };
    (void)ui;
    return state.ops.widget_is_hit != NULL &&
        state.ops.widget_is_hit((void *)widget, point) != 0;
}

static int header_position(void *ui, uint32_t mouse, float *x, float *y) {
    int32_t raw_x, raw_y;
    (void)ui;
    if (x == NULL || y == NULL || state.ops.mouse_position == NULL ||
        !state.ops.mouse_position(&state, mouse, &raw_x, &raw_y)) return 0;
    *x = (float)raw_x;
    *y = (float)raw_y;
    return 1;
}

static int header_navigate_once(void *ui, const a7_header_snapshot *before,
                                uint32_t target, a7_header_snapshot *after) {
    a7_header_snapshot current;
    uint32_t generation;
    (void)ui;
    if (before == NULL || after == NULL || target >= before->category_count ||
        !header_snapshot(NULL, &current) || current.revision != before->revision ||
        current.view != before->view || current.list != before->list ||
        current.root != before->root || current.parent != before->parent ||
        read_u8((void *)current.view, 0x194) != 0) return 0;
    generation = state.generation;
    if (target > current.category) state.ops.ordinary_right((void *)current.view);
    else state.ops.ordinary_left((void *)current.view);
    if (generation != state.generation || state.attached == 0 ||
        state.view != (void *)current.view || !header_snapshot(NULL, after)) return 0;
    return after->category != current.category || after->page != current.page;
}

static a7_header_ops make_header_ops(void) {
    return (a7_header_ops){
        .ui = &state, .snapshot = header_snapshot,
        .widget_active = header_widget_active, .widget_is_hit = header_widget_is_hit,
        .position = header_position, .capture = swipe_set_capture,
        .capture_owned = swipe_capture_owned, .navigate_once = header_navigate_once
    };
}

static int inspect_target(void *ui, const tap_target *requested,
                          tap_target *actual, uint32_t *selected_item,
                          int *has_selection, uint32_t *selected_slot) {
    menu_context context;
    tap_target current;
    uint32_t slot, srnum;
    void *receiver, *requested_item = NULL, *selected = NULL;
    (void)ui;
    if (requested == NULL || actual == NULL || selected_item == NULL ||
        has_selection == NULL || selected_slot == NULL ||
        !load_context(state.list, &context)) return 0;
    *has_selection = 0;
    *selected_item = 0;
    *selected_slot = UINT32_MAX;
    if (context.popup_open) {
        /* Popup slot is the stable absolute zero-based item index.  The
         * original widget/visible slot may move after a stock scroll. */
        if (requested->view != TAP_POPUP ||
            requested->owner != (uint32_t)(uintptr_t)context.view ||
            requested->revision != context.revision ||
            requested->slot >= context.popup_count ||
            !enabled_child(context.popup_node, requested->slot + 1,
                           &requested_item) ||
            requested->item != (uint32_t)(uintptr_t)requested_item) return 0;
        srnum = context.menu_highlight + 1;
        if (srnum <= context.popup_count &&
            child_by_srnum(context.popup_node, srnum, &selected)) {
            *has_selection = 1;
            *selected_item = (uint32_t)(uintptr_t)selected;
            *selected_slot = context.menu_highlight;
        }
        if (!*has_selection || *selected_slot != requested->slot) {
            receiver = (void *)(uintptr_t)requested->widget;
            if (!receiver_slot(&context, receiver, &slot) ||
                context.popup_top + slot != requested->slot) return 0;
        }
        *actual = *requested;
        return 1;
    }

    receiver = (void *)(uintptr_t)requested->widget;
    if (!receiver_slot(&context, receiver, &slot) ||
        !target_for_slot(&context, slot, receiver, &current)) return 0;
    *actual = current;
    if (context.selected <= context.item_count &&
               child_by_srnum(context.parent, context.selected, &selected)) {
        *has_selection = 1;
        *selected_item = (uint32_t)(uintptr_t)selected;
        *selected_slot = context.selected - 1;
    }
    return 1;
}

static int target_same(const tap_target *a, const tap_target *b) {
    return a->view == b->view && a->owner == b->owner &&
        a->widget == b->widget && a->item == b->item &&
        a->revision == b->revision && a->slot == b->slot;
}

static int select_target(void *ui, const tap_target *target) {
    menu_context context, fresh;
    tap_target actual;
    uint32_t selected_item, selected_slot, current, destination, expected, step;
    void *target_item = NULL;
    int has_selection;
    (void)ui;
    ++state.select_count;
    if (target == NULL ||
        !inspect_target(NULL, target, &actual, &selected_item,
                        &has_selection, &selected_slot) ||
        !target_same(&actual, target) ||
        !load_context(state.list, &context)) return 0;

    if (context.popup_open) {
        destination = target->slot;
        current = context.menu_highlight;
        if (destination >= context.popup_count ||
            (destination > current ? destination - current :
                                     current - destination) > 5 ||
            !enabled_child(context.popup_node, destination + 1, &target_item) ||
            target->item != (uint32_t)(uintptr_t)target_item) return 0;
        for (step = 0; current != destination && step < 5; ++step) {
            expected = destination > current ? current + 1 : current - 1;
            if (context.categorized) {
                if (destination > current)
                    state.ops.popup_categorized_next(context.view);
                else state.ops.popup_categorized_previous(context.view);
            } else {
                if (destination > current) state.ops.popup_tab_next(context.view);
                else state.ops.popup_tab_previous(context.view);
            }
            if (!menu_input_foreground()) return 0;
            a7m3_menu_popup_refresh(context.view);
            if (!load_context(state.list, &fresh) || !fresh.popup_open ||
                fresh.view != context.view || fresh.list != context.list ||
                fresh.root != context.root || fresh.parent != context.parent ||
                fresh.family != context.family ||
                fresh.popup_node != context.popup_node ||
                fresh.popup_count != context.popup_count ||
                fresh.revision != context.revision ||
                fresh.menu_highlight != expected ||
                !enabled_child(fresh.popup_node, destination + 1, &target_item) ||
                target->item != (uint32_t)(uintptr_t)target_item) return 0;
            current = fresh.menu_highlight;
        }
        if (current == destination) {
            ++state.select_ok_count;
            return 1;
        }
        return 0;
    }

    state.ops.node_select(context.parent, target->slot + 1);
    state.ops.node_selected(context.parent, &current);
    if (current != target->slot + 1 || !menu_input_foreground()) return 0;
    if (context.categorized) state.ops.refresh_categorized(context.list);
    else state.ops.refresh_tab(context.list);
    if (load_context(state.list, &fresh) && fresh.parent == context.parent) {
        ++state.select_ok_count;
        return 1;
    }
    return 0;
}

static int confirm_target(void *ui, const tap_target *target) {
    tap_target actual;
    uint32_t selected_item, selected_slot;
    int has_selection;
    void *event;
    (void)ui;
    ++state.commit_count;
    /* inspect_target performs the final live grayout check immediately before
     * the exactly-once activation allocation. */
    if (target == NULL ||
        !inspect_target(NULL, target, &actual, &selected_item,
                        &has_selection, &selected_slot) ||
        !target_same(&actual, target) || !has_selection ||
        selected_item != target->item || selected_slot != target->slot) {
        ++state.commit_reject_count;
        return 0;
    }
    event = state.ops.event_factory(ENTER_EVENT, 4);
    if (event == NULL) {
        ++state.commit_reject_count;
        return 0;
    }
    state.ops.event_push(event);
    ++state.commit_ok_count;
    return 1;
}

static void release_capture(void) {
    if (state.capture_owned && state.captured != NULL &&
        state.captured_mouse < 4)
        state.ops.set_mouse_capture(state.captured,
                                    (unsigned char)state.captured_mouse, 0);
    state.captured = NULL;
    state.captured_mouse = 0;
    state.capture_owned = 0;
}

static void reset_gesture(void) {
    if (state.header.active != 0) {
        a7_header_ops header_ops = make_header_ops();
        (void)a7_header_cancel(&state.header, &header_ops);
    }
    release_capture();
    tap_reset(&state.tap);
    if (state.swipe.active != 0) {
        (void)menu_swipe_cancel(&state.swipe, &(menu_swipe_ops){
            .ui = &state, .set_capture = swipe_set_capture,
            .capture_is_owned = swipe_capture_owned, .navigate = swipe_navigate
        });
        ++state.swipe_cancel_count;
    }
}

static void reset_gesture_observed(void) {
    void *system;
    if (state.capture_owned && state.captured != NULL &&
        state.captured_mouse < 4) {
        system = state.ops.widget_system();
        if (system == NULL || state.ops.get_mouse_capture(
                system, (unsigned char)state.captured_mouse) != state.captured)
            state.capture_owned = 0;
    }
    reset_gesture();
}

static int detach_active(void) {
    int on_ui_thread = state.ui_tid > 0 && current_tid() == state.ui_tid;
    int detach_ok = 1;
    state.pending = 0;
    state.attached = 0;
    ++state.generation;
    if (on_ui_thread) {
        /* Capture may have transferred since our last receiver callback. */
        reset_gesture_observed();
    } else {
        /* Never invoke UI ownership methods from a foreign thread.  A bridge
         * callback left behind by a rejected clear is inert after attached=0. */
        state.capture_owned = 0;
        state.captured = NULL;
        state.captured_mouse = 0;
        tap_reset(&state.tap);
        menu_swipe_reset(&state.swipe);
        detach_ok = 0;
    }
    state.view = NULL;
    state.list = NULL;
    state.ui_tid = 0;
    state.busy = 0;
    return detach_ok;
}

static void init_common(void) {
    state.menu_ops.ui = &state;
    state.menu_ops.inspect = inspect_target;
    state.menu_ops.select_item = select_target;
    state.menu_ops.confirm_current = confirm_target;
    menu_swipe_reset(&state.swipe);
    a7_header_reset(&state.header);
    state.generation = 1;
    __sync_synchronize();
    state.magic = RECEIVER_MAGIC;
}

static int prepare_state(void) {
    if (state.magic == RECEIVER_MAGIC) return 1;
#if defined(MENU_RECEIVER_HOST_TEST)
    return 0;
#else
    state.ops.entry = stock_setting_entry;
    state.ops.exit = stock_setting_exit;
    state.ops.get_widget = stock_get_widget;
    state.ops.cast_tab = stock_cast_tab;
    state.ops.cast_categorized = stock_cast_categorized;
    state.ops.get_display = stock_get_display;
    state.ops.caution_active = stock_caution_active;
    state.ops.feedback_caution_active = stock_feedback_caution_active;
    state.ops.node_count = stock_node_count;
    state.ops.node_child = stock_node_child;
    state.ops.node_selected = stock_node_selected;
    state.ops.node_select = stock_node_select;
    state.ops.node_grayout = stock_node_grayout;
    state.ops.refresh_tab = stock_refresh_tab;
    state.ops.refresh_categorized = stock_refresh_categorized;
    state.ops.popup_tab_previous = stock_popup_tab_previous;
    state.ops.popup_tab_next = stock_popup_tab_next;
    state.ops.popup_categorized_previous = stock_popup_categorized_previous;
    state.ops.popup_categorized_next = stock_popup_categorized_next;
    state.ops.ordinary_left = stock_ordinary_left;
    state.ops.ordinary_right = stock_ordinary_right;
    state.ops.ordinary_up = stock_ordinary_up;
    state.ops.ordinary_down = stock_ordinary_down;
    state.ops.widget_is_hit = stock_widget_is_hit;
    state.ops.widget_parent = stock_widget_parent;
    state.ops.widget_system = stock_widget_system;
    state.ops.get_mouse_capture = stock_get_mouse_capture;
    state.ops.set_mouse_capture = stock_set_mouse_capture;
    state.ops.event_factory = stock_event_factory;
    state.ops.event_push = stock_event_push;
    state.ops.mouse_position = receiver_mouse_position_local;
    state.ops.vtable_setting = &stock_vtable_setting;
    state.ops.vtable_tab_list = &stock_vtable_tab_list;
    state.ops.vtable_categorized_list = &stock_vtable_categorized_list;
    state.ops.vtable_ordinary_row_container =
        &stock_vtable_ordinary_row_container;
    state.ops.vtable_widget_node = &stock_vtable_widget_node;
    /* Exact 4.04 libObj address points: WidgetNode 0x121d200,
     * embedded GEN_Button 0x12201e0. Both share this pinned load base. */
    state.ops.vtable_row_button = (const void *)
        ((uintptr_t)&stock_vtable_widget_node + UINT32_C(0x2fe0));
    state.ops.vtable_popup_list = &stock_vtable_popup_list;
    state.ops.vtable_popup_label = &stock_vtable_popup_label;
    state.ops.vtable_popup_icon = &stock_vtable_popup_icon;
    state.ops.vtable_header_icon = &stock_vtable_header_icon;
    init_common();
    return 1;
#endif
}

static int validate_view(void *view, int32_t *tid_out) {
    uint32_t family;
    int32_t tid;
    if (!pointer_is_target(view) || tid_out == NULL ||
        read_ptr(view, 0) != state.ops.vtable_setting) return 0;
    family = read_u32(view, 0x130);
    if (family < 1 || family > 4) return 0;
    tid = current_tid();
    if (tid <= 0) return 0;
    *tid_out = tid;
    return 1;
}

static int view_list(void *view, void **list_out) {
    void *widget, *list;
    uint32_t family;
    if (!pointer_is_target(view) || list_out == NULL ||
        state.view != view ||
        current_tid() != state.ui_tid ||
        read_ptr(view, 0) != state.ops.vtable_setting)
        return 0;
    family = read_u32(view, 0x130);
    if (family < 1 || family > 4) return 0;
    widget = state.ops.get_widget(view,
        family >= 3 ? CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID);
    list = family >= 3 ? state.ops.cast_categorized(widget) :
                         state.ops.cast_tab(widget);
    if (!pointer_is_target(list) || list != widget || read_ptr(list, 0x1c) != list ||
        state.ops.get_display(list) != 1 ||
        read_ptr(list, 0) != (family >= 3 ?
            state.ops.vtable_categorized_list : state.ops.vtable_tab_list)) return 0;
    *list_out = list;
    return 1;
}

static int validate_ready(void *view,void **list_out) {
    return state.pending && !state.attached && view_list(view,list_out);
}

/* The owner can remain in app state 1 while an underlying menu layout is
 * rebuilt. Adopt a replacement only on a new native contact to that layout.
 * Reading its current widget and entire model does not consult the old list,
 * which no longer owns the contact and may already have been destroyed. */
static void resume_list(void *list,const void *event,void *header_icon) {
    if (!event || !state.attached || state.pending || state.busy || list==state.list ||
        state.header.active || state.tap.active || state.swipe.active || state.capture_owned ||
        menu_native_kind(event)!=5 || menu_native_button(event)!=0 ||
        menu_native_mouse(event)>=4) return;
    uint32_t generation=state.generation;
    menu_context context;
    if (!load_list_context(list,list,&context) || state.generation!=generation) return;
    if (header_icon) {
        if (context.family!=1 || context.popup_open || read_u8(context.view,0x194)!=0) return;
        uint32_t n=read_u32(list,0x1c8),i;
        if (!n || n>A7M3_HEADER_TABS) return;
        for (i=0;i<n;++i) {
            unsigned char *base=(unsigned char *)list+i*A7M3_HEADER_STRIDE;
            if (header_icon==base+A7M3_HEADER_ICON_A || header_icon==base+A7M3_HEADER_ICON_B) break;
        }
        if (i==n || read_ptr(header_icon,0)!=state.ops.vtable_header_icon ||
            read_ptr(header_icon,0x1c)!=header_icon || read_u8(header_icon,0x21)!=0 ||
            state.ops.widget_parent(header_icon)!=(unsigned char *)list+0x628) return;
    }
    if (state.generation!=generation) return;
    state.list=list;
    ++state.generation;
    __sync_synchronize();
}

static int activate_pending(void *owner, void *receiver) {
    menu_context context;
    void *list = NULL;
    uint32_t activation_generation, slot;
    if (state.pending == 0 || state.attached != 0 || owner != state.view ||
        !pointer_is_target(receiver) || current_tid() != state.ui_tid)
        return 0;
    activation_generation = state.generation;
    if (!validate_ready(owner, &list) ||
        state.generation != activation_generation || state.pending == 0 ||
        state.attached != 0 || state.view != owner) return 0;

    /* Publishing the exact list only for this bounded validation lets the
     * first real row/popup callback prove the fully constructed UI graph.
     * A premature callback leaves the registration pending for a later retry. */
    state.list = list;
    if (!load_context(list, &context) ||
        !receiver_slot(&context, receiver, &slot)) {
        if (state.generation == activation_generation &&
            state.pending != 0 && state.view == owner) state.list = NULL;
        return 0;
    }
    if (state.generation != activation_generation || state.pending == 0 ||
        state.attached != 0 || state.view != owner || state.list != list)
        return 0;
    state.pending = 0;
    state.attached = 1;
    ++state.generation;
    __sync_synchronize();
    return 1;
}

void a7m3_menu_receiver_setting_entry(void *view) {
    int32_t tid = 0;
    int lifecycle_ok = 1;
    uint32_t entry_generation;
    if (!prepare_state()) return;
    ++state.entry_count;
    ++state.generation;
    if (state.attached || state.pending || state.view != NULL) {
        lifecycle_ok = detach_active();
        if (!lifecycle_ok) ++state.receiver_reject_count;
    }
    entry_generation = state.generation;
    state.ops.entry(view);
    if (!lifecycle_ok || state.generation != entry_generation) return;
    if (!validate_view(view, &tid)) return;

    /* Entry can precede asynchronous list construction.  Publish only the
     * exact private view/UI-thread pending state; the first genuine row
     * container event validates the complete list graph before activation. */
    tap_reset(&state.tap);
    state.view = view;
    state.list = NULL;
    state.ui_tid = tid;
    state.pending = 1;
    state.attached = 0;
    ++state.generation;
    __sync_synchronize();
}

void a7m3_menu_receiver_setting_exit(void *view) {
    if (!prepare_state()) return;
    ++state.exit_count;
    ++state.generation;
    if (state.view == view &&
        (state.attached || state.pending || state.view != NULL)) {
        if (!detach_active()) ++state.receiver_reject_count;
    }
    /* The matching bridge is cleared and owned capture released first. */
    state.ops.exit(view);
}

int a7m3_menu_receiver_cancel_input(void *view) {
    if (!prepare_state() || view == NULL || view != state.view ||
        state.ui_tid <= 0 || current_tid() != state.ui_tid) return 0;
    category_cancel();
    reset_gesture_observed();
    return 1;
}

static int receiver_event(void *owner, void *receiver, const void *event,
                          uint32_t popup_kind) {
    uint32_t kind, mouse, was_active, handling_generation, swipe_generation;
    uint32_t exact_slot;
    menu_context claim_context;
    void *owned_list = NULL;
    void *system, *existing_capture;
    enum tap_result result;
    enum menu_swipe_result swipe_result = MENU_SWIPE_PASS;
    if (state.magic != RECEIVER_MAGIC ||
        (state.attached == 0 && state.pending == 0) || owner != state.view ||
        current_tid() != state.ui_tid || !pointer_is_target(receiver)) {
        ++state.receiver_reject_count;
        return 0;
    }
    if (!(popup_kind ? owned_popup_slot(owner, receiver, popup_kind, &owned_list, &exact_slot) :
        owned_container_slot(owner, receiver, &owned_list, &exact_slot))) {
        ++state.receiver_reject_count;
        return 0;
    }
    if (event == NULL) {
        ++state.receiver_reject_count;
        return 1;
    }
    kind = menu_native_kind(event);
    mouse = menu_native_mouse(event);
    if ((kind != 1 && kind != 2 && kind != 5 && kind != 6) || mouse >= 4) {
        ++state.receiver_reject_count;
        return 1;
    }
    if (state.busy) {
        /* A synchronous redispatch of the exact row is already owned by
         * this generation.  Suppress duplicate stock handling; never claim a
         * different row merely because one callback is in progress. */
        if (state.dispatch_receiver == receiver) return 1;
        ++state.receiver_reject_count;
        return 0;
    }
    /* A new press cannot continue a prior gesture.  Clear it before any
     * validation-failure return, so a stale disabled/modal path cannot hold
     * this receiver's capture into the next contact. */
    if (kind == 5 && state.swipe.active != 0) reset_gesture_observed();
    /* A separate foreground view need not change MENU family/appstate. This
     * exact background receiver must consume the event without acting. */
    if (!menu_input_foreground()) {
        category_cancel();
        reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }
    resume_list(owned_list,event,NULL);
    if (state.pending != 0 &&
        !activate_pending(owner, receiver)) {
        ++state.receiver_reject_count;
        return 1;
    }
    if (state.attached == 0 || state.pending != 0 || owner != state.view) {
        ++state.receiver_reject_count;
        return 1;
    }
    if (state.list != owned_list ||
        !load_context(state.list, &claim_context) ||
        claim_context.popup_open != (popup_kind != 0) ||
        !receiver_slot(&claim_context, receiver, &exact_slot)) {
        if (state.swipe.active != 0) reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }
    if (popup_kind == 0 && read_u8(receiver, 0x21) != 0) {
        if (state.swipe.active != 0) reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }
    if (!claim_context.popup_open && read_u32(state.list,
        claim_context.categorized ? 0x1c0 : 0x1c4) !=
        (claim_context.categorized ? claim_context.family - 2U :
         claim_context.family + 1U)) {
        if (state.swipe.active != 0) reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }
    ++state.receiver_event_count;
    if (kind == 5) ++state.mouse_down_count;
    else if (kind == 6) ++state.mouse_up_count;

    system = state.ops.widget_system();
    if (system == NULL) {
        if ((state.tap.active && state.tap.id == mouse) || state.swipe.active)
            reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }
    existing_capture = state.ops.get_mouse_capture(system, (unsigned char)mouse);
    if (state.tap.active) {
        if ((void *)(uintptr_t)state.tap.target.widget != receiver ||
            (state.captured != NULL && existing_capture != state.captured)) {
            /* Capture loss/transfer and receiver destruction are cancellation.
             * A foreign new capture is never cleared by this component. */
            if (existing_capture != state.captured) state.capture_owned = 0;
            reset_gesture();
            ++state.receiver_reject_count;
            return 1;
        }
    } else if (existing_capture != NULL && existing_capture != receiver) {
        if (state.swipe.active) reset_gesture_observed();
        ++state.receiver_reject_count;
        return 1;
    }

    /* Swipe acquires the one native capture first.  A normal tap then observes
     * the same receiver-owned capture without taking a second ownership. */
    if (state.ops.mouse_position != NULL) {
        menu_swipe_native_ops swipe_ops = {
            .gesture = { .ui = &state, .set_capture = swipe_set_capture,
                .capture_is_owned = swipe_capture_owned, .navigate = swipe_navigate },
            .position = state.ops.mouse_position,
            .resolve = swipe_resolve
        };
        swipe_generation = state.generation;
        swipe_result = menu_swipe_native_event_404(&state.swipe, &swipe_ops,
            (uintptr_t)receiver, event, 12, 0);
        if (state.generation != swipe_generation || state.view != owner ||
            state.attached == 0) return 1;
        if (menu_swipe_blocks_tap(swipe_result)) {
            /* A drag may follow a tentative row tap.  Drop only tap state;
             * menu_swipe owns/released the exact capture itself. */
            tap_reset(&state.tap);
            state.captured = NULL;
            state.captured_mouse = 0;
            state.capture_owned = 0;
            return 1;
        }
        /* DOWN capture was acquired by swipe.  Do not use the pre-swipe
         * snapshot below to make tap claim it a second time. */
        existing_capture = state.ops.get_mouse_capture(system, (unsigned char)mouse);
    }

    was_active = state.tap.active;
    handling_generation = state.generation;
    state.busy = 1;
    state.dispatch_receiver = receiver;
    result = menu_widget_event_404(&state.tap, &state.menu_ops,
                                   resolve_receiver,
                                   (uint32_t)(uintptr_t)receiver,
                                   event, 12, 0, TAP_SLOP);
    state.busy = 0;
    state.dispatch_receiver = NULL;
    /* Enter may synchronously exit this view or enter a replacement.  Its
     * lifecycle owns the old capture.  Never release or overwrite state that
     * belongs to the new generation while unwinding the old receiver call. */
    if (state.generation != handling_generation || state.view != owner ||
        state.attached == 0) return 1;
    state.last_tap_result = (uint32_t)result;
    if (!was_active && state.tap.active && result == TAP_TRACKING) {
        state.captured = receiver;
        state.captured_mouse = mouse;
        state.capture_owned = 0;
        if (existing_capture == NULL) {
            state.ops.set_mouse_capture(receiver, (unsigned char)mouse, 1);
            if (state.ops.get_mouse_capture(system, (unsigned char)mouse) != receiver) {
                tap_reset(&state.tap);
                state.captured = NULL;
                state.captured_mouse = 0;
                state.last_tap_result = TAP_PASS;
                ++state.receiver_reject_count;
            } else {
                state.capture_owned = 1;
            }
        }
    }
    if (was_active && !state.tap.active) {
        if (state.swipe.active != 0) {
            /* Tap crossed its smaller slop first.  Its bookkeeping becomes
             * inert, while the shared capture remains owned by swipe until
             * it reaches 48px, cancels, or receives UP. */
            state.captured = NULL;
            state.captured_mouse = 0;
            state.capture_owned = 0;
        } else {
            reset_gesture_observed();
        }
    }
    return 1;
}

static void forward_stock_container_event(void *row, const void *event) {
#if defined(MENU_RECEIVER_HOST_TEST)
    state.ops.stock_container_event(row, event);
#else
    stock_widgetbase_on_mouse(row, event);
#endif
}

void a7m3_menu_receiver_container_event(void *row, const void *event) {
    if (!prepare_state() || receiver_event(state.view, row, event, 0) != 1)
        forward_stock_container_event(row, event);
}

static int pending_header_context(void *view, void *list, uint32_t generation,
                                  menu_context *context) {
    void *ready = NULL;
    return view && list && state.view == view && state.generation == generation &&
        validate_ready(view, &ready) && ready == list &&
        load_list_context(ready, ready, context) && context->view == view &&
        context->family == 1 && !context->popup_open &&
        state.generation == generation && state.view == view;
}

static int publish_header_activation(void *view, void *list, uint32_t generation) {
    if (!state.pending || state.attached || state.list || state.view != view ||
        state.generation != generation || current_tid() != state.ui_tid) return 0;
    state.list = list;
    state.pending = 0;
    state.attached = 1;
    ++state.generation;
    __sync_synchronize();
    return 1;
}

static int activate_pending_header(void *list) {
    menu_context context;
    void *view = state.view;
    uint32_t generation = state.generation;
    return pending_header_context(view, list, generation, &context) &&
        publish_header_activation(view, list, generation);
}

static void *refresh_idle_system(void) {
    if (!menu_input_foreground() || state.busy ||
        state.capture_owned || state.header.active || state.tap.active ||
        state.swipe.active) return NULL;
    void *system = state.ops.widget_system();
    if (!system) return NULL;
    for (unsigned char mouse = 0; mouse < 4; ++mouse)
        if (state.ops.get_mouse_capture(system, mouse)) return NULL;
    return system;
}

typedef struct {
    a7_header_snapshot header;
    float bounds[TAB_VISIBLE_ROWS][4];
    uint32_t count;
} refreshed_tab;

static int refreshed_tab_snapshot(void *view, void *list, uint32_t generation,
                                  refreshed_tab *snapshot) {
    menu_context context;
    if (!pending_header_context(view, list, generation, &context) ||
        !header_model_snapshot(&context, &snapshot->header) ||
        read_u8(list, 0x21) != 0) return 0;
    unsigned char *group = (unsigned char *)list + 0x82a0;
    if (read_u8(group, 0x21) != 0 || state.ops.widget_parent(group) != list)
        return 0;
    uint32_t count = context.item_count;
    if (count > TAB_VISIBLE_ROWS) count = TAB_VISIBLE_ROWS;
    snapshot->count = count;
    float previous_bottom = 0.0f;
    for (uint32_t i = 0; i < count; ++i) {
        unsigned char *row = (unsigned char *)list + TAB_ROW_OFFSET + i * ROW_STRIDE;
        unsigned char *button = row + 0x1c8;
        uint32_t slot = 0;
        if (!receiver_slot(&context, row, &slot) || slot != i ||
            state.ops.widget_parent(row) != group ||
            state.ops.widget_parent(button) != row ||
            read_u8(button, 0x21) != 2) return 0;
        const volatile float *bounds = (const volatile float *)(button + 0x90);
        float left = bounds[0], top = bounds[1], width = bounds[2], height = bounds[3];
        if (!(left >= 0.0f && top >= previous_bottom && width > 0.0f &&
              height > 0.0f && left + width <= 640.0f && top + height <= 480.0f))
            return 0;
        float point[2] = {left + width / 2.0f, top + height / 2.0f};
        if (!state.ops.widget_is_hit(list, point)) return 0;
        snapshot->bounds[i][0] = left;
        snapshot->bounds[i][1] = top;
        snapshot->bounds[i][2] = width;
        snapshot->bounds[i][3] = height;
        previous_bottom = top + height;
    }
    return 1;
}

int menu_receiver_activate_after_refresh(void *view, void *list, uint32_t family,
                                         uint32_t generation) {
    if (family != 1 || !state.pending || state.attached || state.list ||
        state.view != view || state.generation != generation ||
        current_tid() != state.ui_tid) return 0;
    void *system = refresh_idle_system();
    refreshed_tab before, after;
    if (!system || !refreshed_tab_snapshot(view, list, generation, &before) ||
        !refreshed_tab_snapshot(view, list, generation, &after) ||
        before.header.revision != after.header.revision ||
        before.header.root != after.header.root ||
        before.header.parent != after.header.parent ||
        before.header.category != after.header.category ||
        before.header.page != after.header.page || before.count != after.count ||
        refresh_idle_system() != system) return 0;
    for (uint32_t i = 0; i < before.count; ++i)
        for (uint32_t edge = 0; edge < 4; ++edge)
            if (before.bounds[i][edge] != after.bounds[i][edge]) return 0;
    return publish_header_activation(view, list, generation);
}

/* The held header icon can lose its current-context checks before its UP
 * arrives. Match the stored receiver and lane before touching that capture. */
static int blocked_header_contact(void *receiver, uint32_t kind, uint32_t mouse) {
    if (!state.header.active || state.header.receiver != (uintptr_t)receiver ||
        state.header.touch != mouse || mouse >= 4 ||
        (kind != A7_HEADER_LEAVE && kind != A7_HEADER_MOVE &&
         kind != A7_HEADER_DOWN && kind != A7_HEADER_UP)) return 0;
    if (state.busy) return 1;
    a7_header_ops ops = make_header_ops();
    (void)a7_header_cancel(&state.header, &ops);
    return 1;
}

/* This is deliberately a separate class-receiver contract.  It has no
 * runtime vtable write: the parent builder may route the PAS_MenuListTab
 * slot only after its relocation/fallback arrangement is independently
 * verified. */
static int header_event_claim(void *list, void *input_receiver, const void *event) {
    uint32_t kind, mouse, generation;
    int was_active;
    enum a7_header_result result;
    a7_header_ops ops;
    if (!prepare_state() || list == NULL || input_receiver == NULL || event == NULL ||
        current_tid() != state.ui_tid || state.view == NULL ||
        read_ptr(list, 0) != state.ops.vtable_tab_list ||
        read_ptr(list, 0x1c) != list) return 0;
    kind = menu_native_kind(event);
    mouse = menu_native_mouse(event);
    if ((kind != A7_HEADER_LEAVE && kind != A7_HEADER_MOVE &&
         kind != A7_HEADER_DOWN && kind != A7_HEADER_UP) || mouse >= 4)
        return 0;
    if (!menu_input_foreground()) return blocked_header_contact(input_receiver, kind, mouse);
    resume_list(list,event,input_receiver==list?NULL:input_receiver);
    if (state.pending != 0 && !activate_pending_header(list)) return 0;
    if (state.attached == 0 || state.list != list || state.busy != 0) return 0;
    was_active = state.header.active != 0;
    /* The list bridge and row receiver share one capture.  A new header
     * press first cancels only our prior row gesture; a foreign capture is
     * never stolen and leaves this event for stock. */
    if (kind == A7_HEADER_DOWN && (state.tap.active || state.swipe.active))
        reset_gesture_observed();
    if (!was_active && kind != A7_HEADER_DOWN) return 0;
    generation = state.generation;
    ops = make_header_ops();
    result = a7_header_event_404(&state.header, &ops, (uintptr_t)input_receiver,
                                  kind, mouse);
    if (state.generation != generation || state.view == NULL ||
        state.list != list || state.attached == 0) return was_active ? 1 : 0;
    if (result == A7_HEADER_TRACKING || result == A7_HEADER_HANDLED ||
        (was_active && result == A7_HEADER_CANCELLED)) return 1;
    return 0;
}

int a7m3_menu_receiver_list_header_claim(void *list, const void *event) {
    return header_event_claim(list, list, event);
}

void a7m3_menu_receiver_list_header_event(void *list, const void *event) {
    if (a7m3_menu_receiver_list_header_claim(list, event) != 1)
        forward_stock_container_event(list, event);
}

int a7m3_menu_receiver_header_icon_claim(void *receiver, const void *event) {
    void *list = NULL;
    /* Native hit testing selects the mode-0 GEN_Icon itself, not necessarily
     * its list ancestor.  The generic icon bridge calls us only after popup
     * ownership rejected.  We prove this is a current header child, then run
     * the same gesture while keeping capture on the actual native hit icon.
     * Capturing its ancestor makes stock send LEAVE to the hit icon and
     * cancels the contact before its UP can be delivered. */
    if (!prepare_state() || receiver == NULL || event == NULL ||
        state.view == NULL || current_tid() != state.ui_tid) return 0;
    if (!menu_input_foreground())
        return blocked_header_contact(receiver, menu_native_kind(event), menu_native_mouse(event));
    if (state.attached && menu_native_kind(event)==5 && view_list(state.view,&list))
        resume_list(list,event,receiver);
    if (state.pending != 0) {
        if (!validate_ready(state.view, &list) ||
            !activate_pending_header(list)) return 0;
    }
    if (state.attached == 0 || state.list == NULL ||
        !header_widget_active(NULL, (uintptr_t)receiver)) return 0;
    return header_event_claim(state.list, receiver, event);
}

int a7m3_menu_receiver_popup_claim(void *receiver, const void *event,
                                   uint32_t receiver_kind) {
    if (receiver_kind < 1 || receiver_kind > 2 || !prepare_state()) return 0;
    return receiver_event(state.view, receiver, event, receiver_kind);
}

int a7m3_menu_receiver_get_status(a7m3_menu_receiver_status *out,
                                  size_t out_size) {
    if (out == NULL || out_size < sizeof(*out)) return 0;
    out->version = A7M3_MENU_RECEIVER_STATUS_VERSION;
    out->bytes = (uint32_t)sizeof(*out);
    out->initialized = state.magic == RECEIVER_MAGIC;
    out->active = state.attached;
    out->generation = state.generation;
    out->ui_tid = state.ui_tid;
    out->view = (uintptr_t)state.view;
    out->list = (uintptr_t)state.list;
    out->captured = state.swipe.active && state.swipe.captured ?
        state.swipe.capture_owner : (uintptr_t)state.captured;
    out->deployable = A7M3_MENU_RECEIVER_DEPLOYABLE;
    out->ordinary_enabled = 1;
    out->popup_selection_native_equivalent = 0;
    out->popup_current_selection_only = 0;
    out->entry_count = state.entry_count;
    out->exit_count = state.exit_count;
    out->receiver_event_count = state.receiver_event_count;
    out->receiver_reject_count = state.receiver_reject_count;
    out->mouse_down_count = state.mouse_down_count;
    out->mouse_up_count = state.mouse_up_count;
    out->select_count = state.select_count;
    out->select_ok_count = state.select_ok_count;
    out->commit_count = state.commit_count;
    out->commit_ok_count = state.commit_ok_count;
    out->commit_reject_count = state.commit_reject_count;
    out->last_tap_result = state.last_tap_result;
    return 1;
}

static int return_foreground_base(void *view, void *list) {
    void *current = NULL;
    void *system;
    if (state.magic != RECEIVER_MAGIC || !state.attached || state.pending ||
        !view || !list || state.view != view || state.list != list ||
        current_tid() != state.ui_tid || !menu_input_foreground() ||
        state.busy || state.capture_owned ||
        state.captured || state.header.active || state.tap.active ||
        state.swipe.active || !view_list(view, &current) || current != list)
        return 0;
    system = state.ops.widget_system();
    if (!system) return 0;
    for (unsigned mouse = 0; mouse < 4; ++mouse)
        if (state.ops.get_mouse_capture(system, (unsigned char)mouse)) return 0;
    return 1;
}

static int return_pending_foreground_base(void *view, void *list) {
    void *current = NULL;
    void *system;
    if (state.magic != RECEIVER_MAGIC || !state.pending || state.attached ||
        state.list || !view || !list || state.view != view ||
        current_tid() != state.ui_tid || !menu_input_foreground() ||
        state.busy || state.capture_owned || state.captured ||
        state.header.active || state.tap.active || state.swipe.active ||
        !view_list(view,&current) || current != list) return 0;
    system = state.ops.widget_system();
    if (!system) return 0;
    for (unsigned mouse=0;mouse<4;++mouse)
        if (state.ops.get_mouse_capture(system,(unsigned char)mouse)) return 0;
    return 1;
}

int menu_receiver_return_foreground(void *view, void *list) {
    menu_context context;
    return return_foreground_base(view,list) &&
        load_list_context(list,list,&context) && !context.popup_open;
}

int menu_receiver_popup_prepress_eligible(void *view, void *list,
    uint32_t generation, int32_t x, int32_t y,
    void **popup_out, void **model_out) {
    menu_context context;
    void *item=NULL;
    uint32_t visible, matched=0;
    float fx=(float)x,fy=(float)y;
    if (!popup_out || !model_out || x<0 || x>=640 || y<0 || y>=480 ||
        !return_foreground_base(view,list) || state.generation!=generation ||
        !load_context(list,&context) || context.view!=view ||
        !context.popup_open || context.popup_node==NULL ||
        context.popup_capacity==0 || context.popup_capacity>POPUP_VISIBLE_ROWS)
        return 0;
    visible=context.popup_count-context.popup_top;
    if (visible>context.popup_capacity) visible=context.popup_capacity;
    if (visible==0 || visible>POPUP_VISIBLE_ROWS)return 0;
    for (uint32_t i=0;i<visible;i++) {
        void *label=(unsigned char *)context.popup+POPUP_LABEL_OFFSET+
            (size_t)i*POPUP_LABEL_STRIDE;
        const volatile float *b=(const volatile float *)
            ((unsigned char *)label+0x90);
        float left=b[0],top=b[1],width=b[2],height=b[3];
        uint32_t mode=read_u8(label,0x21);
        if (read_ptr(label,0)!=state.ops.vtable_popup_label ||
            read_ptr(label,0x1c)!=label ||
            state.ops.widget_parent(label)!=(unsigned char *)context.popup+0x4f4 ||
            (mode!=0 && mode!=2) ||
            !(left>=0.0f && top>=0.0f && width>0.0f && height>0.0f &&
              left+width<=640.0f && top+height<=480.0f))return 0;
        if (fx>=left && fx<left+width && fy>=top && fy<top+height) {
            if (!enabled_child(context.popup_node,context.popup_top+i+1,&item))
                return 0;
            ++matched;
        }
    }
    if (matched!=1)return 0;
    *popup_out=context.popup;
    *model_out=context.popup_node;
    return 1;
}

/* The diagnostic PC close saw family 2 before returning to family 1.
 * Validate that exact transient identity and its live selection model. */
int menu_receiver_return_close_model(void *view, void *list, void *popup,
                                     uint32_t generation,
                                     a7m3_menu_return_model *model) {
    void *root, *first, *second, *item;
    uint32_t count, selected;
    if (!return_foreground_base(view,list) || !popup ||
        state.generation != generation ||
        popup != (unsigned char *)list + POPUP_OFFSET ||
        read_u32(view,0x130) != 2u || read_u32(view,4) != 1u ||
        read_u32(list,0x1c4) != 3u) return 0;
    if (read_u8(popup,POPUP_STATE_OFFSET+0x0eu) != 0u) return 0;
    root = read_ptr(list,TAB_ROOT_OFFSET);
    if (!root || root != read_ptr(view,0x184) ||
        !count_selectable(root,&count) ||
        !selected_srnum(root,count,&selected) ||
        !child_by_srnum(root,selected,&first) ||
        !count_selectable(first,&count) ||
        !selected_srnum(first,count,&selected) ||
        !child_by_srnum(first,selected,&second) ||
        !count_selectable(second,&count) ||
        !selected_srnum(second,count,&selected) ||
        !child_by_srnum(second,selected,&item) || !item) return 0;
    if (model) *model=(a7m3_menu_return_model){
        (uintptr_t)root,(uintptr_t)second,(uintptr_t)item,selected
    };
    return 1;
}

int menu_receiver_return_close_foreground(void *view, void *list, void *popup,
                                          uint32_t generation) {
    return menu_receiver_return_close_model(view,list,popup,generation,NULL);
}

/* The stock layout continuation runs after the popup-close wrapper.  Its
 * mode-2 group is eligible for one later repair only when the same selected
 * model, ordinary MENU, live row geometry and non-gray target still exist. */
int menu_receiver_return_stable_row(void *view, void *list,
                                    uint32_t generation, int32_t x, int32_t y,
                                    a7m3_menu_return_model *model) {
    menu_context context;
    void *item=NULL;
    uint32_t visible;
    uint32_t hit=UINT32_MAX;
    float fx=(float)x, fy=(float)y;
    if (!model || x<0 || x>=640 || y<0 || y>=480 ||
        !return_foreground_base(view,list) || state.generation!=generation ||
        !load_list_context(list,list,&context) || context.view!=view ||
        context.family!=1u || context.app_state!=1u || context.popup_open ||
        !child_by_srnum(context.parent,context.selected,&item)) return -1;
    *model=(a7m3_menu_return_model){
        (uintptr_t)context.root,(uintptr_t)context.parent,
        (uintptr_t)item,context.selected
    };
    visible=context.item_count<TAB_VISIBLE_ROWS?context.item_count:TAB_VISIBLE_ROWS;
    for (uint32_t i=0;i<visible;i++) {
        void *row=(unsigned char *)list+TAB_ROW_OFFSET+(size_t)i*ROW_STRIDE;
        const volatile float *bounds=(const volatile float *)
            ((unsigned char *)row+0x1c8u+0x90u);
        float left=bounds[0],top=bounds[1],width=bounds[2],height=bounds[3];
        if (!(left>=0.0f && top>=0.0f && width>0.0f && height>0.0f &&
              left+width<=640.0f && top+height<=480.0f)) return -1;
        if (fx<left || fx>=left+width || fy<top || fy>=top+height) continue;
        if (hit!=UINT32_MAX) return -1;
        hit=i;
    }
    if (hit==UINT32_MAX) return 0;
    void *row=(unsigned char *)list+TAB_ROW_OFFSET+(size_t)hit*ROW_STRIDE;
    uint32_t slot=UINT32_MAX;
    tap_target target;
    if (!receiver_slot(&context,row,&slot) || slot!=hit) return -1;
    return target_for_slot(&context,hit,row,&target) ? 1 : 0;
}

#include "categorized_pointer.inc"

typedef struct {
    void *item;
    int restriction;
    uint32_t state, bounds[4], outsets[2];
} categorized_press_row;

typedef struct {
    void *root, *parent;
    uint32_t revision, selected, count, hit, group_flags, default_mode;
    categorized_press_row rows[CATEGORIZED_VISIBLE_ROWS];
} categorized_press_snapshot;

static int categorized_press_read(void *view, void *list, uint32_t generation,
    const float point[2], int pending, int normalized,
    categorized_press_snapshot *sample) {
    menu_context context;
    if (!state.ops.vtable_widget_node || !state.ops.vtable_row_button ||
        !state.ops.vtable_popup_list || !state.ops.widget_parent ||
        !state.ops.widget_is_hit || category_contact.active ||
        !(pending ? return_pending_foreground_base(view,list) :
                    return_foreground_base(view,list)) || state.generation!=generation ||
        read_u32(view,0x130u)!=3u || read_u32(view,4u)!=5u ||
        read_u8(list,0x21u)!=0u || !load_list_context(list,list,&context) ||
        context.view!=view || context.family!=3u || context.popup_open ||
        context.item_count>CATEGORIZED_VISIBLE_ROWS) return 0;
    unsigned char *group=(unsigned char *)list+CATEGORIZED_GROUP_OFFSET;
    unsigned char *popup_group=(unsigned char *)list+0xb968u;
    if (read_ptr(group,0)!=state.ops.vtable_widget_node ||
        read_ptr(group,0x1cu)!=group || state.ops.widget_parent(group)!=list ||
        read_u8(group,0x21u)!=(normalized ? 0u : 2u) ||
        read_ptr(popup_group,0)!=state.ops.vtable_widget_node ||
        read_ptr(popup_group,0x1cu)!=popup_group ||
        state.ops.widget_parent(popup_group)!=list ||
        read_ptr(context.popup,0)!=state.ops.vtable_popup_list ||
        read_ptr(context.popup,0x1cu)!=context.popup ||
        state.ops.widget_parent(context.popup)!=popup_group) return 0;
    sample->root=context.root;
    sample->parent=context.parent;
    sample->revision=context.revision;
    sample->selected=context.selected;
    sample->count=context.item_count;
    sample->group_flags=read_u8(group,0x20u);
    sample->default_mode=read_u32(list,0x180u);
    if (sample->default_mode!=0u && sample->default_mode!=2u) return 0;
    if (normalized && sample->default_mode!=0u) return 0;
    sample->hit=UINT32_MAX;
    for (uint32_t i=0;i<sample->count;++i) {
        categorized_press_row *entry=&sample->rows[i];
        unsigned char *row=(unsigned char *)list+CATEGORIZED_ROW_OFFSET+(size_t)i*ROW_STRIDE;
        unsigned char *button=row+0x1c8u;
        if (read_ptr(row,0)!=state.ops.vtable_ordinary_row_container ||
            read_ptr(row,0x1cu)!=row || state.ops.widget_parent(row)!=group ||
            read_ptr(button,0)!=state.ops.vtable_row_button ||
            read_ptr(button,0x1cu)!=button || state.ops.widget_parent(button)!=row ||
            !child_by_srnum(context.parent,i+1u,&entry->item)) return 0;
        for (uint32_t j=0;j<i;++j)
            if (entry->item==sample->rows[j].item) return 0;
        unsigned char gray=1;
        entry->restriction=state.ops.node_grayout(entry->item,&gray);
        uint32_t row_mode=read_u8(row,0x21u),button_mode=read_u8(button,0x21u);
        int display=state.ops.get_display(row);
        if ((row_mode!=0u && row_mode!=2u && row_mode!=3u) ||
            (display!=0 && display!=1) || gray>1u) return 0;
        entry->state=row_mode|(button_mode<<8)|((uint32_t)display<<16)|((uint32_t)gray<<24);
        if (row_mode==3u || !display) continue;
        int local_hit=state.ops.widget_is_hit(row,point)!=0;
        const volatile float *rect=(const volatile float *)(row+0x90u);
        float left=rect[0],top=rect[1],width=rect[2],height=rect[3];
        if (!(left>=0.0f && top>=0.0f && width>0.0f && height>0.0f &&
              left+width<=640.0f && top+height<=480.0f)) return 0;
        for (unsigned edge=0;edge<4;++edge) {
            entry->bounds[edge]=read_u32(row,0x90u+4u*edge);
            if (entry->bounds[edge]!=read_u32(button,0x90u+4u*edge)) return 0;
        }
        for (unsigned word=0;word<2;++word)
            entry->outsets[word]=read_u32(row,0x130u+4u*word);
        int in_bounds=point[0]>=left && point[0]<left+width && point[1]>=top && point[1]<top+height;
        if (!local_hit && !in_bounds) continue;
        if (!local_hit || !in_bounds || sample->hit!=UINT32_MAX ||
            row_mode!=0u || button_mode!=2u || gray || entry->restriction!=0) return 0;
        sample->hit=i;
    }
    return sample->hit!=UINT32_MAX && state.generation==generation &&
        !category_contact.active &&
        (pending ? return_pending_foreground_base(view,list) :
                   return_foreground_base(view,list)) &&
        read_u32(view,0x130u)==3u && read_u32(view,4u)==5u &&
        read_u8(list,0x21u)==0u && read_u32(list,0x1c0u)==1u &&
        read_u8(group,0x21u)==(normalized ? 0u : 2u) &&
        read_u32(list,0x180u)==sample->default_mode &&
        read_ptr(list,CATEGORIZED_ROOT_OFFSET)==context.root && read_ptr(view,0x188u)==context.root &&
        read_u8(context.popup,POPUP_STATE_OFFSET+0x0eu)==0u;
}

static uint32_t categorized_press_fingerprint(const categorized_press_snapshot *s) {
    uint32_t hash=UINT32_C(2166136261);
    hash=hash_word(hash,(uint32_t)(uintptr_t)s->root);
    hash=hash_word(hash,(uint32_t)(uintptr_t)s->parent);
    hash=hash_word(hash,s->revision);
    hash=hash_word(hash,s->selected);
    hash=hash_word(hash,s->count);
    hash=hash_word(hash,s->hit);
    hash=hash_word(hash,s->group_flags);
    for (uint32_t i=0;i<s->count;++i) {
        const categorized_press_row *row=&s->rows[i];
        hash=hash_word(hash,(uint32_t)(uintptr_t)row->item);
        hash=hash_word(hash,(uint32_t)row->restriction);
        hash=hash_word(hash,row->state);
        for (unsigned edge=0;edge<4;++edge) hash=hash_word(hash,row->bounds[edge]);
        for (unsigned edge=0;edge<2;++edge) hash=hash_word(hash,row->outsets[edge]);
    }
    return hash;
}

static int categorized_prepress_read_twice(void *view, void *list,
    uint32_t generation, int32_t x, int32_t y, int pending,
    a7m3_menu_categorized_pending *accepted) {
    const float point[2]={(float)x,(float)y};
    categorized_press_snapshot first={0},current={0};
    if (x<0 || x>=640 || y<0 || y>=480 ||
        !categorized_press_read(view,list,generation,point,pending,0,&first) ||
        !categorized_press_read(view,list,generation,point,pending,0,&current) ||
        first.root!=current.root || first.parent!=current.parent ||
        first.revision!=current.revision || first.selected!=current.selected ||
        first.count!=current.count || first.hit!=current.hit ||
        first.group_flags!=current.group_flags || first.default_mode!=current.default_mode) return 0;
    for (uint32_t i=0;i<first.count;++i) {
        const categorized_press_row *a=&first.rows[i],*b=&current.rows[i];
        if (a->item!=b->item || a->restriction!=b->restriction || a->state!=b->state) return 0;
        for (unsigned edge=0;edge<4;++edge)
            if (a->bounds[edge]!=b->bounds[edge]) return 0;
        for (unsigned word=0;word<2;++word)
            if (a->outsets[word]!=b->outsets[word]) return 0;
    }
    if (accepted) *accepted=(a7m3_menu_categorized_pending){
        view,list,current.root,current.parent,generation,
        current.revision,current.selected,current.count,
        categorized_press_fingerprint(&current),x,y
    };
    return 1;
}

int menu_receiver_categorized_prepress_eligible(void *view, void *list,
    uint32_t generation, int32_t x, int32_t y) {
    return categorized_prepress_read_twice(view,list,generation,x,y,0,NULL);
}

int menu_receiver_categorized_pending_eligible(void *view,
    uint32_t generation, int32_t x, int32_t y,
    a7m3_menu_categorized_pending *receipt) {
    void *list=NULL;
    if (!receipt || !view || !validate_ready(view,&list) || !list ||
        !return_pending_foreground_base(view,list) || state.generation!=generation ||
        !categorized_prepress_read_twice(view,list,generation,x,y,1,receipt))
        return 0;
    return 1;
}

int menu_receiver_categorized_pending_publish(
    const a7m3_menu_categorized_pending *receipt) {
    void *view, *list;
    uint32_t generation;
    menu_context context;
    categorized_press_snapshot post={0};
    float point[2];
    unsigned char *group;
    if (!receipt || !receipt->view || !receipt->list) return 0;
    view=receipt->view;
    list=receipt->list;
    generation=receipt->generation;
    point[0]=(float)receipt->x;
    point[1]=(float)receipt->y;
    group=(unsigned char *)list+CATEGORIZED_GROUP_OFFSET;
    /* The normalizer uses original setters. Publish only after the same
     * pending owner, model and list remain and the exact group is now live. */
    if (!return_pending_foreground_base(view,list) ||
        !categorized_press_read(view,list,generation,point,1,1,&post) ||
        categorized_press_fingerprint(&post)!=receipt->fingerprint ||
        !load_list_context(list,list,&context) || context.view!=view ||
        context.family!=3u || context.app_state!=5u || context.popup_open ||
        context.root!=receipt->root || context.parent!=receipt->parent ||
        context.revision!=receipt->revision ||
        context.selected!=receipt->selected || context.item_count!=receipt->count ||
        read_u8(group,0x21u)!=0u || read_u32(list,0x180u)!=0u ||
        state.generation!=generation) return 0;
    return publish_header_activation(view,list,generation);
}

typedef struct {
    uint32_t mode, flags, bounds[4], outsets[2];
} header_press_icon;

typedef struct {
    a7_header_snapshot header;
    const void *selected_row;
    void *categories[A7M3_HEADER_TABS];
    uint32_t selected, hit, group_flags;
    header_press_icon icon[A7M3_HEADER_TABS][2];
} header_press_snapshot;

static int header_press_read_icon(void *widget, void *group, const float point[2],
                                  header_press_icon *sample) {
    if (read_ptr(widget,0)!=state.ops.vtable_header_icon ||
        read_ptr(widget,0x1c)!=widget || state.ops.widget_parent(widget)!=group)
        return -1;
    sample->mode=read_u8(widget,0x21);
    sample->flags=read_u8(widget,0x20);
    if (sample->mode==3u) return 0;
    if (sample->mode!=0u && sample->mode!=2u) return -1;

    /* The stock local test updates the world rectangle and applies the hit
     * outsets. It does not require a mode-0 native routing target. */
    int hit=state.ops.widget_is_hit(widget,point)!=0;
    const volatile float *bounds=(const volatile float *)((unsigned char *)widget+0x90u);
    float left=bounds[0],top=bounds[1],width=bounds[2],height=bounds[3];
    if (!(left>=0.0f && top>=0.0f && width>0.0f && height>0.0f &&
          left+width<=640.0f && top+height<=480.0f)) return -1;
    for (unsigned edge=0;edge<4;++edge)
        sample->bounds[edge]=read_u32(widget,0x90u+4u*edge);
    for (unsigned word=0;word<2;++word)
        sample->outsets[word]=read_u32(widget,0x130u+4u*word);
    return hit;
}

static int header_press_read(void *view, void *list, uint32_t generation,
                             const float point[2], const void *group_vtable,
                             header_press_snapshot *sample) {
    menu_context context;
    void *selected=NULL,*target=NULL;
    if (!group_vtable || !state.ops.vtable_header_icon || !state.ops.widget_parent ||
        !state.ops.widget_is_hit || category_contact.active ||
        !return_foreground_base(view,list) || state.generation!=generation ||
        read_u32(view,0x130u)!=1u || read_u32(view,4u)!=1u ||
        read_u8(list,0x21)!=0u) return 0;
    unsigned char *group=(unsigned char *)list+0x628u;
    if (read_ptr(group,0)!=group_vtable || read_ptr(group,0x1c)!=group ||
        state.ops.widget_parent(group)!=list || read_u8(group,0x21)!=2u ||
        !load_context(list,&context) || context.view!=view ||
        !header_model_snapshot(&context,&sample->header) ||
        sample->header.category_count!=A7M3_HEADER_TABS ||
        !child_by_srnum(context.parent,context.selected,&selected) || !selected) return 0;
    sample->group_flags=read_u8(group,0x20);
    sample->selected_row=selected;
    sample->selected=context.selected;
    sample->hit=A7M3_HEADER_TABS;
    for (uint32_t i=0;i<A7M3_HEADER_TABS;++i)
        if (!child_by_srnum(context.root,i+1u,&sample->categories[i])) return 0;
    for (uint32_t i=0;i<A7M3_HEADER_TABS;++i) {
        unsigned char *icon=(unsigned char *)list+i*A7M3_HEADER_STRIDE;
        int a=header_press_read_icon(icon+A7M3_HEADER_ICON_A,group,point,&sample->icon[i][0]);
        int b=header_press_read_icon(icon+A7M3_HEADER_ICON_B,group,point,&sample->icon[i][1]);
        if (a<0 || b<0) return 0;
        if (a || b) {
            if (sample->hit!=A7M3_HEADER_TABS) return 0;
            sample->hit=i;
        }
    }
    if (sample->hit==A7M3_HEADER_TABS || sample->hit==sample->header.category ||
        !enabled_child(context.root,sample->hit+1u,&target)) return 0;
    return target==sample->categories[sample->hit];
}

static int header_press_same(const header_press_snapshot *a,
                             const header_press_snapshot *b) {
    if (a->header.view!=b->header.view || a->header.list!=b->header.list ||
        a->header.root!=b->header.root || a->header.parent!=b->header.parent ||
        a->header.revision!=b->header.revision || a->header.page!=b->header.page ||
        a->header.category!=b->header.category || a->selected_row!=b->selected_row ||
        a->selected!=b->selected ||
        a->hit!=b->hit || a->group_flags!=b->group_flags) return 0;
    for (unsigned i=0;i<A7M3_HEADER_TABS;++i) {
        if (a->categories[i]!=b->categories[i]) return 0;
        for (unsigned member=0;member<2;++member) {
            const header_press_icon *first=&a->icon[i][member];
            const header_press_icon *second=&b->icon[i][member];
            if (first->mode!=second->mode || first->flags!=second->flags) return 0;
            for (unsigned edge=0;edge<4;++edge)
                if (first->bounds[edge]!=second->bounds[edge]) return 0;
            for (unsigned word=0;word<2;++word)
                if (first->outsets[word]!=second->outsets[word]) return 0;
        }
    }
    return 1;
}

int menu_receiver_header_prepress_eligible(void *view, void *list,
    uint32_t generation, int32_t x, int32_t y, const void *group_vtable) {
    header_press_snapshot first={0},current={0};
    float point[2]={(float)x,(float)y};
    return x>=0 && x<640 && y>=0 && y<480 &&
        header_press_read(view,list,generation,point,group_vtable,&first) &&
        header_press_read(view,list,generation,point,group_vtable,&current) &&
        header_press_same(&first,&current) && state.generation==generation &&
        !category_contact.active && return_foreground_base(view,list);
}

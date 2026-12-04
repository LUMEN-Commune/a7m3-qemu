#include "popup_mode_normalizer.h"

#include <stddef.h>
#include <stdint.h>

#define SETTING_WIDGET_ID UINT32_C(0xa056f604)
#define CATEGORIZED_WIDGET_ID UINT32_C(0xdabd8bcb)
#define TAB_POPUP_PARENT_OFFSET UINT32_C(0x0000f688)
#define TAB_POPUP_OFFSET UINT32_C(0x0000f7c8)
#define CATEGORIZED_POPUP_PARENT_OFFSET UINT32_C(0x0000b968)
#define CATEGORIZED_POPUP_OFFSET UINT32_C(0x0000baa8)
#define POPUP_WIDGET_NODE_OFFSET UINT32_C(0x000004f4)
#define POPUP_LABEL_OFFSET UINT32_C(0x00001050)
#define POPUP_LABEL_STRIDE UINT32_C(0x00000370)
#define POPUP_CALC_OFFSET UINT32_C(0x000024f0)
#define POPUP_CALC_SPAN UINT32_C(0x00000180)
#define POPUP_NEXT_OBJECT_OFFSET UINT32_C(0x00002670)
#define POPUP_ICON_OFFSET UINT32_C(0x00003578)
#define POPUP_ICON_STRIDE UINT32_C(0x00000220)
#define POPUP_STATE_OFFSET UINT32_C(0x00006300)
#define POPUP_SLOTS UINT32_C(6)
#define WIDGET_SELF_OFFSET UINT32_C(0x1c)
#define WIDGET_MODE_OFFSET UINT32_C(0x21)
#define STOCK_OPEN_MODE UINT32_C(2)
#define STOCK_HIDDEN_MODE UINT32_C(3)
#define TOUCH_MODE UINT32_C(0)

static uint8_t read_u8(const void *base, uint32_t offset) {
    return *((const volatile uint8_t *)base + offset);
}

static uint32_t read_u32(const void *base, uint32_t offset) {
    return *(const volatile uint32_t *)((const uint8_t *)base + offset);
}

static void *read_ptr(const void *base, uint32_t offset) {
    return *(void *const volatile *)((const uint8_t *)base + offset);
}

static void *label_at(void *popup, uint32_t index) {
    return (uint8_t *)popup + POPUP_LABEL_OFFSET + index * POPUP_LABEL_STRIDE;
}

static void *calc_at(void *popup) {
    return (uint8_t *)popup + POPUP_CALC_OFFSET;
}

static int exact_widget(void *widget, const void *vptr, uint32_t mode) {
    return widget != NULL && vptr != NULL && read_ptr(widget, 0) == vptr &&
        read_ptr(widget, WIDGET_SELF_OFFSET) == widget &&
        read_u8(widget, WIDGET_MODE_OFFSET) == mode;
}

static int exact_widget_either(void *widget, const void *vptr,
                               uint32_t first, uint32_t second) {
    uint32_t mode;
    if (widget == NULL || vptr == NULL || read_ptr(widget, 0) != vptr ||
        read_ptr(widget, WIDGET_SELF_OFFSET) != widget) return 0;
    mode = read_u8(widget, WIDGET_MODE_OFFSET);
    return mode == first || mode == second;
}

static int complete_ops(const a7m3_popup_v8_mode_ops *ops) {
    return ops != NULL && ops->get_widget != NULL && ops->cast_tab != NULL &&
        ops->cast_categorized != NULL && ops->get_display != NULL &&
        ops->get_parent != NULL && ops->node_count != NULL &&
        ops->set_mode != NULL &&
        ops->setting_vptr != NULL && ops->tab_list_vptr != NULL &&
        ops->categorized_list_vptr != NULL && ops->popup_vptr != NULL &&
        ops->widget_node_vptr != NULL && ops->label_vptr != NULL &&
        ops->calc_hlt_vptr != NULL;
}

static int rectangle_on_screen(const void *widget) {
    const volatile float *rect=(const volatile float *)((const uint8_t *)widget+0x90);
    float left=rect[0],top=rect[1],width=rect[2],height=rect[3];
    return left>=0.0f && top>=0.0f && width>0.0f && height>0.0f &&
        left+width<=640.0f && top+height<=480.0f;
}

/* The pinned 4.04 PAS_MenuPopup constructor builds six labels, then its
 * distinct GEN_CalcHltInfo at +0x24f0, followed by another object at +0x2670.
 * The calculator is a stock highlight-navigation helper whose native hit
 * rectangle overlaps the first two label rows. It must never be mistaken for
 * label slot six. */
static int calc_ready(const a7m3_popup_v8_mode_state *state,
                      const a7m3_popup_v8_mode_ops *ops) {
    void *calc,*node,*label;
    const volatile float *c,*l;
    if (!state || !state->popup || !ops || !ops->get_parent ||
        !ops->calc_hlt_vptr) return 0;
    calc=calc_at(state->popup);
    node=(uint8_t *)state->popup+POPUP_WIDGET_NODE_OFFSET;
    label=label_at(state->popup,0);
    if (!exact_widget(calc,ops->calc_hlt_vptr,TOUCH_MODE) ||
        ops->get_parent(calc)!=node || !rectangle_on_screen(calc) ||
        !rectangle_on_screen(label)) return 0;
    c=(const volatile float *)((const uint8_t *)calc+0x90);
    l=(const volatile float *)((const uint8_t *)label+0x90);
    /* This is an overlay only when it covers a verified visible label
     * center. No fixed screen coordinate is used across popup layouts. */
    return c[0]<=l[0]+l[2]/2.0f && l[0]+l[2]/2.0f<c[0]+c[2] &&
        c[1]<=l[1]+l[3]/2.0f && l[1]+l[3]/2.0f<c[1]+c[3];
}

static int calc_open_preflight(const a7m3_popup_v8_mode_state *state,
                               const a7m3_popup_v8_mode_ops *ops) {
    void *calc;
    const volatile float *rect;
    if (!state || !state->popup || !ops) return 0;
    calc=calc_at(state->popup);
    if (!exact_widget(calc,ops->calc_hlt_vptr,TOUCH_MODE)) return 0;
    rect=(const volatile float *)((const uint8_t *)calc+0x90);
    /* The live stock open callback runs in family 1 before Calc is laid out.
     * Only the observed all-zero rectangle or a fully verified overlay is
     * accepted; neither permits a Calc mode write during this transition. */
    return (rect[0]==0.0f && rect[1]==0.0f && rect[2]==0.0f &&
            rect[3]==0.0f) || calc_ready(state,ops);
}

static int acquire_calc(a7m3_popup_v8_mode_state *state,
                        const a7m3_popup_v8_mode_ops *ops) {
    void *calc;
    void *node;
    if (!state || !state->normalized || !state->popup || !ops) return 0;
    calc=calc_at(state->popup);
    node=(uint8_t *)state->popup+POPUP_WIDGET_NODE_OFFSET;
    if (state->calc_owned) {
        if (exact_widget(calc,ops->calc_hlt_vptr,STOCK_OPEN_MODE) &&
            ops->get_parent(calc)==node) return 1;
        /* Stock may reset an owned Calc to its original mode. Reacquire only
         * after the same parent and overlap proof. */
    }
    if (!calc_ready(state,ops)) return 0;
    ops->set_mode(calc,STOCK_OPEN_MODE);
    if (!exact_widget(calc,ops->calc_hlt_vptr,STOCK_OPEN_MODE) ||
        ops->get_parent(calc)!=node) return 0;
    state->calc_owned=1;
    state->calc_original_mode=TOUCH_MODE;
    return 1;
}

static int restore_calc(a7m3_popup_v8_mode_state *state,
                        const a7m3_popup_v8_mode_ops *ops) {
    void *calc,*node;
    int ok=1;
    if (!state->calc_owned) return 1;
    calc=calc_at(state->popup);
    node=(uint8_t *)state->popup+POPUP_WIDGET_NODE_OFFSET;
    if (state->calc_original_mode!=TOUCH_MODE ||
        !exact_widget_either(calc,ops->calc_hlt_vptr,
                             TOUCH_MODE,STOCK_OPEN_MODE) ||
        ops->get_parent(calc)!=node) ok=0;
    else if (exact_widget(calc,ops->calc_hlt_vptr,STOCK_OPEN_MODE)) {
        ops->set_mode(calc,TOUCH_MODE);
        ok=exact_widget(calc,ops->calc_hlt_vptr,TOUCH_MODE);
    } else if (!exact_widget(calc,ops->calc_hlt_vptr,TOUCH_MODE)) ok=0;
    state->calc_owned=0;
    state->calc_original_mode=0;
    return ok;
}

static int resolve_owner(void *view, const a7m3_popup_v8_mode_ops *ops,
                         uint32_t expected_categorized, void **list_out,
                         void **parent_out, void **popup_out,
                         uint32_t *family_out) {
    uint32_t family, categorized, widget_id, parent_offset, popup_offset;
    void *widget, *list, *parent, *popup;
    const void *list_vptr;
    if (view == NULL || list_out == NULL || parent_out == NULL ||
        popup_out == NULL ||
        family_out == NULL || read_ptr(view, 0) != ops->setting_vptr) return 0;
    family = read_u32(view, 0x130);
    if (family < 1 || family > 4) return 0;
    categorized = family >= 3 ? 1u : 0u;
    if (categorized != expected_categorized) return 0;
    widget_id = categorized ? CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID;
    widget = ops->get_widget(view, widget_id);
    list = categorized ? ops->cast_categorized(widget) : ops->cast_tab(widget);
    list_vptr = categorized ? ops->categorized_list_vptr : ops->tab_list_vptr;
    if (list == NULL || list != widget || read_ptr(list, 0) != list_vptr ||
        read_ptr(list, WIDGET_SELF_OFFSET) != list || ops->get_display(list) != 1)
        return 0;
    parent_offset = categorized ? CATEGORIZED_POPUP_PARENT_OFFSET :
        TAB_POPUP_PARENT_OFFSET;
    popup_offset = categorized ? CATEGORIZED_POPUP_OFFSET : TAB_POPUP_OFFSET;
    parent = (uint8_t *)list + parent_offset;
    popup = (uint8_t *)list + popup_offset;
    if (read_ptr(parent, 0) != ops->widget_node_vptr ||
        read_ptr(parent, WIDGET_SELF_OFFSET) != parent ||
        read_ptr(popup, 0) != ops->popup_vptr ||
        read_ptr(popup, WIDGET_SELF_OFFSET) != popup ||
        ops->get_parent(parent) != list || ops->get_parent(popup) != parent)
        return 0;
    *list_out = list;
    *parent_out = parent;
    *popup_out = popup;
    *family_out = family;
    return 1;
}

static int current_owner(a7m3_popup_v8_mode_state *state,
                         const a7m3_popup_v8_mode_ops *ops,
                         void *expected_popup, uint32_t require_open_family) {
    uint32_t family;
    void *list, *parent, *popup;
    if (state == NULL || state->bound != 1 || state->view == NULL ||
        !resolve_owner(state->view, ops, state->categorized,
                       &list, &parent, &popup, &family) ||
        list != state->list || parent != state->popup_parent ||
        popup != state->popup ||
        (expected_popup != NULL && popup != expected_popup)) return 0;
    if (require_open_family && family != (state->categorized ? 4u : 2u))
        return 0;
    return 1;
}

static int live_visible(a7m3_popup_v8_mode_state *state,
                        const a7m3_popup_v8_mode_ops *ops,
                        void *popup, void *model_node,
                        uint32_t *visible_out) {
    uint32_t count, top, capacity, visible, index;
    void *node, *parent;
    if (visible_out == NULL || popup == NULL || model_node == NULL ||
        !current_owner(state, ops, popup, 0)) return 0;
    node = (uint8_t *)popup + POPUP_WIDGET_NODE_OFFSET;
    parent = state->popup_parent;
    if (!exact_widget_either(popup, ops->popup_vptr,
                             TOUCH_MODE, STOCK_OPEN_MODE) ||
        ops->get_display(popup) != 1 ||
        !exact_widget_either(parent, ops->widget_node_vptr,
                             TOUCH_MODE, STOCK_OPEN_MODE) ||
        ops->get_parent(popup) != parent ||
        ops->get_parent(parent) != state->list ||
        !exact_widget_either(node, ops->widget_node_vptr,
                             TOUCH_MODE, STOCK_OPEN_MODE) ||
        read_u8(popup, POPUP_STATE_OFFSET + 0x0e) != 1 ||
        read_ptr(popup, POPUP_STATE_OFFSET + 0x10) != model_node ||
        !ops->node_count(model_node, &count) || count == 0) return 0;
    capacity = read_u8(popup, POPUP_STATE_OFFSET);
    top = read_u8(popup, POPUP_STATE_OFFSET + 0x0c);
    if (capacity == 0 || capacity > POPUP_SLOTS || top >= count) return 0;
    visible = count - top;
    if (visible > capacity) visible = capacity;
    if (visible == 0 || visible > POPUP_SLOTS) return 0;
    for (index = 0; index < visible; ++index)
        if (!exact_widget_either(label_at(popup, index), ops->label_vptr,
                                 TOUCH_MODE, STOCK_OPEN_MODE)) return 0;
    *visible_out = visible;
    return 1;
}

static int restore_changed(a7m3_popup_v8_mode_state *state,
                           const a7m3_popup_v8_mode_ops *ops) {
    uint32_t index, visible;
    void *node, *parent;
    int ok = 1, calc_ok;
    if (state->normalized != 1 || state->popup == NULL ||
        state->popup_parent == NULL || state->parent_owned != 1 ||
        state->parent_original_mode != STOCK_OPEN_MODE ||
        state->visible_labels == 0 || state->visible_labels > POPUP_SLOTS)
        return 0;
    if (!live_visible(state, ops, state->popup, state->model_node, &visible))
        return 0;
    calc_ok=restore_calc(state,ops);
    node = (uint8_t *)state->popup + POPUP_WIDGET_NODE_OFFSET;
    parent = state->popup_parent;
    /* Only restore fields still at the mode this module owns.  Mode 3 is
     * rejected by live_visible and can never be changed back to visible. */
    if (read_u8(parent, WIDGET_MODE_OFFSET) == TOUCH_MODE)
        ops->set_mode(parent, state->parent_original_mode);
    if (read_u8(state->popup, WIDGET_MODE_OFFSET) == TOUCH_MODE)
        ops->set_mode(state->popup, STOCK_OPEN_MODE);
    if (read_u8(node, WIDGET_MODE_OFFSET) == TOUCH_MODE)
        ops->set_mode(node, STOCK_OPEN_MODE);
    for (index = 0; index < visible; ++index)
        if (read_u8(label_at(state->popup, index), WIDGET_MODE_OFFSET) == TOUCH_MODE)
            ops->set_mode(label_at(state->popup, index), STOCK_OPEN_MODE);
    if (!exact_widget(parent, ops->widget_node_vptr, STOCK_OPEN_MODE) ||
        !exact_widget(state->popup, ops->popup_vptr, STOCK_OPEN_MODE) ||
        !exact_widget(node, ops->widget_node_vptr, STOCK_OPEN_MODE)) ok = 0;
    for (index = 0; index < visible; ++index)
        if (!exact_widget(label_at(state->popup, index), ops->label_vptr,
                          STOCK_OPEN_MODE)) ok = 0;
    state->model_node = NULL;
    state->visible_labels = 0;
    state->normalized = 0;
    state->parent_original_mode = 0;
    state->parent_owned = 0;
    state->calc_original_mode = 0;
    state->calc_owned = 0;
    return ok && calc_ok;
}

int a7m3_popup_v8_bind(a7m3_popup_v8_mode_state *state,
                       const a7m3_popup_v8_mode_ops *ops, void *view) {
    uint32_t family, categorized;
    void *list, *parent, *popup;
    if (state == NULL || !complete_ops(ops) || view == NULL ||
        state->bound != 0 || state->normalized != 0 ||
        read_ptr(view, 0) != ops->setting_vptr) return 0;
    family = read_u32(view, 0x130);
    if (family < 1 || family > 4) return 0;
    categorized = family >= 3 ? 1u : 0u;
    if (!resolve_owner(view, ops, categorized, &list, &parent, &popup, &family))
        return 0;
    state->view = view;
    state->list = list;
    state->popup_parent = parent;
    state->popup = popup;
    state->model_node = NULL;
    state->categorized = categorized;
    state->visible_labels = 0;
    state->bound = 1;
    state->normalized = 0;
    state->parent_original_mode = 0;
    state->parent_owned = 0;
    state->calc_original_mode = 0;
    state->calc_owned = 0;
    return 1;
}

int a7m3_popup_v8_opened(a7m3_popup_v8_mode_state *state,
                         const a7m3_popup_v8_mode_ops *ops,
                         void *popup, void *model_node) {
    uint32_t visible, index;
    void *node, *parent;
    if (state == NULL || !complete_ops(ops) || popup == NULL ||
        model_node == NULL || state->normalized != 0 ||
        !current_owner(state, ops, popup, 0)) return 0;
    if (!live_visible(state, ops, popup, model_node, &visible)) return 0;
    node = (uint8_t *)popup + POPUP_WIDGET_NODE_OFFSET;
    parent = state->popup_parent;
    if (!exact_widget(parent, ops->widget_node_vptr, STOCK_OPEN_MODE) ||
        !exact_widget(popup, ops->popup_vptr, STOCK_OPEN_MODE) ||
        !exact_widget(node, ops->widget_node_vptr, STOCK_OPEN_MODE) ||
        !calc_open_preflight(state,ops)) return 0;
    for (index = 0; index < visible; ++index)
        if (!exact_widget(label_at(popup, index), ops->label_vptr,
                          STOCK_OPEN_MODE)) return 0;

    /* Publish rollback identity only after the complete read-only preflight. */
    state->model_node = model_node;
    state->visible_labels = visible;
    state->normalized = 1;
    state->parent_original_mode = STOCK_OPEN_MODE;
    state->parent_owned = 1;
    state->calc_original_mode = 0;
    state->calc_owned = 0;
    /* Stock mode-3 icons and unused mode-0 labels are intentionally absent. */
    for (index = 0; index < visible; ++index)
        ops->set_mode(label_at(popup, index), TOUCH_MODE);
    for (index = 0; index < visible; ++index) {
        if (!exact_widget(label_at(popup, index), ops->label_vptr, TOUCH_MODE)) {
            (void)restore_changed(state, ops);
            return 0;
        }
    }
    ops->set_mode(node, TOUCH_MODE);
    if (!exact_widget(node, ops->widget_node_vptr, TOUCH_MODE)) {
        (void)restore_changed(state, ops);
        return 0;
    }
    ops->set_mode(popup, TOUCH_MODE);
    if (!exact_widget(popup, ops->popup_vptr, TOUCH_MODE)) {
        (void)restore_changed(state, ops);
        return 0;
    }
    /* The exact three-level path remains stock-pruned until every owned child
     * is ready.  Enable only the verified WidgetNode parent, and do it last. */
    ops->set_mode(parent, TOUCH_MODE);
    if (!exact_widget(parent, ops->widget_node_vptr, TOUCH_MODE)) {
        (void)restore_changed(state, ops);
        return 0;
    }
    return 1;
}

int a7m3_popup_v8_refresh(a7m3_popup_v8_mode_state *state,
                          const a7m3_popup_v8_mode_ops *ops,
                          void *popup, void *model_node) {
    uint32_t visible, index;
    void *node, *parent;
    if (state == NULL || !complete_ops(ops) || popup == NULL ||
        model_node == NULL || state->normalized != 1 ||
        state->model_node != model_node ||
        !current_owner(state, ops, popup, 1) ||
        !live_visible(state, ops, popup, model_node, &visible)) return 0;
    node = (uint8_t *)popup + POPUP_WIDGET_NODE_OFFSET;
    parent = state->popup_parent;
    for (index = 0; index < visible; ++index)
        if (read_u8(label_at(popup, index), WIDGET_MODE_OFFSET) == STOCK_OPEN_MODE)
            ops->set_mode(label_at(popup, index), TOUCH_MODE);
    if (read_u8(node, WIDGET_MODE_OFFSET) == STOCK_OPEN_MODE)
        ops->set_mode(node, TOUCH_MODE);
    if (read_u8(popup, WIDGET_MODE_OFFSET) == STOCK_OPEN_MODE)
        ops->set_mode(popup, TOUCH_MODE);
    if (read_u8(parent, WIDGET_MODE_OFFSET) == STOCK_OPEN_MODE)
        ops->set_mode(parent, TOUCH_MODE);
    state->visible_labels = visible;
    for (index = 0; index < visible; ++index)
        if (!exact_widget(label_at(popup, index), ops->label_vptr, TOUCH_MODE)) {
            (void)restore_changed(state, ops);
            return 0;
        }
    if (!exact_widget(parent, ops->widget_node_vptr, TOUCH_MODE) ||
        !exact_widget(node, ops->widget_node_vptr, TOUCH_MODE) ||
        !exact_widget(popup, ops->popup_vptr, TOUCH_MODE)) {
        (void)restore_changed(state, ops);
        return 0;
    }
    return acquire_calc(state,ops);
}

int a7m3_popup_v8_closing(a7m3_popup_v8_mode_state *state,
                          const a7m3_popup_v8_mode_ops *ops, void *popup) {
    if (state == NULL || !complete_ops(ops) || popup == NULL ||
        state->normalized != 1 || !current_owner(state, ops, popup, 0))
        return 0;
    return restore_changed(state, ops);
}

int a7m3_popup_v8_unbind(a7m3_popup_v8_mode_state *state,
                         const a7m3_popup_v8_mode_ops *ops, void *view) {
    int ok = 1;
    if (state == NULL || !complete_ops(ops) || state->bound != 1 ||
        view == NULL || view != state->view) return 0;
    if (state->normalized == 1) {
        if (!current_owner(state, ops, state->popup, 0) ||
            !restore_changed(state, ops)) ok = 0;
    }
    state->view = NULL;
    state->list = NULL;
    state->popup_parent = NULL;
    state->popup = NULL;
    state->model_node = NULL;
    state->categorized = 0;
    state->visible_labels = 0;
    state->bound = 0;
    state->normalized = 0;
    state->parent_original_mode = 0;
    state->parent_owned = 0;
    state->calc_original_mode = 0;
    state->calc_owned = 0;
    return ok;
}

_Static_assert(POPUP_ICON_OFFSET + (POPUP_SLOTS - 1) * POPUP_ICON_STRIDE <
               POPUP_STATE_OFFSET, "popup icon slots must remain inside popup");
_Static_assert(POPUP_CALC_OFFSET == POPUP_LABEL_OFFSET + POPUP_SLOTS * POPUP_LABEL_STRIDE,
               "CalcHltInfo follows exactly six labels in stock constructor");
_Static_assert(POPUP_CALC_OFFSET + POPUP_CALC_SPAN == POPUP_NEXT_OBJECT_OFFSET,
               "CalcHltInfo has exact stock embedded allocation span");

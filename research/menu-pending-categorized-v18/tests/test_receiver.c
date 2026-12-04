#define MENU_RECEIVER_HOST_TEST 1
#include "../receiver/receiver.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FIXTURE_ROW_BUTTON_OFFSET UINT32_C(0x000001c8)

#define CHECK(expression) do { \
    if (!(expression)) { \
        fprintf(stderr, "CHECK failed %s:%d: %s\n", \
                __FILE__, __LINE__, #expression); \
        return 2; \
    } \
} while (0)

typedef struct test_event {
    uint32_t kind;
    uint32_t mouse;
    uint32_t button;
} test_event;

typedef struct test_node {
    uint32_t count;
    uint32_t selected;
    struct test_node *child[7];
    unsigned char gray;
} test_node;

static unsigned char fake_view[0x200];
static unsigned char fake_manager[0x28], fake_slots[7*16];
static unsigned char fake_list[0x20000];
static unsigned char fake_system[0x10];
static unsigned char event_token;
static unsigned char overlay_widget[0x200];
static unsigned char vtable_setting, vtable_tab, vtable_categorized;
static unsigned char vtable_container, vtable_button, vtable_header_icon;
static unsigned char vtable_label, vtable_icon;
static test_node root_node, level_node, parent_node, row_nodes[7];
static test_node popup_nodes[6];
static void *capture_owner, *last_display_object;
static int forced_capture_mouse = -1;
static void *last_stock_row;
static const void *last_stock_event;
static int entry_calls, exit_calls, stock_event_calls;
static int capture_set_calls, select_calls, refresh_tab_calls;
static int refresh_categorized_calls, event_factory_calls, event_push_calls;
static int display_on_button_calls, widget_ready, position_valid;
static int entry_reentry_mode, exit_on_push;
static int order_counter, release_order, exit_order;
static int reenter_from_position;
static unsigned caution_active;
static unsigned char feedback_caution_active;
static int caution_on_refresh;
static int gray_result = 1, gray_write = 1;
static void *current_test_row;
static int32_t pointer_x = 100, pointer_y = 100;
static int ordinary_nav_calls;
static int header_nav_mode;
static int refresh_move_row;
static int refresh_wrong_parent;
static int popup_refresh_calls;
static uint32_t header_hit_slot;
static unsigned fake_caution_active(void) { return caution_active; }
static unsigned char fake_feedback_caution_active(void) { return feedback_caution_active; }

static void fake_entry(void *view) {
    int mode;
    if (view != fake_view) return;
    ++entry_calls;
    mode = entry_reentry_mode;
    entry_reentry_mode = 0;
    if (mode == 1) a7m3_menu_receiver_setting_exit(view);
    else if (mode == 2) a7m3_menu_receiver_setting_entry(view);
    else if (mode == 3) {
        a7m3_menu_receiver_setting_entry(view);
        a7m3_menu_receiver_setting_exit(view);
    }
}

static void fake_exit(void *view) {
    if (view == fake_view) ++exit_calls;
    exit_order = ++order_counter;
}

static void *fake_get_widget(void *view, uint32_t id) {
    uint32_t family = *(uint32_t *)(fake_view + 0x130);
    if (!widget_ready || view != fake_view) return NULL;
    if (family >= 3) return id == CATEGORIZED_WIDGET_ID ? fake_list : NULL;
    return id == SETTING_WIDGET_ID ? fake_list : NULL;
}

static void *fake_cast(void *widget) { return widget; }

static int fake_display(void *widget) {
    last_display_object = widget;
    if (widget && read_ptr(widget, 0) == &vtable_button)
        ++display_on_button_calls;
    if (widget && read_ptr(widget, 0) == &vtable_header_icon) {
        /* Header GEN_Icon must be checked by its original Widget::isHit,
         * never through LayoutableWidgetBase::getDispState. */
        abort();
    }
    return widget != NULL;
}

static int fake_count(void *raw, uint32_t *count) {
    test_node *node = raw;
    if (!node || !count || node->count == 0) return 0;
    *count = node->count;
    return 1;
}

static void fake_child(void *raw, uint32_t srnum, void **child) {
    test_node *node = raw;
    *child = node && srnum && srnum <= node->count ?
        node->child[srnum - 1] : NULL;
}

static void fake_selected(void *raw, uint32_t *selected) {
    test_node *node = raw;
    *selected = node ? node->selected : 0;
}

static void fake_select(void *raw, uint32_t selected) {
    test_node *node = raw;
    ++select_calls;
    if (node && selected && selected <= node->count) node->selected = selected;
}

static int fake_grayout(void *raw, unsigned char *gray) {
    test_node *node = raw;
    if (!node || !gray) return 0;
    if (gray_write) *gray = node->gray;
    return gray_result;
}

static void fake_refresh_tab(void *list) {
    if (caution_on_refresh) caution_active = 1;
    if (list == fake_list) ++refresh_tab_calls;
}

static void fake_refresh_categorized(void *list) {
    if (list == fake_list) ++refresh_categorized_calls;
}

static void fake_noop(void *ignored) { (void)ignored; }
static void fake_ordinary_previous(void *view) {
    if (view == fake_view && header_nav_mode) {
        if (level_node.selected > 1) --level_node.selected;
        else if (root_node.selected > 1) {
            --root_node.selected;
            level_node.selected = level_node.count;
        } else return;
        *(uint32_t *)(fake_list + 0x1d4) = root_node.selected;
        ++ordinary_nav_calls;
        return;
    }
    if (view == fake_view && parent_node.selected > 1) {
        --parent_node.selected;
        ++ordinary_nav_calls;
    }
}
static void fake_ordinary_next(void *view) {
    if (view == fake_view && header_nav_mode) {
        if (level_node.selected < level_node.count) ++level_node.selected;
        else if (root_node.selected < root_node.count) {
            ++root_node.selected;
            level_node.selected = 1;
        } else return;
        *(uint32_t *)(fake_list + 0x1d4) = root_node.selected;
        ++ordinary_nav_calls;
        return;
    }
    if (view == fake_view && parent_node.selected < parent_node.count) {
        ++parent_node.selected;
        ++ordinary_nav_calls;
    }
}
static void *fake_parent(const void *widget) {
    unsigned char *popup = fake_list + CATEGORIZED_POPUP_OFFSET;
    unsigned char *tab_popup = fake_list + POPUP_OFFSET;
    unsigned char *tab_group = fake_list + 0x82a0;
    if (widget == tab_group || widget == fake_list + 0x628u) return fake_list;
    for (uint32_t i = 0; i < TAB_VISIBLE_ROWS; ++i) {
        unsigned char *row = fake_list + TAB_ROW_OFFSET + i * ROW_STRIDE;
        if (widget == row) return refresh_wrong_parent ? fake_view : tab_group;
        if (widget == row + FIXTURE_ROW_BUTTON_OFFSET) return row;
    }
    if (widget == fake_list+0xb968) return fake_list;
    if (widget == popup) return fake_list+0xb968;
    if (widget == popup+0x4f4) return popup;
    for (uint32_t i=0;i<6;++i)
        if (widget==popup+POPUP_LABEL_OFFSET+i*POPUP_LABEL_STRIDE) return popup+0x4f4;
    for (uint32_t i=0;i<6;++i)
        if (widget==tab_popup+POPUP_LABEL_OFFSET+i*POPUP_LABEL_STRIDE)
            return tab_popup+0x4f4;
    uintptr_t value = (uintptr_t)widget;
    uintptr_t first = (uintptr_t)fake_list + A7M3_HEADER_ICON_A;
    uintptr_t second = (uintptr_t)fake_list + A7M3_HEADER_ICON_B;
    uintptr_t limit = A7M3_HEADER_TABS * A7M3_HEADER_STRIDE;
    if ((value >= first && value < first + limit) ||
        (value >= second && value < second + limit))
        return fake_list + 0x628;
    return NULL;
}
static int fake_widget_is_hit(void *widget, const float *point) {
    uintptr_t first = (uintptr_t)fake_list + A7M3_HEADER_ICON_A;
    uintptr_t second = (uintptr_t)fake_list + A7M3_HEADER_ICON_B;
    uintptr_t value = (uintptr_t)widget;
    uint32_t slot;
    if (widget == fake_list) {
        if (refresh_move_row) {
            float *top = (float *)(fake_list + TAB_ROW_OFFSET + FIXTURE_ROW_BUTTON_OFFSET + 0x94);
            *top += 1.0f;
            refresh_move_row = 0;
        }
        return point != NULL && point[0] >= 0.0f && point[0] < 640.0f &&
            point[1] >= 0.0f && point[1] < 480.0f;
    }
    if (point == NULL || point[1] < 0.0f || point[1] > 66.0f) return 0;
    if (value >= first && value < first + A7M3_HEADER_TABS * A7M3_HEADER_STRIDE)
        slot = (uint32_t)((value - first) / A7M3_HEADER_STRIDE);
    else if (value >= second && value < second + A7M3_HEADER_TABS * A7M3_HEADER_STRIDE)
        slot = (uint32_t)((value - second) / A7M3_HEADER_STRIDE);
    else return 0;
    return slot == header_hit_slot;
}
static void *fake_widget_system(void) { return fake_system; }

static void *fake_get_capture(const void *system, unsigned char mouse) {
    (void)system;
    if ((int)mouse == forced_capture_mouse) return fake_manager;
    return capture_owner;
}

static void fake_set_capture(void *receiver, unsigned char mouse, int on) {
    (void)mouse;
    ++capture_set_calls;
    if (on) capture_owner = receiver;
    else if (capture_owner == receiver) {
        capture_owner = NULL;
        release_order = ++order_counter;
    }
}

static void *fake_event_factory(uint32_t event, unsigned char priority) {
    ++event_factory_calls;
    return event == ENTER_EVENT && priority == 4 ? &event_token : NULL;
}

static void fake_event_push(void *event) {
    if (event == &event_token) {
        ++event_push_calls;
        if (exit_on_push) a7m3_menu_receiver_setting_exit(fake_view);
    }
}

static void fake_stock_container_event(void *row, const void *event) {
    ++stock_event_calls;
    last_stock_row = row;
    last_stock_event = event;
}

void a7m3_menu_popup_refresh(void *view) { if (view == fake_view) ++popup_refresh_calls; }

uint32_t menu_native_kind(const void *event) {
    return ((const test_event *)event)->kind;
}

uint32_t menu_native_mouse(const void *event) {
    return ((const test_event *)event)->mouse;
}

uint32_t menu_native_button(const void *event) {
    return ((const test_event *)event)->button;
}

static int fake_position(void *ui, uint32_t mouse, int32_t *x, int32_t *y) {
    (void)ui;
    (void)mouse;
    if (!position_valid) return 0;
    if (reenter_from_position) {
        test_event nested = {2, 0, 0};
        reenter_from_position = 0;
        a7m3_menu_receiver_container_event(current_test_row, &nested);
    }
    *x = pointer_x;
    *y = pointer_y;
    return 1;
}

int menu_receiver_mouse_position(void *ui, uint32_t mouse,
                                 int32_t *x, int32_t *y) {
    return fake_position(ui, mouse, x, y);
}

enum tap_result menu_widget_event_404(tap_state *tap, const tap_menu_ops *ops,
                                     menu_event_resolve resolve,
                                     uint32_t receiver, const void *record,
                                     size_t bytes, int handled,
                                     uint32_t threshold) {
    return menu_event_404(tap, ops, resolve, fake_position, receiver, record,
                          bytes, handled, threshold);
}

static void init_widget(void *widget, void *vtable, unsigned char mode) {
    *(void **)widget = vtable;
    *(void **)((unsigned char *)widget + 0x1c) = widget;
    *((unsigned char *)widget + 0x21) = mode;
}

static void *row_container(uint32_t family, uint32_t slot) {
    return fake_list + (family >= 3 ? CATEGORIZED_ROW_OFFSET : TAB_ROW_OFFSET) +
           slot * ROW_STRIDE;
}

static void *row_button(uint32_t family, uint32_t slot) {
    return (unsigned char *)row_container(family, slot) +
           FIXTURE_ROW_BUTTON_OFFSET;
}

static void fixture_menu_scene(void) {
    static const uint32_t ids[] = {0x97, 0x9a, 0x98, 0xbe, 0x11, 0xaf};
    memset(fake_slots, 0, sizeof fake_slots);
    category_view_manager = fake_manager;
    *(void **)(fake_manager + 32) = fake_slots;
    *(uint32_t *)fake_manager = 7;
    for (uint32_t i = 0; i < 6; ++i) {
        *(void **)(fake_slots + 16 * i + 4) = i == 5 ? fake_view : fake_manager;
        *(uint32_t *)(fake_slots + 16 * i + 8) = ids[i];
    }
}

static void fixture_extra_view(int present) {
    *(void **)(fake_slots + 16 * 6 + 4) = present ? overlay_widget : NULL;
    *(uint32_t *)(fake_slots + 16 * 6 + 8) = 0x72;
}

static void reset_fixture(uint32_t family) {
    uint32_t i;
    memset(&state, 0, sizeof(state));
    memset(fake_view, 0, sizeof(fake_view));
    memset(fake_list, 0, sizeof(fake_list));
    fixture_menu_scene();
    category_cancel();
    memset(&root_node, 0, sizeof(root_node));
    memset(&level_node, 0, sizeof(level_node));
    memset(&parent_node, 0, sizeof(parent_node));
    memset(row_nodes, 0, sizeof(row_nodes));
    capture_owner = last_display_object = last_stock_row = NULL;
    forced_capture_mouse = -1;
    last_stock_event = NULL;
    entry_calls = exit_calls = stock_event_calls = 0;
    capture_set_calls = select_calls = refresh_tab_calls = 0;
    refresh_categorized_calls = event_factory_calls = event_push_calls = 0;
    popup_refresh_calls = 0;
    display_on_button_calls = 0;
    ordinary_nav_calls = 0;
    header_nav_mode = 0;
    refresh_move_row = refresh_wrong_parent = 0;
    header_hit_slot = 0;
    pointer_x = pointer_y = 100;
    widget_ready = position_valid = 1;
    entry_reentry_mode = exit_on_push = 0;
    order_counter = release_order = exit_order = 0;
    reenter_from_position = 0;
    caution_active = 0;
    feedback_caution_active = 0;
    caution_on_refresh = 0;
    current_test_row = NULL;
    receiver_host_tid = 1;

    state.ops.entry = fake_entry;
    state.ops.exit = fake_exit;
    state.ops.get_widget = fake_get_widget;
    state.ops.cast_tab = fake_cast;
    state.ops.cast_categorized = fake_cast;
    state.ops.get_display = fake_display;
    state.ops.caution_active = fake_caution_active;
    state.ops.feedback_caution_active = fake_feedback_caution_active;
    state.ops.node_count = fake_count;
    state.ops.node_child = fake_child;
    state.ops.node_selected = fake_selected;
    state.ops.node_select = fake_select;
    state.ops.node_grayout = fake_grayout;
    state.ops.refresh_tab = fake_refresh_tab;
    state.ops.refresh_categorized = fake_refresh_categorized;
    state.ops.popup_tab_previous = fake_noop;
    state.ops.popup_tab_next = fake_noop;
    state.ops.popup_categorized_previous = fake_noop;
    state.ops.popup_categorized_next = fake_noop;
    state.ops.ordinary_left = fake_ordinary_previous;
    state.ops.ordinary_right = fake_ordinary_next;
    state.ops.ordinary_up = fake_ordinary_previous;
    state.ops.ordinary_down = fake_ordinary_next;
    state.ops.widget_is_hit = fake_widget_is_hit;
    state.ops.widget_parent = fake_parent;
    state.ops.widget_system = fake_widget_system;
    state.ops.get_mouse_capture = fake_get_capture;
    state.ops.set_mouse_capture = fake_set_capture;
    state.ops.event_factory = fake_event_factory;
    state.ops.event_push = fake_event_push;
    state.ops.mouse_position = NULL;
    state.ops.stock_container_event = fake_stock_container_event;
    state.ops.vtable_setting = &vtable_setting;
    state.ops.vtable_tab_list = &vtable_tab;
    state.ops.vtable_categorized_list = &vtable_categorized;
    state.ops.vtable_ordinary_row_container = &vtable_container;
    state.ops.vtable_popup_label = &vtable_label;
    state.ops.vtable_popup_icon = &vtable_icon;
    state.ops.vtable_header_icon = &vtable_header_icon;
    init_common();

    root_node.count = root_node.selected = 1;
    level_node.count = level_node.selected = 1;
    parent_node.count = family >= 3 ? 7 : 6;
    parent_node.selected = 1;
    root_node.child[0] = family >= 3 ? &parent_node : &level_node;
    level_node.child[0] = &parent_node;
    if (family < 3) {
        root_node.count = 6;
        level_node.count = 3;
        for (i = 0; i < 6; ++i) root_node.child[i] = &level_node;
        for (i = 0; i < 3; ++i) level_node.child[i] = &parent_node;
        *(uint32_t *)(fake_view + 0x140) = UINT32_MAX;
    }
    for (i = 0; i < parent_node.count; ++i) {
        parent_node.child[i] = &row_nodes[i];
        init_widget(row_container(family, i), &vtable_container, 0);
        init_widget(row_button(family, i), &vtable_button, 2);
    }

    *(void **)fake_view = &vtable_setting;
    *(uint32_t *)(fake_view + 4) = family >= 3 ? 5 : 1;
    *(uint32_t *)(fake_view + 0x130) = family;
    *(void **)fake_list = family >= 3 ?
        (void *)&vtable_categorized : (void *)&vtable_tab;
    *(void **)(fake_list + 0x1c) = fake_list;
    *(uint32_t *)(fake_list + 0x1c8) = 6;
    *(uint32_t *)(fake_list + 0x1d4) = 1;
    for (i = 0; i < A7M3_HEADER_TABS; ++i) {
        init_widget(fake_list + A7M3_HEADER_ICON_A + i * A7M3_HEADER_STRIDE,
                    &vtable_header_icon, 0);
        init_widget(fake_list + A7M3_HEADER_ICON_B + i * A7M3_HEADER_STRIDE,
                    &vtable_header_icon, 0);
    }
    if (family >= 3) {
        *(void **)(fake_list + CATEGORIZED_ROOT_OFFSET) = &root_node;
        *(void **)(fake_view + 0x188) = &root_node;
        *(uint32_t *)(fake_list + 0x1c0) = family - 2;
    } else {
        *(void **)(fake_list + TAB_ROOT_OFFSET) = &root_node;
        *(void **)(fake_view + 0x184) = &root_node;
        *(uint32_t *)(fake_list + 0x1c4) = family + 1;
    }
}

static void send_container(uint32_t family, uint32_t slot, uint32_t kind) {
    test_event event = {kind, 0, 0};
    current_test_row = row_container(family, slot);
    a7m3_menu_receiver_container_event(current_test_row, &event);
}

static unsigned char *fixture_popup(uint32_t family) {
    return fake_list + (family >= 3 ? CATEGORIZED_POPUP_OFFSET : POPUP_OFFSET);
}
static void popup_step(int delta) {
    uint32_t family = *(uint32_t *)(fake_view + 0x130);
    unsigned char *popup = fixture_popup(family);
    uint32_t current = *(uint32_t *)(fake_view + 0x140);
    current = delta > 0 ? current + 1 : current - 1;
    if (current < popup[POPUP_STATE_OFFSET + 0xc]) popup[POPUP_STATE_OFFSET + 0xc] = (unsigned char)current;
    if (current >= popup[POPUP_STATE_OFFSET + 0xc] + popup[POPUP_STATE_OFFSET])
        popup[POPUP_STATE_OFFSET + 0xc] = (unsigned char)(current + 1 - popup[POPUP_STATE_OFFSET]);
    popup[POPUP_STATE_OFFSET + 0xd] = (unsigned char)(current - popup[POPUP_STATE_OFFSET + 0xc]);
    *(uint32_t *)(fake_list + (family >= 3 ? 0x1d4 : 0x1e0)) = current;
    *(uint32_t *)(fake_view + 0x140) = current;
}
static void popup_next(void *view) { if (view == fake_view) popup_step(1); }
static void popup_previous(void *view) { if (view == fake_view) popup_step(-1); }
static void setup_popup(uint32_t family, unsigned char top, unsigned char capacity) {
    uint32_t i;
    unsigned char *popup;
    reset_fixture(family);
    memset(popup_nodes, 0, sizeof popup_nodes);
    popup = fixture_popup(family);
    row_nodes[0].count = 6;
    row_nodes[0].selected = (uint32_t)top + 1;
    for (i = 0; i < 6; ++i) {
        row_nodes[0].child[i] = &popup_nodes[i];
        init_widget(popup + POPUP_LABEL_OFFSET + i * POPUP_LABEL_STRIDE, &vtable_label, 0);
        init_widget(popup + POPUP_ICON_OFFSET + i * POPUP_ICON_STRIDE, &vtable_icon, 0);
    }
    popup[POPUP_STATE_OFFSET] = capacity;
    popup[POPUP_STATE_OFFSET + 0xc] = top;
    popup[POPUP_STATE_OFFSET + 0xd] = 0;
    popup[POPUP_STATE_OFFSET + 0xe] = 1;
    *(void **)(popup + POPUP_STATE_OFFSET + 0x10) = &row_nodes[0];
    *(uint32_t *)(fake_list + (family >= 3 ? 0x1d4 : 0x1e0)) = top;
    *(uint32_t *)(fake_view + 0x140) = top;
    state.ops.popup_tab_previous = state.ops.popup_categorized_previous = popup_previous;
    state.ops.popup_tab_next = state.ops.popup_categorized_next = popup_next;
    a7m3_menu_receiver_setting_entry(fake_view);
}
static int send_popup(uint32_t family, uint32_t index, uint32_t phase, uint32_t type) {
    test_event e = {phase, 0, 0};
    void *receiver = fixture_popup(family) + (type == 1 ? POPUP_LABEL_OFFSET : POPUP_ICON_OFFSET) +
        index * (type == 1 ? POPUP_LABEL_STRIDE : POPUP_ICON_STRIDE);
    return a7m3_menu_receiver_popup_claim(receiver, &e, type);
}

static int category_pointer_test(void) {
    static const uint32_t ids[] = { 0x97,0x9a,0x98,0xbe,0x11,0xaf };
    setup_popup(4,0,3);
    category_view_manager = fake_manager;
    *(void **)(fake_manager+32) = fake_slots;
    *(uint32_t *)fake_manager = 7;
    for (uint32_t i=0; i<6; ++i) {
        *(void **)(fake_slots+16*i+4) = i==5 ? fake_view : fake_manager;
        *(uint32_t *)(fake_slots+16*i+8) = ids[i];
        float *rect=(float *)(fixture_popup(4)+POPUP_LABEL_OFFSET+i*POPUP_LABEL_STRIDE+0x90);
        rect[0]=124; rect[1]=95+50*(float)i; rect[2]=400; rect[3]=48;
    }
    CHECK(!a7m3_menu_categorized_pointer(1,110,150));
    CHECK(!a7m3_menu_categorized_pointer(1,150,144));
    CHECK(!a7m3_menu_categorized_pointer(1,325,270));
    capture_owner=fake_manager;
    CHECK(!a7m3_menu_categorized_pointer(1,325,170));
    capture_owner=NULL;
    for (int i=0;i<4;++i) {
        CHECK(a7m3_menu_categorized_pointer(1,325,170));
        CHECK(a7m3_menu_categorized_pointer(3,325,137));
        CHECK(a7m3_menu_categorized_pointer(2,325,110));
        CHECK(read_u32(fake_view,0x140)==(uint32_t)i+1 && event_push_calls==0);
    }
    CHECK(fixture_popup(4)[POPUP_STATE_OFFSET+0xc]==2);
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    CHECK(a7m3_menu_categorized_pointer(2,325,180));
    CHECK(read_u32(fake_view,0x140)==3 && event_push_calls==0);
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    CHECK(a7m3_menu_categorized_pointer(3,400,140));
    CHECK(a7m3_menu_categorized_pointer(2,325,110) && event_push_calls==0);
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    *(void **)(fake_slots+16*6+4)=fake_manager;
    *(uint32_t *)(fake_slots+16*6+8)=0x72;
    CHECK(a7m3_menu_categorized_pointer(2,325,180));
    CHECK(!a7m3_menu_categorized_pointer(1,325,110));
    CHECK(read_u32(fake_view,0x140)==3 && event_push_calls==0);
    *(void **)(fake_slots+16*6+4)=NULL;
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    caution_active=1;
    CHECK(a7m3_menu_categorized_pointer(2,325,110) && event_push_calls==0);
    caution_active=0;
    popup_nodes[2].gray=1;
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    CHECK(a7m3_menu_categorized_pointer(2,325,110) && event_push_calls==0);
    popup_nodes[2].gray=0;
    CHECK(a7m3_menu_categorized_pointer(1,325,110));
    CHECK(a7m3_menu_categorized_pointer(2,325,110));
    CHECK(read_u32(fake_view,0x140)==2 && event_push_calls==1);
    CHECK(!a7m3_menu_categorized_pointer(2,325,110) && event_push_calls==1);
    return 0;
}

static uint32_t fixture_pending_refresh(void) {
    static const uint32_t ids[] = {0x97, 0x9a, 0x98, 0xbe, 0x11, 0xaf};
    reset_fixture(1);
    memset(fake_slots, 0, sizeof fake_slots);
    category_view_manager = fake_manager;
    *(void **)(fake_manager + 32) = fake_slots;
    *(uint32_t *)fake_manager = 7;
    for (uint32_t i = 0; i < 6; ++i) {
        *(void **)(fake_slots + 16 * i + 4) = i == 5 ? fake_view : fake_manager;
        *(uint32_t *)(fake_slots + 16 * i + 8) = ids[i];
        float *rect = (float *)(row_button(1, i) + 0x90);
        rect[0] = 17.0f;
        rect[1] = 126.0f + 50.0f * (float)i;
        rect[2] = 606.0f;
        rect[3] = 48.0f;
    }
    a7m3_menu_receiver_setting_entry(fake_view);
    return state.generation;
}

static int test_refresh_activation(void) {
    a7m3_menu_receiver_status s;
    uint32_t gen = fixture_pending_refresh();
    CHECK(state.pending && !state.attached && !state.list);
    CHECK(!menu_receiver_activate_after_refresh(fake_manager, fake_list, 1, gen));
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_manager, 1, gen));
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 3, gen));
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen - 1));
    receiver_host_tid = 2;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    receiver_host_tid = 1;
    *(uint32_t *)(fake_view + 4) = 5;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    *(uint32_t *)(fake_view + 4) = 1;
    widget_ready = 0;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    widget_ready = 1;
    *(void **)(fake_slots + 16 * 6 + 4) = fake_manager;
    *(uint32_t *)(fake_slots + 16 * 6 + 8) = 0x23;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    *(void **)(fake_slots + 16 * 6 + 4) = NULL;
    caution_active = 1;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    caution_active = 0;
    capture_owner = fake_manager;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    capture_owner = NULL;
    root_node.selected = 2;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    root_node.selected = 1;
    *(uint32_t *)(fake_view + 0x184) = (uint32_t)(uintptr_t)&level_node;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    *(uint32_t *)(fake_view + 0x184) = (uint32_t)(uintptr_t)&root_node;
    fixture_popup(1)[POPUP_STATE_OFFSET + 0xe] = 1;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    fixture_popup(1)[POPUP_STATE_OFFSET + 0xe] = 0;
    fake_view[0x194] = 1;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    fake_view[0x194] = 0;
    *(float *)(row_button(1, 1) + 0x98) = 0.0f;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    *(float *)(row_button(1, 1) + 0x98) = 606.0f;
    *(float *)(row_button(1, 1) + 0x94) = 130.0f;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    *(float *)(row_button(1, 1) + 0x94) = 176.0f;
    refresh_wrong_parent = 1;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    refresh_wrong_parent = 0;
    refresh_move_row = 1;
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    CHECK(state.pending && !state.list && !state.attached && state.generation == gen);
    CHECK(a7m3_menu_receiver_get_status(&s, sizeof s) && !s.active && !s.list);
    fake_refresh_tab(fake_list);
    CHECK(refresh_tab_calls == 1 && menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    CHECK(a7m3_menu_receiver_get_status(&s, sizeof s) && s.active &&
          s.list == (uintptr_t)fake_list && s.view == (uintptr_t)fake_view &&
          s.ui_tid == 1 && s.generation == gen + 1);
    CHECK(!menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen + 1));
    CHECK(capture_set_calls == 0 && select_calls == 0 && event_push_calls == 0);
    a7m3_menu_receiver_setting_exit(fake_view);
    CHECK(a7m3_menu_receiver_get_status(&s, sizeof s) && !s.list && !s.active);
    puts("refresh activation fixture: exact pending owner, scene, model and two-pass layout");
    return 0;
}

static int test_return_foreground(void) {
    uint32_t gen = fixture_pending_refresh();
    fake_refresh_tab(fake_list);
    CHECK(menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    CHECK(menu_receiver_return_foreground(fake_view, fake_list));
    CHECK(!menu_receiver_return_foreground(fake_manager, fake_list));
    CHECK(!menu_receiver_return_foreground(fake_view, fake_manager));

    *(void **)(fake_slots + 16*6 + 4) = fake_manager;
    *(uint32_t *)(fake_slots + 16*6 + 8) = 0x72;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    *(void **)(fake_slots + 16*6 + 4) = NULL;

    caution_active = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    caution_active = 0;
    feedback_caution_active = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    feedback_caution_active = 0;
    for (int mouse = 0; mouse < 4; ++mouse) {
        forced_capture_mouse = mouse;
        CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    }
    forced_capture_mouse = -1;
    state.tap.active = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    state.tap.active = 0;
    state.swipe.active = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    state.swipe.active = 0;
    state.header.active = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    state.header.active = 0;

    widget_ready = 0;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    widget_ready = 1;
    *(void **)(fake_view + 0x184) = &level_node;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    *(void **)(fake_view + 0x184) = &root_node;
    fixture_popup(1)[POPUP_STATE_OFFSET + 0xe] = 1;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    fixture_popup(1)[POPUP_STATE_OFFSET + 0xe] = 0;
    receiver_host_tid = 2;
    CHECK(!menu_receiver_return_foreground(fake_view, fake_list));
    receiver_host_tid = 1;
    CHECK(menu_receiver_return_foreground(fake_view, fake_list));

    /* Exact closed-popup transient observed in the private PC guest. */
    *(uint32_t *)(fake_view + 0x130) = 2;
    *(uint32_t *)(fake_list + 0x1c4) = 3;
    void *popup = fixture_popup(2);
    CHECK(menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation+1));
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,fake_list,state.generation));
    fixture_popup(2)[POPUP_STATE_OFFSET+0xe] = 1;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    fixture_popup(2)[POPUP_STATE_OFFSET+0xe] = 0;
    *(void **)(fake_view+0x184) = &level_node;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    *(void **)(fake_view+0x184) = &root_node;
    parent_node.selected = 0;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    parent_node.selected = 1;
    caution_active = 1;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    caution_active = 0;
    feedback_caution_active = 1;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    feedback_caution_active = 0;
    for (int mouse = 0;mouse < 4;++mouse) {
        forced_capture_mouse = mouse;
        CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    }
    forced_capture_mouse = -1;
    state.tap.active = 1;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    state.tap.active = 0;
    *(uint32_t *)(fake_list+0x1c4) = 2;
    CHECK(!menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    *(uint32_t *)(fake_list+0x1c4) = 3;
    CHECK(menu_receiver_return_close_foreground(fake_view,fake_list,popup,state.generation));
    a7m3_menu_return_model closed={0},stable={0};
    CHECK(menu_receiver_return_close_model(fake_view,fake_list,popup,
                                           state.generation,&closed));
    CHECK(closed.root==(uintptr_t)&root_node &&
          closed.parent==(uintptr_t)&parent_node &&
          closed.item==(uintptr_t)&row_nodes[0] && closed.selected==1);
    *(uint32_t *)(fake_view+0x130)=1;
    *(uint32_t *)(fake_list+0x1c4)=2;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==1);
    CHECK(stable.root==closed.root && stable.parent==closed.parent &&
          stable.item==closed.item && stable.selected==closed.selected);
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          4,4,&stable)==0);
    row_nodes[1].gray=1;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==0);
    row_nodes[1].gray=0;
    float *overlap_bounds=(float *)(row_button(1,2)+0x90);
    float original_top=overlap_bounds[1];
    overlap_bounds[1]=176.0f;
    row_nodes[2].gray=1;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==-1);
    overlap_bounds[1]=original_top;
    row_nodes[2].gray=0;
    caution_active=1;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==-1);
    caution_active=0;
    forced_capture_mouse=3;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==-1);
    forced_capture_mouse=-1;
    float *row_bounds=(float *)(row_button(1,1)+0x90);
    row_bounds[2]=0.0f;
    CHECK(menu_receiver_return_stable_row(fake_view,fake_list,state.generation,
                                          320,200,&stable)==-1);
    row_bounds[2]=606.0f;
    puts("popup return foreground fixture: exact owner, scene, modal, four captures, gesture and model guards");
    return 0;
}

static unsigned char header_group_table;
static test_node header_target_node, header_changed_target;
static unsigned header_local_samples;
static unsigned header_midread_change;

static unsigned char *header_fixture_icon(unsigned index, unsigned member) {
    return fake_list + (member ? A7M3_HEADER_ICON_B : A7M3_HEADER_ICON_A) +
        index * A7M3_HEADER_STRIDE;
}

static int fixture_header_local_hit(void *widget, const float point[2]) {
    float *rect = (float *)((unsigned char *)widget + 0x90u);
    ++header_local_samples;
    if (header_local_samples == 12u) {
        if (header_midread_change == 1u) {
            float *first = (float *)(header_fixture_icon(0, 0) + 0x90u);
            first[0] += 1.0f;
        } else if (header_midread_change == 2u) {
            root_node.child[4] = &header_changed_target;
        } else if (header_midread_change == 3u) {
            ++state.generation;
        } else if (header_midread_change == 4u) {
            forced_capture_mouse = 2;
        } else if (header_midread_change == 5u) {
            *(uint32_t *)(header_fixture_icon(0, 0) + 0x130u) = 1u;
        }
    }
    return point[0] >= rect[0] && point[0] < rect[0] + rect[2] &&
        point[1] >= rect[1] && point[1] < rect[1] + rect[3];
}

static int test_header_prepress(void) {
    uint32_t gen = fixture_pending_refresh();
    CHECK(menu_receiver_activate_after_refresh(fake_view, fake_list, 1, gen));
    unsigned char *group = fake_list + 0x628u;
    init_widget(group, &header_group_table, 2);
    for (unsigned i = 0; i < 6; ++i) {
        for (unsigned member = 0; member < 2; ++member) {
            unsigned char *icon = header_fixture_icon(i, member);
            init_widget(icon, &vtable_header_icon, 2);
            float *rect = (float *)(icon + 0x90u);
            rect[0] = 18.0f + (float)i * 86.0f;
            rect[1] = 6.0f;
            rect[2] = 72.0f;
            rect[3] = 56.0f;
        }
    }
    state.ops.widget_is_hit = fixture_header_local_hit;
    root_node.child[4] = &header_target_node;
    header_target_node.gray = 0;
    a7m3_menu_return_model row = {0};
    test_event down = {5, 0, 0};
    CHECK(menu_receiver_return_stable_row(fake_view, fake_list, state.generation, 408, 30, &row) == 0);
    CHECK(!a7m3_menu_receiver_header_icon_claim(header_fixture_icon(4, 0), &down));

#define HEADER_AT(x, y) menu_receiver_header_prepress_eligible( \
    fake_view, fake_list, state.generation, (x), (y), &header_group_table)
    header_local_samples = header_midread_change = 0;
    CHECK(HEADER_AT(408, 30) && header_local_samples == 24);
    CHECK(capture_set_calls == 0 && select_calls == 0 && ordinary_nav_calls == 0 && event_push_calls == 0);
    CHECK(group[0x21] == 2 && header_fixture_icon(4, 0)[0x21] == 2);
    CHECK(!HEADER_AT(56, 30) && !HEADER_AT(95, 30) && !HEADER_AT(408, 85));
    CHECK(!HEADER_AT(-1, 30) && !HEADER_AT(640, 30));
    header_target_node.gray = 1;
    CHECK(!HEADER_AT(408, 30));
    header_target_node.gray = 0;
    header_fixture_icon(4, 0)[0x21] = 3;
    CHECK(HEADER_AT(408, 30));
    header_fixture_icon(4, 1)[0x21] = 3;
    CHECK(!HEADER_AT(408, 30));
    header_fixture_icon(4, 0)[0x21] = header_fixture_icon(4, 1)[0x21] = 2;
    float *adjacent = (float *)(header_fixture_icon(3, 0) + 0x90u);
    adjacent[0] = 375.0f;
    CHECK(!HEADER_AT(408, 30));
    adjacent[0] = 276.0f;
    adjacent[2] = 0.0f;
    CHECK(!HEADER_AT(408, 30));
    adjacent[2] = 72.0f;

    CHECK(!menu_receiver_header_prepress_eligible(fake_view, fake_list, gen, 408, 30, &header_group_table));
    CHECK(!menu_receiver_header_prepress_eligible(fake_view, fake_list, state.generation, 408, 30, &vtable_tab));
    CHECK(!menu_receiver_header_prepress_eligible(fake_manager, fake_list, state.generation, 408, 30, &header_group_table));
    CHECK(!menu_receiver_header_prepress_eligible(fake_view, fake_manager, state.generation, 408, 30, &header_group_table));
    group[0x21] = 0;
    CHECK(!HEADER_AT(408, 30));
    group[0x21] = 3;
    CHECK(!HEADER_AT(408, 30));
    group[0x21] = 2;
    unsigned char *first = header_fixture_icon(0, 0);
    init_widget(first, &vtable_icon, 2);
    CHECK(!HEADER_AT(408, 30));
    init_widget(first, &vtable_header_icon, 2);
    *(void **)(first + 0x1c) = NULL;
    CHECK(!HEADER_AT(408, 30));
    *(void **)(first + 0x1c) = first;

    receiver_host_tid = 2;
    CHECK(!HEADER_AT(408, 30));
    receiver_host_tid = 1;
    fake_view[0x194] = 1;
    CHECK(!HEADER_AT(408, 30));
    fake_view[0x194] = 0;
    *(uint32_t *)(fake_list + 0x1c4) = 3;
    CHECK(!HEADER_AT(408, 30));
    *(uint32_t *)(fake_list + 0x1c4) = 2;
    *(uint32_t *)(fake_list + 0x1d4) = 2;
    CHECK(!HEADER_AT(408, 30));
    *(uint32_t *)(fake_list + 0x1d4) = 1;
    level_node.selected = 4;
    CHECK(!HEADER_AT(408, 30));
    level_node.selected = 1;
    *(void **)(fake_view + 0x184) = &level_node;
    CHECK(!HEADER_AT(408, 30));
    *(void **)(fake_view + 0x184) = &root_node;
    fixture_popup(1)[POPUP_STATE_OFFSET + 0x0e] = 1;
    CHECK(!HEADER_AT(408, 30));
    fixture_popup(1)[POPUP_STATE_OFFSET + 0x0e] = 0;
    caution_active = 1;
    CHECK(!HEADER_AT(408, 30));
    caution_active = 0;
    *(void **)(fake_slots + 16 * 6 + 4) = fake_manager;
    *(uint32_t *)(fake_slots + 16 * 6 + 8) = 0x72;
    CHECK(!HEADER_AT(408, 30));
    *(uint32_t *)(fake_slots + 16 * 6 + 8) = 0x16;
    CHECK(!HEADER_AT(408, 30));
    *(void **)(fake_slots + 16 * 6 + 4) = NULL;
    for (int mouse = 0; mouse < 4; ++mouse) {
        forced_capture_mouse = mouse;
        CHECK(!HEADER_AT(408, 30));
    }
    forced_capture_mouse = -1;
    state.header.active = 1;
    CHECK(!HEADER_AT(408, 30));
    state.header.active = 0;
    state.tap.active = 1;
    CHECK(!HEADER_AT(408, 30));
    state.tap.active = 0;
    state.swipe.active = 1;
    CHECK(!HEADER_AT(408, 30));
    state.swipe.active = 0;
    category_contact.active = 1;
    CHECK(!HEADER_AT(408, 30));
    category_contact.active = 0;

    for (unsigned changed = 1; changed <= 5; ++changed) {
        header_local_samples = 0;
        header_midread_change = changed;
        CHECK(!HEADER_AT(408, 30));
        *(float *)(first + 0x90u) = 18.0f;
        *(uint32_t *)(first + 0x130u) = 0;
        root_node.child[4] = &header_target_node;
        forced_capture_mouse = -1;
    }
    header_local_samples = header_midread_change = 0;
    CHECK(HEADER_AT(408, 30));
    CHECK(capture_set_calls == 0 && select_calls == 0 && ordinary_nav_calls == 0 && event_push_calls == 0);
    puts("header prepress fixture: mode-2 missed contact, exact live geometry/model, foreground and no routing writes");
#undef HEADER_AT
    return 0;
}

static int test_popup_prepress(void) {
    static const uint32_t ids[] = {0x97,0x9a,0x98,0xbe,0x11,0xaf};
    void *popup=NULL,*model=NULL;
    unsigned char *p;
    setup_popup(2,0,3);
    p=fixture_popup(2);
    category_view_manager=fake_manager;
    memset(fake_slots,0,sizeof fake_slots);
    memset(fake_manager,0,sizeof fake_manager);
    *(uint32_t *)fake_manager=6;
    *(void **)(fake_manager+32)=fake_slots;
    for (unsigned i=0;i<6;i++) {
        *(void **)(fake_slots+16*i+4)=i==5?fake_view:fake_manager;
        *(uint32_t *)(fake_slots+16*i+8)=ids[i];
        unsigned char *label=p+POPUP_LABEL_OFFSET+i*POPUP_LABEL_STRIDE;
        float rect[4]={124.0f,95.0f+50.0f*(float)i,400.0f,48.0f};
        memcpy(label+0x90,rect,sizeof rect);
    }
    CHECK(send_popup(2,0,5,1)==1);
    CHECK(a7m3_menu_receiver_cancel_input(fake_view));
#define ELIG(X,Y) menu_receiver_popup_prepress_eligible(fake_view,fake_list,\
    state.generation,(X),(Y),&popup,&model)
    CHECK(ELIG(200,120) && popup==p && model==&row_nodes[0]);
    CHECK(ELIG(200,170));
    CHECK(!ELIG(200,350));
    CHECK(!menu_receiver_popup_prepress_eligible(fake_view,fake_list,
        state.generation+1,200,120,&popup,&model));
    CHECK(!menu_receiver_popup_prepress_eligible(fake_manager,fake_list,
        state.generation,200,120,&popup,&model));
    popup_nodes[0].gray=1;CHECK(!ELIG(200,120));popup_nodes[0].gray=0;
    forced_capture_mouse=3;CHECK(!ELIG(200,120));forced_capture_mouse=-1;
    state.swipe.active=1;CHECK(!ELIG(200,120));state.swipe.active=0;
    caution_active=1;CHECK(!ELIG(200,120));caution_active=0;
    *(void **)(p+POPUP_STATE_OFFSET+0x10)=&row_nodes[1];
    CHECK(!ELIG(200,120));
    *(void **)(p+POPUP_STATE_OFFSET+0x10)=&row_nodes[0];
    *(uint32_t *)(fake_view+0x130)=1;CHECK(!ELIG(200,120));
    *(uint32_t *)(fake_view+0x130)=2;
    p[POPUP_STATE_OFFSET+0xe]=0;CHECK(!ELIG(200,120));
    p[POPUP_STATE_OFFSET+0xe]=1;
    *(unsigned char *)(p+POPUP_LABEL_OFFSET+0x21)=3;
    CHECK(!ELIG(200,120));
    *(unsigned char *)(p+POPUP_LABEL_OFFSET+0x21)=0;
    float *rect=(float *)(p+POPUP_LABEL_OFFSET+0x90);
    rect[2]=0.0f;CHECK(!ELIG(200,120));rect[2]=400.0f;
    float *second=(float *)(p+POPUP_LABEL_OFFSET+POPUP_LABEL_STRIDE+0x90);
    second[1]=100.0f;CHECK(!ELIG(200,120));second[1]=145.0f;
    receiver_host_tid=2;CHECK(!ELIG(200,120));receiver_host_tid=1;
    CHECK(ELIG(200,120));
#undef ELIG
    puts("popup prepress fixture: exact enabled label, foreground, model, capture and scene");
    return 0;
}

static int test_blocked_rows(void) {
    for (uint32_t family = 1; family <= 3; family += 2) {
        reset_fixture(family);
        a7m3_menu_receiver_setting_entry(fake_view);
        state.ops.mouse_position = receiver_mouse_position_local;
        pointer_x = 320;
        pointer_y = 200;

        fixture_extra_view(1);
        send_container(family, 1, 5);
        send_container(family, 1, 6);
        CHECK(state.pending && !state.attached && !state.tap.active && !state.swipe.active);
        CHECK(event_factory_calls == 0 && !capture_owner && stock_event_calls == 0);

        fixture_extra_view(0);
        send_container(family, 1, 5);
        CHECK(capture_owner == row_container(family, 1));
        fixture_extra_view(1);
        capture_owner = overlay_widget;
        int before_cancel = capture_set_calls;
        send_container(family, 1, 2);
        send_container(family, 1, 6);
        CHECK(capture_owner == overlay_widget && capture_set_calls == before_cancel);
        CHECK(!state.tap.active && !state.swipe.active && event_factory_calls == 0);

        fixture_extra_view(0);
        capture_owner = NULL;
        send_container(family, 1, 5);
        send_container(family, 1, 6);
        CHECK(!capture_owner && select_calls == 1 && event_push_calls == 1 && stock_event_calls == 0);
    }
    return 0;
}

static void popup_next_into_overlay(void *view) {
    popup_next(view);
    fixture_extra_view(1);
}

static int test_blocked_popups(void) {
    for (uint32_t family = 2; family <= 4; family += 2) {
        for (uint32_t type = 1; type <= 2; ++type) {
            setup_popup(family, 0, 3);
            state.ops.mouse_position = receiver_mouse_position_local;
            pointer_x = 320;
            pointer_y = 120;
            fixture_extra_view(1);
            CHECK(send_popup(family, 0, 5, type) == 1);
            CHECK(send_popup(family, 0, 6, type) == 1);
            CHECK(!capture_owner && event_factory_calls == 0 && state.pending);
            CHECK(!a7m3_menu_receiver_popup_claim(overlay_widget, &(test_event){5, 0, 0}, type));

            fixture_extra_view(0);
            CHECK(send_popup(family, 0, 5, type) == 1 && capture_owner);
            fixture_extra_view(1);
            CHECK(send_popup(family, 0, 6, type) == 1);
            CHECK(!capture_owner && !state.tap.active && !state.swipe.active && event_factory_calls == 0);

            fixture_extra_view(0);
            CHECK(send_popup(family, 0, 5, type) == 1);
            CHECK(send_popup(family, 0, 6, type) == 1);
            CHECK(!capture_owner && event_push_calls == 1);
        }
    }

    setup_popup(2, 0, 3);
    state.ops.mouse_position = receiver_mouse_position_local;
    state.ops.popup_tab_next = popup_next_into_overlay;
    pointer_x = 320;
    pointer_y = 170;
    CHECK(send_popup(2, 1, 5, 1) == 1);
    CHECK(send_popup(2, 1, 6, 1) == 1);
    CHECK(read_u32(fake_view, 0x140u) == 1 && event_factory_calls == 0 && popup_refresh_calls == 0);
    CHECK(!state.tap.active && !state.swipe.active && !capture_owner);
    return 0;
}

static int test_blocked_headers(void) {
    for (int via_icon = 0; via_icon <= 1; ++via_icon) {
        for (int via_caution_service = 0; via_caution_service <= 1; ++via_caution_service) {
            test_event down = {5, 0, 0}, up = {6, 0, 0}, other_lane = {6, 2, 0};
            reset_fixture(1);
            a7m3_menu_receiver_setting_entry(fake_view);
            state.ops.mouse_position = receiver_mouse_position_local;
            header_nav_mode = 1;
            header_hit_slot = 3;
            pointer_x = 300;
            pointer_y = 20;
            void *receiver = via_icon ? header_fixture_icon(3, 0) : fake_list;
            int (*dispatch)(void *, const void *) = via_icon ? a7m3_menu_receiver_header_icon_claim :
                a7m3_menu_receiver_list_header_claim;

            fixture_extra_view(!via_caution_service);
            caution_active = via_caution_service ? 1u : 0u;
            CHECK(!dispatch(receiver, &down));
            CHECK(state.pending && !capture_owner && ordinary_nav_calls == 0);
            if (!via_icon) {
                a7m3_menu_receiver_list_header_event(fake_list, &down);
                CHECK(stock_event_calls == 1);
            }

            fixture_extra_view(0);
            caution_active = 0;
            CHECK(dispatch(receiver, &down) == 1 && capture_owner == receiver);
            fixture_extra_view(!via_caution_service);
            caution_active = via_caution_service ? 1u : 0u;
            capture_owner = overlay_widget;
            int before_cancel = capture_set_calls;
            CHECK(!dispatch(receiver, &other_lane));
            CHECK(!a7m3_menu_receiver_header_icon_claim(overlay_widget, &up));
            CHECK(state.header.active && capture_owner == overlay_widget);
            CHECK(dispatch(receiver, &up) == 1);
            CHECK(!state.header.active && capture_owner == overlay_widget && capture_set_calls == before_cancel);
            CHECK(ordinary_nav_calls == 0 && event_factory_calls == 0);

            fixture_extra_view(0);
            caution_active = 0;
            capture_owner = NULL;
            CHECK(dispatch(receiver, &down) == 1 && dispatch(receiver, &up) == 1);
            CHECK(ordinary_nav_calls > 0 && !capture_owner && !state.header.active && event_push_calls == 0);
        }
    }
    return 0;
}

static void *reject_enter_factory(uint32_t event, unsigned char priority) {
    (void)event;
    (void)priority;
    ++event_factory_calls;
    return NULL;
}

static int test_modal_factory_and_resume(void) {
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    state.ops.event_factory = reject_enter_factory;
    pointer_x = 320;
    pointer_y = 150;
    send_container(1, 0, 5);
    send_container(1, 0, 6);
    CHECK(!capture_owner && event_factory_calls == 1 && event_push_calls == 0 && stock_event_calls == 0);

    /* The cached pointer is deliberately unsuitable for dereferencing. The
     * current native list is returned by the original getter in the fixture. */
    void *stale = (void *)(uintptr_t)0x1000u;
    state.list = stale;
    uint32_t generation = state.generation;
    header_hit_slot = 3;
    header_nav_mode = 1;
    pointer_x = 300;
    pointer_y = 20;
    unsigned char *icon = header_fixture_icon(3, 0);
    test_event down = {5, 0, 0}, up = {6, 0, 0};
    fixture_extra_view(1);
    CHECK(!a7m3_menu_receiver_header_icon_claim(icon, &down));
    CHECK(state.list == stale && state.generation == generation && !capture_owner);

    fixture_extra_view(0);
    CHECK(a7m3_menu_receiver_header_icon_claim(icon, &down) == 1);
    CHECK(state.list == fake_list && state.generation == generation + 1u && capture_owner == icon);
    CHECK(a7m3_menu_receiver_header_icon_claim(icon, &up) == 1);
    CHECK(!capture_owner && ordinary_nav_calls > 0 && event_factory_calls == 1 && event_push_calls == 0);
    return 0;
}

int main(void) {
    test_event down = {5, 0, 0};
    test_event unknown = {99, 0, 0};
    void *row;
    void *button;
    int stock_before;

    CHECK(test_refresh_activation() == 0);
    CHECK(test_return_foreground() == 0);
    CHECK(test_header_prepress() == 0);
    CHECK(test_popup_prepress() == 0);
    CHECK(test_blocked_rows() == 0);
    CHECK(test_blocked_popups() == 0);
    CHECK(test_blocked_headers() == 0);
    CHECK(test_modal_factory_and_resume() == 0);
    puts("menu modal foreground: all native families, exact cancellation, foreign capture and cached list resume");
    reset_fixture(1);
    row = row_container(1, 2);
    button = row_button(1, 2);

    /* No active menu registration: fallback to stock exactly once. */
    a7m3_menu_receiver_container_event(row, &down);
    CHECK(stock_event_calls == 1 && last_stock_row == row);
    CHECK(last_stock_event == &down);

    widget_ready = 0;
    a7m3_menu_receiver_setting_entry(fake_view);
    CHECK(entry_calls == 1);
    CHECK(state.pending == 1 && state.attached == 0 && state.list == NULL);
    a7m3_menu_receiver_container_event(row, &down);
    CHECK(stock_event_calls == 2 && state.pending == 1);

    widget_ready = 1;
    stock_before = stock_event_calls;
    send_container(1, 2, 5);
    CHECK(stock_event_calls == stock_before);
    CHECK(state.pending == 0 && state.attached == 1 && state.tap.active == 1);
    CHECK(capture_owner == row && display_on_button_calls == 0);
    CHECK(last_display_object == row);
    CHECK(*((unsigned char *)button + 0x21) == 2);
    send_container(1, 2, 6);
    CHECK(stock_event_calls == stock_before);
    CHECK(parent_node.selected == 3 && select_calls == 1);
    CHECK(refresh_tab_calls == 1 && event_push_calls == 1);
    CHECK(state.tap.active == 0 && capture_owner == NULL);

    /* The embedded stock GEN_Button is not this narrow receiver. */
    a7m3_menu_receiver_container_event(button, &down);
    CHECK(stock_event_calls == stock_before + 1);
    CHECK(last_stock_row == button && last_stock_event == &down);

    /* Unknown events on an exact owned row are claimed, not double-dispatched. */
    stock_before = stock_event_calls;
    a7m3_menu_receiver_container_event(row, &unknown);
    CHECK(stock_event_calls == stock_before && event_push_calls == 1);

    /* Ownership wins over a temporarily wrong container mode, but no action. */
    *((unsigned char *)row + 0x21) = 2;
    send_container(1, 2, 5);
    CHECK(stock_event_calls == stock_before && state.tap.active == 0);
    CHECK(select_calls == 1 && event_push_calls == 1);
    *((unsigned char *)row + 0x21) = 0;
    CHECK(a7m3_menu_receiver_cancel_input(fake_view) == 1);
    CHECK(state.swipe.active == 0 && capture_owner == NULL);

    /* Exact ownership also wins over a temporarily ineligible list/modal
     * mode; the action is rejected without falling through to stock. */
    *(uint32_t *)(fake_list + 0x1c4) = 99;
    send_container(1, 4, 5);
    CHECK(stock_event_calls == stock_before);
    CHECK(select_calls == 1 && event_push_calls == 1 && capture_owner == NULL);
    *(uint32_t *)(fake_list + 0x1c4) = 2;

    /* Gray menu rows are owned but never select, capture or submit. */
    row_nodes[3].gray = 1;
    send_container(1, 3, 5);
    CHECK(stock_event_calls == stock_before);
    CHECK(select_calls == 1 && event_push_calls == 1 && capture_owner == NULL);

    /* Wrong thread cannot claim and therefore falls back exactly once. */
    receiver_host_tid = 2;
    send_container(1, 4, 5);
    CHECK(stock_event_calls == stock_before + 1);
    receiver_host_tid = 1;
    stock_before = stock_event_calls;

    /* Reentrant exact-row dispatch is claimed without stock or duplicate commit. */
    reenter_from_position = 1;
    send_container(1, 1, 5);
    CHECK(stock_event_calls == stock_before && state.tap.active == 1);
    send_container(1, 1, 6);
    CHECK(stock_event_calls == stock_before);
    CHECK(event_push_calls == 2);

    /* Exit releases owned capture before forwarding to stock Exit. */
    send_container(1, 0, 5);
    CHECK(state.tap.active == 1 && capture_owner == row_container(1, 0));
    a7m3_menu_receiver_setting_exit(fake_view);
    CHECK(release_order && exit_order > release_order);
    CHECK(capture_owner == NULL && exit_calls == 1 && state.view == NULL);

    /* Categorized geometry remains an offline candidate. */
    reset_fixture(3);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(3, 4, 5);
    send_container(3, 4, 6);
    CHECK(parent_node.selected == 5 && refresh_categorized_calls == 1);
    CHECK(event_push_calls == 1 && display_on_button_calls == 0);

    /* Family 3 has seven real containers: list+0x3118+i*0x10a8.  Its final
     * row is selectable, while an inactive seventh row and a tab-family
     * lookalike do not escape into an unbounded claim. */
    reset_fixture(3);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(3, 6, 5);
    send_container(3, 6, 6);
    CHECK(parent_node.selected == 7 && refresh_categorized_calls == 1 &&
          event_push_calls == 1);
    *((unsigned char *)row_container(3, 6) + 0x21) = 2;
    send_container(3, 6, 5);
    CHECK(parent_node.selected == 7 && event_push_calls == 1 &&
          stock_event_calls == 0);
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(3, 6, 5);
    CHECK(stock_event_calls == 1);

    /* The isolated tap core is intentionally asymmetric: only categorized
     * rows gain slot 6; Tab and generic/global views remain bounded at six. */
    {
        tap_target target = { TAP_CATEGORIZED, 1, 1, 1, 1, 6 };
        tap_state local_tap = {0};
        uint32_t local_slot = UINT32_MAX;
        CHECK(tap_handle(&local_tap, TAP_DOWN, 0, 0, 0, 0, &target, 24,
                         NULL, NULL) == TAP_TRACKING);
        target.view = TAP_TAB;
        CHECK(tap_handle(&(tap_state){0}, TAP_DOWN, 0, 0, 0, 0, &target, 24,
                         NULL, NULL) == TAP_PASS);
        target.view = TAP_GLOBAL;
        CHECK(tap_handle(&(tap_state){0}, TAP_DOWN, 0, 0, 0, 0, &target, 24,
                         NULL, NULL) == TAP_PASS);
        CHECK(tap_404_row_slot(TAP_CATEGORIZED, UINT32_C(0x10000000),
              UINT32_C(0x10000000) + CATEGORIZED_ROW_OFFSET +
              6 * ROW_STRIDE, &local_slot) == 1 && local_slot == 6);
        CHECK(tap_404_row_slot(TAP_CATEGORIZED, UINT32_C(0x10000000),
              UINT32_C(0x10000000) + CATEGORIZED_ROW_OFFSET +
              7 * ROW_STRIDE, &local_slot) == 0);
    }

    /* A list-class bridge is optional linkage, but its claim itself is
     * usable offline: it activates from pending, uses original child isHit,
     * releases its one capture before each stock wrapper, and commits no row. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    header_nav_mode = 1;
    header_hit_slot = 4;
    pointer_x = 400; pointer_y = 20;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 1);
    CHECK(state.attached == 1 && state.header.active == 1 &&
          capture_owner == fake_list && event_push_calls == 0);
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list,
          &(test_event){6, 0, 0}) == 1);
    CHECK(state.header.active == 0 && capture_owner == NULL &&
          *(uint32_t *)(fake_list + 0x1d4) == 5 && event_push_calls == 0);
    CHECK(ordinary_nav_calls == 12 && level_node.selected == 1 &&
          *(uint32_t *)(fake_view + 0x140) == UINT32_MAX);
    header_hit_slot = 5;
    pointer_x = 500; pointer_y = 20;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 1);
    pointer_x = 540;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list,
          &(test_event){2, 0, 0}) == 1);
    CHECK(state.header.active == 0 && capture_owner == NULL &&
          *(uint32_t *)(fake_list + 0x1d4) == 5 && event_push_calls == 0);
    header_hit_slot = 5;
    pointer_x = 500;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 1);
    caution_active = 1;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list,
          &(test_event){6, 0, 0}) == 1);
    CHECK(state.header.active == 0 && capture_owner == NULL &&
          *(uint32_t *)(fake_list + 0x1d4) == 5);
    caution_active = 0;

    /* Normalized header children are the actual native hit receivers.  The
     * generic icon bridge must call this narrow claim after popup=0; it
     * routes through the list capture and remains correct if later UP is
     * still delivered to the icon rather than its ancestor. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    header_nav_mode = 1;
    header_hit_slot = 3;
    pointer_x = 300; pointer_y = 20;
    CHECK(a7m3_menu_receiver_header_icon_claim(
          fake_list + A7M3_HEADER_ICON_A + 3 * A7M3_HEADER_STRIDE, &down) == 1);
    CHECK(state.attached == 1 && state.header.active == 1 &&
          capture_owner == fake_list + A7M3_HEADER_ICON_A + 3 * A7M3_HEADER_STRIDE &&
          state.header.receiver == (uintptr_t)capture_owner);
    CHECK(a7m3_menu_receiver_header_icon_claim(
          fake_list + A7M3_HEADER_ICON_A + 3 * A7M3_HEADER_STRIDE,
          &(test_event){6, 0, 0}) == 1);
    CHECK(state.header.active == 0 && capture_owner == NULL &&
          *(uint32_t *)(fake_list + 0x1d4) == 4 && event_push_calls == 0);
    *((unsigned char *)fake_list + A7M3_HEADER_ICON_A +
      3 * A7M3_HEADER_STRIDE + 0x21) = 2;
    CHECK(a7m3_menu_receiver_header_icon_claim(
          fake_list + A7M3_HEADER_ICON_A + 3 * A7M3_HEADER_STRIDE, &down) == 0);

    /* The registered owner survived its layout. The new header must refer to
     * the current stock lookup and model before the original tap may resume. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.attached=1;state.pending=0;state.list=&event_token;
    state.ops.mouse_position=receiver_mouse_position_local;
    header_nav_mode=1;header_hit_slot=3;pointer_x=300;pointer_y=20;
    void *new_header=fake_list+A7M3_HEADER_ICON_A+3*A7M3_HEADER_STRIDE;
    uint32_t before_resume=state.generation;
    CHECK(!a7m3_menu_receiver_header_icon_claim(new_header,&(test_event){6,0,0}));
    CHECK(!a7m3_menu_receiver_header_icon_claim(fake_list+0x123,&down));
    CHECK(state.list==&event_token && state.generation==before_resume);
    *(void **)(fake_view + 0x184) = NULL;
    CHECK(!a7m3_menu_receiver_header_icon_claim(new_header, &down));
    CHECK(state.list == &event_token && state.generation == before_resume);
    *(void **)(fake_view + 0x184) = &root_node;
    caution_active=1;
    CHECK(!a7m3_menu_receiver_header_icon_claim(new_header,&down));
    CHECK(state.list==&event_token && state.generation==before_resume);
    caution_active=0;
    CHECK(a7m3_menu_receiver_header_icon_claim(new_header,&down));
    CHECK(state.list==fake_list && state.generation==before_resume+1 && capture_owner==new_header);
    CHECK(a7m3_menu_receiver_header_icon_claim(new_header,&(test_event){6,0,0}));
    CHECK(!capture_owner && *(uint32_t *)(fake_list+0x1d4)==4);

    /* A first press on an ordinary row may also resume this owner. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.attached = 1;
    state.pending = 0;
    state.list = &event_token;
    before_resume = state.generation;
    send_container(1, 2, 5);
    CHECK(state.list == fake_list && state.generation == before_resume + 1);
    send_container(1, 2, 6);
    CHECK(parent_node.selected == 3 && event_push_calls == 1);

    /* Native cache SRNum 1/6 maps to visual 0/5; invalid 0/7 never captures. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    header_nav_mode = 1;
    header_hit_slot = 0;
    pointer_x = 20; pointer_y = 20;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 0);
    CHECK(capture_owner == NULL && event_push_calls == 0);
    *(uint32_t *)(fake_list + 0x1d4) = 6;
    root_node.selected = 6;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 1);
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list,
          &(test_event){6, 0, 0}) == 1);
    CHECK(*(uint32_t *)(fake_list + 0x1d4) == 1 && capture_owner == NULL);
    *(uint32_t *)(fake_list + 0x1d4) = 0;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 0);
    *(uint32_t *)(fake_list + 0x1d4) = 7;
    CHECK(a7m3_menu_receiver_list_header_claim(fake_list, &down) == 0);
    CHECK(capture_owner == NULL && event_push_calls == 0);

    /* Popup families cannot act, but the exact background ordinary row is
     * still claimed so stock cannot activate it through the overlay. */
    reset_fixture(2);
    fake_list[POPUP_OFFSET + POPUP_STATE_OFFSET + 0x0e] = 1;
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(2, 0, 5);
    CHECK(stock_event_calls == 0 && state.pending == 1);

    /* Stock Entry nesting cannot let an outer stale generation rebind. */
    reset_fixture(1);
    entry_reentry_mode = 1;
    a7m3_menu_receiver_setting_entry(fake_view);
    CHECK(entry_calls == 1 && exit_calls == 1);
    CHECK(state.view == NULL && state.pending == 0 && state.attached == 0);

    reset_fixture(1);
    entry_reentry_mode = 2;
    a7m3_menu_receiver_setting_entry(fake_view);
    CHECK(entry_calls == 2 && state.pending == 1);
    send_container(1, 0, 5);
    CHECK(state.attached == 1 && stock_event_calls == 0);

    /* Commit-triggered exit is exactly once and does not rebind old state. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    exit_on_push = 1;
    send_container(1, 1, 5);
    send_container(1, 1, 6);
    CHECK(event_push_calls == 1 && exit_calls == 1);
    CHECK(state.view == NULL && capture_owner == NULL && stock_event_calls == 0);

    /* A native caution may overlay a still-live ordinary menu. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    caution_active = 1;
    send_container(1, 2, 5);
    send_container(1, 2, 6);
    CHECK(select_calls == 0 && event_push_calls == 0 && stock_event_calls == 0);
    CHECK(capture_owner == NULL && state.tap.active == 0);
    /* Closing it restores menu touch through the normal next gesture. */
    caution_active = 0;
    send_container(1, 2, 5);
    send_container(1, 2, 6);
    CHECK(select_calls == 1 && event_push_calls == 1 && parent_node.selected == 3);

    /* Modal opening between down/up cancels our captured gesture. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(1, 2, 5);
    CHECK(state.tap.active && capture_owner == row_container(1, 2));
    caution_active = 1;
    send_container(1, 2, 6);
    CHECK(state.tap.active == 0 && capture_owner == NULL);
    CHECK(select_calls == 0 && event_push_calls == 0 && stock_event_calls == 0);
    caution_active = 0;
    send_container(1, 2, 6);
    CHECK(select_calls == 0 && event_push_calls == 0);

    /* A modal's foreign capture must survive cancellation of our gesture. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(1, 2, 5);
    capture_owner = &event_token;
    caution_active = 1;
    send_container(1, 2, 6);
    CHECK(state.tap.active == 0 && capture_owner == &event_token);
    CHECK(select_calls == 0 && event_push_calls == 0);

    /* Missing native status API fails closed for our exact row. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.caution_active = NULL;
    send_container(1, 2, 5);
    send_container(1, 2, 6);
    CHECK(select_calls == 0 && event_push_calls == 0 && stock_event_calls == 0);
    CHECK(capture_owner == NULL);

    /* Caution opening during stock refresh prevents subsequent confirmation. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(1, 2, 5);
    caution_on_refresh = 1;
    send_container(1, 2, 6);
    CHECK(select_calls == 1 && caution_active == 1 && event_push_calls == 0);
    CHECK(state.tap.active == 0 && capture_owner == NULL);

    /* Alternate stock feedback caution uses its own byte, with mode still 0. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    feedback_caution_active = 1;
    send_container(1, 2, 5);
    send_container(1, 2, 6);
    CHECK(select_calls == 0 && event_push_calls == 0 && stock_event_calls == 0);
    CHECK(capture_owner == NULL && state.tap.active == 0);
    feedback_caution_active = 0;
    send_container(1, 2, 5);
    feedback_caution_active = 1;
    send_container(1, 2, 6);
    CHECK(select_calls == 0 && event_push_calls == 0);
    CHECK(capture_owner == NULL && state.tap.active == 0);
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.feedback_caution_active = NULL;
    send_container(1, 2, 5);
    CHECK(select_calls == 0 && event_push_calls == 0 && capture_owner == NULL);

    /* Native first-page items return zero with a valid ungrayed output. */
    reset_fixture(1);
    gray_result = 0;
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(1, 1, 5);
    send_container(1, 1, 6);
    CHECK(select_calls == 1 && event_push_calls == 1);
    CHECK(parent_node.selected == 2 && capture_owner == NULL);

    reset_fixture(1);
    gray_write = 0;
    a7m3_menu_receiver_setting_entry(fake_view);
    send_container(1, 1, 5);
    send_container(1, 1, 6);
    CHECK(select_calls == 0 && event_push_calls == 0 && capture_owner == NULL);
    gray_result = 1;
    gray_write = 1;

    setup_popup(2, 0, 6);
    CHECK(send_popup(2, 2, 5, 1) == 1 && state.attached == 1);
    CHECK(send_popup(2, 2, 6, 1) == 1 && event_push_calls == 1);
    CHECK(*(uint32_t *)(fake_view + 0x140) == 2 && state.select_ok_count == 1);
    CHECK(capture_owner == NULL && display_on_button_calls == 0);

    /* Absolute popup item survives a nonzero scroll-window origin. */
    setup_popup(4, 4, 2);
    CHECK(send_popup(4, 1, 5, 2) == 1);
    CHECK(send_popup(4, 1, 6, 2) == 1 && event_push_calls == 1);
    CHECK(*(uint32_t *)(fake_view + 0x140) == 5 && state.commit_ok_count == 1);

    setup_popup(2, 0, 6);
    popup_nodes[1].gray = 1;
    CHECK(send_popup(2, 1, 5, 1) == 1 && send_popup(2, 1, 6, 1) == 1);
    CHECK(event_push_calls == 0 && capture_owner == NULL);
    caution_active = 1;
    CHECK(send_popup(2, 2, 5, 1) == 1 && send_popup(2, 2, 6, 1) == 1);
    CHECK(event_push_calls == 0 && capture_owner == NULL);

    setup_popup(2, 4, 2);
    CHECK(send_popup(2, 3, 5, 1) == 1 && state.pending == 1);
    CHECK(event_push_calls == 0);
    CHECK(a7m3_menu_receiver_popup_claim(row_container(2, 0), &down, 1) == 0);

    setup_popup(2, 0, 6);
    CHECK(send_popup(2, 2, 5, 1) == 1);
    popup_nodes[2].gray = 1;
    CHECK(send_popup(2, 2, 6, 1) == 1 && event_push_calls == 0 && capture_owner == NULL);

    /* One capture is shared by tap and swipe.  Crossing drag distance drops
     * the tap, releases only our capture, and uses the original full-view
     * down route; it never synthesizes Enter. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    pointer_x = 100; pointer_y = 100;
    send_container(1, 2, 5);
    CHECK(state.tap.active && state.swipe.active && capture_owner == row_container(1, 2));
    CHECK(capture_set_calls == 1);
    pointer_y = 90;
    send_container(1, 2, 2);
    CHECK(state.tap.active && state.swipe.active && capture_set_calls == 1);
    pointer_y = 70;
    send_container(1, 2, 2);
    CHECK(state.tap.active == 0 && state.swipe.active && capture_owner == row_container(1, 2));
    pointer_y = 50;
    send_container(1, 2, 2);
    CHECK(state.swipe.active && capture_owner == row_container(1, 2) && capture_set_calls == 1);
    pointer_y = 0;
    send_container(1, 2, 6);
    CHECK(parent_node.selected == 2 && ordinary_nav_calls == 1 && event_push_calls == 0);
    CHECK(state.swipe.active == 0 && capture_owner == NULL && capture_set_calls == 2);

    /* Returning to the start after a recognized drag must neither navigate
     * nor revive the tap.  Likewise a diagonal release cannot reuse the
     * axis of an earlier MOVE. Exercise the real receiver callback path. */
    for (int diagonal = 0; diagonal < 2; ++diagonal) {
        reset_fixture(1);
        a7m3_menu_receiver_setting_entry(fake_view);
        state.ops.mouse_position = receiver_mouse_position_local;
        pointer_x = 320; pointer_y = 200;
        send_container(1, 2, 5);
        pointer_x = 240;
        send_container(1, 2, 2);
        CHECK(state.swipe.active && !state.tap.active);
        pointer_x = diagonal ? 260 : 320;
        pointer_y = diagonal ? 260 : 200;
        send_container(1, 2, 6);
        CHECK(ordinary_nav_calls == 0 && event_push_calls == 0);
        CHECK(select_calls == 0 && !state.swipe.active && !state.tap.active);
        CHECK(capture_owner == NULL && capture_set_calls == 2);
    }

    /* Alternating genuine gestures still move exactly one item each time.
     * An earlier abandoned drag must not disable the next interaction. */
    for (int axis = 0; axis < 2; ++axis) {
        reset_fixture(1);
        a7m3_menu_receiver_setting_entry(fake_view);
        state.ops.mouse_position = receiver_mouse_position_local;
        for (int step = 0; step < 4; ++step) {
            int delta = step % 2 == 0 ? -80 : 80;
            pointer_x = 320; pointer_y = 200;
            send_container(1, 2, 5);
            if (axis == 0) pointer_x += delta;
            else pointer_y += delta;
            send_container(1, 2, 2);
            send_container(1, 2, 6);
            CHECK(parent_node.selected == (step % 2 == 0 ? 2U : 1U));
            CHECK(ordinary_nav_calls == step + 1 && event_push_calls == 0);
            CHECK(!state.swipe.active && capture_owner == NULL);
        }
    }

    /* A captured row-boundary LEAVE keeps the swipe and cancels the tap.
     * It cannot navigate until UP, and leaving the menu cancels ownership. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    pointer_x = 320; pointer_y = 200;
    send_container(1, 2, 5);
    pointer_y = 180;
    send_container(1, 2, 1);
    CHECK(state.swipe.active && !state.tap.active && capture_set_calls == 1);
    CHECK(ordinary_nav_calls == 0 && event_push_calls == 0);
    pointer_y = 100;
    send_container(1, 2, 2);
    send_container(1, 2, 6);
    CHECK(ordinary_nav_calls == 1 && event_push_calls == 0 && capture_owner == NULL);

    pointer_y = 200;
    send_container(1, 2, 5);
    pointer_y = -1;
    send_container(1, 2, 1);
    CHECK(!state.swipe.active && !state.tap.active && capture_owner == NULL);
    CHECK(ordinary_nav_calls == 1 && event_push_calls == 0);

    pointer_y = 200;
    send_container(1, 2, 5);
    capture_owner = fake_system;
    pointer_y = 100;
    send_container(1, 2, 1);
    CHECK(!state.swipe.active && capture_owner == fake_system);
    CHECK(ordinary_nav_calls == 1 && event_push_calls == 0);

    /* Caution and owner teardown cancel an in-flight drag without touching
     * any foreign capture or invoking stock Exit. */
    reset_fixture(1);
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    pointer_x = pointer_y = 100;
    send_container(1, 2, 5);
    caution_active = 1;
    pointer_y = 70;
    send_container(1, 2, 2);
    CHECK(state.swipe.active == 0 && capture_owner == NULL && event_push_calls == 0);
    caution_active = 0;
    send_container(1, 2, 5);
    CHECK(state.swipe.active && capture_owner == row_container(1, 2));
    CHECK(a7m3_menu_receiver_cancel_input(fake_view) == 1);
    CHECK(state.swipe.active == 0 && capture_owner == NULL && exit_calls == 0);

    /* Grayed rows remain scroll/swipe receivers but cannot submit a tap. */
    reset_fixture(1);
    row_nodes[2].gray = 1;
    a7m3_menu_receiver_setting_entry(fake_view);
    state.ops.mouse_position = receiver_mouse_position_local;
    pointer_x = 100; pointer_y = 100;
    send_container(1, 2, 5);
    pointer_y = 20;
    send_container(1, 2, 2);
    send_container(1, 2, 6);
    CHECK(ordinary_nav_calls == 1 && select_calls == 0 && event_push_calls == 0);

    /* Popup vertical swipe uses its proven full-view next wrapper and the
     * live absolute popup highlight rather than its visible row index. */
    setup_popup(2, 0, 6);
    state.ops.mouse_position = receiver_mouse_position_local;
    pointer_x = 100; pointer_y = 100;
    CHECK(send_popup(2, 1, 5, 1) == 1);
    pointer_y = 20;
    CHECK(send_popup(2, 1, 2, 1) == 1);
    CHECK(send_popup(2, 1, 6, 1) == 1);
    CHECK(*(uint32_t *)(fake_view + 0x140) == 1 && event_push_calls == 0 &&
          capture_owner == NULL);

    /* Same release rule for open option lists, in both menu families.
     * The highlighted item and popup-open state remain unchanged. */
    for (uint32_t family = 2; family <= 4; family += 2) {
        for (int diagonal = 0; diagonal < 2; ++diagonal) {
            setup_popup(family, 0, 6);
            state.ops.mouse_position = receiver_mouse_position_local;
            pointer_x = 320; pointer_y = 200;
            CHECK(send_popup(family, 1, 5, 1) == 1);
            pointer_y = 120;
            CHECK(send_popup(family, 1, 2, 1) == 1);
            pointer_x = diagonal ? 380 : 320;
            pointer_y = diagonal ? 140 : 200;
            CHECK(send_popup(family, 1, 6, 1) == 1);
            CHECK(read_u32(fake_view, 0x140) == 0 && event_push_calls == 0);
            CHECK(fixture_popup(family)[POPUP_STATE_OFFSET + 0xe] == 1);
            CHECK(!state.swipe.active && !state.tap.active && capture_owner == NULL);
        }
    }

    CHECK(category_pointer_test()==0);
    CHECK(A7M3_MENU_RECEIVER_DEPLOYABLE == 0);
    puts("swipe integration host fixture: tap, ordinary and popup native navigation");
    return 0;
}

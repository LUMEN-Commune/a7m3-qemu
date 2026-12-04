#define FN_QUICK_HOST_TEST 1
#define FNQ_TEST_EXECUTE_CONFIRM 1
#include "../src/fnq_component.c"
#include <assert.h>
#include <string.h>

static uint8_t view2[0x8d7000] __attribute__((aligned(4096)));
static uint8_t view6[0x84000] __attribute__((aligned(4096)));
static uint8_t obj[0x1221000] __attribute__((aligned(4096)));
static uint8_t manager[64], slots[39 * 16], views[7][0x128];
static uint8_t buttons[2][0x1180], replacement[0x1180], root[0x100], alternate_root[0x100];
static int sys, foreign, shown[2], omit_hit, overlap, caution, bad_converter, captured_writes;
static int32_t tid;
static void *captured[4], *global_hit, *queued_receiver;
static unsigned queued, queued_event, hits, refuse_after;
static void *registered[2];
void *stock_detail_manager;

uintptr_t fnq_test_execute_get_widget_anchor(void) { return (uintptr_t)obj + 0x12e4a9; }

static void pointer_field(void *object, unsigned offset, const void *value) {
    memcpy((uint8_t *)object + offset, &value, sizeof value);
}

static void word(void *object, unsigned offset, uint32_t value) {
    memcpy((uint8_t *)object + offset, &value, sizeof value);
}

static void rectangle(void *object, float x, float y, float w, float h) {
    const float values[] = { x, y, w, h };
    memcpy((uint8_t *)object + 0x90, values, sizeof values);
}

static void set_type(void *object, uint8_t *module, unsigned vptr, unsigned typeinfo) {
    pointer_field(object, 0, module + vptr);
    pointer_field(module + vptr - 4, 0, module + typeinfo);
}

static void *get_widget(void *view, uint32_t key) {
    if (view != views[6]) return NULL;
    if (key == dialog_ids[0]) return registered[0];
    if (key == dialog_ids[1]) return registered[1];
    return NULL;
}

static int get_display(void *button) {
    return button == registered[0] ? shown[0] : button == registered[1] && shown[1];
}

static void *get_parent(const void *widget) {
    for (unsigned i = 0; i < 2; ++i) {
        if (widget == registered[i]) return root;
        if (widget == (uint8_t *)registered[i] + 0x1c0 || widget == (uint8_t *)registered[i] + 0xe00)
            return read_ptr((uint8_t *)registered[i] + 0x10, 0) == alternate_root ? &foreign : registered[i];
    }
    return NULL;
}

static int local_hit(void *p, const void *point) {
    const float *xy = point;
    if (omit_hit || xy[0] < 200 || xy[0] >= 440) return 0;
    if (overlap) return 1;
    if (p == registered[0]) return xy[1] >= 274 && xy[1] < 330;
    return p == registered[1] && xy[1] >= 340 && xy[1] < 396;
}

static void *find(void *system, float x, float y, uint32_t flags) {
    assert(system == &sys && flags == 0 && x >= 0 && y >= 0);
    ++hits;
    if (refuse_after && hits > refuse_after) return &foreign;
    return global_hit;
}

static void *system(void) { return &sys; }
static void *capture(const void *s, unsigned char i) { assert(s == &sys && i < 4); return captured[i]; }
static void set_capture(void *p, unsigned char i, int on) { (void)p; (void)i; (void)on; captured_writes++; }
static unsigned caution_active(void) { return (unsigned)caution; }
static unsigned char no_feedback(void) { return 0; }
static void noop(void *view) { (void)view; }
static int32_t current_tid(void) { return tid; }

static int dialog_event(void *view, uint32_t index, uint32_t *event) {
    assert(view == views[6]);
    if (index > 1) return 0;
    *event = bad_converter ? 3 : 2 - index;
    return 1;
}

static void push(void *p, uint32_t event, void *param) {
    assert(!param && state.busy && !execute_touch.tap.active);
    assert(a7m3_fnq_detail_pointer(2, 320, 368) == 0);
    queued_receiver = p;
    queued_event = event;
    queued++;
}

uint32_t menu_native_kind(const void *p) { (void)p; return 0; }
uint32_t menu_native_mouse(const void *p) { (void)p; return 0; }
enum tap_result menu_widget_event_404(tap_state *s, const tap_menu_ops *o,
    menu_event_resolve resolve, uint32_t widget, const void *event, size_t bytes,
    int handled, uint32_t threshold) {
    (void)s; (void)o; (void)resolve; (void)widget; (void)event; (void)bytes;
    (void)handled; (void)threshold;
    return TAP_PASS;
}

static void create_button(unsigned i) {
    uint8_t *button = buttons[i];
    uint8_t *gen = button + 0x1c0, *label = button + 0xe00;
    memset(button, 0, sizeof buttons[i]);
    set_type(button, view2, 0x8d52b8, 0x8d52a0);
    pointer_field(button, 0x10, root + 4);
    pointer_field(button, 0x1c, button);
    pointer_field(view2 + 0x8d52b8, 0x188, view2 + 0x580419);
    button[0x20] = 8;
    button[0x1bc] = 1;
    word(button, 0x14c, 57);
    word(button, 0x1174, 2 - i);
    word(button, 0x1178, 0x11012004);
    set_type(gen, obj, 0x12201e0, 0x1220324);
    pointer_field(gen, 0x1c, gen);
    gen[0x20] = 8;
    gen[0x29d] = 1;
    set_type(label, obj, 0x121d5d0, 0x121d5b8);
    pointer_field(label, 0x1c, label);
    const float y = i == 0 ? 274.0f : 340.0f;
    rectangle(button, 200, y, 240, 56);
    rectangle(gen, 200, y, 240, 56);
    rectangle(label, 200, y, 240, 56);
    registered[i] = button;
    shown[i] = 1;
}

static void setup(void) {
    static const unsigned expected_slots[] = { 1, 2, 3, 6, 17, 19, 28 };
    static const unsigned pages[] = { 0x97, 0x9a, 0x98, 0xbe, 0x11, 0xaf, 57 };
    static const unsigned modes[] = { 2, 1, 1, 0, 1, 1, 1 };
    static const unsigned vptrs[] = { 0x87ba90, 0x87d738, 0x87c280, 0x878328, 0x87a0d8, 0x87b600, 0x839c0 };
    static const unsigned types[] = { 0x87bbf8, 0x87d70c, 0x87c3e8, 0x878510, 0x87a240, 0x87b5bc, 0x839a8 };
    memset(slots, 0, sizeof slots);
    memset(views, 0, sizeof views);
    memset(captured, 0, sizeof captured);
    memset(root, 0, sizeof root);
    memset(&execute_touch, 0, sizeof execute_touch);
    omit_hit = overlap = caution = bad_converter = captured_writes = 0;
    queued = queued_event = hits = refuse_after = 0;
    queued_receiver = NULL;
    tid = 194;
    for (unsigned i = 0; i < 39; ++i) word(slots, 16 * i + 8, UINT32_MAX);
    for (unsigned i = 0; i < 7; ++i) {
        pointer_field(slots, expected_slots[i] * 16 + 4, views[i]);
        word(slots, expected_slots[i] * 16 + 8, pages[i]);
        set_type(views[i], i == 6 ? view6 : view2, vptrs[i], types[i]);
        word(views[i], 4, modes[i]);
    }
    stock_detail_manager = manager;
    word(manager, 0, 39);
    pointer_field(manager, 32, slots);
    pointer_field(views[6], 0x24, manager);
    word(views[6], 0x18, 57);
    word(views[6], 0x124, 1);
    pointer_field(views[6], 0x20, view6 + 0x42d15);
    pointer_field(view6 + 0x839c0, 0xec, view6 + 0x43799);
    pointer_field(view6 + 0x839c0, 0xf8, view6 + 0x43a5d);
    word(views[6], 0x74, 0xabe45573);
    pointer_field(views[6], 0x78, view6 + 0x438a5);
    word(views[6], 0x80, 0x391d32);
    for (unsigned i = 1; i <= 5; ++i) word(views[6], 0x80 + 4 * i, 0x35cc4d2e);
    set_type(root, obj, 0x121d200, 0x121d2a0);
    pointer_field(root, 0x1c, root);
    root[0x20] = 0x0a;
    rectangle(root, 0, 0, 640, 480);
    create_button(0);
    create_button(1);
    global_hit = buttons[1] + 0xe00;
    const a7m3_fnq_host_api api = {
        .dialog_entry = noop, .dialog_exit = noop, .get_widget = get_widget, .get_display = get_display,
        .caution_active = caution_active, .feedback_caution_active = no_feedback, .widget_system = system,
        .find_hit = find, .widget_is_hit = local_hit, .widget_parent = get_parent, .get_capture = capture,
        .set_capture = set_capture, .push_event = push, .dialog_index_to_event = dialog_event,
        .current_tid = current_tid, .dialog_vtable = view6 + 0x839c0, .dialog_button_vtable = view2 + 0x8d52b8,
    };
    assert(a7m3_fnq_host_init(&api));
    a7m3_fnq_dialog_entry(views[6]);
}

static int pointer(uint32_t phase, int32_t x, int32_t y) {
    const int handled = a7m3_fnq_detail_pointer(phase, x, y);
    assert(captured_writes == 0);
    return handled;
}

static void positive(void) {
    setup();
    assert(pointer(1, 320, 368) && queued == 0);
    assert(pointer(3, 324, 369) && queued == 0);
    assert(pointer(2, 324, 369) && queued == 1 && queued_event == 1 && queued_receiver == buttons[1]);
    assert(!pointer(2, 324, 369) && queued == 1);
    assert(state.confirm_count == 1 && state.confirm_ok == 1 && state.select_count == 0);

    setup();
    global_hit = buttons[0] + 0xe00;
    assert(pointer(1, 320, 302) && pointer(2, 320, 302));
    assert(queued == 1 && queued_event == 2 && queued_receiver == buttons[0]);

    setup();
    global_hit = buttons[1];
    assert(pointer(1, 320, 368) && pointer(2, 320, 368));
    assert(queued == 1 && queued_event == 1);
}

static void no_down(void) {
    assert(!pointer(1, 320, 368) && !pointer(2, 320, 368) && queued == 0);
}

static void initial_rejections(void) {
    setup(); word(views[6], 0x124, 2); no_down();
    setup(); word(views[6], 4, 2); no_down();
    setup(); pointer_field(slots, 36 * 16 + 4, &foreign); no_down();
    setup(); word(slots, 18 * 16 + 8, 0xaf); no_down();
    setup(); word(views[6], 0x84, 0x391d32); no_down();
    setup(); pointer_field(views[6], 0x78, view6 + 0x438a7); no_down();
    setup(); pointer_field(view6 + 0x839c0, 0xf8, view6 + 0x43a5f); no_down();
    setup(); pointer_field(view2 + 0x8d52b4, 0, view2 + 0x8d52a4); no_down();
    setup(); pointer_field(view2 + 0x8d52b8, 0x188, view2 + 0x58041b); no_down();
    setup(); state.ops.dialog_button_vtable = view2 + 0x8d52ba; no_down();
    setup(); buttons[1][0x21] = 2; no_down();
    setup(); shown[1] = 0; no_down();
    setup(); word(buttons[1], 0x1174, 2); no_down();
    setup(); buttons[0][0x1c0 + 0x2a8 + 8 * 20] = 1; no_down();
    setup(); buttons[1][0x1c0 + 0x29d] = 0; no_down();
    setup(); pointer_field(buttons[1], 0x10, alternate_root); no_down();
    setup(); global_hit = &foreign; no_down();
    setup(); global_hit = buttons[0] + 0xe00; no_down();
    setup(); global_hit = buttons[1] + 0x1c0; no_down();
    setup(); global_hit = NULL; no_down();
    setup(); omit_hit = 1; no_down();
    setup(); overlap = 1; no_down();
    setup(); bad_converter = 1; no_down();
    setup(); caution = 1; no_down();
    setup(); state.busy = 1; no_down();
    setup(); tid++; no_down();
    for (unsigned i = 0; i < 4; ++i) { setup(); captured[i] = &foreign; no_down(); assert(captured[i] == &foreign); }
}

static void expect_owned_noop(int32_t x, int32_t y) {
    assert(pointer(3, x, y));
    assert(pointer(2, x, y));
    assert(!pointer(2, x, y) && queued == 0);
}

static void release_rejections(void) {
    setup(); assert(pointer(1, 320, 368)); expect_owned_noop(320, 399);
    setup(); assert(pointer(1, 320, 368)); expect_owned_noop(345, 368);
    setup(); assert(pointer(1, 320, 368)); global_hit = buttons[0] + 0xe00; expect_owned_noop(320, 301);
    setup(); assert(pointer(1, 320, 368)); global_hit = NULL; expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); word(views[6], 0x124, 2); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); pointer_field(slots, 36 * 16 + 4, &foreign); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); word(views[6], 0x84, 0x391d32); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); next_generation(); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); rectangle(buttons[1], 200, 341, 240, 56); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368)); word(buttons[1], 0x1174, 2); expect_owned_noop(320, 368);
    setup(); assert(pointer(1, 320, 368));
    memcpy(replacement, buttons[0], sizeof replacement);
    pointer_field(replacement, 0x1c, replacement);
    pointer_field(replacement + 0x1c0, 0x1c, replacement + 0x1c0);
    pointer_field(replacement + 0xe00, 0x1c, replacement + 0xe00);
    registered[0] = replacement;
    expect_owned_noop(320, 368);
    for (unsigned i = 0; i < 4; ++i) {
        setup(); assert(pointer(1, 320, 368)); captured[i] = &foreign;
        expect_owned_noop(320, 368); assert(captured[i] == &foreign);
    }
    setup(); assert(pointer(1, 320, 368));
    assert(pointer(4, 320, 368) && !pointer(2, 320, 368) && queued == 0);

    /* The first release inspection passes. The commit-time origin hit then
     * changes, so even a locally qualified tap does not reach stock push. */
    setup(); assert(pointer(1, 320, 368) && hits == 2);
    refuse_after = 4;
    assert(pointer(2, 320, 368) && hits == 5 && queued == 0);
    assert(!pointer(2, 320, 368) && state.confirm_count == 0);
}

int main(void) {
    positive();
    initial_rejections();
    release_rejections();
    return 0;
}

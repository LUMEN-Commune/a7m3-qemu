/* Original ILCE-7M3 4.04 temperature confirmation on top of MENU. */
extern void *stock_detail_manager __asm__("pViewManager");

#if defined(FNQ_TEST_EXECUTE_CONFIRM)
extern uintptr_t fnq_test_execute_get_widget_anchor(void);
#endif

enum { EXECUTE_PAGE = 0x39, EXECUTE_SLOTS = 39 };

static const struct {
    unsigned slot, page, mode, vptr, typeinfo;
} execute_views[] = {
    { 1, 0x97, 2, 0x87ba90, 0x87bbf8 },
    { 2, 0x9a, 1, 0x87d738, 0x87d70c },
    { 3, 0x98, 1, 0x87c280, 0x87c3e8 },
    { 6, 0xbe, 0, 0x878328, 0x878510 },
    { 17, 0x11, 1, 0x87a0d8, 0x87a240 },
    { 19, 0xaf, 1, 0x87b600, 0x87b5bc },
    { 28, EXECUTE_PAGE, 1, 0x839c0, 0x839a8 }
};

typedef struct {
    void *manager, *slots, *system, *view[7], *root, *button[2];
    uint32_t generation;
} execute_scene;

static struct {
    execute_scene origin;
    tap_state tap;
    int32_t final_x, final_y;
    int contact;
} execute_touch;

static uintptr_t execute_base(uintptr_t anchor, uintptr_t rva) {
    if (anchor <= rva || anchor > UINT32_MAX) return 0;
    const uintptr_t base = anchor - rva;
    return (base & UINT32_C(0xfff)) == 0 ? base : 0;
}

static int execute_type(const void *object, uintptr_t vptr, uintptr_t typeinfo) {
    return pointer_ok(object) && (uintptr_t)read_ptr(object, 0) == vptr &&
        (uintptr_t)read_ptr((void *)(vptr - 4u), 0) == typeinfo;
}

static int execute_rect(const void *object, uint32_t x, uint32_t y, uint32_t w, uint32_t h) {
    return read_u32(object, 0x90) == x && read_u32(object, 0x94) == y &&
        read_u32(object, 0x98) == w && read_u32(object, 0x9c) == h;
}

static int execute_button_rect(const void *object, unsigned index) {
    /* Exact original cached 200,274/340,240,56 float bounds. */
    const uint32_t y = index == 0 ? UINT32_C(0x43890000) : UINT32_C(0x43aa0000);
    return execute_rect(object, UINT32_C(0x43480000), y,
                        UINT32_C(0x43700000), UINT32_C(0x42600000));
}

static int execute_view_slots(execute_scene *out, uintptr_t vu2, uintptr_t vu6) {
    void *manager = stock_detail_manager;
    if (!pointer_ok(manager) || read_u32(manager, 0) != EXECUTE_SLOTS) return 0;
    const uint8_t *slots = read_ptr(manager, 32);
    if (!pointer_ok(slots)) return 0;
    unsigned index = 0;
    for (unsigned slot = 0; slot < EXECUTE_SLOTS; ++slot) {
        void *view = read_ptr(slots, 16u * slot + 4u);
        const uint32_t page = read_u32(slots, 16u * slot + 8u);
        if (index == sizeof execute_views / sizeof execute_views[0] || slot != execute_views[index].slot) {
            if (view || page != UINT32_MAX) return 0;
            continue;
        }
        const uintptr_t base = page == EXECUTE_PAGE ? vu6 : vu2;
        if (page != execute_views[index].page ||
            !execute_type(view, base + execute_views[index].vptr, base + execute_views[index].typeinfo) ||
            read_u32(view, 4) != execute_views[index].mode) return 0;
        out->view[index++] = view;
    }
    out->manager = manager;
    out->slots = (void *)slots;
    return 1;
}

static int execute_scene_read(execute_scene *out) {
    if (!on_owner_thread() || state.active_kind != FNQ_DIALOG || state.base_kind != FNQ_NONE ||
        state.base_view || state.tap.active || state.captured || modal_blocks_base()) return 0;
    const uintptr_t vu2 = execute_base((uintptr_t)state.ops.dialog_button_vtable, 0x8d52b8);
    const uintptr_t vu6 = execute_base((uintptr_t)state.ops.dialog_vtable, 0x839c0);
#if defined(FNQ_TEST_EXECUTE_CONFIRM)
    const uintptr_t obj = execute_base(fnq_test_execute_get_widget_anchor(), 0x12e4a9);
#else
    const uintptr_t obj = execute_base((uintptr_t)state.ops.get_widget, 0x12e4a9);
#endif
    if (!vu2 || !vu6 || !obj || !execute_view_slots(out, vu2, vu6)) return 0;
    void *view = out->view[6];
    const void *table = state.ops.dialog_vtable;
    if (view != state.dialog_view || read_ptr(view, 0x24) != out->manager ||
        read_u32(view, 0x18) != EXECUTE_PAGE || read_u32(view, 0x124) != 1 ||
        (uintptr_t)read_ptr(view, 0x20) != vu6 + 0x42d15 ||
        (uintptr_t)read_ptr(table, 0xec) != vu6 + 0x43799 ||
        (uintptr_t)read_ptr(table, 0xf8) != vu6 + 0x43a5d ||
        read_u32(view, 0x74) != UINT32_C(0xabe45573) ||
        (uintptr_t)read_ptr(view, 0x78) != vu6 + 0x438a5 || read_u32(view, 0x80) != 0x391d32 ||
        (uintptr_t)read_ptr(state.ops.dialog_button_vtable, 0x188) != vu2 + 0x580419) return 0;
    for (unsigned i = 1; i < 6; ++i)
        if (read_u32(view, 0x80 + 4u * i) != UINT32_C(0x35cc4d2e)) return 0;
    out->system = state.ops.widget_system();
    if (!pointer_ok(out->system)) return 0;
    for (unsigned char i = 0; i < 4; ++i)
        if (state.ops.get_capture(out->system, i)) return 0;
    out->root = NULL;
    for (unsigned i = 0; i < 2; ++i) {
        void *button = state.ops.get_widget(view, dialog_ids[i]);
        if (!execute_type(button, vu2 + 0x8d52b8, vu2 + 0x8d52a0) ||
            !target_eligible(FNQ_DIALOG, view, button) || read_ptr(button, 0x1c) != button ||
            read_u8(button, 0x20) != 8 || read_u32(button, 0x14c) != EXECUTE_PAGE ||
            read_u8(button, 0x1bc) != 1 || !execute_button_rect(button, i) ||
            read_u32(button, 0x1174) != 2u - i || read_u32(button, 0x1178) != UINT32_C(0x11012004)) return 0;
        void *root = state.ops.widget_parent(button);
        if (!execute_type(root, obj + 0x121d200, obj + 0x121d2a0) ||
            read_ptr(root, 0x1c) != root || read_u8(root, 0x20) != 0x0a || read_u8(root, 0x21) != 0 ||
            !execute_rect(root, 0, 0, UINT32_C(0x44200000), UINT32_C(0x43f00000)) ||
            (out->root && out->root != root)) return 0;
        if (((uintptr_t)read_ptr(button, 0x10) & ~(uintptr_t)3u) != (uintptr_t)root + 4u) return 0;
        void *gen = (uint8_t *)button + 0x1c0;
        void *label = (uint8_t *)button + 0xe00;
        if (!execute_type(gen, obj + 0x12201e0, obj + 0x1220324) || read_ptr(gen, 0x1c) != gen ||
            state.ops.widget_parent(gen) != button || read_u8(gen, 0x20) != 8 || read_u8(gen, 0x21) != 0 ||
            read_u8(gen, 0x29d) != 1 || !execute_button_rect(gen, i) ||
            !execute_type(label, obj + 0x121d5d0, obj + 0x121d5b8) || read_ptr(label, 0x1c) != label ||
            state.ops.widget_parent(label) != button || read_u8(label, 0x20) != 0 || read_u8(label, 0x21) != 0 ||
            !execute_button_rect(label, i)) return 0;
        for (unsigned event = 0; event <= 0x14; ++event)
            if (read_u8(gen, 0x2a8 + 8u * event) != 0) return 0;
        out->root = root;
        out->button[i] = button;
    }
    out->generation = state.generation;
    return 1;
}

static int execute_scene_same(const execute_scene *a, const execute_scene *b) {
    if (a->manager != b->manager || a->slots != b->slots || a->system != b->system ||
        a->root != b->root || a->generation != b->generation) return 0;
    for (unsigned i = 0; i < 7; ++i)
        if (a->view[i] != b->view[i]) return 0;
    return a->button[0] == b->button[0] && a->button[1] == b->button[1];
}

static void *execute_hit(const execute_scene *scene, int32_t x, int32_t y) {
    if (x < 200 || x >= 440 || y < 274 || y >= 396) return NULL;
    const float point[2] = { (float)x, (float)y };
    const int first = state.ops.widget_is_hit(scene->button[0], point);
    const int second = state.ops.widget_is_hit(scene->button[1], point);
    if (!!first == !!second || (first && y >= 330) || (second && y < 340)) return NULL;
    void *button = scene->button[first ? 0 : 1];
    void *global = state.ops.find_hit(scene->system, point[0], point[1], 0);
    return global == button || global == (uint8_t *)button + 0xe00 ? button : NULL;
}

static int execute_inspect(void *ui, const tap_target *requested, tap_target *actual,
                           uint32_t *selected_item, int *has_selection, uint32_t *selected_slot) {
    execute_scene current;
    void *button = (void *)(uintptr_t)requested->widget;
    if (!execute_scene_read(&current) || !execute_scene_same(&execute_touch.origin, &current) ||
        execute_hit(&current, execute_touch.tap.x, execute_touch.tap.y) != button ||
        execute_hit(&current, execute_touch.final_x, execute_touch.final_y) != button ||
        !resolve_target(ui, requested->widget, execute_touch.final_x, execute_touch.final_y, actual)) return 0;
    *has_selection = 1;
    *selected_item = actual->item;
    *selected_slot = actual->slot;
    return 1;
}

static int execute_confirm_pointer(uint32_t phase, int32_t x, int32_t y) {
    if (!on_owner_thread()) return 0;
    const int owned = execute_touch.contact && phase != 1u;
    if (state.busy) return owned;
    if (phase == 1u && execute_touch.contact) {
        tap_reset(&execute_touch.tap);
        execute_touch.contact = 0;
        if (execute_touch.origin.generation == state.generation) return 1;
    }
    if (phase != 1u && !owned) return 0;
    if (phase == 2u || phase == 4u) execute_touch.contact = 0;
    if (phase == 4u) { tap_reset(&execute_touch.tap); return 1; }
    if (phase < 1u || phase > 3u) return 0;
    if (owned && !execute_touch.tap.active) return 1;

    execute_scene current;
    tap_target target;
    void *button = NULL;
    if (execute_scene_read(&current) && (!owned || execute_scene_same(&execute_touch.origin, &current)))
        button = execute_hit(&current, x, y);
    if (!button || !resolve_target(&state, (uint32_t)(uintptr_t)button, x, y, &target)) {
        if (owned) tap_reset(&execute_touch.tap);
        return owned;
    }
    if (!owned) execute_touch.origin = current;
    execute_touch.final_x = x;
    execute_touch.final_y = y;
    tap_menu_ops ops = state.menu_ops;
    ops.inspect = execute_inspect;
    state.busy = 1;
    const enum tap_event event = phase == 1u ? TAP_DOWN : phase == 2u ? TAP_UP : TAP_MOVE;
    const enum tap_result result = tap_handle(&execute_touch.tap, event, 0, x, y, 0, &target, TAP_SLOP,
                                               tap_commit_current, &ops);
    state.busy = 0;
    if (result == TAP_TRACKING) execute_touch.contact = 1;
    return owned || result != TAP_PASS;
}

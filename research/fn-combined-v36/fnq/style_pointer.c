/* Standard Creative Style on the verified stock ILCE-7M3 4.04 view. */
#define STYLE_PAGE UINT32_C(0x20)
#define STYLE_EVENT UINT32_C(0x13020000)
enum { STYLE_TAP_SLOP = 12, STYLE_SWIPE = 24, STYLE_PREPARE = 15 };
enum style_control { STYLE_ARROW, STYLE_CONTRAST, STYLE_SATURATION, STYLE_SHARPNESS, STYLE_NO_HIT };
enum style_stage {
    STYLE_SCENE = 1, STYLE_ABI, STYLE_MODEL, STYLE_CONTROLS,
    STYLE_LOCAL_MISS, STYLE_GLOBAL_MISS, STYLE_HIT, STYLE_PREPARE_REFUSED, STYLE_POSTED,
    STYLE_VALUES_REFUSED, STYLE_HIT_UNLISTED
};

typedef void (*style_action)(void *, uint32_t);
typedef struct {
    void *widget;
    uint32_t index;
} style_value;
typedef struct {
    void *view, *system, *root, *provider, *util, *arrow, *panel, *value_group;
    detail_hit row;
    detail_belt_item item;
    style_action action;
    uint32_t generation, focus, up_state;
    uint32_t row_bounds[4];
    style_value values[3];
} style_scene;

static struct {
    style_scene scene;
    enum style_control origin;
    int x, y, active, cancelled, dragged;
} style_touch;

static volatile struct {
    uint32_t serial, stage, view, focus, root, control, hit, hit_vptr, x, y;
} style_probe;

static void style_reset(void) {
    style_touch.active = 0;
}

static const struct {
    uint32_t key;
    int x, y, w, h;
} style_rects[] = {
    {UINT32_C(0xca5c4e9c), 118, 195, 21, 38},
    {UINT32_C(0x6c1ae279), 151, 348, 152, 74},
    {UINT32_C(0xbf331baa), 305, 348, 152, 74},
    {UINT32_C(0xc25939da), 459, 348, 152, 74}
};

static int style_value_layout(style_scene *scene, uintptr_t base) {
    void *group = view_widget(scene->view, UINT32_C(0xd1053927));
    if (!named(group, "N2ux6wgtlay12LayoutMasterE") || detail_field(group, 0x1c) != group ||
        read_u8(group, 0x20) != 0x0a || read_u8(group, 0x21) ||
        state.ops.widget_parent(group) != scene->root || !wb_bounds(group, 0, 0, 640, 480)) return 0;
    scene->value_group = group;
    for (unsigned i = STYLE_CONTRAST; i < STYLE_NO_HIT; ++i) {
        void *combo = view_widget(scene->view, style_rects[i].key);
        if (!named(combo, "12PAS_BtnCombo") ||
            (uintptr_t)detail_field(combo, 0) != base + UINT32_C(0x8dbe68) ||
            detail_field(combo, 0x1c) != combo || read_u32(combo, 0x14c) != STYLE_PAGE ||
            read_u8(combo, 0x20) != 8 || read_u8(combo, 0x21) != 2 ||
            state.ops.widget_parent(combo) != group || state.ops.get_display(combo) != 1 ||
            !wb_bounds(combo, style_rects[i].x, style_rects[i].y, style_rects[i].w, style_rects[i].h)) return 0;
        /* Stock 0x5ab438 returns 3 - index. The stock modifier and
         * renderer both use this exact per-field value. */
        const uint32_t index = read_u32(combo, 0x1c0);
        if (index > 6) return 0;
        scene->values[i - STYLE_CONTRAST] = (style_value){combo, index};
    }
    return scene->values[0].widget != scene->values[1].widget &&
        scene->values[0].widget != scene->values[2].widget &&
        scene->values[1].widget != scene->values[2].widget;
}

static int style_icon(void *widget, void *root, uintptr_t base, int x, int y, int w, int h) {
    return named(widget, "8PAS_Icon") &&
        (uintptr_t)detail_field(widget, 0) == base + UINT32_C(0x8cded0) &&
        detail_field(widget, 0x1c) == widget && read_u32(widget, 0x14c) == STYLE_PAGE &&
        read_u8(widget, 0x20) == 8 && read_u8(widget, 0x21) == 2 && state.ops.get_display(widget) == 1 &&
        state.ops.widget_parent(widget) == root && wb_bounds(widget, x, y, w, h);
}

static int style_scene_read(style_scene *out, int probe) {
    uint32_t page = 0;
    void *menu = NULL;
    if (popup_seen || modal_blocks_base() || state.active_kind == FNQ_DIALOG || state.busy) return 0;
    void *view = detail_scan_view_with_menu(&page, 1, &menu);
    if (page != STYLE_PAGE || menu || !named(view, "17ViewCreativeStyle") ||
        read_u32(view, 0x18) != page || read_u32(view, 4) != 1) return 0;

    const uint32_t focus = read_u32(view, 0x140);
    if (probe) {
        ++style_probe.serial;
        style_probe.stage = STYLE_SCENE;
        style_probe.view = (uint32_t)(uintptr_t)view;
        style_probe.focus = focus;
        style_probe.root = style_probe.control = style_probe.hit = style_probe.hit_vptr = 0;
    }
    void *vtable = detail_field(view, 0);
    uintptr_t base = (uintptr_t)vtable - UINT32_C(0x8dee20);
    style_action action = (style_action)detail_field(vtable, 0xf8);
    if (focus > 3 || (uintptr_t)action != base + UINT32_C(0x5bc415) ||
        (uintptr_t)detail_field(vtable, 0xec) != base + UINT32_C(0x5baf95) ||
        (uintptr_t)detail_field(view, 0x20) != base + UINT32_C(0x5b930d)) return 0;
    if (probe) style_probe.stage = STYLE_ABI;

    void *system = state.ops.widget_system();
    if (!system) return 0;
    for (unsigned char slot = 0; slot < 4; ++slot)
        if (state.ops.get_capture(system, slot)) return 0;

    /* Stock Up/Down leave +0x16d/+0x16e at 1. Reject other unobserved
     * direction state and honor the independent +0x171 busy gate. */
    const uint32_t up_state = read_u32(view, 0x16c);
    if (read_u32(view, 0x168) || read_u8(view, 0x170) || read_u8(view, 0x171) ||
        (up_state != 0 && up_state != UINT32_C(0x100) && up_state != UINT32_C(0x10000))) return 0;
    if (read_u32(view, 0x80) != UINT32_C(0xf3eee436)) return 0;
    for (unsigned i = 1; i < 6; ++i)
        if (read_u32(view, 0x80 + 4 * i) != UINT32_C(0x35cc4d2e)) return 0;
    void *root = view_widget(view, UINT32_C(0x984516c0));
    if (!named(root, "N2ux6wgtsys10WidgetNodeE") || detail_field(root, 0x1c) != root ||
        read_u8(root, 0x20) != 0x0a || read_u8(root, 0x21) != 0 ||
        !wb_bounds(root, 0, 0, 640, 480)) return 0;
    if (probe) style_probe.root = (uint32_t)(uintptr_t)root;

    detail_hit layout, current;
    detail_belt_item item;
    detail_key key;
    void *provider = detail_field(view, 0x124);
    void *util = detail_field(view, 0x12c);
    if (!provider || !util || !detail_layout(view, page, &layout) ||
        layout.belt != detail_field(view, 0x130)) return 0;
    void *belt = layout.belt;
    if (detail_field(belt, 0x1c) != belt || read_u32(belt, 0x14c) != page ||
        read_u8(belt, 0x20) != 8 || read_u8(belt, 0x21) != 2 || state.ops.get_display(belt) != 1 ||
        state.ops.widget_parent(belt) != root || !wb_bounds(belt, 0, 0, 114, 426) ||
        !detail_current_row(&layout, &current) || current.logical != 0 || current.raw != current.selected ||
        !detail_data_row(&current, 1, &item) || item.model != detail_field(view, 0x128) ||
        detail_field(util, 0) != item.model || !detail_key_for(&current, 1, &key) ||
        key.node != item.item || key.value != 0 || wb_get_id(util) != key.value ||
        !detail_selected_visible(&current)) return 0;
    if (probe) style_probe.stage = STYLE_MODEL;

    void *arrow = view_widget(view, style_rects[STYLE_ARROW].key);
    void *panel = view_widget(view, UINT32_C(0x654cb9e6));
    if (!style_icon(arrow, root, base, 118, 195, 21, 38) ||
        !style_icon(panel, root, base, 148, 357, 466, 62)) return 0;
    *out = (style_scene){.view=view, .system=system, .root=root, .provider=provider, .util=util,
        .arrow=arrow, .panel=panel, .row=current, .item=item, .action=action,
        .generation=state.generation, .focus=focus, .up_state=up_state};
    if (!style_value_layout(out, base)) {
        if (probe) style_probe.stage = STYLE_VALUES_REFUSED;
        return 0;
    }
    if (probe) style_probe.stage = STYLE_CONTROLS;
    for (unsigned i = 0; i < 4; ++i) out->row_bounds[i] = read_u32(current.icon, 0x90 + 4 * i);
    return 1;
}

static int style_same(const style_scene *a, const style_scene *b) {
    for (unsigned i = 0; i < 4; ++i)
        if (a->row_bounds[i] != b->row_bounds[i]) return 0;
    for (unsigned i = 0; i < 3; ++i)
        if (a->values[i].widget != b->values[i].widget || a->values[i].index != b->values[i].index) return 0;
    return a->view == b->view && a->system == b->system && a->root == b->root &&
        a->provider == b->provider && a->util == b->util && a->action == b->action &&
        a->value_group == b->value_group &&
        a->arrow == b->arrow && a->panel == b->panel &&
        a->item.model == b->item.model && a->item.parent == b->item.parent && a->item.item == b->item.item &&
        a->generation == b->generation && a->focus == b->focus && detail_same_row(&a->row, &b->row);
}

static void *style_target(const style_scene *scene, enum style_control control) {
    return control == STYLE_ARROW ? scene->arrow : scene->values[control - STYLE_CONTRAST].widget;
}

static enum style_control style_hit(const style_scene *s, int x, int y, int probe) {
    for (unsigned i = 0; i < STYLE_NO_HIT; ++i) {
        if (i == STYLE_ARROW && s->focus) continue;
        if (x < style_rects[i].x || x >= style_rects[i].x + style_rects[i].w ||
            y < style_rects[i].y || y >= style_rects[i].y + style_rects[i].h) continue;
        void *widget = style_target(s, (enum style_control)i);
        if (probe) style_probe.control = (uint32_t)(uintptr_t)widget;
        const point p = {(float)x, (float)y};
        if (!widget_hit(widget, &p)) {
            if (probe) style_probe.stage = STYLE_LOCAL_MISS;
            return STYLE_NO_HIT;
        }
        void *hit = state.ops.find_hit(s->system, p.x, p.y, 0);
        /* The global walk omitted the visible stock mode-2 controls.
         * Explicit nonnull hits still have to identify the exact control. */
        const int allowed = !hit || hit == widget;
        if (probe) {
            style_probe.stage = !hit ? STYLE_HIT_UNLISTED : allowed ? STYLE_HIT : STYLE_GLOBAL_MISS;
            style_probe.hit = (uint32_t)(uintptr_t)hit;
            style_probe.hit_vptr = hit ? (uint32_t)(uintptr_t)detail_field(hit, 0) : 0;
        }
        return allowed ? (enum style_control)i : STYLE_NO_HIT;
    }
    return STYLE_NO_HIT;
}

static uint32_t style_key(const style_scene *scene, int dx, int dy) {
    const int ax = dx < 0 ? -dx : dx;
    const int ay = dy < 0 ? -dy : dy;
    if (style_touch.origin == STYLE_ARROW) return style_touch.dragged ? 0 : UINT32_C(0x15010092);
    if (!scene->focus) return 0;
    if (ax > STYLE_SWIPE && ax >= 2 * ay) return dx < 0 ? UINT32_C(0x150100a2) : UINT32_C(0x15010092);
    if (ay > STYLE_SWIPE && ay >= 2 * ax && scene->focus == (uint32_t)style_touch.origin)
        return dy < 0 ? UINT32_C(0x15010072) : UINT32_C(0x15010082);
    return 0;
}

static void style_release(const style_scene *scene, int x, int y) {
    const uint32_t key = style_key(scene, x - style_touch.x, y - style_touch.y);
    if (!key) return;
    uint32_t event;
    switch (key) {
    case UINT32_C(0x15010072): event=STYLE_EVENT+3; break;
    case UINT32_C(0x15010082): event=STYLE_EVENT+4; break;
    case UINT32_C(0x150100a2): event=STYLE_EVENT+6; break;
    default: event=STYLE_EVENT+5; break;
    }
    if (detail_transform_event(scene->view, key-1) != STYLE_EVENT+14 ||
        detail_transform_event(scene->view, key) != event) return;

    /* The pinned original selector 15 performs only native key preparation. */
    scene->action(scene->view, STYLE_PREPARE);
    style_scene prepared;
    const enum style_control expected = style_touch.origin;
    if (!style_scene_read(&prepared, 0) || prepared.up_state || !style_same(scene, &prepared) ||
        style_hit(&prepared, style_touch.x, style_touch.y, 0) != expected ||
        style_hit(&prepared, x, y, 0) != expected || detail_transform_event(prepared.view, key) != event) {
        style_probe.stage = STYLE_PREPARE_REFUSED;
        return;
    }
    ++state.select_count;
    ++detail_diag[14];
    detail_diag[10] = event;
    style_probe.stage = STYLE_POSTED;
    state.ops.push_event(style_target(&prepared, expected), event, NULL);
}

static int style_pointer(uint32_t phase, int32_t x, int32_t y) {
    const int32_t tid = native_tid();
    if (tid <= 0 || tid != detail_owner()) return 0;
    if (phase < 1 || phase > 3) {
        const int active = style_touch.active;
        style_reset();
        return active;
    }
    if (phase == 1) style_reset();
    else if (!style_touch.active) return 0;

    style_scene current;
    const int onscreen = x >= 0 && x < 640 && y >= 0 && y < 480;
    const uint32_t prior_serial = style_probe.serial;
    const int available = onscreen && style_scene_read(&current, phase == 1);
    if (phase == 1 && style_probe.serial != prior_serial) {
        style_probe.x = (uint32_t)x;
        style_probe.y = (uint32_t)y;
    }
    const enum style_control hit = available ? style_hit(&current, x, y, phase == 1) : STYLE_NO_HIT;
    if (phase == 1) {
        if (hit == STYLE_NO_HIT) return 0;
        detail_reset();
        style_touch.scene = current;
        style_touch.x = x;
        style_touch.y = y;
        style_touch.origin = hit;
        style_touch.active = 1;
        style_touch.cancelled = style_touch.dragged = 0;
        return 1;
    }
    if (phase == 2) style_reset();
    if (style_touch.cancelled) return 1;
    if (hit != style_touch.origin || !style_same(&style_touch.scene, &current) ||
        style_touch.scene.up_state != current.up_state ||
        style_hit(&current, style_touch.x, style_touch.y, 0) != style_touch.origin) {
        style_touch.cancelled = 1;
        return 1;
    }
    const int dx = x - style_touch.x;
    const int dy = y - style_touch.y;
    if (dx > STYLE_TAP_SLOP || dx < -STYLE_TAP_SLOP || dy > STYLE_TAP_SLOP || dy < -STYLE_TAP_SLOP)
        style_touch.dragged = 1;
    if (phase == 2) style_release(&current, x, y);
    return 1;
}

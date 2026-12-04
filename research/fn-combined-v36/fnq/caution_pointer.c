/* One acknowledgment on the verified ILCE-7M3 4.04 Slot 2 media warning. */
#define CAUTION_PAGE UINT32_C(0x16)
#define CAUTION_REASON UINT32_C(0x0f82)
#define CAUTION_ENTER UINT32_C(0x15010062)
#define CAUTION_EVENT UINT32_C(0x13016003)

enum { CAUTION_SLOTS = 39, CAUTION_SLOP = 12, CAUTION_TARGET = 2 };
enum caution_stage {
    CAUTION_SCENE = 1, CAUTION_STATE, CAUTION_ABI, CAUTION_CAPTURE,
    CAUTION_WIDGET, CAUTION_LOCAL_MISS, CAUTION_GLOBAL_MISS, CAUTION_HIT,
    CAUTION_STALE, CAUTION_CANCELLED, CAUTION_TRANSLATOR, CAUTION_POSTED,
    CAUTION_HIT_UNLISTED
};

typedef struct {
    void *manager, *slots, *views[6], *system, *root, *icons[3];
    uint32_t generation;
} caution_scene;

static const struct {
    uint32_t slot, page, mode, vptr, typeinfo;
} caution_views[] = {
    {1,  0x97, 2, 0x87ba90, 0x87bbf8},
    {2,  0x9a, 1, 0x87d738, 0x87d70c},
    {3,  0x98, 1, 0x87c280, 0x87c3e8},
    {6,  0xbe, 0, 0x878328, 0x878510},
    {10, 0x1a, 1, 0x28c660, 0x28c63c},
    {36, 0x16, 6, 0x875320, 0x87530c}
};

static const struct {
    uint32_t key;
    int x, y, w, h;
} caution_icons[] = {
    {UINT32_C(0x807a1da9), 0, 0, 640, 480},
    {UINT32_C(0x807d1da9), 20, 4, 600, 416},
    {UINT32_C(0x807e1da9), 200, 340, 240, 56}
};

static struct {
    caution_scene scene;
    int32_t x, y;
    int active, cancelled;
} caution_touch;

static volatile struct {
    uint32_t serial, stage, view, reason, root, control, hit, hit_vptr, x, y, phase, event;
} caution_probe;

static void caution_reset(void) {
    caution_touch.active = 0;
}

static uintptr_t caution_module_base(const void *anchor, uintptr_t rva) {
    const uintptr_t address = (uintptr_t)anchor;
    if (!pointer_ok(anchor) || address <= rva) return 0;
    const uintptr_t base = address - rva;
    return (base & UINT32_C(0xfff)) == 0 ? base : 0;
}

static int caution_vptr(void *object, uintptr_t expected, uintptr_t typeinfo) {
    if (!pointer_ok(object) || (uintptr_t)detail_field(object, 0) != expected) return 0;
    return (uintptr_t)detail_field((unsigned char *)expected - 4, 0) == typeinfo;
}

static int caution_view_slots(caution_scene *out, uintptr_t vu2, uintptr_t vu4) {
    void *manager = stock_detail_manager;
    if (!pointer_ok(manager) || read_u32(manager, 0) != CAUTION_SLOTS) return 0;
    unsigned char *slots = detail_field(manager, 32);
    if (!pointer_ok(slots)) return 0;
    unsigned next = 0;
    for (unsigned i = 0; i < CAUTION_SLOTS; ++i) {
        void *view = detail_field(slots, 16u*i + 4u);
        const uint32_t page = read_u32(slots, 16u*i + 8u);
        if (next == sizeof caution_views / sizeof caution_views[0] || i != caution_views[next].slot) {
            if (view || page != UINT32_MAX) return 0;
            continue;
        }
        const uintptr_t base = i == 10 ? vu4 : vu2;
        if (page != caution_views[next].page ||
            !caution_vptr(view, base + caution_views[next].vptr, base + caution_views[next].typeinfo) ||
            read_u32(view, 4) != caution_views[next].mode) return 0;
        out->views[next++] = view;
    }
    out->manager = manager;
    out->slots = slots;
    return 1;
}

static int caution_scene_read(caution_scene *out, int probe) {
    if (probe) caution_probe.stage = CAUTION_SCENE;
    if (state.active_kind != FNQ_NONE || state.dialog_view || state.busy || popup_seen) return 0;
    const uintptr_t vu2 = caution_module_base(state.ops.fn_button_vtable, UINT32_C(0x8d50e0));
    const uintptr_t vu4 = caution_module_base(state.ops.fn_vtable, UINT32_C(0x292190));
    const uintptr_t obj = caution_module_base((const void *)state.ops.get_widget, UINT32_C(0x12e4a9));
    if (!vu2 || !vu4 || !obj || !caution_view_slots(out, vu2, vu4)) return 0;

    void *view = out->views[5];
    const uint32_t reason = read_u32(view, 0x144) & UINT32_C(0xffff);
    if (probe) {
        caution_probe.stage = CAUTION_STATE;
        caution_probe.view = (uint32_t)(uintptr_t)view;
        caution_probe.reason = reason;
    }
    if (read_u32(view, 0x18) != CAUTION_PAGE || detail_field(view, 0x24) != out->manager ||
        reason != CAUTION_REASON || read_u8(view, 0x13c) != 4 || read_u8(view, 0xe4) != 1 ||
        read_u8(view, 0x146) != 1 || read_u8(view, 0x147) || read_u8(view, 0x148)) return 0;
    if (probe) caution_probe.stage = CAUTION_ABI;
    const void *table = detail_field(view, 0);
    if ((uintptr_t)detail_field(view, 0x20) != vu2 + UINT32_C(0x16e4a5) ||
        (uintptr_t)read_ptr(table, 0xec) != vu2 + UINT32_C(0x171b19) ||
        (uintptr_t)read_ptr(table, 0xf8) != vu2 + UINT32_C(0x171003) ||
        read_u32(view, 0x74) != UINT32_C(0xf3a6733f) ||
        (uintptr_t)detail_field(view, 0x78) != vu2 + UINT32_C(0x16f4fd) ||
        read_u32(view, 0x80) != UINT32_C(0xab454b42) ||
        read_u32(view, 0x84) != UINT32_C(0x88307f42)) return 0;
    for (unsigned i = 2; i < 6; ++i)
        if (read_u32(view, 0x80 + 4*i) != UINT32_C(0x35cc4d2e)) return 0;

    if (probe) caution_probe.stage = CAUTION_CAPTURE;
    void *system = state.ops.widget_system();
    if (!pointer_ok(system)) return 0;
    for (unsigned char i = 0; i < 4; ++i)
        if (state.ops.get_capture(system, i)) return 0;

    if (probe) caution_probe.stage = CAUTION_WIDGET;
    void *root = NULL;
    for (unsigned i = 0; i < sizeof caution_icons / sizeof caution_icons[0]; ++i) {
        void *icon = view_widget(view, caution_icons[i].key);
        if (!caution_vptr(icon, vu2 + UINT32_C(0x8cded0), vu2 + UINT32_C(0x8ce090)) ||
            detail_field(icon, 0x1c) != icon || read_u8(icon, 0x20) != 8 || read_u8(icon, 0x21) != 2 ||
            read_u32(icon, 0x14c) != CAUTION_PAGE || state.ops.get_display(icon) != 1 ||
            !wb_bounds(icon, caution_icons[i].x, caution_icons[i].y, caution_icons[i].w, caution_icons[i].h)) return 0;
        void *parent = state.ops.widget_parent(icon);
        if (!root) {
            if (!caution_vptr(parent, obj + UINT32_C(0x121d200), obj + UINT32_C(0x121d2a0)) ||
                detail_field(parent, 0x1c) != parent || read_u8(parent, 0x20) != 0x0a ||
                read_u8(parent, 0x21) || !wb_bounds(parent, 0, 0, 640, 480)) return 0;
            root = parent;
        }
        if (parent != root) return 0;
        out->icons[i] = icon;
    }
    out->root = root;
    out->system = system;
    out->generation = state.generation;
    if (probe) {
        caution_probe.root = (uint32_t)(uintptr_t)root;
        caution_probe.control = (uint32_t)(uintptr_t)out->icons[CAUTION_TARGET];
    }
    return 1;
}

static int caution_same(const caution_scene *a, const caution_scene *b) {
    if (a->manager != b->manager || a->slots != b->slots || a->system != b->system ||
        a->root != b->root || a->generation != b->generation) return 0;
    for (unsigned i = 0; i < sizeof a->views / sizeof a->views[0]; ++i)
        if (a->views[i] != b->views[i]) return 0;
    for (unsigned i = 0; i < sizeof a->icons / sizeof a->icons[0]; ++i)
        if (a->icons[i] != b->icons[i]) return 0;
    return 1;
}

static int caution_hit(const caution_scene *scene, int32_t x, int32_t y, int probe) {
    void *icon = scene->icons[CAUTION_TARGET];
    const point p = {(float)x, (float)y};
    if (probe) caution_probe.stage = CAUTION_LOCAL_MISS;
    if (x < caution_icons[CAUTION_TARGET].x ||
        x >= caution_icons[CAUTION_TARGET].x + caution_icons[CAUTION_TARGET].w ||
        y < caution_icons[CAUTION_TARGET].y ||
        y >= caution_icons[CAUTION_TARGET].y + caution_icons[CAUTION_TARGET].h ||
        !widget_hit(icon, &p)) return 0;
    void *hit = state.ops.find_hit(scene->system, p.x, p.y, 0);
    /* v39: this exact foreground reason/layout/button passes original isHit,
     * while the global walk returns NULL. Foreign nonnull hits still reject. */
    const int allowed = !hit || hit == icon;
    if (probe) {
        caution_probe.hit = (uint32_t)(uintptr_t)hit;
        caution_probe.hit_vptr = pointer_ok(hit) ? (uint32_t)(uintptr_t)detail_field(hit, 0) : 0;
        caution_probe.stage = !hit ? CAUTION_HIT_UNLISTED : allowed ? CAUTION_HIT : CAUTION_GLOBAL_MISS;
    }
    return allowed;
}

static void caution_claim(void) {
    cancel_gesture();
    detail_reset();
    popup_reset();
    date_reset();
    scale_reset();
    iso_limit_reset();
    wb_reset();
    style_reset();
    horizontal_belt_cancel();
}

static int caution_pointer(uint32_t phase, int32_t x, int32_t y) {
    const int32_t tid = native_tid();
    if (tid <= 0 || tid != detail_owner()) return 0;
    if (phase == 1) caution_reset();
    else if (!caution_touch.active) return 0;

    if (phase < 1 || phase > 3) {
        caution_probe.stage = CAUTION_CANCELLED;
        caution_reset();
        return 1;
    }
    if (phase == 1) {
        /* Observe only the warning scene. Other controller requests keep the
         * last warning probe intact. */
        void *manager = stock_detail_manager;
        if (!pointer_ok(manager) || read_u32(manager, 0) != CAUTION_SLOTS) return 0;
        void *slots = detail_field(manager, 32);
        if (!pointer_ok(slots) || read_u32(slots, 16u*36u + 8u) != CAUTION_PAGE) return 0;
        ++caution_probe.serial;
        caution_probe.view = caution_probe.reason = caution_probe.root = caution_probe.control = 0;
        caution_probe.event = 0;
    }
    caution_probe.x = (uint32_t)x;
    caution_probe.y = (uint32_t)y;
    caution_probe.phase = phase;
    caution_probe.hit = caution_probe.hit_vptr = 0;
    if (phase == 2) caution_reset();
    if (phase != 1 && caution_touch.cancelled) return 1;

    caution_scene scene;
    const int eligible = caution_scene_read(&scene, 1) && caution_hit(&scene, x, y, 1);
    if (phase == 1) {
        if (!eligible) return 0;
        caution_claim();
        caution_touch.scene = scene;
        caution_touch.x = x;
        caution_touch.y = y;
        caution_touch.active = 1;
        caution_touch.cancelled = 0;
        return 1;
    }
    if (!eligible || !caution_same(&caution_touch.scene, &scene) ||
        !caution_hit(&scene, caution_touch.x, caution_touch.y, 0)) {
        if (eligible) caution_probe.stage = CAUTION_STALE;
        caution_touch.cancelled = 1;
        return 1;
    }
    /* Both coordinates are inside the same exact button before subtraction. */
    const int32_t dx = x - caution_touch.x;
    const int32_t dy = y - caution_touch.y;
    if (dx > CAUTION_SLOP || dx < -CAUTION_SLOP || dy > CAUTION_SLOP || dy < -CAUTION_SLOP) {
        caution_touch.cancelled = 1;
        caution_probe.stage = CAUTION_CANCELLED;
        return 1;
    }
    if (phase == 2) {
        const uint32_t event = detail_transform_event(scene.views[5], CAUTION_ENTER);
        if (event != CAUTION_EVENT) {
            caution_probe.stage = CAUTION_TRANSLATOR;
            return 1;
        }
        caution_scene current;
        if (!caution_scene_read(&current, 0) || !caution_same(&scene, &current) ||
            !caution_hit(&current, x, y, 0) || !caution_hit(&current, caution_touch.x, caution_touch.y, 0)) {
            caution_probe.stage = CAUTION_STALE;
            return 1;
        }
        caution_probe.event = event;
        caution_probe.stage = CAUTION_POSTED;
        state.ops.push_event(current.icons[CAUTION_TARGET], event, NULL);
    }
    return 1;
}

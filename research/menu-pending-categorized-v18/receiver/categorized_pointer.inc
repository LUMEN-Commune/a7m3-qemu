/* The stock categorized assignment popup places GEN_CalcHltInfo over the row
 * labels. Resolve the current native row geometry before legacy dispatch. */
#if defined(MENU_RECEIVER_HOST_TEST)
static void *category_view_manager;
#else
extern void *category_view_manager __asm__("pViewManager");
#endif

static struct {
    uint32_t active, revision, top, selected, slot;
    int32_t x, y;
    int moved;
    void *label;
} category_contact;

static void category_cancel(void) {
    category_contact.active = 0;
}

static int category_foreground(void) {
    void *manager = category_view_manager;
    if (!manager) return 0;
    uint32_t count = read_u32(manager, 0), mask = 0;
    void *slots = read_ptr(manager, 32);
    if (!slots || count > 256) return 0;
    for (uint32_t i = 0; i < count; ++i) {
        void *view = read_ptr(slots, 16*i+4);
        if (!view) continue;
        uint32_t bit;
        switch (read_u32(slots, 16*i+8)) {
        case 0x97: bit = 1; break;
        case 0x9a: bit = 2; break;
        case 0x98: bit = 4; break;
        case 0xbe: bit = 8; break;
        case 0x11: bit = 16; break;
        case 0xaf:
            if (view != state.view || !(mask & 16)) return 0;
            bit = 32; break;
        default: return 0;
        }
        if (mask & bit) return 0;
        mask |= bit;
    }
    return mask == 63;
}

static int category_context(menu_context *context) {
    void *list = NULL, *system;
    if (state.view == NULL || state.busy || state.capture_owned ||
        state.header.active || state.tap.active || state.swipe.active ||
        state.ui_tid != current_tid() || !menu_input_foreground() ||
        read_u32(state.view, 0x130) != 4 || !view_list(state.view,&list) ||
        !load_list_context(list,list,context)) return 0;
    unsigned char *popup = context->popup, *body = popup + 0x4f4;
    void *group = (unsigned char *)list + 0xb968;
    if (state.ops.widget_parent(body) != popup ||
        state.ops.widget_parent(popup) != group ||
        state.ops.widget_parent(group) != list ||
        read_u8(popup, 0x21) != 0 || read_u8(body, 0x21) != 0) return 0;
    system = state.ops.widget_system();
    return system != NULL && state.ops.get_mouse_capture(system, 0) == NULL;
}

static int category_row(const menu_context *context, int32_t x, int32_t y,
                        void **hit_label, uint32_t *hit_slot) {
    int hits = 0;
    unsigned char *popup = context->popup;
    uint32_t count = context->popup_count - context->popup_top;
    if (count > context->popup_capacity) count = context->popup_capacity;
    for (uint32_t i = 0; i < count; ++i) {
        unsigned char *label = popup + POPUP_LABEL_OFFSET + i*POPUP_LABEL_STRIDE;
        if (read_ptr(label, 0) != state.ops.vtable_popup_label ||
            read_ptr(label, 0x1c) != label || read_u8(label, 0x21) != 0 ||
            state.ops.widget_parent(label) != popup+0x4f4) continue;
        const volatile float *rect = (const volatile float *)(label+0x90);
        float left=rect[0], top=rect[1], width=rect[2], height=rect[3];
        if (!(left >= 0 && top >= 0 && width > 0 && height > 0 &&
              left+width <= 640 && top+height <= 480)) continue;
        if ((float)x >= left && (float)x < left+width &&
            (float)y >= top && (float)y < top+height) {
            *hit_label = label;
            *hit_slot = i;
            ++hits;
        }
    }
    return hits == 1;
}

int a7m3_menu_categorized_pointer(uint32_t phase, int32_t x, int32_t y) {
    menu_context context;
    void *label = NULL;
    uint32_t slot = 0;
    if (phase == 1) {
        category_cancel();
        if (!category_context(&context) || !category_row(&context,x,y,&label,&slot))
            return 0;
        if (state.pending) {
            if (!activate_pending(state.view,label)) return 0;
        } else if (state.attached && state.list != context.list) {
            state.list = context.list;
            ++state.generation;
        }
        if (!state.attached || !load_context(context.list,&context)) return 0;
        category_contact.active = 1;
        category_contact.label = label;
        category_contact.slot = slot;
        category_contact.revision = context.revision;
        category_contact.top = context.popup_top;
        category_contact.selected = context.menu_highlight;
        category_contact.x = x;
        category_contact.y = y;
        category_contact.moved = 0;
        ++state.mouse_down_count;
        return 1;
    }
    if (!category_contact.active) return 0;
    if ((phase != 2 && phase != 3) || x < 0 || x >= 640 || y < 0 || y >= 480 ||
        !category_context(&context) || context.revision != category_contact.revision ||
        context.popup_top != category_contact.top ||
        context.menu_highlight != category_contact.selected) {
        category_cancel();
        return 1;
    }
    int32_t dx = x-category_contact.x, dy = y-category_contact.y;
    int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ax > 24 || ay > 24) category_contact.moved = 1;
    if (phase == 3) return 1;
    category_cancel();
    ++state.mouse_up_count;
    if (ay >= (int32_t)A7M3_MENU_SWIPE_MIN_DISTANCE && 2*ay >= 3*ax) {
        menu_swipe_navigation nav = {
            .owner = (uintptr_t)context.view, .revision = context.revision,
            .scope = MENU_SWIPE_POPUP, .family = context.family,
            .page_top = context.popup_top, .axis = MENU_SWIPE_AXIS_VERTICAL,
            .direction = dy < 0 ? MENU_SWIPE_NEXT : MENU_SWIPE_PREVIOUS
        };
        (void)swipe_navigate(NULL,&nav);
    } else if (!category_contact.moved && category_row(&context,x,y,&label,&slot) &&
               label == category_contact.label && slot == category_contact.slot) {
        tap_target target;
        if (target_for_slot(&context,slot,label,&target) && select_target(NULL,&target))
            (void)confirm_target(NULL,&target);
    }
    return 1;
}

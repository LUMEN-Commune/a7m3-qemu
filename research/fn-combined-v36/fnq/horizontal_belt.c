#include "horizontal_belt.h"
#include <stdint.h>

/* Vector2 is two IEEE-754 binary32 words in the stock ARM soft-float ABI. */
typedef struct { uint32_t x, y; } point;
extern void *widget_for_id(void *, uint32_t) __asm__("_ZN8ViewBase9getWidgetEj");
extern int display_state(void *) __asm__("_ZN20LayoutableWidgetBase12getDispStateEv");
extern int hit(void *, const point *) __asm__("_ZN2ux6wgtsys6Widget5isHitERKNS_4core7Vector2E");
extern int count(void *) __asm__("_ZN12GEN_GridList14getListItemNumEv");
extern int selected(void *) __asm__("_ZNK12GEN_GridList18getSingleSelectPosEv");
extern int cache_first(void *) __asm__("_ZN12GEN_GridList18getCacheStartIndexEv");
extern int cache_end(void *) __asm__("_ZN12GEN_GridList16getCacheEndIndexEv");
extern int logical_pos(void *, int) __asm__("_ZN12GEN_GridList13calcItemIndexEi");
typedef void (*scroll_method)(void *, int, int, int);
extern void scroll_fn(void *, int, int, int) __asm__("_ZN20PAS_MenuSelectBeltFn9reqScrollE17WGT_MoveDirectionN24PAS_MenuSelectBeltBaseFn6BeltIDEi");
extern void scroll_wheel(void *, int, int, int) __asm__("_ZN23PAS_MenuSelectBeltWheel9reqScrollE17WGT_MoveDirectionN27PAS_MenuSelectBeltBaseWheel6BeltIDEi");
extern uint32_t wheel_view_event(void *, uint32_t) __asm__("_ZN8ViewBase35transformByTriggerTableForFuncEventEm");
extern void wheel_post_event(void *,uint32_t,void *) __asm__("_ZN13AppWidgetBase9pushEventEmP9ParamList");

struct layout { const char *view_name; uint32_t id; scroll_method scroll; };
static const struct layout layouts[] = {
    {"10ViewFnMenu", 0xe22901f2u, scroll_fn},
    {"13ViewQuickNavi", 0xe22901f2u, scroll_fn},
    {"23ViewManualControlDial_D", 0x37fb5276u, scroll_fn},
    {"12ViewFocusSet", 0x772492a1u, scroll_wheel},
    {"16ViewShutterSpeed", 0x772492a1u, scroll_wheel},
    {"11ViewTriDial", 0x772492a1u, scroll_wheel}
};

struct target {
    void *view, *belt, *grid;
    const struct layout *layout;
    int body, size, cursor, item;
};
static struct {
    struct target target;
    int x, y, cancelled;
    unsigned generation;
} gesture;

static int named(void *instance, const char *expected) {
    if (!instance) return 0;
    void *const *vt = *(void *const **)instance;
    if (!vt || !vt[-1]) return 0;
    const char *name = ((const char *const *)vt[-1])[1];
    if (!name) return 0;
    while (*name && *name == *expected) { ++name; ++expected; }
    return *name == *expected;
}

static int word(const unsigned char *object, unsigned offset) {
    return *(const int *)(object + offset);
}

static uint32_t screen_float(unsigned pixels) {
    if (!pixels) return 0;
    unsigned exponent = 31u - (unsigned)__builtin_clz(pixels);
    return ((127u + exponent) << 23) | ((pixels << (23u - exponent)) & 0x7fffffu);
}

static int locate(void *view, int x, int y, struct target *out) {
    if (!view || x < 0 || x >= 640 || y < 0 || y >= 480) return 0;
    const struct layout *layout = 0;
    for (unsigned i = 0; i < sizeof(layouts)/sizeof(layouts[0]); ++i) {
        if (named(view, layouts[i].view_name)) { layout = &layouts[i]; break; }
    }
    if (!layout) return 0;
    int state = word(view, 4);
    /* The Fn page installs its interactive trigger table for both 2 and 3.
     * Quick installs the same class of navigation handlers for 1 and 2. */
    if (layout == &layouts[0]) {
        if (state != 2 && state != 3) return 0;
    } else if (layout == &layouts[1]) {
        if (state != 1 && state != 2) return 0;
    } else if (layout == &layouts[3]) {
        /* FocusSet opens its area belt on entry to state 2. */
        if (state != 2) return 0;
    } else if (state != 1) return 0;
    unsigned char *belt = widget_for_id(view, layout->id);
    if (!named(belt, layout->scroll == scroll_fn ? "20PAS_MenuSelectBeltFn" : "23PAS_MenuSelectBeltWheel") ||
        !display_state(belt)) return 0;
    /* Stock reqScroll records which of the two nested grids it owns here. */
    int body_index = word(belt, 0x1c8c);
    if (body_index != 0 && body_index != 1) return 0;
    unsigned char *owner = view;
    if (layout == &layouts[3] &&
        (body_index != 0 || *(void **)(owner + 0x12c) != belt)) return 0;
    if (layout == &layouts[0] &&
        (*(void **)(owner + 0x148) != belt || word(owner, 0x360) < 2 ||
         word(owner, 0x360) > 3 || word(owner, 0x1c4) != body_index)) return 0;
    if (layout == &layouts[1] &&
        (*(void **)(owner + 0x310) != belt || word(owner, 0x158) != 2 ||
         word(owner, 0x154) != body_index)) return 0;
    unsigned char *body = belt + (body_index ? 0x1030 : 0x3f0);
    if (!display_state(body) || !body[0xc30] || body[0xc3c]) return 0;
    unsigned char *grid = body + 0x3e0;
    if (!named(grid, "12GEN_GridList")) return 0;
    const uint32_t w = (uint32_t)word(grid, 0x98), h = (uint32_t)word(grid, 0x9c);
    point p = {screen_float((unsigned)x), screen_float((unsigned)y)};
    if (!h || w <= h || w >= 0x7f800000u || !hit(grid, &p)) return 0;
    int n = count(grid), cursor = selected(grid);
    if (n < 2 || cursor < cache_first(grid) || cursor >= cache_end(grid)) return 0;
    int item = logical_pos(grid, cursor);
    if (item < 0 || item >= n) return 0;
    *out = (struct target){view, belt, grid, layout, body_index, n, cursor, item};
    return 1;
}

void horizontal_belt_cancel(void) { gesture.target.view = 0; }

int horizontal_belt_pointer(void *view, unsigned generation, unsigned phase, int x, int y) {
    if (phase == 1) {
        horizontal_belt_cancel();
        if (!locate(view, x, y, &gesture.target)) return 0;
        gesture.generation = generation;
        gesture.x = x;
        gesture.y = y;
        gesture.cancelled = 0;
        return 1;
    }
    if (!gesture.target.view) return 0;
    struct target old = gesture.target;
    if (phase != 2 && phase != 3) { horizontal_belt_cancel(); return 1; }
    if (phase == 2) horizontal_belt_cancel();
    if (gesture.cancelled) return 1;
    struct target now;
    if (view != old.view || generation != gesture.generation || !locate(view, x, y, &now) ||
        now.layout != old.layout || now.belt != old.belt || now.grid != old.grid ||
        now.body != old.body || now.size != old.size || now.cursor != old.cursor ||
        now.item != old.item) { gesture.cancelled = 1; return 1; }
    int dx = x - gesture.x, dy = y - gesture.y;
    int ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy;
    if (ay >= 32 && ay > ax) { gesture.cancelled = 1; return 1; }
    if (phase == 2 && ax >= 32 && ax >= 2 * ay) {
        if (now.layout == &layouts[3]) {
            /* The native FocusSet action also schedules the model write and
             * renews the visible belt's three-second inactivity timer. */
            uint32_t key = dx < 0 ? 0x150a0c40u : 0x150a0c30u;
            uint32_t expected = dx < 0 ? 0x1304c003u : 0x1304c002u;
            uint32_t event = wheel_view_event(now.view,key);
            if (event == expected) wheel_post_event(now.belt,event,0);
        } else {
            now.layout->scroll(now.belt, dx < 0 ? 3 : 2, now.body, 1);
        }
    }
    return 1;
}

int horizontal_belt_replay_safe(void *view,unsigned generation,int x,int y) {
    if (!gesture.target.view || gesture.target.view!=view ||
        gesture.generation!=generation ||
        !horizontal_belt_pointer(view,generation,3,x,y)) return 0;
    return gesture.target.view==view && !gesture.cancelled;
}

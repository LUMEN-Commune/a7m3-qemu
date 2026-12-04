#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "horizontal_belt.c"

static _Alignas(8) unsigned char test_view[0x400], test_belt[0x2000];
static int vis, body_vis, nrows, pos, calls, direction, expected_body;
static void *tables[3][2], *infos[3][2];
static const struct layout *test_layout;
static void *expected_grid(void) { return test_belt + (expected_body ? 0x1030 : 0x3f0) + 0x3e0; }
static void name_object(void *obj, unsigned slot, const char *name) {
    infos[slot][1] = (void *)name;
    tables[slot][0] = infos[slot];
    *(void ***)obj = &tables[slot][1];
}
void *widget_for_id(void *v, uint32_t id) {
    assert(v == test_view);
    return id == test_layout->id ? test_belt : 0;
}
int display_state(void *object) { return object == test_belt ? vis : body_vis; }
int hit(void *obj, const point *p) {
    assert(obj == expected_grid());
    float x, y;
    memcpy(&x, &p->x, 4); memcpy(&y, &p->y, 4);
    return 50 <= x && x < 500 && 110 <= y && y < 200;
}
int count(void *g) { assert(g == expected_grid()); return nrows; }
int selected(void *g) { assert(g == expected_grid()); return pos; }
int cache_first(void *g) { assert(g == expected_grid()); return 0; }
int cache_end(void *g) { assert(g == expected_grid()); return nrows; }
int logical_pos(void *g, int cursor) { assert(g == expected_grid()); return cursor; }
static void record(void *b, int dir, int body, int step) {
    assert(b == test_belt && body == expected_body && step == 1);
    ++calls; direction = dir;
    pos += dir == 3 ? 1 : -1;
}
void scroll_fn(void *b, int dir, int body, int step) {
    assert(test_layout->scroll == scroll_fn); record(b, dir, body, step);
}
void scroll_wheel(void *b, int dir, int body, int step) {
    assert(test_layout->scroll == scroll_wheel); record(b, dir, body, step);
}
uint32_t wheel_view_event(void *v,uint32_t key) {
    assert(v == test_view && (key == 0x150a0c40u || key == 0x150a0c30u));
    return key == 0x150a0c40u ? 0x1304c003u : 0x1304c002u;
}
void wheel_post_event(void *b,uint32_t event,void *args) {
    assert(!args && (event == 0x1304c003u || event == 0x1304c002u));
    record(b,event == 0x1304c003u ? 3 : 2,0,1);
}
static void setup(unsigned layout, int body) {
    memset(test_view, 0, sizeof(test_view)); memset(test_belt, 0, sizeof(test_belt));
    test_layout = &layouts[layout]; expected_body = body;
    unsigned char *b = test_belt + (body ? 0x1030 : 0x3f0);
    name_object(test_view, 0, test_layout->view_name);
    name_object(test_belt, 1, layout < 3 ? "20PAS_MenuSelectBeltFn" : "23PAS_MenuSelectBeltWheel");
    unsigned char *g = expected_grid(); name_object(g, 2, "12GEN_GridList");
    *(int *)(test_view + 4) = (layout == 0 || layout == 3) ? 2 : 1;
    *(void **)(test_view + 0x148) = test_belt; *(void **)(test_view + 0x310) = test_belt;
    *(void **)(test_view + 0x12c) = test_belt;
    *(int *)(test_view + 0x360) = 2; *(int *)(test_view + 0x1c4) = body;
    *(int *)(test_view + 0x158) = 2; *(int *)(test_view + 0x154) = body;
    *(int *)(test_belt + 0x1c8c) = body; b[0xc30] = 1;
    *(float *)(g + 0x98) = 450.0f; *(float *)(g + 0x9c) = 90.0f;
    vis = body_vis = 1; nrows = 5; pos = 2; calls = direction = 0;
    horizontal_belt_cancel();
}
static int event(unsigned ph, int x, int y) { return horizontal_belt_pointer(test_view, 42, ph, x, y); }
static void start(void) { assert(event(1, 220, 140)); }
int main(void) {
    for (unsigned x = 0; x < 640; ++x) {
        float f = (float)x; uint32_t bits;
        memcpy(&bits, &f, sizeof(bits)); assert(bits == screen_float(x));
    }
    for (unsigned l = 0; l < 6; ++l) for (int b = 0; b < 2; ++b) {
        setup(l, b);
        if (l == 3 && b == 1) { assert(!event(1,220,140)); continue; }
        start(); assert(event(3, 190, 140)); assert(calls == 0);
        assert(event(2, 164, 145)); assert(direction == 3 && pos == 3);
        start(); assert(event(2, 310, 140)); assert(direction == 2 && calls == 2 && pos == 2);
        start(); assert(event(2, 220, 140)); assert(calls == 2);
        start(); assert(event(3, 30, 140)); assert(event(2, 280, 140)); assert(calls == 2);
        start(); assert(event(3, 225, 182)); assert(event(2, 280, 140)); assert(calls == 2);
        start(); assert(horizontal_belt_pointer(test_view,43,2,280,140)); assert(calls == 2);
        start(); ++pos; assert(event(2, 280, 140)); assert(calls == 2); --pos;
        start(); assert(event(4, 220, 140)); assert(!event(2, 280, 140)); assert(calls == 2);
        vis = 0; assert(!event(1, 220, 140)); vis = 1;
        body_vis = 0; assert(!event(1, 220, 140)); body_vis = 1;
        nrows = 1; assert(!event(1, 220, 140)); nrows = 5;
        assert(!event(1, 220, 15)); assert(!event(1, -1, 150));
        if (l == 0) { *(int *)(test_view+0x360) = 0; assert(!event(1,220,140)); }
        if (l == 1) { *(int *)(test_view+0x158) = 0; assert(!event(1,220,140)); }
        if (l == 3) { *(int *)(test_view+4) = 1; assert(!event(1,220,140)); }
    }
    puts("6 layout types: active-body ownership, FocusSet state 2, bidirectional scrolling and cancellation passed");
    return 0;
}

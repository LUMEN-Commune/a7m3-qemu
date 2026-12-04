#include "fnq_component.h"
#include "menu_event.h"
#include <stdio.h>
#include <string.h>

#if defined(FNQ_TEST_NATIVE_QUEUE)
/* Exercise the production queued entry, including ownership/cancel/Quick
 * cases, with the same strict core resolver as the direct entry. */
#define a7m3_fnq_pointer a7m3_fnq_detail_pointer
#endif

typedef union blob { uintptr_t align; unsigned char bytes[0x400]; } blob;
typedef struct quick_position { uint32_t x, y; uint8_t tail[4]; } quick_position;
typedef struct quick_node { uint32_t key; } quick_node;

static blob view, buttons[12], quick_button, foreign;
static uint32_t view_vt, button_vt, quick_button_vt;
static blob quick_view_vt;
static void *captured, *global_hit;
static unsigned caution_on, pushed, checks;
static quick_position quick_cursor;
static quick_node quick_nodes[16];
static uint8_t quick_mapping[42];
static unsigned quick_select_count, quick_wrong_cursor, substituted_item;

static const uint32_t fn_ids[12] = {
    0xa50e7508u,0x0267006du,0x5fbf8bd2u,0xbd181737u,
    0x2fac4774u,0x8d04d2d9u,0xea5d5e3eu,0x47b5e9a3u,
    0xba4a19e0u,0x17a2a545u,0xb8b7006du,0x441c006du
};

static void put(void *p, unsigned offset, const void *value) {
    memcpy((unsigned char *)p + offset, &value, sizeof value);
}
static void *get(void *v, uint32_t id) {
    unsigned i;
    (void)v;
    for (i = 0; i < 12; ++i)
        if (fn_ids[i] == id) return buttons[i].bytes;
    return id == 0x4a861e81u ? quick_button.bytes : NULL;
}
static int disp(void *p) { (void)p; return 1; }
static unsigned caution(void) { return caution_on; }
static unsigned char feedback(void) { return 0; }
static void *system(void) { return view.bytes; }
static void *find(void *s, float x, float y, uint32_t f) {
    (void)s; (void)x; (void)y; (void)f; return global_hit;
}
static int hit(void *p, const void *v) {
    const float *xy = v;
    return (p == buttons[1].bytes && xy[0] == 475.0f && xy[1] == 338.0f) ||
           (p == quick_button.bytes && xy[0] == 589.0f && xy[1] == 100.0f);
}
static void *parent(const void *p) { (void)p; return NULL; }
static void *capture(const void *s, unsigned char mouse) {
    (void)s; (void)mouse; return captured;
}
static void setcap(void *p, unsigned char mouse, int on) {
    (void)mouse; captured = on ? p : NULL;
}
static void push(void *p, uint32_t event, void *params) {
    (void)p; (void)params; if (event == 0x15010062u) ++pushed;
}
static void noop(void *p) { (void)p; }
static void next(void *p) {
    uint32_t *slot = (uint32_t *)((unsigned char *)p + 0x14c);
    if (*slot < 11) ++*slot;
}
static int32_t tid(void) { return 9; }

static void qmake(void *out, uint32_t x, uint32_t y) {
    quick_position *position = out;
    memset(position, 0, sizeof *position);
    position->x = x; position->y = y; position->tail[0] = 1;
}
static uint32_t qmap(void *map, const void *where) {
    const quick_position *position = where;
    uint32_t slot;
    (void)map;
    if (position->x >= 6 || position->y >= 7) return 0xffu;
    slot = position->x + 6u * position->y;
    return quick_mapping[slot];
}
static void qselect(void *v, const void *where) {
    (void)v; (void)where;
}
static void qmove(void *v, uint32_t action) {
    (void)v;
    ++quick_select_count;
    if (!quick_wrong_cursor && action == 4) ++quick_cursor.x;
}
static void qcopy(void *out, const void *cursor) {
    memcpy(out, cursor, sizeof(quick_position));
}
static int qvalid(const void *where) {
    const quick_position *position = where;
    return position->tail[0] != 0 && position->x < 6 && position->y < 7;
}
/* The native model can substitute a different item in some settings. */
static void *qcurrent(void *v) { (void)v; return &quick_nodes[substituted_item ? 9 : 7]; }
static uint32_t qkey(void *v, void *node) {
    (void)v; return ((quick_node *)node)->key;
}
static void *qat(void *v, uint32_t index) {
    (void)v; return index < 16 ? &quick_nodes[index] : NULL;
}

uint32_t menu_native_kind(const void *p) { (void)p; return 0; }
uint32_t menu_native_mouse(const void *p) { (void)p; return 0; }
enum tap_result menu_widget_event_404(tap_state *s, const tap_menu_ops *o,
    menu_event_resolve resolve, uint32_t widget, const void *event, size_t bytes,
    int handled, uint32_t threshold) {
    (void)s; (void)o; (void)resolve; (void)widget; (void)event; (void)bytes;
    (void)handled; (void)threshold; return TAP_PASS;
}
void stock_set_mode(void *p, unsigned char mode)
    __asm__("_ZN2ux6wgtsys6Widget7setModeENS0_10WidgetModeE");
void stock_set_mode(void *p, unsigned char mode) {
    ((unsigned char *)p)[0x21] = mode;
}

#define CHECK(x) do { ++checks; if (!(x)) { \
    printf("fail:%d\n", __LINE__); return 1; } } while (0)

static int click(int32_t x, int32_t y) {
    if (a7m3_fnq_pointer(1, x, y) != 1) return 0;
    return a7m3_fnq_pointer(2, x, y) == 1;
}

int main(void) {
    a7m3_fnq_host_api api;
    a7m3_fnq_status before_status, after_status;
    unsigned i, before_push, before_select;

    memset(&api, 0, sizeof api);
    memset(&view, 0, sizeof view);
    put(view.bytes, 0, &view_vt);
    *(uint32_t *)(view.bytes + 4) = 2;
    for (i = 0; i < 12; ++i) {
        put(buttons[i].bytes, 0, &button_vt);
        put(buttons[i].bytes, 0x1c, buttons[i].bytes);
        buttons[i].bytes[0x21] = 0;
        *(uint32_t *)(view.bytes + 0x298 + i * 8) = 0;
    }
    api.fn_entry=noop; api.fn_exit=noop; api.quick_entry=noop; api.quick_exit=noop;
    api.dialog_entry=noop; api.dialog_exit=noop; api.get_widget=get;
    api.get_display=disp; api.caution_active=caution;
    api.feedback_caution_active=feedback; api.widget_system=system;
    api.find_hit=find; api.widget_is_hit=hit; api.widget_parent=parent;
    api.get_capture=capture; api.set_capture=setcap; api.push_event=push;
    api.fn_next=next; api.quick_make_pos=qmake; api.quick_map=qmap;
    api.quick_select=qselect; api.quick_copy_pos=qcopy; api.quick_pos_valid=qvalid;
    api.quick_current_item=qcurrent; api.quick_item_key=qkey; api.quick_item_at=qat;
    api.current_tid=tid; api.fn_vtable=&view_vt; api.quick_vtable=&quick_view_vt;
    api.dialog_vtable=(void *)2; api.fn_button_vtable=&button_vt;
    api.quick_button_vtable=&quick_button_vt; api.dialog_button_vtable=(void *)4;

    CHECK(a7m3_fnq_host_init(&api));
    a7m3_fnq_fn_entry(view.bytes);
    CHECK(a7m3_fnq_pointer(1,475,338)==1);
    CHECK(captured==buttons[1].bytes);
    CHECK(a7m3_fnq_pointer(3,475,338)==1);
    CHECK(a7m3_fnq_pointer(2,475,338)==1);
    CHECK(*(uint32_t*)(view.bytes+0x14c)==1);
    CHECK(pushed==1);
    CHECK(captured==NULL);
    CHECK(a7m3_fnq_pointer(2,475,338)==0);
    global_hit=foreign.bytes;
    CHECK(a7m3_fnq_pointer(1,475,338)==0);
    global_hit=NULL; caution_on=1;
    CHECK(a7m3_fnq_pointer(1,475,338)==0);
    caution_on=0;
    CHECK(a7m3_fnq_pointer(1,475,338)==1);
    CHECK(a7m3_fnq_pointer(4,475,338)==1);
    CHECK(captured==NULL);
    CHECK(a7m3_fnq_pointer(1,476,338)==0);

    a7m3_fnq_fn_exit(view.bytes);
    memset(&view, 0, sizeof view);
    put(view.bytes, 0, &quick_view_vt);
    put(quick_view_vt.bytes, 0xf8, (const void *)qmove);
    *(uint32_t *)(view.bytes + 4) = 1;
    memset(&quick_button, 0, sizeof quick_button);
    put(quick_button.bytes, 0, &quick_button_vt);
    put(quick_button.bytes, 0x1c, quick_button.bytes);
    memset(quick_mapping, 0xff, sizeof quick_mapping);
    quick_mapping[4] = 7;
    for (i=0; i<4; ++i) quick_mapping[i]=9;
    quick_nodes[7].key = 0x7007u;
    quick_nodes[9].key = 0x9009u;
    qmake(&quick_cursor, 0, 0);
    put(view.bytes, 0x344, &quick_cursor);
    a7m3_fnq_quick_entry(view.bytes);

    CHECK(a7m3_fnq_get_status(&before_status, sizeof before_status));
    before_push = pushed;
    CHECK(click(589,100));
    CHECK(quick_cursor.x==4 && quick_cursor.y==0);
    CHECK(quick_select_count==4);
    CHECK(pushed==before_push+1);
    CHECK(captured==NULL);
    CHECK(a7m3_fnq_get_status(&after_status, sizeof after_status));
    CHECK(after_status.select_count==before_status.select_count+1);
    CHECK(after_status.confirm_count==before_status.confirm_count+1);

    before_status=after_status; before_push=pushed; before_select=quick_select_count;
    CHECK(click(589,100));
    CHECK(quick_select_count==before_select);
    CHECK(pushed==before_push+1);
    CHECK(a7m3_fnq_get_status(&after_status, sizeof after_status));
    CHECK(after_status.select_count==before_status.select_count);
    CHECK(after_status.confirm_count==before_status.confirm_count+1);

    qmake(&quick_cursor,0,0); quick_wrong_cursor=1;
    before_status=after_status; before_push=pushed; before_select=quick_select_count;
    CHECK(click(589,100));
    CHECK(quick_select_count==before_select+1);
    CHECK(pushed==before_push);
    CHECK(a7m3_fnq_get_status(&after_status, sizeof after_status));
    CHECK(after_status.select_count==before_status.select_count+1);
    CHECK(after_status.confirm_count==before_status.confirm_count);

    qmake(&quick_cursor,4,0); substituted_item=1;
    before_push=pushed;
    CHECK(click(589,100));
    CHECK(pushed==before_push);
    printf("fnq quick-cursor fixture: %u checks passed\n", checks);
    return 0;
}

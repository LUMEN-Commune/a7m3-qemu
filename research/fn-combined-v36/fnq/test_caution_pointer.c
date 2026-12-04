#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { float x, y; } point;
enum { FNQ_NONE, FNQ_DIALOG };
static _Alignas(4096) unsigned char vu2_mem[0x8d6000], vu4_mem[0x293000], obj_mem[0x121e000];
static _Alignas(8) unsigned char manager[0x30], slots[39*16], views[6][0x160];
static _Alignas(8) unsigned char icons[3][0x160], alternate_icon[0x160], roots[2][0xa0];
static _Alignas(8) unsigned char alternate_underlay[0x40], foreign[0x40], system;
static void *stock_detail_manager;
static void *registered[3], *parents[3], *top_hit;
static uintptr_t vu2, vu4, obj;
static uint32_t reset_mask, posted, translated, event;
static int32_t owner, tid;
static unsigned captures;
static int bad_local, bad_conversion, translation_mutation, popup_seen, popup_claim, popup_calls;

static void word(void *p, unsigned off, uint32_t value) {
    memcpy((unsigned char *)p+off,&value,sizeof value);
}

static void pointer(void *p, unsigned off, uintptr_t value) {
    assert(value <= UINT32_MAX);
    word(p,off,(uint32_t)value);
}

static uint32_t read_u32(const void *p, unsigned off) {
    uint32_t value;
    memcpy(&value,(const unsigned char *)p+off,sizeof value);
    return value;
}

static uint8_t read_u8(const void *p, unsigned off) {
    return ((const unsigned char *)p)[off];
}

static void *read_ptr(const void *p, unsigned off) {
    return (void *)(uintptr_t)read_u32(p,off);
}

static void *detail_field(void *p, unsigned off) {
    return read_ptr(p,off);
}

static int pointer_ok(const void *p) {
    return p != NULL && (uintptr_t)p <= UINT32_MAX;
}

static void put_bounds(void *p, float x, float y, float w, float h) {
    const float bounds[] = {x,y,w,h};
    memcpy((unsigned char *)p+0x90,bounds,sizeof bounds);
}

static int wb_bounds(void *p, int x, int y, int w, int h) {
    const float want[] = {(float)x,(float)y,(float)w,(float)h};
    return !memcmp((unsigned char *)p+0x90,want,sizeof want);
}

static int32_t native_tid(void) { return tid; }
static int32_t detail_owner(void) { return owner; }
static void *widget_system(void) { return &system; }
static void cancel_gesture(void) { reset_mask |= 1u << 0; }
static void detail_reset(void) { reset_mask |= 1u << 1; }
static void popup_reset(void) { reset_mask |= 1u << 2; }
static void date_reset(void) { reset_mask |= 1u << 3; }
static void scale_reset(void) { reset_mask |= 1u << 4; }
static void iso_limit_reset(void) { reset_mask |= 1u << 5; }
static void wb_reset(void) { reset_mask |= 1u << 6; }
static void style_reset(void) { reset_mask |= 1u << 7; }
static void horizontal_belt_cancel(void) { reset_mask |= 1u << 8; }

static void *capture(void *p, unsigned char i) {
    assert(p == &system && i < 4);
    return captures & (1u << i) ? foreign : NULL;
}

static int display(void *p) { return read_u8(p,0x15c); }

static void *view_widget(void *view, uint32_t key) {
    assert(view == views[5]);
    switch (key) {
    case 0x807a1da9: return registered[0];
    case 0x807d1da9: return registered[1];
    case 0x807e1da9: return registered[2];
    default: assert(0); return NULL;
    }
}

static void *parent(void *p) {
    for (unsigned i=0; i<3; ++i)
        if (p == registered[i]) return parents[i];
    return NULL;
}

static int widget_hit(void *p, const point *pt) {
    assert(p == registered[2]);
    return !bad_local && pt->x >= 200 && pt->x < 440 && pt->y >= 340 && pt->y < 396;
}

static void *find_hit(void *p, float x, float y, uint32_t flags) {
    assert(p == &system && flags == 0 && x >= 200 && x < 440 && y >= 340 && y < 396);
    return top_hit;
}

static uint32_t detail_transform_event(void *p, uint32_t input) {
    assert(p == views[5] && input == 0x15010062u && !posted);
    ++translated;
    if (translation_mutation == 1) word(views[5],0x144,0x10f81);
    if (translation_mutation == 2) captures = 8;
    if (translation_mutation == 3) top_hit = foreign;
    return bad_conversion ? 3u : 0x13016003u;
}

static void push(void *p, uint32_t value, void *data) {
    assert(p == registered[2] && data == NULL && value == 0x13016003u);
    assert((read_u32(views[5],0x144) & 0xffffu) == 0xf82u && !posted && translated == 1);
    event = value;
    ++posted;
}

static struct {
    int active_kind, busy;
    void *dialog_view;
    uint32_t generation;
    struct {
        const void *fn_button_vtable, *fn_vtable;
        void *(*get_widget)(void *,uint32_t);
        void *(*widget_system)(void);
        void *(*get_capture)(void *,unsigned char);
        int (*get_display)(void *);
        void *(*widget_parent)(void *);
        void *(*find_hit)(void *,float,float,uint32_t);
        void (*push_event)(void *,uint32_t,void *);
    } ops;
} state;

#include "caution_pointer.c"

static int popup_pointer(uint32_t phase,int32_t x,int32_t y) {
    (void)phase; (void)x; (void)y;
    ++popup_calls;
    return popup_claim;
}

static int bypass(uint32_t phase,int32_t x,int32_t y) {
    (void)phase; (void)x; (void)y;
    return 0;
}

#define iso_limit_pointer bypass
#define wb_pointer bypass
#define style_pointer bypass
#define date_pointer bypass
#define scale_pointer bypass
#define detail_handle bypass
#include "detail_dispatch.h"

static void type(void *object, uintptr_t base, uint32_t vptr, uint32_t info) {
    pointer((void *)(base + vptr - 4),0,base + info);
    pointer(object,0,base + vptr);
}

static void fixture(void) {
    vu2 = (uintptr_t)vu2_mem;
    vu4 = (uintptr_t)vu4_mem;
    obj = (uintptr_t)obj_mem;
    memset(views,0,sizeof views);
    memset(icons,0,sizeof icons);
    memset(roots,0,sizeof roots);
    memset(slots,0,sizeof slots);
    word(manager,0,39);
    pointer(manager,32,(uintptr_t)slots);
    stock_detail_manager = manager;
    for (unsigned i=0; i<39; ++i) word(slots,16*i+8,UINT32_MAX);
    for (unsigned i=0; i<sizeof caution_views/sizeof caution_views[0]; ++i) {
        const uintptr_t base = caution_views[i].slot == 10 ? vu4 : vu2;
        type(views[i],base,caution_views[i].vptr,caution_views[i].typeinfo);
        word(views[i],4,caution_views[i].mode);
        word(views[i],0x18,caution_views[i].page);
        pointer(views[i],0x24,(uintptr_t)manager);
        pointer(slots,16*caution_views[i].slot+4,(uintptr_t)views[i]);
        word(slots,16*caution_views[i].slot+8,caution_views[i].page);
    }
    memcpy(alternate_underlay,views[4],sizeof alternate_underlay);
    pointer(views[5],0x20,vu2+0x16e4a5u);
    pointer((void *)(vu2+0x875320u),0xec,vu2+0x171b19u);
    pointer((void *)(vu2+0x875320u),0xf8,vu2+0x171003u);
    word(views[5],0x74,0xf3a6733fu);
    pointer(views[5],0x78,vu2+0x16f4fdu);
    word(views[5],0x80,0xab454b42u);
    word(views[5],0x84,0x88307f42u);
    for (unsigned i=2; i<6; ++i) word(views[5],0x80+4*i,0x35cc4d2eu);
    word(views[5],0xe4,0xffff0001u);
    word(views[5],0x13c,4);
    word(views[5],0x144,0x10f82u);

    for (unsigned i=0; i<2; ++i) {
        type(roots[i],obj,0x121d200u,0x121d2a0u);
        pointer(roots[i],0x1c,(uintptr_t)roots[i]);
        roots[i][0x20] = 0xa;
        put_bounds(roots[i],0,0,640,480);
    }
    for (unsigned i=0; i<3; ++i) {
        type(icons[i],vu2,0x8cded0u,0x8ce090u);
        pointer(icons[i],0x1c,(uintptr_t)icons[i]);
        icons[i][0x20] = 8;
        icons[i][0x21] = 2;
        icons[i][0x15c] = 1;
        word(icons[i],0x14c,0x16);
        put_bounds(icons[i],(float)caution_icons[i].x,(float)caution_icons[i].y,
                   (float)caution_icons[i].w,(float)caution_icons[i].h);
        registered[i] = icons[i];
        parents[i] = roots[0];
    }
    memcpy(alternate_icon,icons[2],sizeof alternate_icon);
    pointer(alternate_icon,0x1c,(uintptr_t)alternate_icon);
    top_hit = icons[2];

    state.ops.fn_button_vtable = (void *)(vu2+0x8d50e0u);
    state.ops.fn_vtable = (void *)(vu4+0x292190u);
    state.ops.get_widget = (void *(*)(void *,uint32_t))(obj+0x12e4a9u);
    state.ops.widget_system = widget_system;
    state.ops.get_capture = capture;
    state.ops.get_display = display;
    state.ops.widget_parent = parent;
    state.ops.find_hit = find_hit;
    state.ops.push_event = push;
    state.active_kind = FNQ_NONE;
    state.generation = 8;
    state.busy = 0;
    state.dialog_view = NULL;
    owner = tid = 4;
    posted = event = translated = reset_mask = captures = 0;
    bad_conversion = bad_local = translation_mutation = popup_seen = popup_claim = popup_calls = 0;
    caution_reset();
    memset((void *)&caution_probe,0,sizeof caution_probe);
}

static void reject_start(unsigned which) {
    switch (which) {
    case 0: owner=0; break;
    case 1: tid=5; break;
    case 2: word(manager,0,38); break;
    case 3: pointer(manager,32,0); break;
    case 4: pointer(slots,16*10+4,0); break;
    case 5: pointer(slots,16*10+4,(uintptr_t)views[0]); break;
    case 6: pointer(slots,16*35+4,(uintptr_t)foreign); break;
    case 7: word(slots,16*38+8,0); break;
    case 8: word(views[3],4,1); break;
    case 9: word(views[5],4,5); break;
    case 10: word(views[5],0x18,0x17); break;
    case 11: word(views[5],0x144,0x10f81); break;
    case 12: views[5][0x146]=0; break;
    case 13: views[5][0x147]=1; break;
    case 14: views[5][0x148]=1; break;
    case 15: views[5][0x13c]=5; break;
    case 16: views[5][0xe4]=0; break;
    case 17: word(views[5],0x84,0); break;
    case 18: word(views[5],0x94,0xab454b42u); break;
    case 19: word(views[5],0x20,0); break;
    case 20: pointer((void *)(vu2+0x875320u),0xf8,0); break;
    case 21: registered[2]=NULL; break;
    case 22: icons[2][0x15c]=0; break;
    case 23: icons[2][0x21]=3; break;
    case 24: parents[2]=roots[1]; break;
    case 25: roots[0][0x21]=1; break;
    case 26: put_bounds(icons[2],199,340,240,56); break;
    case 27: top_hit=NULL; bad_local=1; break;
    case 28: top_hit=roots[0]; break;
    case 29: top_hit=icons[1]; break;
    case 30: top_hit=foreign; break;
    case 31: bad_local=1; break;
    case 32: state.active_kind=FNQ_DIALOG; break;
    case 33: state.busy=1; break;
    case 34: popup_seen=1; break;
    default: captures=1u<<(which-35); break;
    }
    assert(!component_detail_pointer(1,320,368));
    assert(!component_detail_pointer(2,320,368) && !posted && !translated);
}

static void reject_after_press(unsigned which) {
    assert(component_detail_pointer(1,320,368));
    switch (which) {
    case 0: ++state.generation; break;
    case 1: word(views[5],0x144,0x10f81); break;
    case 2: pointer(slots,16*10+4,(uintptr_t)alternate_underlay); break;
    case 3: pointer(slots,16*38+4,(uintptr_t)foreign); break;
    case 4: registered[2]=alternate_icon; top_hit=alternate_icon; break;
    case 5: for (unsigned i=0; i<3; ++i) parents[i]=roots[1]; break;
    case 6: put_bounds(icons[2],200,340,239,56); break;
    case 7: top_hit=roots[0]; break;
    case 8: popup_seen=1; break;
    default: captures=1u<<(which-9); break;
    }
    /* A popup that appears mid-contact cannot take over a Caution release. */
    popup_claim=1;
    assert(component_detail_pointer(3,320,368) && popup_calls==0);
    popup_claim=0;
    assert(component_detail_pointer(2,320,368));
    assert(!component_detail_pointer(2,320,368) && !posted && !translated);
}

int main(void) {
    fixture();
    assert(component_detail_pointer(1,320,368));
    assert(reset_mask == 0x1ffu && posted == 0 && translated == 0 && popup_calls == 0);
    assert(caution_probe.stage == CAUTION_HIT && caution_probe.reason == 0xf82u);
    assert(component_detail_pointer(3,321,369));
    assert(component_detail_pointer(2,320,368));
    assert(caution_probe.stage == CAUTION_POSTED && caution_probe.event == event && event == 0x13016003);
    assert(!component_detail_pointer(2,320,368) && posted == 1 && translated == 1);

    fixture(); top_hit=NULL;
    assert(component_detail_pointer(1,320,368));
    assert(caution_probe.stage==CAUTION_HIT_UNLISTED && !caution_probe.hit);
    assert(component_detail_pointer(3,321,369));
    assert(component_detail_pointer(2,320,368));
    assert(caution_probe.stage==CAUTION_POSTED && posted==1 && translated==1);
    assert(!component_detail_pointer(2,320,368) && posted==1);

    for (unsigned unlisted=0; unlisted<2; ++unlisted) {
        for (unsigned which=0; which<39; ++which) {
            fixture(); if (unlisted) top_hit=NULL;
            reject_start(which);
        }
        for (unsigned which=0; which<13; ++which) {
            fixture(); if (unlisted) top_hit=NULL;
            reject_after_press(which);
        }
    }
    fixture(); assert(!component_detail_pointer(1,440,368));
    fixture(); assert(!component_detail_pointer(1,320,396));
    fixture(); assert(!component_detail_pointer(1,INT32_MIN,368));
    fixture(); assert(component_detail_pointer(1,320,368));
    assert(component_detail_pointer(3,333,368));
    assert(component_detail_pointer(2,320,368) && !posted && !translated);
    fixture(); assert(component_detail_pointer(1,320,368));
    assert(component_detail_pointer(2,320,355) && !posted && !translated);
    fixture(); assert(component_detail_pointer(1,320,368));
    assert(component_detail_pointer(3,INT32_MAX,368));
    assert(component_detail_pointer(2,320,368) && !posted && !translated);
    fixture(); assert(component_detail_pointer(1,320,368));
    assert(component_detail_pointer(4,320,368));
    assert(!component_detail_pointer(2,320,368) && !posted && !translated);
    fixture(); assert(component_detail_pointer(1,320,368));
    bad_conversion=1;
    assert(component_detail_pointer(2,320,368));
    assert(caution_probe.stage==CAUTION_TRANSLATOR && translated==1 && !posted);
    for (translation_mutation=1; translation_mutation<=3;) {
        int fault=translation_mutation;
        fixture(); assert(component_detail_pointer(1,320,368));
        translation_mutation=fault;
        assert(component_detail_pointer(2,320,368));
        assert(caution_probe.stage==CAUTION_STALE && translated==1 && !posted);
        translation_mutation=fault+1;
    }
    puts("Caution exact Slot 2 local hit with exact/NULL global hit, single release, 78 start/26 stale refusals and cancellation passed");
    return 0;
}

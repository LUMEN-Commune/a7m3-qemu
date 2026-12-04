#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FNQ_DIALOG 7
typedef struct { float x, y; } point;
typedef struct { void *view, *belt, *row, *icon; int raw, logical, selected; } detail_hit;
typedef struct { void *model, *parent, *item; } detail_belt_item;
typedef struct { int value; void *node; } detail_key;

static _Alignas(8) unsigned char view[0x178], vtable[0x100], root[0x200], controls[2][0x200], util[8];
static void *native_vtable_address;
static _Alignas(8) unsigned char belt[0x200], icon[0x200];
static _Alignas(8) unsigned char values[3][0x200], other_value[0x200];
static _Alignas(8) unsigned char value_group[0xa0];
static unsigned char provider, model, parent, item, row, foreign, descendant, system;
static int tid, owner, popup_seen, popup_claim, modal, menu, visible, logical, key_id;
static int model_override, changed_parent, bad_local, global_hit, prepare_fault, bad_transform;
static int replace_value, wrong_value_group, omit_value;
static unsigned captures, prepared, posted, resets;
static uint32_t detail_diag[16], last_event;

static uint32_t read_u32(const void *p, size_t off) {
    uint32_t v;
    memcpy(&v, (const char *)p + off, sizeof v);
    return v;
}

static unsigned char read_u8(const void *p, size_t off) {
    return ((const unsigned char *)p)[off];
}

static void word(void *p, size_t off, uint32_t value) {
    memcpy((char *)p + off, &value, sizeof value);
}

static void ptr(void *p, size_t off, const void *value) {
    memcpy((char *)p + off, &value, sizeof value);
}

static void *detail_field(void *p, size_t off) {
    void *value;
    if (p == native_vtable_address) p = vtable;
    memcpy(&value, (const char *)p + off, sizeof value);
    return value;
}

static int native_tid(void) { return tid; }
static int detail_owner(void) { return owner; }
static int modal_blocks_base(void) { return modal; }
static void detail_reset(void) { ++resets; }

static void set_rect(void *p, float x, float y, float w, float h) {
    const float bounds[] = {x,y,w,h};
    memcpy((char *)p + 0x90, bounds, sizeof bounds);
}

static int wb_bounds(void *p, int x, int y, int w, int h) {
    const float expected[] = {(float)x,(float)y,(float)w,(float)h};
    return memcmp((char *)p + 0x90, expected, sizeof expected) == 0;
}

static int widget_hit(void *p, const point *at) {
    float bounds[4];
    memcpy(bounds, (char *)p + 0x90, sizeof bounds);
    return !bad_local && at->x >= bounds[0] && at->x < bounds[0]+bounds[2] &&
        at->y >= bounds[1] && at->y < bounds[1]+bounds[3];
}

static void *detail_scan_view_with_menu(uint32_t *page, int kind, void **underlay) {
    assert(kind == 1);
    *page=0x20;
    *underlay=menu ? &foreign : NULL;
    return visible ? view : NULL;
}

static int named(void *p, const char *name) {
    if (p == view) return strcmp(name,"17ViewCreativeStyle") == 0;
    if (p == root) return strcmp(name,"N2ux6wgtsys10WidgetNodeE") == 0;
    if (p == value_group) return strcmp(name,"N2ux6wgtlay12LayoutMasterE") == 0;
    if (p == values[0] || p == values[1] || p == values[2] || p == other_value)
        return strcmp(name,"12PAS_BtnCombo") == 0;
    return (p == controls[0] || p == controls[1]) && strcmp(name,"8PAS_Icon") == 0;
}

static void *view_widget(void *p, uint32_t key) {
    assert(p == view);
    switch (key) {
    case 0x984516c0: return root;
    case 0xca5c4e9c: return controls[0];
    case 0x654cb9e6: return controls[1];
    case 0xd1053927: return value_group;
    case 0x6c1ae279: return omit_value ? NULL : values[0];
    case 0xbf331baa: return replace_value ? other_value : values[1];
    case 0xc25939da: return values[2];
    default: assert(0); return NULL;
    }
}

static int detail_layout(void *p, uint32_t page, detail_hit *hit) {
    assert(p == view && page == 0x20);
    *hit = (detail_hit){view,belt,&row,icon,21,logical,21};
    return 1;
}

static int detail_current_row(const detail_hit *layout, detail_hit *current) {
    *current = *layout;
    return 1;
}

static int detail_selected_visible(const detail_hit *current) { return current->row == &row; }

static int detail_key_for(const detail_hit *current, int selected, detail_key *key) {
    assert(selected && current->row == &row);
    *key = (detail_key){key_id,&item};
    return 1;
}

static int detail_data_row(const detail_hit *current, int navigation, detail_belt_item *value) {
    assert(navigation && current->row == &row);
    *value=(detail_belt_item){model_override ? &foreign : &model, changed_parent ? &foreign : &parent, &item};
    return 1;
}

static int wb_get_id(void *p) { assert(p == util); return key_id; }

static int detail_same_row(const detail_hit *a, const detail_hit *b) {
    return a->view==b->view && a->belt==b->belt && a->row==b->row && a->icon==b->icon &&
           a->raw==b->raw && a->logical==b->logical && a->selected==b->selected;
}

static uint32_t detail_transform_event(void *p, uint32_t key) {
    assert(p == view);
    if (bad_transform) return 0;
    switch (key) {
    case 0x15010071: case 0x15010081: case 0x150100a1: case 0x15010091: return 0x1302000e;
    case 0x15010072: return 0x13020003;
    case 0x15010082: return 0x13020004;
    case 0x15010092: return 0x13020005;
    case 0x150100a2: return 0x13020006;
    default: assert(0); return 0;
    }
}

static void *widget_system(void) { return &system; }

static void *widget_parent(void *p) {
    if (p==value_group) return root;
    if (p==values[0] || p==values[1] || p==values[2] || p==other_value)
        return wrong_value_group ? root : value_group;
    assert(p == controls[0] || p == controls[1] || p == belt);
    return root;
}

static int display(void *p) { return read_u8(p,0x15c); }

static void *capture(void *p, unsigned char slot) {
    assert(p == &system && slot < 4);
    return captures & (1u << slot) ? &foreign : NULL;
}

static void *find_hit(void *p, float x, float y, uint32_t slot) {
    assert(p == &system && slot == 0);
    (void)y;
    if (global_hit == 1) return NULL;
    if (global_hit == 2) return &foreign;
    if (global_hit == 3) return root;
    if (global_hit == 4) return &descendant;
    if (global_hit == 5) return controls[1];
    if (global_hit == 6) return value_group;
    if (global_hit == 7) return values[2];
    if (x<145) return controls[0];
    if (x<303) return values[0];
    if (x<457) return values[1];
    return values[2];
}

static void stock_prepare(void *p, uint32_t action) {
    assert(p == view && action == 15 && prepared == posted);
    ++prepared;
    word(view,0x168,0);
    memset(view+0x16d,0,3);
    view[0x170]=0;
    if (prepare_fault == 1) view[0x16d]=1;
    else if (prepare_fault == 2) word(view,0x140,2);
    else if (prepare_fault == 3) captures=4;
    else if (prepare_fault == 4) global_hit=2;
    else if (prepare_fault == 5) changed_parent=1;
    else if (prepare_fault == 6) bad_transform=1;
    else if (prepare_fault == 7) word(values[2],0x1c0,2);
    else if (prepare_fault == 8) view[0x171]=1;
}

static void post(void *widget, uint32_t event, void *data) {
    assert(!data && prepared == posted + 1 && read_u32(view,0x16c) == 0);
    uint32_t focus=read_u32(view,0x140);
    assert(widget == values[0] || widget == values[1] || widget == values[2] ||
        (widget == controls[0] && event == 0x13020005 && !focus));
    switch (event) {
    case 0x13020003:
        assert(focus>0 && focus<=3 && widget==values[focus-1]);
        word(values[focus-1],0x1c0,read_u32(values[focus-1],0x1c0)-1);
        view[0x16d]=1;
        break;
    case 0x13020004:
        assert(focus>0 && focus<=3 && widget==values[focus-1]);
        word(values[focus-1],0x1c0,read_u32(values[focus-1],0x1c0)+1);
        /* Original v39 Down readback sets +0x16e, just as Up sets +0x16d. */
        view[0x16e]=1;
        break;
    case 0x13020005: word(view,0x140,(focus+1)%4); break;
    case 0x13020006: word(view,0x140,(focus+3)%4); break;
    default: assert(0);
    }
    ++posted;
    last_event=event;
}

static struct {
    struct { void *(*widget_system)(void); void *(*widget_parent)(void *); int (*get_display)(void *);
        void *(*get_capture)(void *,unsigned char); void *(*find_hit)(void *,float,float,uint32_t);
        void (*push_event)(void *,uint32_t,void *); } ops;
    uint32_t generation, select_count;
    int active_kind, busy;
} state={{widget_system,widget_parent,display,capture,find_hit,post},1,0,0,0};

#include "style_pointer.c"

static void date_reset(void) {}
static void scale_reset(void) {}
static void iso_limit_reset(void) {}
static void wb_reset(void) {}
static int popup_pointer(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return popup_claim && tid==owner; }
static int iso_limit_pointer(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return 0; }
static int wb_pointer(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return 0; }
static int date_pointer(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return 0; }
static int scale_pointer(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return 0; }
static int detail_handle(uint32_t p,int32_t x,int32_t y) { (void)p;(void)x;(void)y;return 0; }
static int caution_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
#include "detail_dispatch.h"

static void fixture(uint32_t focus) {
    assert(sizeof(void *)==4);
    memset(view,0,sizeof view);
    memset(vtable,0,sizeof vtable);
    memset(root,0,sizeof root);
    memset(controls,0,sizeof controls);
    memset(values,0,sizeof values);
    memset(value_group,0,sizeof value_group);
    tid=owner=visible=1;
    popup_seen=popup_claim=modal=menu=logical=key_id=0;
    model_override=changed_parent=bad_local=prepare_fault=bad_transform=0;
    global_hit=1;
    replace_value=wrong_value_group=omit_value=0;
    captures=prepared=posted=resets=last_event=0;
    state.generation=1;
    state.select_count=0;
    state.active_kind=state.busy=0;
    style_reset();
    const uintptr_t base=(uintptr_t)&stock_prepare-0x5bc415u;
    native_vtable_address=(void *)(base+0x8dee20u);
    ptr(view,0,native_vtable_address);
    ptr(vtable,0xec,(void *)(base+0x5baf95u));
    ptr(vtable,0xf8,(void *)(base+0x5bc415u));
    ptr(view,0x20,(void *)(base+0x5b930du));
    word(view,4,1);
    word(view,0x18,0x20);
    word(view,0x80,0xf3eee436u);
    for (unsigned i=1; i<6; ++i) word(view,0x80+4*i,0x35cc4d2eu);
    ptr(view,0x124,&provider);
    ptr(view,0x128,&model);
    ptr(view,0x12c,util);
    ptr(view,0x130,belt);
    ptr(util,0,&model);
    word(view,0x140,focus);
    ptr(root,0x1c,root);
    root[0x20]=0x0a;
    set_rect(root,0,0,640,480);
    ptr(value_group,0x1c,value_group);
    value_group[0x20]=0x0a;
    set_rect(value_group,0,0,640,480);
    ptr(belt,0x1c,belt);
    word(belt,0x14c,0x20);
    belt[0x20]=8;
    belt[0x21]=2;
    belt[0x15c]=1;
    set_rect(belt,0,0,114,426);
    set_rect(icon,24,201,68,30);
    for (unsigned i=0; i<2; ++i) {
        ptr(controls[i],0,(void *)(base+0x8cded0u));
        ptr(controls[i],0x1c,controls[i]);
        word(controls[i],0x14c,0x20);
        controls[i][0x20]=8;
        controls[i][0x21]=2;
        controls[i][0x15c]=1;
    }
    set_rect(controls[0],118,195,21,38);
    set_rect(controls[1],148,357,466,62);
    for (unsigned i=0; i<3; ++i) {
        ptr(values[i],0,(void *)(base+0x8dbe68u));
        ptr(values[i],0x1c,values[i]);
        word(values[i],0x14c,0x20);
        values[i][0x20]=8;
        values[i][0x21]=2;
        values[i][0x15c]=1;
        word(values[i],0x1c0,3);
    }
    set_rect(values[0],151,348,152,74);
    set_rect(values[1],305,348,152,74);
    set_rect(values[2],459,348,152,74);
    memcpy(other_value,values[1],sizeof other_value);
    ptr(other_value,0x1c,other_value);
}

static void contact(int x,int y,int xx,int yy) {
    int claimed=component_detail_pointer(1,x,y);
    if (!claimed)
        fprintf(stderr,"Unclaimed fixture down (%d,%d), focus %u, stage %u\n",x,y,read_u32(view,0x140),style_probe.stage);
    assert(claimed);
    assert(component_detail_pointer(3,xx,yy));
    assert(component_detail_pointer(2,xx,yy));
    assert(!component_detail_pointer(2,xx,yy));
}

int main(void) {
    fixture(0);
    word(view,0x170,0x04000000);
    contact(129,215,129,215);
    assert(prepared==1 && posted==1 && read_u32(view,0x140)==1 &&
        last_event==0x13020005 && view[0x173]==4);
    const int center[] = {228,381,535};
    for (unsigned i=0; i<3; ++i) {
        const int x=center[i];
        assert(read_u32(view,0x140)==i+1);
        contact(x,388,x,354);
        assert(style_probe.control==(uint32_t)(uintptr_t)values[i] && !style_probe.hit);
        assert(read_u32(values[i],0x1c0)==2 && last_event==0x13020003 && view[0x16d]==1);
        contact(x,354,x,388);
        assert(read_u32(values[i],0x1c0)==3 && last_event==0x13020004 && view[0x16e]==1);
        contact(x,388,x+40,388);
        assert(last_event==0x13020005);
    }
    assert(read_u32(view,0x140)==0 && prepared==10 && posted==10 && state.select_count==10);
    fixture(3); contact(535,388,495,388); assert(last_event==0x13020006 && read_u32(view,0x140)==2);
    fixture(1); contact(228,388,188,388); assert(last_event==0x13020006 && read_u32(view,0x140)==0);
    fixture(2); global_hit=0; contact(381,388,341,388);
    assert(last_event==0x13020006 && read_u32(view,0x140)==1 && style_probe.stage==STYLE_POSTED);
    fixture(1);
    assert(component_detail_pointer(1,228,388) && style_probe.stage==STYLE_HIT_UNLISTED);
    assert(component_detail_pointer(2,228,388) && !prepared && !posted);
    fixture(2); contact(228,388,228,354); assert(!prepared && !posted && read_u32(values[1],0x1c0)==3);
    fixture(1); contact(228,388,381,388); assert(!prepared && !posted);
    fixture(1); assert(component_detail_pointer(1,228,388));
    assert(component_detail_pointer(3,304,388));
    assert(component_detail_pointer(2,268,388) && !prepared && !posted);
    fixture(1); assert(!component_detail_pointer(1,303,388));
    assert(!component_detail_pointer(1,304,388));
    assert(!component_detail_pointer(1,457,388));
    assert(!component_detail_pointer(1,458,388));
    fixture(1); contact(220,389,220,389); assert(!prepared && !posted);
    fixture(0); contact(220,389,260,389); assert(!prepared && !posted);
    fixture(2); contact(220,367,260,407); assert(!prepared && !posted);
    fixture(1); assert(!style_pointer(1,129,215));
    for (unsigned mode=0; mode<=1; ++mode) {
        int x=mode ? 220 : 129, y=mode ? 389 : 215;
        for (unsigned reject=0; reject<27; ++reject) {
            fixture(mode);
            switch (reject) {
            case 0: tid=2; break;
            case 1: owner=0; break;
            case 2: modal=1; break;
            case 3: popup_seen=1; break;
            case 4: menu=1; break;
            case 5: visible=0; break;
            case 6: state.active_kind=FNQ_DIALOG; break;
            case 7: state.busy=1; break;
            case 8: model_override=1; break;
            case 9: logical=1; break;
            case 10: key_id=1; break;
            case 11: global_hit=4; break;
            case 12: global_hit=2; break;
            case 13: global_hit=3; break;
            case 14: bad_local=1; break;
            case 15: word(view,0x84,0xf3eee436); break;
            case 16: word(view,0x80,0x984516c0); break;
            case 17: view[0x171]=1; break;
            case 18: view[0x16d]=2; break;
            case 19: word(view,0x170,0x04000001); break;
            case 20: global_hit=5; break;
            case 21: global_hit=6; break;
            case 22: global_hit=7; break;
            default: captures=1u << (reject-23); break;
            }
            assert(!component_detail_pointer(1,x,y) && !prepared && !posted);
        }
    }
    for (unsigned stale=0; stale<11; ++stale) {
        fixture(1);
        assert(component_detail_pointer(1,220,367));
        switch (stale) {
        case 0: ++state.generation; break;
        case 1: changed_parent=1; break;
        case 2: ptr(util,0,&foreign); break;
        case 3: controls[1][0x15c]=0; break;
        case 4: word(view,0x140,2); break;
        case 5: set_rect(controls[1],147,357,466,62); break;
        case 6: view[0x16d]=1; break;
        case 7: modal=1; break;
        case 8: set_rect(icon,24,200,68,30); break;
        case 9: belt[0x15c]=0; break;
        default: global_hit=2; break;
        }
        assert(component_detail_pointer(3,220,407));
        assert(component_detail_pointer(2,220,407) && !prepared && !posted);
    }
    for (int fault=1; fault<=8; ++fault) {
        fixture(1);
        prepare_fault=fault;
        contact(220,367,220,407);
        assert(prepared==1 && !posted && style_probe.stage==STYLE_PREPARE_REFUSED);
    }
    fixture(1); assert(component_detail_pointer(1,220,367)); bad_transform=1;
    assert(component_detail_pointer(2,220,407) && !prepared && !posted);
    fixture(1); assert(component_detail_pointer(1,220,367)); view[0x171]=1;
    assert(component_detail_pointer(2,220,407) && !prepared && !posted);
    fixture(1); assert(component_detail_pointer(1,220,367));
    assert(component_detail_pointer(3,INT32_MIN,367));
    assert(component_detail_pointer(2,220,407) && !prepared && !posted);
    fixture(1); assert(component_detail_pointer(1,220,367));
    assert(component_detail_pointer(4,220,367));
    assert(!component_detail_pointer(2,220,407) && !prepared && !posted);
    fixture(1); assert(component_detail_pointer(1,220,367)); popup_claim=popup_seen=1;
    assert(component_detail_pointer(3,220,407)); popup_claim=popup_seen=0;
    assert(!component_detail_pointer(2,220,407) && !prepared && !posted);
    for (unsigned i=0; i<3; ++i) {
        /* A normal key can change one combo without replacing the scene. */
        fixture(1); assert(component_detail_pointer(1,220,367));
        word(values[i],0x1c0,2);
        assert(component_detail_pointer(3,220,407));
        word(values[i],0x1c0,3);
        assert(component_detail_pointer(2,220,407) && !prepared && !posted);
        fixture(1); assert(component_detail_pointer(1,220,367));
        assert(component_detail_pointer(3,220,407));
        word(values[i],0x1c0,4);
        assert(component_detail_pointer(2,220,407) && !prepared && !posted);
        fixture(1); word(values[i],0x1c0,7);
        assert(!component_detail_pointer(1,220,367) && style_probe.stage==STYLE_VALUES_REFUSED);
    }
    fixture(1); wrong_value_group=1;
    assert(!component_detail_pointer(1,220,367) && style_probe.stage==STYLE_VALUES_REFUSED);
    fixture(1); omit_value=1;
    assert(!component_detail_pointer(1,220,367) && style_probe.stage==STYLE_VALUES_REFUSED);
    for (unsigned which=0; which<3; ++which) {
        fixture(1); values[which][0x15c]=0;
        assert(!component_detail_pointer(1,228,388) && style_probe.stage==STYLE_VALUES_REFUSED);
        fixture(1); values[which][0x21]=3;
        assert(!component_detail_pointer(1,228,388) && style_probe.stage==STYLE_VALUES_REFUSED);
        fixture(1); ptr(values[which],0,NULL);
        assert(!component_detail_pointer(1,228,388) && style_probe.stage==STYLE_VALUES_REFUSED);
    }
    fixture(1); set_rect(values[2],458,348,152,74);
    assert(!component_detail_pointer(1,228,388) && style_probe.stage==STYLE_VALUES_REFUSED);
    fixture(1); value_group[0x20]=8;
    assert(!component_detail_pointer(1,228,388) && style_probe.stage==STYLE_VALUES_REFUSED);
    fixture(1); assert(component_detail_pointer(1,220,367)); replace_value=1;
    assert(component_detail_pointer(2,220,407) && !prepared && !posted);
    puts("Creative Style exact arrow and three Combo hits, bounded NULL, original press/release, field swipes and cancellation passed");
    return 0;
}

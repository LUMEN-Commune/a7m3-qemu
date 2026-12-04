#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>

typedef struct {long sec,usec;} detail_timeval;
static int32_t owner_tid=7,current_tid=7;
static int capture_lane=-1,read_ok=1,wrong_map=0;
static unsigned factory_calls,push_calls;
static uint32_t last_key;
static unsigned char last_phase;
static volatile uint32_t detail_diag[16];
#define DTRACE(n) (detail_diag[1]=(uint32_t)(n))
static int native_tid(void) {return current_tid;}
static int detail_owner(void) {return owner_tid;}
static void *get_capture(void *system,unsigned char lane) {
    (void)system;return capture_lane==(int)lane ? system:NULL;
}
static struct {
    struct {void *(*get_capture)(void *,unsigned char);} ops;
    uint32_t generation;
} state={{get_capture},9};
uint32_t detail_transform_event(void *view,uint32_t key);
static int fixture_time(detail_timeval *out,void *unused) {
    (void)unused;*out=(detail_timeval){100,1000};return 0;
}
#define gettimeofday fixture_time
#define FNQ_MYMENU_FIXTURE 1
#include "mymenu_pointer.c"

static mymenu_live template;
static int mymenu_live_read(int32_t x,int32_t y,mymenu_live *out) {
    if (!read_ok || template.scene.mode==11 ||
        x<180 || x>220 || y<180 || y>220 || capture_lane>=0) return 0;
    *out=template;
    out->x=x;out->y=y;
    return mymenu_derive_rows(&out->scene,&out->model,&out->rows);
}
uint32_t detail_transform_event(void *view,uint32_t key) {
    assert(view==template.view);
    if (wrong_map) return 0;
    if (key==UINT32_C(0x15010072)) return UINT32_C(0x130af002);
    if (key==UINT32_C(0x15010082)) return UINT32_C(0x130af001);
    if (key==UINT32_C(0x15010062)) return UINT32_C(0x130af005);
    return 0;
}
void *mymenu_stock_event_factory(uint32_t key,unsigned char phase) {
    ++factory_calls;last_key=key;last_phase=phase;
    return &factory_calls;
}
void mymenu_stock_event_push(void *event) {
    assert(event==&factory_calls);++push_calls;
}
static void initialize_add(void) {
    const uint32_t group_lengths[33]={6,4,6,2,6,6,6,2,6,4,6,6,6,3,6,6,6,
                                      6,3,6,2,6,5,5,6,1,6,6,6,6,6,6,3};
    template=(mymenu_live){0};
    template.view=(void *)(uintptr_t)0x100000;
    template.widget=(void *)(uintptr_t)0x200000;
    template.model_ptr=(void *)(uintptr_t)0x300000;
    template.root=(void *)(uintptr_t)0x400000;
    template.system=(void *)(uintptr_t)0x500000;
    template.generation=9;
    template.scene=(mymenu_scene){
        .view2_base=0x600000,.widget_vtable=0x600000+0x8d24d8,
        .model_vtable=0x600000+0x89f158,.widget_self=0x200000,
        .widget_address=0x200000,.model_address=0x300000,
        .page=0xaf,.mode=7,.family=1,.root_present=1,
        .widget_id=0x1687fca0,.widget_mode=2,.widget_display=1,.field64=5
    };
    template.model.options_group_count=33;
    for (unsigned i=0;i<33;++i) template.model.options_group_lengths[i]=group_lengths[i];
    template.slot=2;
    capture_lane=-1;read_ok=1;wrong_map=0;current_tid=owner_tid=7;
    state.generation=9;
    mymenu_reset();
}
static void initialize_sort_source(void) {
    initialize_add();
    template.scene.mode=8;
    template.scene.widget_id=0xb81b3bec;
    template.scene.model_vtable=0x600000+0x89f068;
    template.scene.field60=2;template.scene.field64=1;
    template.model.selection_page_count=5;
    for (unsigned p=0;p<5;++p) for (unsigned i=0;i<6;++i) {
        template.model.selection_slot_word0[p][i]=0xff;
        template.model.selection_slot_word4[p][i]=0xff;
        template.model.selection_slot_word8[p][i]=0xff;
    }
    for (unsigned i=0;i<2;++i) {
        template.model.selection_slot_word0[0][i]=1;
        template.model.selection_slot_word4[0][i]=1;
        template.model.selection_slot_word8[0][i]=i+1;
    }
    template.slot=1;
}
int main(void) {
    initialize_add();
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(3,203,202));
    assert(mymenu_pointer(2,200,200));
    assert(factory_calls==1 && push_calls==1 && last_key==UINT32_C(0x15010082) && last_phase==4);
    mymenu_tick();assert(push_calls==1); /* stock has not advanced */
    template.scene.options_word8=1;
    mymenu_tick();assert(push_calls==2 && last_key==UINT32_C(0x15010082));
    template.scene.options_word8=2;
    mymenu_tick();assert(push_calls==3 && last_key==UINT32_C(0x15010062));
    assert(!mymenu_wait.active && !mymenu_pointer(2,200,200));

    initialize_add();template.slot=0;template.scene.options_word8=0;
    const unsigned before=push_calls;
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1 && last_key==UINT32_C(0x15010062));

    initialize_add();
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(3,230,200));
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1);

    initialize_add();
    assert(mymenu_pointer(1,200,200));
    template.model.options_group_lengths[1]=3; /* changed model */
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1);

    initialize_add();
    assert(mymenu_pointer(1,200,200));
    template.option_current[2][1]=77; /* selected descriptor replaced */
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1);

    initialize_add();
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(4,200,200));
    assert(!mymenu_pointer(2,200,200) && push_calls==before+1);

    for (int lane=0;lane<4;++lane) {
        initialize_add();capture_lane=lane;
        assert(!mymenu_pointer(1,200,200));
    }
    initialize_add();current_tid=8;
    assert(mymenu_pointer(1,200,200)); /* synthetic reader owns identity */
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1); /* event emitter checks actual UI owner */
    initialize_add();
    assert(mymenu_pointer(1,200,200));
    state.generation=10;
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1);
    initialize_add();wrong_map=1;
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+1);

    initialize_sort_source();
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+2 && last_key==UINT32_C(0x15010082));
    template.scene.selection_word24=1;
    mymenu_tick();
    assert(push_calls==before+3 && last_key==UINT32_C(0x15010062));

    initialize_add();
    assert(mymenu_pointer(1,200,200));
    assert(mymenu_pointer(2,200,200));
    assert(push_calls==before+4);
    for (unsigned i=0;i<13;++i) mymenu_tick();
    assert(!mymenu_wait.active && push_calls==before+4); /* bounded no-progress */

    initialize_sort_source();
    template.scene.mode=11;template.scene.widget_id=0x5a4a3bec;
    template.scene.field60=3;template.scene.field64=5;
    assert(!mymenu_pointer(1,200,200)); /* no insertion tap mapping */
    puts("MyMenu native gesture, one-step wait, cancellation and event mapping PASS");
    return 0;
}

/* Isolated Runtime candidate for original My Menu Add and Sort-source rows.
 * Sort insertion strokes have no proven touch region and are refused. */
#include "mymenu_scene.h"

/* PC diagnostic only. The first rejected predicate survives generic DTRACE
 * fallthrough and can be read from this local ELF symbol after one contact. */
static volatile struct {
    uint32_t sequence,phase,reason,x,y,a,b,c,d;
} mymenu_reject_probe;

static void mymenu_probe_begin(uint32_t phase,int32_t x,int32_t y) {
    ++mymenu_reject_probe.sequence;
    mymenu_reject_probe.phase=phase;
    mymenu_reject_probe.reason=0;
    mymenu_reject_probe.x=(uint32_t)x;
    mymenu_reject_probe.y=(uint32_t)y;
    mymenu_reject_probe.a=0;
    mymenu_reject_probe.b=0;
    mymenu_reject_probe.c=0;
    mymenu_reject_probe.d=0;
}
static int mymenu_probe_fail(uint32_t reason,uintptr_t a,uintptr_t b,
                             uintptr_t c,uintptr_t d) {
    if (mymenu_reject_probe.reason==0) {
        mymenu_reject_probe.a=(uint32_t)a;
        mymenu_reject_probe.b=(uint32_t)b;
        mymenu_reject_probe.c=(uint32_t)c;
        mymenu_reject_probe.d=(uint32_t)d;
        mymenu_reject_probe.reason=reason;
    }
    return 0;
}

#define MYMENU_PROBE_FAIL mymenu_probe_fail
#include "mymenu_scene.c"
#undef MYMENU_PROBE_FAIL

#define MYMENU_VIEW_VTABLE UINT32_C(0x87b600)
#define MYMENU_PAGE UINT32_C(0xaf)
#define MYMENU_ID_ADD UINT32_C(0x1687fca0)
#define MYMENU_ID_SELECTION UINT32_C(0xb81b3bec)
#define MYMENU_ID_INSERT UINT32_C(0x5a4a3bec)
#define MYMENU_TAP_SLOP 12
#define MYMENU_EVENT_PREFIX UINT32_C(0x130af000)

extern void *mymenu_stock_event_factory(uint32_t,unsigned char)
    __asm__("a7m3_obj_event_factory");
extern void mymenu_stock_event_push(void *) __asm__("a7m3_obj_event_push");

typedef struct {
    mymenu_scene scene;
    mymenu_model_window model;
    mymenu_row_window rows;
    void *view,*widget,*model_ptr,*root,*system;
    uint32_t generation,slot;
    uint32_t rects[6][4];
    uint32_t option_current[6][3];
    int32_t x,y;
} mymenu_live;

static struct {
    mymenu_live live;
    int32_t x,y,active,cancelled;
} mymenu_touch;
static struct {
    mymenu_live live;
    detail_timeval start;
    uint32_t target,previous,expected,ticks;
    int active;
} mymenu_wait;

static void mymenu_reset(void) {
    mymenu_touch.active=0;
    mymenu_wait.active=0;
}
#if defined(FNQ_MYMENU_FIXTURE)
static int mymenu_live_read(int32_t x,int32_t y,mymenu_live *out);
#else
static int mymenu_range(uintptr_t begin,uintptr_t end,uintptr_t capacity,
                       uint32_t max_bytes,uint32_t expected) {
    return begin>=UINT32_C(0x10000) && end>=begin && capacity>=end &&
        capacity<UINT32_C(0x80000000) && !(begin&3u) && !(end&3u) &&
        !(capacity&3u) && end-begin<=max_bytes &&
        (end-begin)%12u==0 && (expected==0 || (end-begin)/12u==expected);
}
static int mymenu_model_read(const mymenu_scene *s,void *model,
                            mymenu_model_window *out) {
    if (s->mode==7) {
        const uintptr_t begin=(uintptr_t)detail_field(model,12);
        const uintptr_t end=(uintptr_t)detail_field(model,16);
        const uintptr_t cap=(uintptr_t)detail_field(model,20);
        if (!mymenu_range(begin,end,cap,768,33))
            return mymenu_probe_fail(160,begin,end,cap,33);
        out->options_group_count=33;
        uint32_t sum=0;
        for (uint32_t i=0;i<33;++i) {
            const void *row=(const void *)(begin+12u*i);
            const uintptr_t a=(uintptr_t)detail_field((void *)row,0);
            const uintptr_t b=(uintptr_t)detail_field((void *)row,4);
            const uintptr_t c=(uintptr_t)detail_field((void *)row,8);
            if (!mymenu_range(a,b,c,72,0))
                return mymenu_probe_fail(161,i,a,b,c);
            if (b==a) return mymenu_probe_fail(162,i,a,b,c);
            out->options_group_lengths[i]=(uint32_t)((b-a)/12u);
            sum+=out->options_group_lengths[i];
        }
        if (sum!=166) return mymenu_probe_fail(163,sum,166,0,0);
        return 1;
    }
    const uintptr_t begin=(uintptr_t)detail_field(model,4);
    const uintptr_t end=(uintptr_t)detail_field(model,8);
    const uintptr_t cap=(uintptr_t)detail_field(model,12);
    if (!mymenu_range(begin,end,cap,120,5))
        return mymenu_probe_fail(164,begin,end,cap,5);
    out->selection_page_count=5;
    for (uint32_t p=0;p<5;++p) {
        const void *page=(const void *)(begin+12u*p);
        const uintptr_t a=(uintptr_t)detail_field((void *)page,0);
        const uintptr_t b=(uintptr_t)detail_field((void *)page,4);
        const uintptr_t c=(uintptr_t)detail_field((void *)page,8);
        if (!mymenu_range(a,b,c,72,6))
            return mymenu_probe_fail(165,p,a,b,c);
        for (uint32_t i=0;i<6;++i) {
            const void *record=(const void *)(a+12u*i);
            out->selection_slot_word0[p][i]=read_u32(record,0);
            out->selection_slot_word4[p][i]=read_u32(record,4);
            out->selection_slot_word8[p][i]=read_u32(record,8);
        }
    }
    return 1;
}

static int mymenu_stack(void **out,uintptr_t *view2) {
    static const uint32_t pages[6]={0x97,0x9a,0x98,0xbe,0x11,MYMENU_PAGE};
    static const uint32_t vtables[6]={0x87ba90,0x87d738,0x87c280,0x878328,0x87a0d8,MYMENU_VIEW_VTABLE};
    static const uint32_t modes[5]={2,1,1,0,1};
    static const uint32_t indices[6]={1,2,3,6,17,19};
    void *manager=stock_detail_manager;
    if (!manager) return mymenu_probe_fail(140,0,0,0,0);
    if (read_u32(manager,0)!=39)
        return mymenu_probe_fail(141,(uintptr_t)manager,read_u32(manager,0),0,0);
    unsigned char *slots=detail_field(manager,32);
    if (!slots) return mymenu_probe_fail(142,(uintptr_t)manager,0,0,0);
    void *view=detail_field(slots+16u*19u,4);
    if (!view) return mymenu_probe_fail(143,(uintptr_t)slots,0,0,0);
    if (read_u32(slots+16u*19u,8)!=MYMENU_PAGE)
        return mymenu_probe_fail(144,read_u32(slots+16u*19u,8),MYMENU_PAGE,0,0);
    if (!named(view,"15ViewSettingMenu"))
        return mymenu_probe_fail(145,(uintptr_t)view,(uintptr_t)detail_field(view,0),0,0);
    if (read_u32(view,0x18)!=MYMENU_PAGE)
        return mymenu_probe_fail(146,read_u32(view,0x18),MYMENU_PAGE,0,0);
    if (detail_field(view,0x24)!=manager)
        return mymenu_probe_fail(147,(uintptr_t)detail_field(view,0x24),(uintptr_t)manager,0,0);
    const uintptr_t vptr=(uintptr_t)detail_field(view,0);
    if (vptr<MYMENU_VIEW_VTABLE)
        return mymenu_probe_fail(148,vptr,MYMENU_VIEW_VTABLE,0,0);
    const uintptr_t base=vptr-MYMENU_VIEW_VTABLE;
    if ((uintptr_t)detail_field((void *)vptr,0xec)!=base+UINT32_C(0x218ebd))
        return mymenu_probe_fail(149,vptr,(uintptr_t)detail_field((void *)vptr,0xec),base+UINT32_C(0x218ebd),0);
    if ((uintptr_t)detail_field((void *)vptr,0xf8)!=base+UINT32_C(0x21fd8f))
        return mymenu_probe_fail(150,vptr,(uintptr_t)detail_field((void *)vptr,0xf8),base+UINT32_C(0x21fd8f),0);
    unsigned found=0;
    for (uint32_t i=0;i<39;++i) {
        const unsigned char *slot=slots+16u*i;
        void *entry=detail_field((void *)slot,4);
        if (!entry) continue;
        if (found>=6) return mymenu_probe_fail(151,i,found,(uintptr_t)entry,0);
        if (i!=indices[found])
            return mymenu_probe_fail(152,i,found,indices[found],0);
        if (read_u32(slot,8)!=pages[found])
            return mymenu_probe_fail(153,i,read_u32(slot,8),pages[found],0);
        if ((uintptr_t)detail_field(entry,0)!=base+vtables[found])
            return mymenu_probe_fail(154,i,(uintptr_t)detail_field(entry,0),base+vtables[found],0);
        if (found<5 && read_u32(entry,4)!=modes[found])
            return mymenu_probe_fail(155,i,read_u32(entry,4),modes[found],0);
        if (found==5 && entry!=view)
            return mymenu_probe_fail(156,i,(uintptr_t)entry,(uintptr_t)view,0);
        ++found;
    }
    if (found!=6) return mymenu_probe_fail(157,found,6,0,0);
    *out=view;*view2=base;
    return 1;
}

static int mymenu_original_hit(void *widget,const float *xy) {
    point p={xy[0],xy[1]};
    return widget_hit(widget,&p);
}
static void *mymenu_original_parent(const void *widget) {
    return state.ops.widget_parent(widget);
}
static int mymenu_live_read(int32_t x,int32_t y,mymenu_live *out) {
    if (!out) return mymenu_probe_fail(101,0,0,0,0);
    if (x<0 || x>=640 || y<0 || y>=480)
        return mymenu_probe_fail(102,(uint32_t)x,(uint32_t)y,0,0);
    if (native_tid()!=detail_owner())
        return mymenu_probe_fail(103,(uint32_t)native_tid(),(uint32_t)detail_owner(),0,0);
    if (detail_owner()<=0)
        return mymenu_probe_fail(104,(uint32_t)detail_owner(),0,0,0);
    if (state.active_kind==FNQ_DIALOG)
        return mymenu_probe_fail(105,state.active_kind,0,0,0);
    if (modal_blocks_base())
        return mymenu_probe_fail(106,state.active_kind,0,0,0);
    void *view=NULL;
    uintptr_t view2=0;
    if (!mymenu_stack(&view,&view2))
        return mymenu_probe_fail(107,(uintptr_t)view,view2,0,0);
    if (!state.ops.widget_system)
        return mymenu_probe_fail(108,0,0,0,0);
    void *system=state.ops.widget_system();
    if (!system) return mymenu_probe_fail(109,0,0,0,0);
    for (unsigned lane=0;lane<4;++lane)
        if (state.ops.get_capture(system,(unsigned char)lane))
            return mymenu_probe_fail(110,lane,(uintptr_t)system,0,0);
    const uint32_t mode=read_u32(view,4);
    if (mode!=7 && mode!=8 && mode!=11)
        return mymenu_probe_fail(111,mode,(uintptr_t)view,0,0);
    uint32_t ids[3]={MYMENU_ID_ADD,MYMENU_ID_SELECTION,MYMENU_ID_INSERT};
    void *widget=NULL;
    uint32_t id=0;
    for (unsigned i=0;i<3;++i) {
        void *candidate=view_widget(view,ids[i]);
        if (candidate) {
            if (widget) return mymenu_probe_fail(112,i,(uintptr_t)widget,(uintptr_t)candidate,0);
            widget=candidate;id=ids[i];
        }
    }
    if (!widget) return mymenu_probe_fail(113,mode,(uintptr_t)view,0,0);
    if (!named(widget,"17PAS_MyMenuListTab"))
        return mymenu_probe_fail(114,(uintptr_t)widget,(uintptr_t)detail_field(widget,0),0,0);
    if (detail_field(widget,0x1c)!=widget)
        return mymenu_probe_fail(115,(uintptr_t)widget,(uintptr_t)detail_field(widget,0x1c),0,0);
    if (read_u32(view,0x130)!=1)
        return mymenu_probe_fail(116,read_u32(view,0x130),(uintptr_t)view,0,0);
    if (!detail_field(view,0x184))
        return mymenu_probe_fail(117,(uintptr_t)view,0,0,0);
    if (detail_field(view,0x188))
        return mymenu_probe_fail(118,(uintptr_t)detail_field(view,0x188),0,0,0);
    if (state.ops.get_display(widget)!=1)
        return mymenu_probe_fail(119,(uintptr_t)widget,read_u8(widget,0x15c),0,0);
    void *model=detail_field(widget,0x6e74);
    if (!model) return mymenu_probe_fail(120,(uintptr_t)widget,0,0,0);
    mymenu_live result={0};
    result.view=view;result.widget=widget;result.model_ptr=model;
    result.root=detail_field(view,0x184);result.system=system;
    result.generation=state.generation;result.x=x;result.y=y;
    result.scene=(mymenu_scene){
        .view2_base=view2,.widget_vtable=(uintptr_t)detail_field(widget,0),
        .model_vtable=(uintptr_t)detail_field(model,0),
        .widget_self=(uintptr_t)detail_field(widget,0x1c),
        .widget_address=(uintptr_t)widget,.model_address=(uintptr_t)model,
        .page=MYMENU_PAGE,.mode=mode,.family=read_u32(view,0x130),
        .root_present=1,.root188=read_u32(view,0x188),.widget_id=id,
        .widget_mode=((const unsigned char *)widget)[0x21],
        .widget_display=(uint32_t)state.ops.get_display(widget),
        .field60=read_u32(widget,0x6e60),.field64=read_u32(widget,0x6e64),
        .options_word4=read_u32(model,4),.options_word8=read_u32(model,8),
        .selection_word20=read_u32(model,20),.selection_word24=read_u32(model,24)
    };
    uint32_t selected;
    if (mymenu_classify(&result.scene,&selected)==MYMENU_NONE)
        return mymenu_probe_fail(121,mode,id,(uintptr_t)widget,(uintptr_t)model);
    if (!mymenu_model_read(&result.scene,model,&result.model))
        return mymenu_probe_fail(122,mode,(uintptr_t)model,0,0);
    if (!mymenu_derive_rows(&result.scene,&result.model,&result.rows))
        return mymenu_probe_fail(123,mode,selected,0,0);
    if (mode==7) {
        const uintptr_t outer=(uintptr_t)detail_field(model,12);
        const void *group=(const void *)(outer+12u*result.scene.options_word4);
        const uintptr_t entries=(uintptr_t)detail_field((void *)group,0);
        for (uint32_t i=0;i<result.rows.visible_count;++i)
            for (uint32_t j=0;j<3;++j)
                result.option_current[i][j]=read_u32((const void *)(entries+12u*i),4u*j);
    }
    const uintptr_t icon_vtable=(uintptr_t)detail_field((unsigned char *)widget+0x38d0u,0);
    if (icon_vtable<UINT32_C(0x121e848))
        return mymenu_probe_fail(124,icon_vtable,0,0,0);
    if (!named((unsigned char *)widget+0x38d0u,"8GEN_Icon"))
        return mymenu_probe_fail(125,icon_vtable,(uintptr_t)widget,0,0);
    const uintptr_t libobj=icon_vtable-UINT32_C(0x121e848);
    for (unsigned i=0;i<6;++i) {
        void *icon=(unsigned char *)widget+0x38d0u+0x220u*i;
        if (!named(icon,"8GEN_Icon"))
            return mymenu_probe_fail(126,i,(uintptr_t)icon,0,0);
        for (unsigned j=0;j<4;++j)
            result.rects[i][j]=read_u32(icon,0x90u+4u*j);
        if (detail_pixel(icon,0x90,640)!=82 ||
            detail_pixel(icon,0x94,480)!=126+50*(int)i ||
            detail_pixel(icon,0x98,640)!=473 ||
            detail_pixel(icon,0x9c,480)!=49)
            return mymenu_probe_fail(127,i,(uintptr_t)icon,0,0);
    }
    if (mode==11) return mymenu_probe_fail(128,mode,0,0,0);
    void *other=state.ops.find_hit(system,(float)x,(float)y,0);
    if (other && !detail_contains(widget,other) && !detail_contains(other,widget))
        return mymenu_probe_fail(129,(uintptr_t)other,(uintptr_t)widget,(uintptr_t)system,0);
    const mymenu_hit_ops ops={mymenu_original_hit,mymenu_original_parent};
    const float xy[2]={(float)x,(float)y};
    if (!mymenu_hit_slot(&result.scene,widget,libobj,
                        &result.model,xy,&ops,&result.slot))
        return mymenu_probe_fail(130,(uintptr_t)widget,libobj,mode,0);
    *out=result;
    return 1;
}
#endif

static int mymenu_same(const mymenu_live *a,const mymenu_live *b,int cursor_can_move) {
    if (a->view!=b->view || a->widget!=b->widget ||
        a->model_ptr!=b->model_ptr || a->root!=b->root ||
        a->system!=b->system || a->generation!=b->generation ||
        a->slot!=b->slot || a->rows.total_items!=b->rows.total_items ||
        a->rows.first_absolute!=b->rows.first_absolute ||
        a->rows.visible_count!=b->rows.visible_count ||
        a->rows.occupied_count!=b->rows.occupied_count ||
        a->scene.view2_base!=b->scene.view2_base ||
        a->scene.widget_vtable!=b->scene.widget_vtable ||
        a->scene.model_vtable!=b->scene.model_vtable ||
        a->scene.widget_self!=b->scene.widget_self ||
        a->scene.page!=b->scene.page || a->scene.mode!=b->scene.mode ||
        a->scene.family!=b->scene.family ||
        a->scene.root_present!=b->scene.root_present ||
        a->scene.root188!=b->scene.root188 ||
        a->scene.widget_id!=b->scene.widget_id ||
        a->scene.widget_mode!=b->scene.widget_mode ||
        a->scene.widget_display!=b->scene.widget_display ||
        a->scene.field60!=b->scene.field60 ||
        a->scene.field64!=b->scene.field64 ||
        a->scene.options_word4!=b->scene.options_word4 ||
        a->scene.selection_word20!=b->scene.selection_word20 ||
        (!cursor_can_move && a->rows.selected_absolute!=b->rows.selected_absolute)) return 0;
    for (uint32_t i=0;i<a->model.options_group_count;++i)
        if (a->model.options_group_lengths[i]!=b->model.options_group_lengths[i]) return 0;
    if (a->model.options_group_count!=b->model.options_group_count ||
        a->model.selection_page_count!=b->model.selection_page_count) return 0;
    for (uint32_t p=0;p<a->model.selection_page_count;++p)
        for (uint32_t i=0;i<6;++i)
            if (a->model.selection_slot_word0[p][i]!=b->model.selection_slot_word0[p][i] ||
                a->model.selection_slot_word4[p][i]!=b->model.selection_slot_word4[p][i] ||
                a->model.selection_slot_word8[p][i]!=b->model.selection_slot_word8[p][i]) return 0;
    for (uint32_t i=0;i<6;++i)
        for (uint32_t j=0;j<4;++j)
            if (a->rects[i][j]!=b->rects[i][j]) return 0;
    for (uint32_t i=0;i<6;++i)
        for (uint32_t j=0;j<3;++j)
            if (a->option_current[i][j]!=b->option_current[i][j]) return 0;
    return 1;
}

static uint32_t mymenu_raw_key(enum mymenu_step step) {
    if (step==MYMENU_STEP_UP) return UINT32_C(0x15010072);
    if (step==MYMENU_STEP_DOWN) return UINT32_C(0x15010082);
    if (step==MYMENU_STEP_ENTER) return UINT32_C(0x15010062);
    return 0;
}
static uint32_t mymenu_local_event(enum mymenu_step step) {
    if (step==MYMENU_STEP_UP) return MYMENU_EVENT_PREFIX+2u;
    if (step==MYMENU_STEP_DOWN) return MYMENU_EVENT_PREFIX+1u;
    if (step==MYMENU_STEP_ENTER) return MYMENU_EVENT_PREFIX+5u;
    return 0;
}
static int mymenu_emit(const mymenu_live *live,enum mymenu_step step) {
    if (!live || native_tid()!=detail_owner() ||
        live->generation!=state.generation ||
        detail_transform_event(live->view,mymenu_raw_key(step))!=mymenu_local_event(step) ||
        !mymenu_local_event(step)) return 0;
    for (unsigned lane=0;lane<4;++lane)
        if (state.ops.get_capture(live->system,(unsigned char)lane)) return 0;
    void *event=mymenu_stock_event_factory(mymenu_raw_key(step),4);
    if (!event) return 0;
    mymenu_stock_event_push(event);
    detail_diag[10]=mymenu_local_event(step);
    return 1;
}

static int mymenu_clock_ok(const detail_timeval *start) {
    detail_timeval now;
    if (gettimeofday(&now,NULL)!=0 || now.sec<start->sec ||
        now.sec-start->sec>2) return 0;
    long elapsed=(now.sec-start->sec)*1000000L+now.usec-start->usec;
    return elapsed>=0 && elapsed<=1750000;
}
static void mymenu_tick(void) {
    if (!mymenu_wait.active) return;
    if (++mymenu_wait.ticks>12 || !mymenu_clock_ok(&mymenu_wait.start)) {
        mymenu_wait.active=0;return;
    }
    mymenu_live current;
    if (!mymenu_live_read(mymenu_wait.live.x,mymenu_wait.live.y,&current) ||
        !mymenu_same(&mymenu_wait.live,&current,1)) {
        mymenu_wait.active=0;return;
    }
    uint32_t cursor=current.rows.selected_absolute-current.rows.first_absolute;
    if (cursor==mymenu_wait.previous) return;
    if (cursor!=mymenu_wait.expected) {mymenu_wait.active=0;return;}
    mymenu_live confirm;
    if (!mymenu_live_read(current.x,current.y,&confirm) ||
        !mymenu_same(&current,&confirm,0)) {mymenu_wait.active=0;return;}
    mymenu_wait.live=confirm;
    if (cursor==mymenu_wait.target) {
        mymenu_wait.active=0;
        if (mymenu_plan_one(&confirm.scene,cursor,&confirm.model,1,1)==MYMENU_STEP_ENTER)
            (void)mymenu_emit(&confirm,MYMENU_STEP_ENTER);
        return;
    }
    enum mymenu_step step=mymenu_plan_one(&confirm.scene,mymenu_wait.target,
                                          &confirm.model,1,1);
    if (step!=MYMENU_STEP_UP && step!=MYMENU_STEP_DOWN) {mymenu_wait.active=0;return;}
    mymenu_wait.previous=cursor;
    mymenu_wait.expected=step==MYMENU_STEP_UP?cursor-1u:cursor+1u;
    if (!mymenu_emit(&confirm,step)) mymenu_wait.active=0;
}

static int mymenu_pointer(uint32_t phase,int32_t x,int32_t y) {
    if (phase==4) {
        const int owned=mymenu_touch.active;
        mymenu_reset();
        return owned;
    }
    if (phase==1) {
        mymenu_reset();
        mymenu_probe_begin(phase,x,y);
        mymenu_live first,current;
        if (!mymenu_live_read(x,y,&first)) return 0;
        if (!mymenu_live_read(x,y,&current)) return 0;
        if (!mymenu_same(&first,&current,0))
            return mymenu_probe_fail(193,(uintptr_t)first.view,(uintptr_t)current.view,
                                     first.generation,current.generation);
        mymenu_touch.live=current;
        mymenu_touch.x=x;mymenu_touch.y=y;
        mymenu_touch.active=1;mymenu_touch.cancelled=0;
        DTRACE(130);
        return 1;
    }
    if (!mymenu_touch.active) return 0;
    mymenu_live current;
    const int dx=x-mymenu_touch.x,dy=y-mymenu_touch.y;
    const int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if (!mymenu_touch.cancelled &&
        (ax>MYMENU_TAP_SLOP || ay>MYMENU_TAP_SLOP ||
         !mymenu_live_read(x,y,&current) ||
         !mymenu_same(&mymenu_touch.live,&current,0)))
        mymenu_touch.cancelled=1;
    if (phase==3) return 1;
    mymenu_touch.active=0;
    if (phase!=2 || mymenu_touch.cancelled) {DTRACE(131);return 1;}
    enum mymenu_step step=mymenu_plan_one(&current.scene,current.slot,
                                           &current.model,1,1);
    if (step==MYMENU_STEP_REFUSE) return 1;
    if (step==MYMENU_STEP_ENTER) {
        (void)mymenu_emit(&current,step);
    } else if (gettimeofday(&mymenu_wait.start,NULL)==0) {
        const uint32_t cursor=current.rows.selected_absolute-current.rows.first_absolute;
        mymenu_wait.live=current;
        mymenu_wait.target=current.slot;
        mymenu_wait.previous=cursor;
        mymenu_wait.expected=step==MYMENU_STEP_UP?cursor-1u:cursor+1u;
        mymenu_wait.ticks=0;mymenu_wait.active=1;
        if (!mymenu_emit(&current,step)) mymenu_wait.active=0;
    }
    DTRACE(132);
    return 1;
}

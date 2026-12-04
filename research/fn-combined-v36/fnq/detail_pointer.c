/* PC port for the first belt of the original ISO and WB controllers. */
#include "detail_hit.c"
#include "detail_scene.c"
#include "iso_model.h"

static int32_t detail_tid;
typedef struct { long sec, usec; } detail_timeval;
extern int gettimeofday(detail_timeval *,void *);

static int32_t detail_owner(void) {
    return __atomic_load_n(&detail_tid,__ATOMIC_ACQUIRE);
}

static int detail_bind(int32_t tid) {
    int32_t owner=0;
    return __atomic_compare_exchange_n(&detail_tid,&owner,tid,0,
                                       __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE) ||
        owner==tid;
}

A7M3_FNQ_EXPORT int a7m3_fnq_detail_bind_ui(int32_t verified_tid) {
    return verified_tid>0 && verified_tid==native_tid() && detail_bind(verified_tid);
}

typedef struct { int value; void *node; } detail_key;
typedef struct {
    detail_hit row;
    detail_belt_item model;
    uint32_t rect[4];
} detail_nav_anchor;

/* Keep the generic navigation witnesses separate from the tap receipt. */
static struct {
    detail_nav_anchor origin,current;
    int32_t count;
} detail_navigation;

static struct {
    detail_hit start;
    detail_key key;
    uint32_t generation;
    int32_t x,y;
    int active, cancelled, can_tap, dragged;
} detail_touch;
static struct {
    detail_hit wanted;
    detail_key key;
    uint32_t generation;
    detail_timeval start;
    int active, from_logical;
} detail_pending;

static void drive_reset(void);

static void detail_reset(void) {
    detail_touch.active=0; detail_pending.active=0;
    drive_reset();
}

static int detail_key_for(const detail_hit *h,int selected,detail_key *out) {
    detail_diag[4]=(uint32_t)h->raw; detail_diag[5]=(uint32_t)h->logical;
    detail_diag[6]=(uint32_t)h->selected; detail_diag[7]=h->image;
    if (h->page==0x67) {
        iso_choice c;
        if (!iso_read_choice(h->view,h->belt,h->logical,row_count(h->grid),selected!=0,&c)) return 0;
        *out=(detail_key){c.process_value,c.node};
        return 1;
    }
    if (family_of(h->view)==BELT_SETTING) {
        iso_choice c;
        if (!setting_read_choice(h->belt,h->logical,row_count(h->grid),selected!=0,&c)) return 0;
        *out=(detail_key){c.serial,c.node};
        return 1;
    }
    int key;
    void *top=NULL;
    DTRACE(50);
    if (!detail_wb_item(h,selected,&key,&top)) return 0;

    detail_diag[9]=(uint32_t)key;
    DTRACE(51);
    if (selected && h->page==0xd3) {
        void *util=detail_field(h->view,0x1a4);
        if (!util) return 0;
        int id=wb_get_id(util);
        detail_diag[10]=(uint32_t)id;
        if (id!=key) return 0;
    }
    *out=(detail_key){key,top};
    return 1;
}

static int detail_equal_key(detail_key a,detail_key b) {
    return a.value==b.value && a.node==b.node;
}

static int detail_generic(const detail_hit *row) {
    return row->page!=0x67 && row->page!=0xd3;
}

static int detail_nav_anchor_read(const detail_hit *row,int32_t count,detail_nav_anchor *out) {
    detail_belt_item item;
    if (family_of(row->view)==BELT_SETTING) {
        if (!setting_row_node(row->belt,row->logical,count,&item.model,&item.item)) return 0;
        item.parent=item.model;
    } else if (!detail_data_row(row,1,&item)) return 0;
    *out=(detail_nav_anchor){.row=*row,.model=item};
    for (uint32_t i=0;i<4;++i) out->rect[i]=read_u32(row->icon,0x90u+4u*i);
    return 1;
}

static int detail_nav_anchor_same(const detail_nav_anchor *old,const detail_nav_anchor *live) {
    if (!detail_same_row(&old->row,&live->row) || old->model.model!=live->model.model ||
        old->model.parent!=live->model.parent || old->model.item!=live->model.item) return 0;
    for (unsigned i=0;i<4;++i) if (old->rect[i]!=live->rect[i]) return 0;
    return 1;
}

static int detail_navigation_begin(const detail_hit *origin) {
    detail_hit current;
    detail_navigation.count=row_count(origin->grid);
    return detail_current_row(origin,&current) &&
        detail_nav_anchor_read(origin,detail_navigation.count,&detail_navigation.origin) &&
        detail_nav_anchor_read(&current,detail_navigation.count,&detail_navigation.current) &&
        detail_navigation.origin.model.model==detail_navigation.current.model.model &&
        detail_navigation.origin.model.parent==detail_navigation.current.model.parent;
}

/* A stock hit can be an ancestor when native embedded rows have no global
 * mouse registration. A different tree represents an overlapping widget. */
static int detail_contains(void *parent,void *child) {
    for (unsigned depth=0; child && depth<32; ++depth) {
        if (child==parent) return 1;
        child=state.ops.widget_parent(child);
    }
    return 0;
}

static int detail_topmost(const detail_hit *hit,void *system,int x,int y) {
    if (hit->page==0x67 || hit->page==0xd3) return 1;
    void *other=state.ops.find_hit(system,(float)x,(float)y,0);
    return !other || detail_contains(hit->belt,other) || detail_contains(other,hit->belt);
}

static int detail_verified_scene(const detail_hit *old) {
    uint32_t page=0;
    void *v=detail_active_view(&page);
    detail_hit base;
    return v==old->view && page==old->page && !modal_blocks_base() &&
        state.active_kind!=FNQ_DIALOG && detail_layout(v,page,&base) &&
        base.belt==old->belt && base.grid==old->grid;
}

static int detail_navigation_live(const detail_hit *base,void *system,detail_hit *current) {
    int32_t count=row_count(base->grid);
    if (count!=detail_navigation.count || !detail_verified_scene(base)) return 0;
    detail_hit origin;
    detail_nav_anchor live;
    return detail_hit_at(base->view,base->page,detail_touch.x,detail_touch.y,&origin) &&
        detail_topmost(base,system,detail_touch.x,detail_touch.y) &&
        detail_nav_anchor_read(&origin,count,&live) &&
        detail_nav_anchor_same(&detail_navigation.origin,&live) &&
        detail_current_row(base,current) && detail_nav_anchor_read(current,count,&live) &&
        detail_nav_anchor_same(&detail_navigation.current,&live) && selected_pos(base->grid)==origin.selected;
}

static int detail_pixel(const void *sprite,uint32_t off,int maximum) {
    uint32_t bits=read_u32(sprite,off);
    uint32_t exponent=bits>>23;
    if (exponent<127u) return 0;
    if (exponent>137u) return -1;
    uint32_t pixels=((bits&UINT32_C(0x7fffff))|UINT32_C(0x800000))>>(150u-exponent);
    return pixels<=(uint32_t)maximum?(int)pixels:-1;
}

static int detail_selected_visible(const detail_hit *row) {
    int x=detail_pixel(row->icon,0x90,640),y=detail_pixel(row->icon,0x94,480);
    int w=detail_pixel(row->icon,0x98,640),h=detail_pixel(row->icon,0x9c,480);
    detail_hit visible;
    if (x<0 || y<0 || w<=0 || h<=0) return 0;
    if (!detail_hit_at(row->view,row->page,x+w/2,y+h/2,&visible)) return 0;
    void *system=state.ops.widget_system();
    return system && detail_topmost(row,system,x+w/2,y+h/2) &&
        detail_same_row(&visible,row) && visible.selected==visible.raw;
}

extern uint32_t detail_transform_event(void *,uint32_t)
    __asm__("_ZN8ViewBase35transformByTriggerTableForFuncEventEm");

/* Compare the currently registered native key conversion with its verified
 * state-1 mapping and the actual page slot. Reject global or stale events. */
static uint32_t detail_route(const detail_hit *row,int direction) {
    const struct family_entry *entry=family_entry_for(row->view);
    if (!entry || !entry->up || row->page>=0x1000u) return 0;
    uint32_t key=direction<0?UINT32_C(0x15010072):
        direction>0?UINT32_C(0x15010082):UINT32_C(0x15010062);
    uint32_t local=direction<0?entry->up:direction>0?entry->down:entry->confirm;
    uint32_t expected=UINT32_C(0x13000000)+(row->page<<12)+local;
    uint32_t converted=detail_transform_event(row->view,key);
    if (converted!=expected) {DTRACE(30);return 0;}
    return converted;
}

#include "drive_pointer.c"
#include "date_row_pointer.c"
#include "popup_pointer.c"

A7M3_FNQ_EXPORT int a7m3_fnq_detail_has_pending(void) {
    int32_t tid=native_tid();
    if (tid<=0 || tid!=detail_owner()) return 0;
    return detail_pending.active || popup_wait.active || date_wait.active || date_field_wait.active;
}

static int detail_confirm(const detail_hit *want,detail_key key) {
    detail_hit current;
    detail_key actual;
    if (!detail_verified_scene(want) || !detail_current_row(want,&current) ||
        current.logical!=want->logical || !detail_selected_visible(&current) ||
        !detail_key_for(&current,1,&actual) || !detail_equal_key(key,actual)) return 0;
    /* Original normal events give GetEventId the expected value at close. */
    uint32_t event;
    if (want->page==0x67) event=UINT32_C(0x13067002);
    else if (want->page==0xd3) event=UINT32_C(0x130d3003);
    else event=detail_route(&current,0);
    if (!event) return 0;
    ++state.confirm_count;
    ++detail_diag[15];
    state.ops.push_event(current.icon,event,NULL);
    ++state.confirm_ok;
    return 1;
}

A7M3_FNQ_EXPORT void a7m3_fnq_detail_tick(void) {
    /* In the PC viewer this public frame callback comes from observe_draw
     * on the native UI rendering stack. Bind once before normal MENU input. */
    const int32_t tid=native_tid();
    if (tid<=0 || (detail_owner()!=tid && !detail_bind(tid))) return;
    popup_tick();
    date_tick();
    if (!detail_pending.active) return;
    detail_timeval now;
    if (gettimeofday(&now,NULL)!=0 || now.sec<detail_pending.start.sec ||
        now.sec-detail_pending.start.sec>1) { detail_reset(); return; }
    long elapsed=(now.sec-detail_pending.start.sec)*1000000L+now.usec-detail_pending.start.usec;
    if (elapsed<0 || elapsed>750000 || detail_pending.generation!=state.generation ||
        !detail_verified_scene(&detail_pending.wanted)) { detail_reset(); return; }
    detail_hit current;
    detail_key actual;
    if (!detail_current_row(&detail_pending.wanted,&current)) return;
    if (current.logical==detail_pending.from_logical) return;
    if (current.logical!=detail_pending.wanted.logical) { detail_reset(); return; }
    if (!detail_selected_visible(&current) || !detail_key_for(&current,1,&actual) ||
        !detail_equal_key(actual,detail_pending.key)) return;
    detail_hit want=detail_pending.wanted;
    detail_key key=detail_pending.key;
    detail_reset();
    (void)detail_confirm(&want,key);
}

static void detail_move(const detail_hit *want,detail_key key,int commit) {
    detail_hit current;
    detail_key actual;
    if (!detail_verified_scene(want) || !detail_current_row(want,&current) ||
        !detail_key_for(&current,0,&actual)) return;
    int delta=want->raw-current.raw;
    if ((delta!=1 && delta!=-1) || want->logical-current.logical!=delta) return;
    if (!detail_key_for(want,0,&actual) || !detail_equal_key(actual,key)) return;
    typedef void (*view_action)(void *,uint32_t);
    view_action move=NULL;
    if (want->page==0x67 || want->page==0xd3) {
        move=(view_action)detail_field(*(void **)want->view,0xf8);
        if (!move) return;
    }
    uint32_t event=move?0:detail_route(&current,delta);
    if (!move && !event) return;
    if (commit && gettimeofday(&detail_pending.start,NULL)==0) {
        detail_pending.wanted=*want;
        detail_pending.key=key;
        detail_pending.from_logical=current.logical;
        detail_pending.generation=state.generation;
        detail_pending.active=1;
    }
    uint32_t action=want->page==0x67?(delta>0?4u:5u):(delta>0?1u:0u);
    ++state.select_count;
    ++detail_diag[14];
    if (move) move(want->view,action);
    else state.ops.push_event(current.icon,event,NULL);
    if (commit) a7m3_fnq_detail_tick();
}

static int detail_handle(uint32_t phase,int32_t x,int32_t y) {
    const int32_t tid=native_tid(), owner=detail_owner();
    detail_diag[0]=phase; detail_diag[11]=(uint32_t)tid; detail_diag[12]=(uint32_t)owner;
    DTRACE(1);
    if (owner<=0 || owner!=tid) return 0;
    if (phase==1) detail_pending.active=0;
    if (phase==4 || phase<1 || phase>3) {
        int owned=detail_touch.active;
        detail_reset(); return owned;
    }
    if (phase!=1 && !detail_touch.active) return 0;
    uint32_t page=0;
    void *v=detail_active_view(&page);
    detail_hit base,hit;
    point p={(float)x,(float)y};
    detail_diag[2]=page; detail_diag[3]=(uint32_t)(uintptr_t)v;
    DTRACE(2);
    int available=v && !modal_blocks_base() && state.active_kind!=FNQ_DIALOG &&
        x>=0 && x<640 && y>=0 && y<480 && detail_layout(v,page,&base);
    int on_row=available && detail_hit_at(v,page,x,y,&hit);
    int on_belt=available && (on_row || widget_hit(base.belt,&p));
    void *system=available?state.ops.widget_system():NULL;
    void *capture=system?state.ops.get_capture(system,0):NULL;
    int generic=available && detail_generic(&base);
    if (on_belt && system && !detail_topmost(&base,system,x,y)) { DTRACE(29); on_belt=0; }
    if (!system || (capture && (generic || !on_row || (capture!=hit.icon && capture!=hit.row)))) {
        if (available) DTRACE(27);
        on_belt=0;
    }
    if (on_belt && generic) for (unsigned char slot=1;slot<4;++slot) {
        if (state.ops.get_capture(system,slot)) { DTRACE(27); on_belt=0; break; }
    }
    if (phase==1) {
        detail_reset();
        if (generic && (!on_belt || !on_row || !detail_navigation_begin(&hit))) return 0;
        if (!on_belt || (!on_row && !detail_current_row(&base,&hit))) return 0;
        detail_key k={0};
        int can_tap=detail_key_for(&hit,0,&k);
        if (!can_tap && !generic) return 0;
        detail_touch.start=hit; detail_touch.key=k;
        detail_touch.generation=state.generation;
        detail_touch.x=x; detail_touch.y=y; detail_touch.active=1;
        detail_touch.can_tap=on_row && can_tap; detail_touch.cancelled=0; detail_touch.dragged=0;
        if (generic && on_row) drive_touch.active=drive_branch_read(&hit,&drive_touch.start);
        DTRACE(60);
        return 1;
    }
    if (x<0 || x>=640 || y<0 || y>=480) {
        detail_touch.cancelled=1;
        if (phase==2) detail_reset();
        return 1;
    }
    int dx=x-detail_touch.x,dy=y-detail_touch.y;
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if (!on_belt || state.generation!=detail_touch.generation || !available ||
        v!=detail_touch.start.view || base.grid!=detail_touch.start.grid ||
        selected_pos(base.grid)!=detail_touch.start.selected)
        detail_touch.cancelled=1;
    const int horizontal=ax>24 && ax>=ay;
    if (!detail_touch.cancelled && drive_motion(phase,&base,system,x,y,dx,ax,ay,horizontal)) {
        if (phase==2) detail_reset();
        return 1;
    }
    if (horizontal) detail_touch.cancelled=1;
    if (ax>24 || ay>24) detail_touch.dragged=1;
    if (phase==3) return 1;
    detail_touch.active=0;
    if (detail_touch.cancelled) return 1;
    detail_hit current;
    if (generic && !detail_navigation_live(&base,system,&current)) return 1;
    detail_key key;
    if (detail_touch.dragged) {
        detail_hit anchor;
        if (!detail_row_at(&base,detail_touch.start.raw,&anchor) ||
            !detail_same_row(&detail_touch.start,&anchor)) return 1;
        if (!generic && (!detail_key_for(&anchor,0,&key) ||
                         !detail_equal_key(key,detail_touch.key))) return 1;
        /* The live sprite's cached world rectangle supplies its height. The
         * stock UI presents binary32 pixels in this 4.04 field. */
        uint32_t size=read_u32(anchor.icon,0x9c);
        if (size<UINT32_C(0x3f800000) || size>UINT32_C(0x43f00000)) return 1;
        uint32_t pixels=((size&UINT32_C(0x7fffff))|UINT32_C(0x800000)) >> (150u-(size>>23));
        if (4u*(uint32_t)ay<3u*pixels || ay<2*ax) return 1;
        int32_t direction=dy<0?1:-1;
        if (generic) {
            /* A genuine navigation event lets the active page apply its own
             * skip, wrap, separator and endpoint rules for browsing. */
            uint32_t event=detail_route(&current,direction);
            if (event) {
                ++state.select_count;++detail_diag[14];
                state.ops.push_event(current.icon,event,NULL);
            }
            return 1;
        }
        detail_hit adjacent;
        if (detail_row_at(&detail_touch.start,detail_touch.start.selected+direction,&adjacent) &&
            detail_key_for(&adjacent,0,&key)) detail_move(&adjacent,key,0);
        return 1;
    }
    if (!on_row || !detail_touch.can_tap || !detail_same_row(&detail_touch.start,&hit) ||
        !detail_key_for(&hit,0,&key) || !detail_equal_key(key,detail_touch.key)) return 1;
    if (hit.raw==hit.selected) (void)detail_confirm(&hit,key);
    else detail_move(&hit,key,1);
    return 1;
}

A7M3_FNQ_EXPORT uint32_t a7m3_fnq_detail_probe(uint32_t n) {
    return n<16?detail_diag[n]:0;
}

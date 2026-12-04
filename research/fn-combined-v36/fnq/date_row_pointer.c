/* ILCE-7M3 4.04 ViewDateSet base page. Keep the model and focus writes in
 * the original actions and wait for the original view to move its cursor. */
#define DATE_PAGE UINT32_C(0x23)
#define DATE_PREFIX UINT32_C(0x13023000)
#define DATE_UP UINT32_C(0x13023001)
#define DATE_DOWN UINT32_C(0x13023002)
#define DATE_ENTER_KEY UINT32_C(0x13023f09)

enum { DATE_ROWS = 3, DATE_TAP_SLOP = 24 };
static const uint32_t date_row_ids[DATE_ROWS] = {
    UINT32_C(0xfab03441), UINT32_C(0xfab13441), UINT32_C(0xfab23441)
};
static const uint32_t date_row_events[DATE_ROWS] = { 10, 8, 11 };

extern int date_button_attribute(void *, int)
    __asm__("_ZN10GEN_Button15getBtnAttributeENS_7BTN_ATTE");

typedef struct {
    void *owner, *button, *item;
    int x, y, width, height, enabled;
} date_row;

typedef struct {
    void *view, *popup, *model, *parent, *system;
    uint32_t generation, selected;
    date_row rows[DATE_ROWS];
} date_scene;

static struct {
    date_scene scene;
    int32_t x, y, row;
    int active, cancelled;
} date_touch;

static struct {
    date_scene scene;
    detail_timeval start;
    int32_t x, y, row;
    int active;
} date_wait;

enum date_trace_reason {
    DATE_TRACE_CHECKING=1, DATE_TRACE_MODAL, DATE_TRACE_VIEW, DATE_TRACE_MODE,
    DATE_TRACE_KEYS, DATE_TRACE_POPUP, DATE_TRACE_POPUP_OPEN, DATE_TRACE_SELECTED,
    DATE_TRACE_MODEL, DATE_TRACE_PARENT, DATE_TRACE_SYSTEM, DATE_TRACE_CAPTURE,
    DATE_TRACE_COUNT, DATE_TRACE_ROW_WIDGET, DATE_TRACE_ROW_PAGE, DATE_TRACE_ROW_INIT,
    DATE_TRACE_ROW_EVENT, DATE_TRACE_BUTTON, DATE_TRACE_BUTTON_PARENT,
    DATE_TRACE_ITEM, DATE_TRACE_DUPLICATE, DATE_TRACE_SELECTION_CHANGED,
    DATE_TRACE_GENERATION_CHANGED, DATE_TRACE_LAYOUT_OK, DATE_TRACE_COORDINATES,
    DATE_TRACE_OVERLAP, DATE_TRACE_NO_ROW, DATE_TRACE_DISABLED, DATE_TRACE_FOREIGN_HIT,
    DATE_TRACE_HIT, DATE_TRACE_OWNED, DATE_TRACE_NO_OWNED_TOUCH, DATE_TRACE_CANCELLED,
    DATE_TRACE_SLOP, DATE_TRACE_SCENE_CHANGED, DATE_TRACE_CLOCK, DATE_TRACE_WAITING,
    DATE_TRACE_WRONG_TARGET, DATE_TRACE_POST_SELECT, DATE_TRACE_POST_CONFIRM,
    DATE_TRACE_CANCEL, DATE_TRACE_PREVIOUS_DISABLED
};

/* Latest down, up, move and confirmation tick. Each updates only on the
 * existing UI path. A release that falls through cannot erase the down. */
typedef struct {
    uint32_t count, reason;
    int32_t x, y, row;
    uint32_t actual, expected, disabled_rows;
} date_trace_record;

static volatile date_trace_record date_trace[4];

static void date_trace_begin(volatile date_trace_record *trace,int32_t x,int32_t y) {
    ++trace->count;
    trace->reason=DATE_TRACE_CHECKING;
    trace->x=x;
    trace->y=y;
    trace->row=-1;
    trace->actual=0;
    trace->expected=0;
    trace->disabled_rows=0;
}

static int date_trace_set(volatile date_trace_record *trace,uint32_t reason,int32_t row,
                          uintptr_t actual,uintptr_t expected) {
    trace->row=row;
    trace->actual=(uint32_t)actual;
    trace->expected=(uint32_t)expected;
    trace->reason=reason;
    return 0;
}

#include "date_fields_pointer.c"
#include "date_footer_pointer.c"

static void date_reset(void) {
    date_touch.active=0;
    date_wait.active=0;
    date_fields_reset();
    date_footer_reset();
}

static int date_keys(void *view) {
    return detail_transform_event(view,UINT32_C(0x15010072))==DATE_UP &&
        detail_transform_event(view,UINT32_C(0x15010082))==DATE_DOWN &&
        detail_transform_event(view,UINT32_C(0x15010062))==DATE_ENTER_KEY;
}

static int date_layout(date_scene *s,volatile date_trace_record *trace) {
    if (state.active_kind==FNQ_DIALOG || modal_blocks_base())
        return date_trace_set(trace,DATE_TRACE_MODAL,-1,state.active_kind,0);
    uint32_t page=0;
    void *view=detail_scan_view(&page,2);
    if (page!=DATE_PAGE || !named(view,"11ViewDateSet"))
        return date_trace_set(trace,DATE_TRACE_VIEW,-1,page,(uintptr_t)view);
    uint32_t mode=read_u32(view,4);
    if (mode!=2) return date_trace_set(trace,DATE_TRACE_MODE,-1,mode,2);
    uint32_t displayed=read_u32(view,0x15c);
    if (displayed!=1) return date_trace_set(trace,DATE_TRACE_MODE,-1,displayed,1);
    if (!date_keys(view)) return date_trace_set(trace,DATE_TRACE_KEYS,-1,0,0);
    DTRACE(90);
    void *popup=view_widget(view,UINT32_C(0x758c4faf));
    if (!named(popup,"13PAS_MenuPopup"))
        return date_trace_set(trace,DATE_TRACE_POPUP,-1,(uintptr_t)popup,0x758c4faf);
    unsigned int popup_open=*((unsigned char *)popup+0x630e);
    if (popup_open!=0) return date_trace_set(trace,DATE_TRACE_POPUP_OPEN,-1,popup_open,0);
    uint32_t selected=read_u32(view,0x16c);
    void *model=detail_field(view,0x160), *parent=detail_field(view,0x164);
    void *system=state.ops.widget_system();
    if (selected>=DATE_ROWS)
        return date_trace_set(trace,DATE_TRACE_SELECTED,-1,selected,DATE_ROWS);
    if (!named(model,"15CmnViewMenuData"))
        return date_trace_set(trace,DATE_TRACE_MODEL,-1,(uintptr_t)model,0);
    if (!parent) return date_trace_set(trace,DATE_TRACE_PARENT,-1,0,0);
    if (!system) return date_trace_set(trace,DATE_TRACE_SYSTEM,-1,0,0);
    void *capture=state.ops.get_capture(system,0);
    if (capture) return date_trace_set(trace,DATE_TRACE_CAPTURE,-1,(uintptr_t)capture,0);
    int count=wb_count(model,parent);
    if (count!=DATE_ROWS)
        return date_trace_set(trace,DATE_TRACE_COUNT,-1,(uint32_t)count,DATE_ROWS);
    *s=(date_scene){.view=view,.popup=popup,.model=model,.parent=parent,
        .system=system,.generation=state.generation,.selected=selected};
    for (int i=0;i<DATE_ROWS;++i) {
        date_row *row=&s->rows[i];
        void *w=view_widget(view,date_row_ids[i]);
        if (!named(w,"12PAS_BtnPopup"))
            return date_trace_set(trace,DATE_TRACE_ROW_WIDGET,i,(uintptr_t)w,date_row_ids[i]);
        uint32_t widget_page=read_u32(w,0x14c);
        if (widget_page!=DATE_PAGE)
            return date_trace_set(trace,DATE_TRACE_ROW_PAGE,i,widget_page,DATE_PAGE);
        unsigned int initialized=*((unsigned char *)w+0x1bc);
        if (initialized!=1) return date_trace_set(trace,DATE_TRACE_ROW_INIT,i,initialized,1);
        uint32_t event=read_u32(w,0x1c4);
        if (event!=date_row_events[i])
            return date_trace_set(trace,DATE_TRACE_ROW_EVENT,i,event,date_row_events[i]);
        void *button=(unsigned char *)w+0x1c8;
        if (!named(button,"10GEN_Button"))
            return date_trace_set(trace,DATE_TRACE_BUTTON,i,(uintptr_t)button,0);
        void *button_parent=state.ops.widget_parent(button);
        if (button_parent!=w)
            return date_trace_set(trace,DATE_TRACE_BUTTON_PARENT,i,(uintptr_t)button_parent,(uintptr_t)w);
        int found=wb_subitem(model,parent,i,&row->item);
        if (!found || !row->item)
            return date_trace_set(trace,DATE_TRACE_ITEM,i,(uint32_t)found,(uintptr_t)row->item);
        for (int j=0;j<i;++j)
            if (s->rows[j].owner==w || s->rows[j].item==row->item)
                return date_trace_set(trace,DATE_TRACE_DUPLICATE,i,(uint32_t)j,0);
        row->owner=w;
        row->button=button;
        row->x=detail_pixel(button,0x90,640);
        row->y=detail_pixel(button,0x94,480);
        row->width=detail_pixel(button,0x98,640);
        row->height=detail_pixel(button,0x9c,480);
        const unsigned int wrapper_mode=*((unsigned char *)w+0x21);
        const unsigned int button_mode=*((unsigned char *)button+0x21);
        /* The outer layout object is visible. Stock DateSet renders the
         * embedded GEN_Button in mode 2 with its own display byte at zero.
         * Its stock setButtonState(1) sets BTN_ATTE index 0 to one. */
        unsigned int disabled=0;
        if (wrapper_mode!=0) disabled=1;
        else if (button_mode!=2) disabled=2;
        else if (state.ops.get_display(w)!=1) disabled=3;
        else if (date_button_attribute(button,0)!=1) disabled=4;
        else if (wb_gray(model,row->item)) disabled=5;
        row->enabled=disabled==0;
        trace->disabled_rows|=disabled<<(4u*(unsigned int)i);
    }
    uint32_t final_selected=read_u32(view,0x16c);
    if (final_selected!=selected)
        return date_trace_set(trace,DATE_TRACE_SELECTION_CHANGED,-1,final_selected,selected);
    if (state.generation!=s->generation)
        return date_trace_set(trace,DATE_TRACE_GENERATION_CHANGED,-1,state.generation,s->generation);
    date_trace_set(trace,DATE_TRACE_LAYOUT_OK,-1,selected,s->generation);
    return 1;
}

static int date_same(const date_scene *before,const date_scene *now) {
    if (before->view!=now->view || before->popup!=now->popup ||
        before->system!=now->system || before->model!=now->model ||
        before->parent!=now->parent || before->generation!=now->generation) return 0;
    for (int i=0;i<DATE_ROWS;++i) {
        const date_row *a=&before->rows[i],*b=&now->rows[i];
        if (a->owner!=b->owner || a->button!=b->button || a->item!=b->item ||
            a->x!=b->x || a->y!=b->y || a->width!=b->width || a->height!=b->height ||
            a->enabled!=b->enabled) return 0;
    }
    return 1;
}

static int date_coordinates(int32_t x,int32_t y) {
    return x>=0 && x<640 && y>=0 && y<480;
}

static int date_hit(const date_scene *s,int32_t x,int32_t y,volatile date_trace_record *trace) {
    if (!date_coordinates(x,y)) {
        date_trace_set(trace,DATE_TRACE_COORDINATES,-1,0,0);
        return -1;
    }
    int hit=-1;
    for (int i=0;i<DATE_ROWS;++i) {
        const date_row *r=&s->rows[i];
        if (r->x<0 || r->y<0 || r->width<=0 || r->height<=0 ||
            r->x+r->width>640 || r->y+r->height>480 ||
            x<r->x || x>=r->x+r->width || y<r->y || y>=r->y+r->height) continue;
        if (hit>=0) {
            date_trace_set(trace,DATE_TRACE_OVERLAP,i,(uint32_t)hit,0);
            return -1;
        }
        hit=i;
    }
    if (hit<0 || !s->rows[hit].enabled) {
        date_trace_set(trace,hit<0?DATE_TRACE_NO_ROW:DATE_TRACE_DISABLED,hit,0,0);
        return -1;
    }
    void *other=state.ops.find_hit(s->system,(float)x,(float)y,0);
    void *owner=s->rows[hit].owner;
    if (other && !detail_contains(owner,other) && !detail_contains(other,owner)) {
        date_trace_set(trace,DATE_TRACE_FOREIGN_HIT,hit,(uintptr_t)other,(uintptr_t)owner);
        return -1;
    }
    date_trace_set(trace,DATE_TRACE_HIT,hit,(uintptr_t)other,(uintptr_t)owner);
    return hit;
}

static int date_same_trace(const date_scene *before,const date_scene *now,
                           volatile date_trace_record *trace) {
    if (!date_same(before,now))
        return date_trace_set(trace,DATE_TRACE_SCENE_CHANGED,-1,now->generation,before->generation);
    return 1;
}

static int date_same_hit(const date_scene *scene,int32_t x,int32_t y,int32_t row,
                         volatile date_trace_record *trace) {
    int hit=date_hit(scene,x,y,trace);
    if (hit<0) return 0;
    if (hit!=row) return date_trace_set(trace,DATE_TRACE_WRONG_TARGET,hit,(uint32_t)row,0);
    return 1;
}

static void date_confirm(const date_scene *s,int32_t row,volatile date_trace_record *trace) {
    /* The widget-scoped action uses the verified PAS_BtnPopup +0x1c4 event.
     * Local 8 opens the date editor. Local 10 or 11 handles its popup row. */
    uint32_t event=DATE_PREFIX+date_row_events[row];
    detail_diag[10]=event;
    ++state.confirm_count;
    ++detail_diag[15];
    DTRACE(94);
    date_trace_set(trace,DATE_TRACE_POST_CONFIRM,row,event,(uintptr_t)s->rows[row].owner);
    state.ops.push_event(s->rows[row].owner,event,NULL);
    ++state.confirm_ok;
}

static void date_tick(void) {
    date_fields_tick();
    if (!date_wait.active) return;
    detail_timeval now;
    date_scene scene;
    volatile date_trace_record *trace=&date_trace[3];
    date_trace_begin(trace,date_wait.x,date_wait.y);
    if (gettimeofday(&now,NULL)!=0 || now.sec<date_wait.start.sec ||
        now.sec-date_wait.start.sec>1) {
        date_trace_set(trace,DATE_TRACE_CLOCK,date_wait.row,0,0);
        date_wait.active=0;
        return;
    }
    if (!date_layout(&scene,trace) || !date_same_trace(&date_wait.scene,&scene,trace) ||
        !date_same_hit(&scene,date_wait.x,date_wait.y,date_wait.row,trace)) {
        date_wait.active=0;
        return;
    }
    long elapsed=(now.sec-date_wait.start.sec)*1000000L+now.usec-date_wait.start.usec;
    if (elapsed<0 || elapsed>750000) {
        date_trace_set(trace,DATE_TRACE_CLOCK,date_wait.row,(uint32_t)elapsed,750000);
        date_wait.active=0;
        return;
    }
    if (scene.selected==date_wait.scene.selected) {
        date_trace_set(trace,DATE_TRACE_WAITING,date_wait.row,scene.selected,(uint32_t)elapsed);
        return;
    }
    date_wait.active=0;
    if (scene.selected==(uint32_t)date_wait.row) date_confirm(&scene,date_wait.row,trace);
    else date_trace_set(trace,DATE_TRACE_WRONG_TARGET,date_wait.row,scene.selected,0);
}

static int date_pointer(uint32_t phase,int32_t x,int32_t y) {
    if (native_tid()!=detail_owner() || detail_owner()<=0) return 0;
    if (date_footer_pointer(phase,x,y)) return 1;
    if (date_fields_pointer(phase,x,y)) return 1;
    volatile date_trace_record *trace=&date_trace[phase==1?0:(phase==3?2:1)];
    date_trace_begin(trace,x,y);
    if (phase==4) {
        int owned=date_touch.active;
        date_reset();
        date_trace_set(trace,DATE_TRACE_CANCEL,-1,(uint32_t)owned,0);
        return owned;
    }
    if (phase==1) {
        date_reset();
        date_scene scene;
        if (!date_layout(&scene,trace)) return 0;
        int hit=date_hit(&scene,x,y,trace);
        if (hit<0) return 0;
        date_touch.scene=scene;
        date_touch.x=x;
        date_touch.y=y;
        date_touch.row=hit;
        date_touch.active=1;
        date_touch.cancelled=0;
        detail_diag[4]=scene.selected;
        detail_diag[5]=(uint32_t)hit;
        DTRACE(91);
        date_trace_set(trace,DATE_TRACE_OWNED,hit,scene.selected,scene.generation);
        return 1;
    }
    if (!date_touch.active) return date_trace_set(trace,DATE_TRACE_NO_OWNED_TOUCH,-1,0,0);
    date_scene scene;
    if (date_touch.cancelled) {
        date_trace_set(trace,DATE_TRACE_CANCELLED,date_touch.row,0,0);
    } else if (!date_coordinates(x,y) ||
        x-date_touch.x>DATE_TAP_SLOP || date_touch.x-x>DATE_TAP_SLOP ||
        y-date_touch.y>DATE_TAP_SLOP || date_touch.y-y>DATE_TAP_SLOP) {
        date_trace_set(trace,DATE_TRACE_SLOP,date_touch.row,(uint32_t)date_touch.x,(uint32_t)date_touch.y);
        date_touch.cancelled=1;
    } else if (!date_layout(&scene,trace) || !date_same_trace(&date_touch.scene,&scene,trace)) {
        date_touch.cancelled=1;
    } else if (scene.selected!=date_touch.scene.selected) {
        date_trace_set(trace,DATE_TRACE_SELECTION_CHANGED,date_touch.row,scene.selected,date_touch.scene.selected);
        date_touch.cancelled=1;
    } else if (!date_same_hit(&scene,x,y,date_touch.row,trace)) {
        date_touch.cancelled=1;
    }
    if (phase==3) return 1;
    date_touch.active=0;
    if (phase!=2 || date_touch.cancelled) { DTRACE(92); return 1; }
    const int32_t row=date_touch.row;
    if (scene.selected==(uint32_t)row) {
        date_confirm(&scene,row,trace);
    } else if (scene.rows[scene.selected].enabled && gettimeofday(&date_wait.start,NULL)==0) {
        date_wait.scene=scene;
        date_wait.x=x;
        date_wait.y=y;
        date_wait.row=row;
        date_wait.active=1;
        /* Stock wraps around three rows. One native step reaches either
         * other row and never crosses a disabled intermediate row. */
        uint32_t event=(scene.selected+1u)%DATE_ROWS==(uint32_t)row?DATE_DOWN:DATE_UP;
        detail_diag[10]=event;
        ++state.select_count;
        ++detail_diag[14];
        DTRACE(93);
        date_trace_set(trace,DATE_TRACE_POST_SELECT,row,event,scene.selected);
        state.ops.push_event(scene.rows[scene.selected].owner,event,NULL);
    } else {
        date_trace_set(trace,scene.rows[scene.selected].enabled?DATE_TRACE_CLOCK:DATE_TRACE_PREVIOUS_DISABLED,
                       row,scene.selected,0);
    }
    return 1;
}

/* 4.04 PAS_MenuPopup owns six GEN_Label rows, a menu data model and one
 * viewport cursor. The view dispatches all movement and confirmation. */
typedef struct {
    void *view,*popup,*model,*parent;
    uint32_t page,mode,generation,up,down,confirm;
    int first,visible,selected,total;
} popup_list;
typedef struct {int x,y,w,h;} popup_rect;
enum popup_date_scope { POPUP_DATE_NONE, POPUP_DATE_DST, POPUP_DATE_FORMAT };
static struct {
    popup_list scene;
    int active,x,y,dragged,cancelled,row,row_height;
} popup_touch;
static struct {
    popup_list scene;
    detail_timeval start;
    int active,previous,wanted;
    enum popup_date_scope date_scope;
    unsigned int step_ticks;
} popup_wait;

enum { POPUP_WAIT_US=750000, DATE_POPUP_WAIT_US=1250000, DATE_POPUP_MAX_TICKS=64 };

enum popup_tick_reason {
    POPUP_ARMED=1, POPUP_RESET, POPUP_CLOCK_ERROR, POPUP_CLOCK_REVERSED,
    POPUP_CLOCK_SECONDS, POPUP_MODAL, POPUP_VIEW, POPUP_WIDGET, POPUP_WIDGET_TYPE,
    POPUP_CLOSED, POPUP_DUPLICATE, POPUP_CAPACITY, POPUP_HIGHLIGHT, POPUP_MODEL,
    POPUP_PARENT, POPUP_MODEL_VTABLE, POPUP_COUNT_METHOD, POPUP_TOTAL,
    POPUP_CURSOR_RANGE, POPUP_VISIBILITY, POPUP_KEYS, POPUP_SCENE_CHANGED,
    POPUP_ELAPSED, POPUP_WAITING, POPUP_OVERSHOT, POPUP_LABEL_INDEX,
    POPUP_LABEL_TYPE, POPUP_LABEL_GEOMETRY, POPUP_SYSTEM, POPUP_CAPTURE,
    POPUP_ROW_ORDER, POPUP_OVERLAP, POPUP_NO_HIT, POPUP_WRONG_HIT,
    POPUP_NEXT_STEP, POPUP_CONFIRM, POPUP_DST_TICK_LIMIT, POPUP_DST_SCOPE,
    POPUP_FORMAT_TICK_LIMIT, POPUP_FORMAT_SCOPE, POPUP_FORMAT_STEP
};

/* Updated only for deferred popup confirmation. Ordinary pointer hit tests
 * cannot replace the reason recorded by the deferred callback. */
static volatile struct {
    uint32_t contact, calls, reason, a, b;
    int32_t row, previous, wanted, selected, elapsed_us, x, y, width, height;
} popup_tick_trace;

static int popup_note(int observe,uint32_t reason,int row,uintptr_t a,uintptr_t b) {
    if (observe) {
        popup_tick_trace.row=row;
        popup_tick_trace.a=(uint32_t)a;
        popup_tick_trace.b=(uint32_t)b;
        popup_tick_trace.reason=reason;
    }
    return 0;
}

static const char *const popup_views[]={
    "16ViewAfAdjustment","19ViewAutoPlaySetting","11ViewDateSet",
    "15ViewDpofSetting","7ViewEpo","19ViewEvfAdjustment_D","17ViewEvfBrightness",
    "13ViewFtpServer","18ViewInitialSetting","21ViewMonitorBrightness",
    "23ViewSetupCustomFunction","31ViewViewOnTVForSlideShowSetting"
};

static int popup_seen;

static int popup_view_ok(void *v) {
    for (size_t i=0;i<sizeof(popup_views)/sizeof(popup_views[0]);++i)
        if (named(v,popup_views[i])) return 1;
    return 0;
}

static void popup_reset(void) {
    if (popup_wait.active) popup_note(1,POPUP_RESET,-1,0,0);
    popup_touch.active=0;
    popup_wait.active=0;
    popup_wait.date_scope=POPUP_DATE_NONE;
    popup_wait.step_ticks=0;
}

static int popup_keys(popup_list *s) {
    const uint32_t prefix=UINT32_C(0x13000000)+(s->page<<12);
    s->up=detail_transform_event(s->view,UINT32_C(0x15010072));
    s->down=detail_transform_event(s->view,UINT32_C(0x15010082));
    s->confirm=detail_transform_event(s->view,UINT32_C(0x15010062));
    detail_diag[9]=s->confirm;
    if (s->page==0x72u && s->mode==1u && named(s->view,"21ViewMonitorBrightness") &&
        s->up==prefix+3u && s->down==prefix+4u && s->confirm==prefix+0xf09u)
        s->confirm=prefix+5u; /* 120 ordinary Enter -> 0x13072005 -> action 22 */
    return s->up>prefix && s->up-prefix<4096 && s->down>prefix && s->down-prefix<4096 &&
        s->confirm>prefix && s->confirm-prefix<4096 && s->up!=s->down &&
        s->confirm!=s->up && s->confirm!=s->down;
}

static int popup_layout(popup_list *s,int observe) {
    uint32_t page=0;
    if (state.active_kind==FNQ_DIALOG || modal_blocks_base())
        return popup_note(observe,POPUP_MODAL,-1,0,0);
    void *view=detail_scan_view(&page,2);
    if (!view || page>=0x1000u || !popup_view_ok(view))
        return popup_note(observe,POPUP_VIEW,-1,(uintptr_t)view,page);
    popup_seen=1;
    detail_diag[2]=page; detail_diag[3]=(uint32_t)(uintptr_t)view; DTRACE(70);
    void *popup=view_widget(view,UINT32_C(0x758c4faf));
    if (!named(popup,"13PAS_MenuPopup")) {
        popup_note(observe,popup?POPUP_WIDGET_TYPE:POPUP_WIDGET,-1,(uintptr_t)popup,0);
        popup=NULL;
    } else {
        unsigned int open=*((unsigned char *)popup+0x630e);
        if (open!=1) {
            popup_note(observe,POPUP_CLOSED,-1,open,1);
            popup=NULL;
        }
    }
    if (named(view,"13ViewFtpServer")) {
        void *second=view_widget(view,UINT32_C(0xc38dca23));
        if (named(second,"13PAS_MenuPopup") && *((unsigned char *)second+0x630e)==1) {
            if (popup) return popup_note(observe,POPUP_DUPLICATE,-1,(uintptr_t)popup,(uintptr_t)second);
            popup=second;
        }
    }
    if (!popup) return 0;
    DTRACE(71);
    const unsigned char *w=popup;
    int capacity=w[0x6300],first=w[0x630c],hlt=w[0x630d];
    detail_diag[4]=(uint32_t)capacity;detail_diag[5]=(uint32_t)first;detail_diag[6]=(uint32_t)hlt;
    if (capacity<2 || capacity>6)
        return popup_note(observe,POPUP_CAPACITY,-1,(uint32_t)capacity,0);
    if (hlt>=capacity)
        return popup_note(observe,POPUP_HIGHLIGHT,hlt,(uint32_t)capacity,0);
    void *model=detail_field(popup,0x6314),*parent=detail_field(popup,0x6310);
    if (!model) return popup_note(observe,POPUP_MODEL,-1,0,0);
    if (!parent) return popup_note(observe,POPUP_PARENT,-1,0,0);
    if (!detail_field(model,0)) return popup_note(observe,POPUP_MODEL_VTABLE,-1,(uintptr_t)model,0);
    typedef int (*row_count_fn)(void *,void *);
    row_count_fn size=(row_count_fn)detail_field(detail_field(model,0),0x20);
    if (!size) return popup_note(observe,POPUP_COUNT_METHOD,-1,(uintptr_t)model,0);
    int total=size(model,parent);detail_diag[8]=(uint32_t)total;DTRACE(72);
    if (total<2 || total>255) return popup_note(observe,POPUP_TOTAL,-1,(uint32_t)total,0);
    if (first+hlt>=total)
        return popup_note(observe,POPUP_CURSOR_RANGE,first+hlt,(uint32_t)total,0);
    int visible=total-first;
    if (visible>capacity) visible=capacity;
    if (visible<2 || hlt>=visible)
        return popup_note(observe,POPUP_VISIBILITY,hlt,(uint32_t)visible,(uint32_t)first);
    *s=(popup_list){.view=view,.popup=popup,.model=model,.parent=parent,.page=page,
        .mode=read_u32(view,4),.generation=state.generation,.first=first,.visible=visible,
        .selected=first+hlt,.total=total};
    DTRACE(73);
    if (!popup_keys(s)) return popup_note(observe,POPUP_KEYS,-1,s->confirm,s->page);
    return 1;
}

static int popup_same(const popup_list *a,const popup_list *b) {
    return a->view==b->view && a->popup==b->popup && a->model==b->model &&
        a->parent==b->parent && a->page==b->page && a->mode==b->mode &&
        a->generation==b->generation && a->total==b->total &&
        a->up==b->up && a->down==b->down && a->confirm==b->confirm;
}

static enum popup_date_scope popup_date_scope(const popup_list *s) {
    if (s->page!=UINT32_C(0x23) || s->mode!=2 || !named(s->view,"11ViewDateSet") ||
        s->up!=UINT32_C(0x13023001) || s->down!=UINT32_C(0x13023002) ||
        s->confirm!=UINT32_C(0x13023f09)) return POPUP_DATE_NONE;
    const uint32_t base_row=read_u32(s->view,0x16c);
    if (base_row==0 && s->total==2) return POPUP_DATE_DST;
    if (base_row==2 && s->total==4 && s->first==0 && s->visible==4) return POPUP_DATE_FORMAT;
    return POPUP_DATE_NONE;
}

static uint32_t popup_scene_diff(const popup_list *a,const popup_list *b) {
#define FIELD(field,bit) ((uint32_t)(a->field!=b->field)<<(bit))
    return FIELD(view,0) | FIELD(popup,1) | FIELD(model,2) | FIELD(parent,3) |
        FIELD(page,4) | FIELD(mode,5) | FIELD(generation,6) | FIELD(total,7) |
        FIELD(up,8) | FIELD(down,9) | FIELD(confirm,10);
#undef FIELD
}

static void *popup_label(const popup_list *s,int i,popup_rect *r,int observe) {
    if (i<0 || i>=s->visible) {
        popup_note(observe,POPUP_LABEL_INDEX,i,(uint32_t)s->visible,(uint32_t)s->first);
        return NULL;
    }
    void *row=(unsigned char *)s->popup+0x1050+(unsigned)i*0x370;
    if (!named(row,"9GEN_Label")) {
        popup_note(observe,POPUP_LABEL_TYPE,i,(uintptr_t)row,0);
        return NULL;
    }
    *r=(popup_rect){detail_pixel(row,0x90,640),detail_pixel(row,0x94,480),
        detail_pixel(row,0x98,640),detail_pixel(row,0x9c,480)};
    if (r->x>=0 && r->y>=0 && r->w>0 && r->h>0) return row;
    popup_note(observe,POPUP_LABEL_GEOMETRY,i,0,0);
    if (observe) {
        popup_tick_trace.x=r->x;popup_tick_trace.y=r->y;
        popup_tick_trace.width=r->w;popup_tick_trace.height=r->h;
    }
    return NULL;
}

static int popup_capture_ok(const popup_list *s,unsigned char slots,int observe) {
    void *system=state.ops.widget_system();
    DTRACE(74);
    if (!system) return popup_note(observe,POPUP_SYSTEM,-1,0,0);
    for (unsigned char slot=0;slot<slots;++slot) {
        void *capture=state.ops.get_capture(system,slot);
        if (capture && !detail_contains(s->popup,capture)) {
            DTRACE(75);
            return popup_note(observe,POPUP_CAPTURE,slot,(uintptr_t)capture,(uintptr_t)s->popup);
        }
    }
    return 1;
}

static int popup_hit(const popup_list *s,int x,int y,int *height,int observe) {
    unsigned char slots=popup_date_scope(s)==POPUP_DATE_FORMAT?4:1;
    if (!popup_capture_ok(s,slots,observe)) return -1;
    int result=-1;popup_rect previous={0};

    for (int i=0;i<s->visible;++i) {
        popup_rect r;
        void *row=popup_label(s,i,&r,observe);
        if (!row) {DTRACE(76);return -1;}
        if (i && (r.y<=previous.y || r.x>=previous.x+previous.w || previous.x>=r.x+r.w)) {
            DTRACE(76);popup_note(observe,POPUP_ROW_ORDER,i,(uint32_t)r.y,(uint32_t)previous.y);return -1;
        }
        previous=r;
        /* A GEN_Label's optional mouse hit callback can decline input even
         * when the stock menu is drawing that label. Its validated world
         * rectangle is the native content area for this visible row. */
        if (x<r.x || x>=r.x+r.w || y<r.y || y>=r.y+r.h) continue;
        if (result>=0) {DTRACE(77);popup_note(observe,POPUP_OVERLAP,i,(uint32_t)result,0);return -1;}
        result=s->first+i;*height=r.h;
    }
    if (result<0) {
        DTRACE(78);
        popup_note(observe,POPUP_NO_HIT,-1,(uint32_t)x,(uint32_t)y);
    }
    return result;
}

static void popup_post(const popup_list *s,int direction) {
    uint32_t event=direction>0?s->down:direction<0?s->up:s->confirm;
    detail_diag[10]=event;
    if (direction) { ++state.select_count; ++detail_diag[14]; DTRACE(82); }
    else { ++state.confirm_count; ++detail_diag[15]; DTRACE(83); }
    state.ops.push_event(s->popup,event,NULL);
    if (!direction) ++state.confirm_ok;
}

static void popup_tick(void) {
    if (!popup_wait.active) return;
    detail_timeval now;
    popup_list s;
    ++popup_tick_trace.calls;
    popup_tick_trace.previous=popup_wait.previous;
    const enum popup_date_scope scope=popup_wait.date_scope;
    const int format=scope==POPUP_DATE_FORMAT;
    if (scope!=POPUP_DATE_NONE && ++popup_wait.step_ticks>DATE_POPUP_MAX_TICKS) {
        popup_note(1,format?POPUP_FORMAT_TICK_LIMIT:POPUP_DST_TICK_LIMIT,-1,
                   popup_wait.step_ticks,DATE_POPUP_MAX_TICKS);
        popup_wait.active=0;return;
    }
    const long max_elapsed=scope!=POPUP_DATE_NONE?DATE_POPUP_WAIT_US:POPUP_WAIT_US;
    const long max_seconds=scope!=POPUP_DATE_NONE?2:1;
    if (gettimeofday(&now,NULL)!=0) {
        popup_note(1,POPUP_CLOCK_ERROR,-1,0,0);
        popup_wait.active=0;return;
    }
    if (now.sec<popup_wait.start.sec) {
        popup_note(1,POPUP_CLOCK_REVERSED,-1,(uint32_t)now.sec,(uint32_t)popup_wait.start.sec);
        popup_wait.active=0;return;
    }
    if (now.sec-popup_wait.start.sec>max_seconds) {
        popup_note(1,POPUP_CLOCK_SECONDS,-1,(uint32_t)now.sec,(uint32_t)popup_wait.start.sec);
        popup_wait.active=0;return;
    }
    if (!popup_layout(&s,1)) {
        popup_wait.active=0;return;
    }
    popup_tick_trace.selected=s.selected;
    if (!popup_same(&popup_wait.scene,&s)) {
        popup_note(1,POPUP_SCENE_CHANGED,-1,popup_scene_diff(&popup_wait.scene,&s),0);
        popup_wait.active=0;return;
    }
    if (scope!=POPUP_DATE_NONE && popup_date_scope(&s)!=scope) {
        popup_note(1,format?POPUP_FORMAT_SCOPE:POPUP_DST_SCOPE,-1,s.page,s.mode);
        popup_wait.active=0;return;
    }
    long elapsed=(now.sec-popup_wait.start.sec)*1000000L+now.usec-popup_wait.start.usec;
    popup_tick_trace.elapsed_us=(int32_t)elapsed;
    if (elapsed<0 || elapsed>max_elapsed) {
        popup_note(1,POPUP_ELAPSED,-1,(uint32_t)elapsed,(uint32_t)max_elapsed);
        popup_wait.active=0;return;
    }
    int old=popup_wait.previous,wanted=popup_wait.wanted;
    if (format && !popup_capture_ok(&s,4,1)) {popup_wait.active=0;return;}
    if (s.selected==old) {popup_note(1,POPUP_WAITING,old,0,0);return;}
    if ((old<wanted && (s.selected<old || s.selected>wanted)) ||
        (old>wanted && (s.selected>old || s.selected<wanted))) {
        popup_note(1,POPUP_OVERSHOT,s.selected,(uint32_t)old,(uint32_t)wanted);
        popup_wait.active=0;return;
    }
    if (format && s.selected!=old+(wanted>old?1:-1)) {
        popup_note(1,POPUP_FORMAT_STEP,s.selected,(uint32_t)old,(uint32_t)wanted);
        popup_wait.active=0;return;
    }
    if (s.selected==wanted) {
        popup_rect r;
        void *row=popup_label(&s,s.selected-s.first,&r,1);
        int height=0;
        popup_wait.active=0;
        if (row) {
            int hit=popup_hit(&s,r.x+r.w/2,r.y+r.h/2,&height,1);
            if (hit==wanted) {
                popup_note(1,POPUP_CONFIRM,wanted,s.confirm,0);
                popup_post(&s,0);
            } else if (hit>=0) {
                popup_note(1,POPUP_WRONG_HIT,hit,(uint32_t)wanted,0);
            }
        }
        return;
    }
    popup_note(1,POPUP_NEXT_STEP,s.selected,(uint32_t)wanted,0);
    if (format) {
        /* Four choices permit at most three verified moves. Extend only
         * after the expected adjacent readback, never while a step stalls. */
        popup_wait.start=now;
        popup_wait.step_ticks=0;
    }
    popup_wait.previous=s.selected;popup_post(&s,wanted>s.selected?1:-1);
}

static int popup_pointer(uint32_t phase,int x,int y) {
    popup_seen=0;
    const int32_t owner=detail_owner();
    if (owner<=0 || owner!=native_tid()) return 0;
    if (phase==4) {int owned=popup_touch.active;popup_reset();return owned;}
    if (phase!=1 && !popup_touch.active) return 0;
    if (phase==1) {popup_reset();detail_diag[0]=phase;}
    popup_list s;
    int available=popup_layout(&s,0);
    if (phase==1) {
        if (!available) return 0;
        int height=0,row=popup_hit(&s,x,y,&height,0);
        if (row<0) return 0;
        detail_diag[0]=phase;detail_diag[2]=s.page;detail_diag[3]=(uint32_t)(uintptr_t)s.view;
        detail_diag[4]=(uint32_t)s.selected;detail_diag[5]=(uint32_t)row;
        detail_diag[6]=(uint32_t)s.visible;detail_diag[7]=s.mode;detail_diag[8]=(uint32_t)s.total;
        DTRACE(80);
        popup_touch.scene=s;popup_touch.x=x;popup_touch.y=y;
        popup_touch.row=row;popup_touch.row_height=height;popup_touch.active=1;
        popup_touch.cancelled=0;popup_touch.dragged=0;
        return 1;
    }
    detail_diag[0]=phase; DTRACE(81);
    int dx=x-popup_touch.x,dy=y-popup_touch.y;
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if (!available || !popup_same(&s,&popup_touch.scene) || s.selected!=popup_touch.scene.selected ||
        x<0 || x>=640 || y<0 || y>=480 || (ax>24 && ax>=ay)) popup_touch.cancelled=1;
    if (ax>24 || ay>24) popup_touch.dragged=1;
    if (phase==3) return 1;
    popup_touch.active=0;
    if (phase!=2 || popup_touch.cancelled) return 1;
    int height=0;
    if (popup_hit(&s,popup_touch.x,popup_touch.y,&height,0)!=popup_touch.row) return 1;
    if (popup_touch.dragged) {
        if (ay>=2*ax && 4*ay>=3*popup_touch.row_height) popup_post(&s,dy<0?1:-1);
    } else if (popup_hit(&s,x,y,&height,0)==popup_touch.row) {
        int wanted=popup_touch.row;
        if (wanted==s.selected) popup_post(&s,0);
        else if (gettimeofday(&popup_wait.start,NULL)==0) {
            popup_wait.previous=s.selected;popup_wait.wanted=wanted;
            popup_wait.scene=s;popup_wait.active=1;
            popup_wait.date_scope=popup_date_scope(&s);
            popup_wait.step_ticks=0;
            uint32_t contact=popup_tick_trace.contact+1;
            popup_tick_trace.contact=contact;
            popup_tick_trace.calls=0;
            popup_tick_trace.previous=s.selected;popup_tick_trace.wanted=wanted;
            popup_tick_trace.selected=s.selected;popup_tick_trace.elapsed_us=0;
            popup_tick_trace.x=0;popup_tick_trace.y=0;
            popup_tick_trace.width=0;popup_tick_trace.height=0;
            popup_note(1,POPUP_ARMED,wanted,0,0);
            popup_post(&s,wanted>s.selected?1:-1);
        } else {
            popup_note(1,POPUP_CLOCK_ERROR,wanted,0,0);
        }
    }
    return 1;
}

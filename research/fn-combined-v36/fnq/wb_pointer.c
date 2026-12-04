/* White balance: original registered controls, one native event per contact. */
enum { WB_PAGE=0xd3, WB_TAP_SLOP=12, WB_SWIPE=24 };
enum wb_control { WB_ENTRY, WB_CCT, WB_FILTER, WB_GRID, WB_LEFT, WB_RIGHT,
                  WB_UP, WB_DOWN, WB_CONTROL_COUNT, WB_NO_HIT };
typedef struct { uint32_t id; int x,y,w,h; const char *name; unsigned char mode; } wb_rect;
static const wb_rect wb_rects[WB_CONTROL_COUNT]={
    {0x807c1da9u,118,195,21,38,"8PAS_Icon",2},
    {0xc8c64714u,188,350,170,76,"17PAS_BtnComboLabel",0},
    {0x1b4ad21cu,358,370,21,38,"8PAS_Icon",2},
    {0xd2edab45u,451,237,169,169,"11PAS_WbShift",2},
    {0x48901923u,430,302,21,38,"8PAS_Icon",2},
    {0x1b4ad21cu,619,302,21,38,"8PAS_Icon",2},
    {0xeb378dbeu,519,219,34,18,"8PAS_Icon",2},
    {0x03412fedu,519,406,34,18,"8PAS_Icon",2}
};
typedef struct {
    void *view,*system,*layer,*model,*util,*control[WB_CONTROL_COUNT];
    void *belt,*selected;
    uint32_t generation,mode,flags,axes,cct_index,cct_count;
    int selected_value;
    uintptr_t base;
} wb_scene;
static struct {wb_scene scene; int active,cancelled,dragged,x,y; enum wb_control origin;} wb_touch;
static volatile struct {uint32_t serial,stage,mode,control,widget,layer,hit,x,y;} wb_probe;
static void wb_reset(void) {wb_touch.active=0;}
static uint32_t wb_float(float value) {union {float f;uint32_t u;} v={.f=value};return v.u;}
static int wb_bounds(void *w,int x,int y,int width,int height) {
    return read_u32(w,0x90)==wb_float((float)x) && read_u32(w,0x94)==wb_float((float)y) &&
        read_u32(w,0x98)==wb_float((float)width) && read_u32(w,0x9c)==wb_float((float)height);
}
static int wb_registered(void *w,void *layer,const char *name,unsigned char mode) {
    return named(w,name) && detail_field(w,0x1c)==w && read_u32(w,0x14c)==WB_PAGE &&
        read_u8(w,0x21)==mode && state.ops.widget_parent(w)==layer;
}
static int wb_layout(wb_scene *s) {
    uint32_t page=0;
    void *menu=NULL;
    if (popup_seen || modal_blocks_base() || state.active_kind==FNQ_DIALOG) return 0;
    void *view=detail_scan_view_with_menu(&page,1,&menu);
    if (menu || page!=WB_PAGE || !named(view,"16ViewWhiteBalance") || read_u32(view,0x18)!=page) return 0;
    uint32_t mode=read_u32(view,4);
    if (mode<1 || mode>3) return 0;
    void *vt=detail_field(view,0);
    uintptr_t base=(uintptr_t)vt-UINT32_C(0x7e188);
    static const uint32_t transforms[]={0,0x2eb5d,0x2ec5d,0x2e9cd};
    if ((uintptr_t)detail_field(vt,0xec)!=base+UINT32_C(0x315e9) ||
        (uintptr_t)detail_field(vt,0xf8)!=base+UINT32_C(0x34add) ||
        (uintptr_t)detail_field(view,0x20)!=base+transforms[mode]) return 0;
    void *system=state.ops.widget_system();
    if (!system) return 0;
    for (unsigned char i=0;i<4;++i) if (state.ops.get_capture(system,i)) return 0;
    void *model=detail_field(view,0x1a0),*util=detail_field(view,0x1a4);
    if (!named(model,"15CmnViewMenuData") || !util || detail_field(util,0)!=model) return 0;
    static const uint32_t layers[]={0,0x90e28155u,0x3ab065b7u,0xa7f353c1u};
    /* The layer key belongs to ViewBase's layer traversal, not its widget
     * mapper. Original Layer::getWidget(0x984516c0) returns layer+0x64. */
    if (read_u32(view,0x80)!=layers[mode]) return 0;
    for (unsigned i=1;i<6;++i)
        if (read_u32(view,0x80+4*i)!=UINT32_C(0x35cc4d2e)) return 0;
    void *layer=view_widget(view,UINT32_C(0x984516c0));
    if (!named(layer,"N2ux6wgtsys10WidgetNodeE") || detail_field(layer,0x1c)!=layer ||
        read_u8(layer,0x20)!=0x0a || read_u8(layer,0x21)!=0 || !wb_bounds(layer,0,0,640,480)) return 0;
    uint32_t flags=read_u32(view,0x1c0);
    if ((mode==1 && flags!=0) || (mode==2 && flags!=0x00000101u) ||
        (mode==3 && flags!=0x00010000u && flags!=0x00010100u)) return 0;
    static const uint32_t keys[]={0x15010072u,0x15010082u,0x150100a2u,0x15010092u};
    static const uint32_t local[]={1,2,4,5};
    for (unsigned i=0;i<4;++i)
        if (detail_transform_event(view,keys[i])!=UINT32_C(0x130d3000)+local[i]) return 0;
    *s=(wb_scene){.view=view,.system=system,.layer=layer,.model=model,.util=util,
        .generation=state.generation,.mode=mode,.flags=flags,.axes=read_u32(view,0x1c8),.base=base};
    unsigned first=mode==1?WB_ENTRY:mode==2?WB_CCT:WB_GRID;
    unsigned stop=mode==1?WB_CCT:mode==2?WB_GRID:WB_CONTROL_COUNT;
    for (unsigned i=first;i<stop;++i) {
        const wb_rect *r=&wb_rects[i];
        void *w=view_widget(view,r->id);
        if (!wb_registered(w,layer,r->name,r->mode) || state.ops.get_display(w)!=1 ||
            !wb_bounds(w,r->x,r->y,r->w,r->h)) return 0;
        if (r->mode==2 && read_u8(w,0x20)!=8) return 0;
        s->control[i]=w;
    }
    if (mode==1) {
        detail_hit layout,current;
        detail_key key;
        if (!detail_layout(view,WB_PAGE,&layout) || !detail_current_row(&layout,&current) ||
            !detail_key_for(&current,1,&key) || !detail_selected_visible(&current)) return 0;
        s->belt=layout.belt;s->selected=key.node;s->selected_value=key.value;
    } else if (mode==2) {
        void *w=s->control[WB_CCT];
        s->cct_index=read_u32(w,0x1bc);s->cct_count=read_u32(w,0x1c4);
        if (read_u8(w,0x1c0)!=1 || s->cct_count!=75 || s->cct_index>=75) return 0;
    } else {
        void *inactive=view_widget(view,UINT32_C(0xd2edab44));
        if (!wb_registered(inactive,layer,"11PAS_WbShift",3) ||
            state.ops.get_display(inactive)!=0 || !wb_bounds(inactive,0,0,0,0)) return 0;
    }
    return 1;
}
static int wb_same(const wb_scene *a,const wb_scene *b) {
    if (a->view!=b->view || a->system!=b->system || a->layer!=b->layer ||
        a->model!=b->model || a->util!=b->util || a->belt!=b->belt || a->selected!=b->selected ||
        a->selected_value!=b->selected_value || a->generation!=b->generation || a->mode!=b->mode ||
        a->flags!=b->flags || a->axes!=b->axes || a->cct_index!=b->cct_index ||
        a->cct_count!=b->cct_count || a->base!=b->base) return 0;
    for (unsigned i=0;i<WB_CONTROL_COUNT;++i) if (a->control[i]!=b->control[i]) return 0;
    return 1;
}
static int wb_inside(const wb_rect *r,int x,int y) {return x>=r->x && x<r->x+r->w && y>=r->y && y<r->y+r->h;}
static enum wb_control wb_hit(const wb_scene *s,int x,int y,int observe) {
    for (unsigned i=0;i<WB_CONTROL_COUNT;++i) {
        void *w=s->control[i];
        if (!w || !wb_inside(&wb_rects[i],x,y)) continue;
        point p={(float)x,(float)y};
        if (observe) {++wb_probe.serial;wb_probe.stage=1;wb_probe.mode=s->mode;wb_probe.control=i;
            wb_probe.widget=(uint32_t)(uintptr_t)w;wb_probe.layer=(uint32_t)(uintptr_t)s->layer;
            wb_probe.hit=0;wb_probe.x=(uint32_t)x;wb_probe.y=(uint32_t)y;}
        if (!widget_hit(w,&p)) return WB_NO_HIT;
        void *hit=state.ops.find_hit(s->system,p.x,p.y,0);
        /* The exact mode-2 tree is skipped by the original global mouse walk.
         * Its registered mode-0 parent has verified no-self-hit flags 0xA. */
        int allowed=wb_rects[i].mode==2?hit==NULL:hit==s->layer || detail_contains(w,hit);
        if (observe) {wb_probe.hit=(uint32_t)(uintptr_t)hit;wb_probe.stage=allowed?3u:2u;}
        return allowed?(enum wb_control)i:WB_NO_HIT;
    }
    return WB_NO_HIT;
}
static void wb_dispatch(const wb_scene *s,enum wb_control end,int dx,int dy) {
    enum wb_control origin=wb_touch.origin;
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    uint32_t local=0;
    if (!wb_touch.dragged && end==origin) {
        if (origin==WB_ENTRY || origin==WB_FILTER || origin==WB_RIGHT) local=5;
        else if (origin==WB_LEFT) local=4;
        else if (origin==WB_UP) local=1;
        else if (origin==WB_DOWN) local=2;
    } else if (end==origin && (origin==WB_GRID || origin==WB_CCT)) {
        if (ay>WB_SWIPE && ay>=2*ax) local=dy<0?1u:2u;
        else if (origin==WB_GRID && ax>WB_SWIPE && ax>=2*ay) local=dx<0?4u:5u;
    }
    if (!local) return;
    ++state.select_count;++detail_diag[14];detail_diag[10]=UINT32_C(0x130d3000)+local;
    state.ops.push_event(s->control[origin],UINT32_C(0x130d3000)+local,NULL);
}
static int wb_pointer(uint32_t phase,int32_t x,int32_t y) {
    int32_t tid=native_tid();
    if (tid<=0 || tid!=detail_owner()) return 0;
    if (phase<1 || phase>3) {int owned=wb_touch.active;wb_reset();return owned;}
    if (phase!=1 && !wb_touch.active) return 0;
    if (phase==1) wb_reset();
    wb_scene current;
    int available=x>=0 && x<640 && y>=0 && y<480 && wb_layout(&current);
    enum wb_control end=available?wb_hit(&current,x,y,phase==1):WB_NO_HIT;
    if (phase==1) {
        if (end==WB_NO_HIT) return 0;
        detail_reset();wb_touch.scene=current;wb_touch.active=1;wb_touch.cancelled=wb_touch.dragged=0;
        wb_touch.x=x;wb_touch.y=y;wb_touch.origin=end;
        detail_diag[0]=phase;detail_diag[1]=160;detail_diag[2]=WB_PAGE;
        detail_diag[3]=(uint32_t)(uintptr_t)current.view;detail_diag[4]=(uint32_t)end;detail_diag[10]=0;
        return 1;
    }
    if (end==WB_NO_HIT || !wb_same(&wb_touch.scene,&current) ||
        wb_hit(&current,wb_touch.x,wb_touch.y,0)!=wb_touch.origin) wb_touch.cancelled=1;
    if (phase==2) wb_reset();
    detail_diag[0]=phase;detail_diag[1]=wb_touch.cancelled?162u:161u;
    if (wb_touch.cancelled) return 1;
    int dx=x-wb_touch.x,dy=y-wb_touch.y;
    if (dx>WB_TAP_SLOP || dx<-WB_TAP_SLOP || dy>WB_TAP_SLOP || dy<-WB_TAP_SLOP) wb_touch.dragged=1;
    if (phase==2) wb_dispatch(&current,end,dx,dy);
    return 1;
}

/* Original ILCE-7M3 4.04 ISO AUTO limits and the selected AUTO entry arrow. */
#define ISO_LIMIT_PAGE UINT32_C(0x67)
#define ISO_LIMIT_LAYER UINT32_C(0x984516c0)

enum iso_limit_control {
    ISO_LIMIT_LOWER, ISO_LIMIT_UPPER, ISO_LIMIT_ENTRY, ISO_LIMIT_NO_HIT
};
enum { ISO_LIMIT_TAP_SLOP = 12, ISO_LIMIT_SWIPE = 24 };
enum { ISO_ACTION_DOWN=4, ISO_ACTION_UP=5, ISO_ACTION_LEFT=9,
       ISO_ACTION_PRESS=21, ISO_ACTION_RIGHT=22 };

enum iso_arrow_probe_stage {
    ISO_ARROW_LAYOUT=1, ISO_ARROW_GEOMETRY_REFUSED, ISO_ARROW_HIT_REFUSED, ISO_ARROW_HIT_ALLOWED
};
static volatile struct {
    uint32_t serial, stage, view, layer, arrow, hit, hit_vptr, x, y;
} iso_limit_arrow_probe;

typedef void (*iso_limit_action)(void *,uint32_t);

typedef struct {
    uint32_t id;
    int x, y, width, height;
} iso_limit_rect;

static const iso_limit_rect iso_limit_rects[]={
    {UINT32_C(0x6b6dbbaf),137,350,244,76},
    {UINT32_C(0x0e15304a),381,350,244,76},
    {UINT32_C(0x807a1da9),118,195,21,38}
};

typedef struct {
    void *view, *system, *layer, *belt, *util, *root, *provider, *auto_node;
    void *controls[3];
    uintptr_t view_base;
    uint32_t generation, focus, horizontal_state, index[2], count[2];
    iso_limit_action action;
} iso_limit_scene;

static struct {
    iso_limit_scene scene;
    enum iso_limit_control origin;
    int32_t x, y;
    int active, cancelled, dragged;
} iso_limit_touch;

static void iso_limit_reset(void) {
    iso_limit_touch.active=0;
}

static uint32_t iso_limit_float_bits(float value) {
    union { float f; uint32_t u; } bits={.f=value};
    return bits.u;
}

static int iso_limit_bounds(void *widget,int x,int y,int width,int height) {
    return read_u32(widget,0x90)==iso_limit_float_bits((float)x) &&
        read_u32(widget,0x94)==iso_limit_float_bits((float)y) &&
        read_u32(widget,0x98)==iso_limit_float_bits((float)width) &&
        read_u32(widget,0x9c)==iso_limit_float_bits((float)height);
}

static int iso_limit_registered(void *widget,void *layer,const char *name,
                                unsigned char mode) {
    return named(widget,name) && detail_field(widget,0x1c)==widget &&
        read_u32(widget,0x14c)==ISO_LIMIT_PAGE && read_u8(widget,0x21)==mode &&
        state.ops.widget_parent(widget)==layer;
}

static int iso_limit_read_controls(iso_limit_scene *s) {
    void *lower=view_widget(s->view,iso_limit_rects[ISO_LIMIT_LOWER].id);
    void *upper=view_widget(s->view,iso_limit_rects[ISO_LIMIT_UPPER].id);
    if (lower==upper) return 0;
    s->controls[ISO_LIMIT_LOWER]=lower;
    s->controls[ISO_LIMIT_UPPER]=upper;
    for (unsigned i=0;i<2;++i) {
        void *w=s->controls[i];
        const iso_limit_rect *rect=&iso_limit_rects[i];
        if (!iso_limit_registered(w,s->layer,"17PAS_BtnComboLabel",0) ||
            state.ops.get_display(w)!=1 ||
            !iso_limit_bounds(w,rect->x,rect->y,rect->width,rect->height) ||
            read_u8(w,0x1c0)!=(s->focus==i+1u)) return 0;
        s->index[i]=read_u32(w,0x1bc);
        s->count[i]=read_u32(w,0x1c4);
        if (s->index[i]>=s->count[i] || s->count[i]>256u) return 0;
    }
    /* The other mode's combos occupy the same UXC positions. Their actual
     * layout and display state must leave these two registered controls clear. */
    static const uint32_t inactive[]={
        UINT32_C(0xc8c64714),UINT32_C(0xb0bca4e5),UINT32_C(0x3e2874a8)
    };
    for (unsigned i=0;i<sizeof inactive/sizeof *inactive;++i) {
        void *w=view_widget(s->view,inactive[i]);
        if (!iso_limit_registered(w,s->layer,"17PAS_BtnComboLabel",3) ||
            state.ops.get_display(w)!=0 || !iso_limit_bounds(w,0,0,0,0)) return 0;
    }
    return 1;
}

static int iso_limit_read_entry(iso_limit_scene *s) {
    detail_hit layout,current;
    detail_key key;
    const iso_limit_rect *entry=&iso_limit_rects[ISO_LIMIT_ENTRY];
    void *arrow=view_widget(s->view,entry->id);
    if (!iso_limit_registered(arrow,s->layer,"8PAS_Icon",2) ||
        state.ops.get_display(arrow)!=1 || read_u8(arrow,0x20)!=0x08 ||
        detail_field(s->layer,0x1c)!=s->layer ||
        read_u8(s->layer,0x20)!=0x0a || read_u8(s->layer,0x21)!=0 ||
        !iso_limit_bounds(arrow,entry->x,entry->y,entry->width,entry->height) ||
        !detail_layout(s->view,ISO_LIMIT_PAGE,&layout) || layout.belt!=s->belt ||
        !detail_current_row(&layout,&current) || current.logical!=0 ||
        !detail_key_for(&current,1,&key) || key.value!=125 ||
        !detail_selected_visible(&current)) return 0;
    s->controls[ISO_LIMIT_ENTRY]=arrow;
    s->auto_node=key.node;
    return 1;
}

static int iso_limit_layout(iso_limit_scene *s,int observe_arrow) {
    uint32_t page=0;
    void *menu=NULL;
    if (popup_seen || modal_blocks_base() || state.active_kind==FNQ_DIALOG) return 0;
    void *view=detail_scan_view_with_menu(&page,1,&menu);
    if (menu || page!=ISO_LIMIT_PAGE || !named(view,"18ViewIsoSensitivity") ||
        read_u32(view,4)!=1 || read_u32(view,0x18)!=page) return 0;
    const uint32_t focus=read_u32(view,0x18c);
    if (observe_arrow && focus==0) {
        const uint32_t serial=iso_limit_arrow_probe.serial+1u;
        iso_limit_arrow_probe.serial=serial;
        iso_limit_arrow_probe.stage=ISO_ARROW_LAYOUT;
        iso_limit_arrow_probe.view=(uint32_t)(uintptr_t)view;
        iso_limit_arrow_probe.layer=iso_limit_arrow_probe.arrow=iso_limit_arrow_probe.hit=0;
        iso_limit_arrow_probe.hit_vptr=iso_limit_arrow_probe.x=iso_limit_arrow_probe.y=0;
    }
    const uint32_t horizontal_state=read_u8(view,0x2a8);
    if (focus>2 || horizontal_state>1 || read_u32(view,0x2a4) ||
        read_u8(view,0x2a9) || read_u8(view,0x2b0)) return 0;
    void *system=state.ops.widget_system();
    if (!system) return 0;
    for (unsigned char slot=0;slot<4;++slot)
        if (state.ops.get_capture(system,slot)) return 0;

    void *vt=detail_field(view,0);
    const uintptr_t base=(uintptr_t)vt-UINT32_C(0x293b20);
    void *action=detail_field(vt,0xf8);
    void *provider=detail_field(view,0x2ac);
    void *util=detail_field(view,0x294);
    void *belt=view_widget(view,UINT32_C(0xdcaeb587));
    if (!action || (uintptr_t)action!=base+UINT32_C(0x1bb733) ||
        (uintptr_t)detail_field(vt,0xec)!=base+UINT32_C(0x1b826d) ||
        (uintptr_t)detail_field(view,0x20)!=base+UINT32_C(0x1b7a31) ||
        (uintptr_t)detail_field(view,0x290)!=base+UINT32_C(0x2a7608) ||
        (uintptr_t)provider!=base+UINT32_C(0x2a4e58) ||
        !named(provider,"21CmnViewProcessDataMgr") ||
        !named(util,"18CmnSettingNodeUtil") ||
        belt!=detail_field(view,0x184) || !named(belt,"22PAS_MenuSelectBeltZako")) return 0;
    void *root=detail_field(util,0xc);
    void *layer=view_widget(view,ISO_LIMIT_LAYER);
    if (!root || detail_field(belt,0x3ec)!=root ||
        !named(layer,"N2ux6wgtsys10WidgetNodeE") ||
        !iso_limit_bounds(layer,0,0,640,480) ||
        detail_transform_event(view,UINT32_C(0x15010091))!=UINT32_C(0x13067013) ||
        detail_transform_event(view,UINT32_C(0x150100a1))!=UINT32_C(0x13067013) ||
        detail_transform_event(view,UINT32_C(0x15010071))!=UINT32_C(0x13067013) ||
        detail_transform_event(view,UINT32_C(0x15010081))!=UINT32_C(0x13067013) ||
        detail_transform_event(view,UINT32_C(0x15010092))!=UINT32_C(0x13067003) ||
        detail_transform_event(view,UINT32_C(0x150100a2))!=UINT32_C(0x13067004) ||
        detail_transform_event(view,UINT32_C(0x15010072))!=UINT32_C(0x13067005) ||
        detail_transform_event(view,UINT32_C(0x15010082))!=UINT32_C(0x13067006)) return 0;

    *s=(iso_limit_scene){.view=view,.system=system,.layer=layer,.belt=belt,.util=util,.root=root,
        .provider=provider,.view_base=base,.generation=state.generation,.focus=focus,
        .horizontal_state=horizontal_state,.action=(iso_limit_action)action};
    return iso_limit_read_controls(s) && (focus || iso_limit_read_entry(s));
}

static int iso_limit_same_layout(const iso_limit_scene *a,const iso_limit_scene *b) {
    if (a->view!=b->view || a->system!=b->system || a->layer!=b->layer ||
        a->belt!=b->belt || a->util!=b->util || a->root!=b->root ||
        a->provider!=b->provider || a->auto_node!=b->auto_node || a->view_base!=b->view_base ||
        a->generation!=b->generation || a->focus!=b->focus || a->action!=b->action) return 0;
    for (unsigned i=0;i<3;++i)
        if (a->controls[i]!=b->controls[i]) return 0;
    for (unsigned i=0;i<2;++i)
        if (a->index[i]!=b->index[i] || a->count[i]!=b->count[i]) return 0;
    return 1;
}

static int iso_limit_rect_contains(const iso_limit_rect *rect,int32_t x,int32_t y) {
    return x>=rect->x && x<rect->x+rect->width && y>=rect->y && y<rect->y+rect->height;
}

static enum iso_limit_control iso_limit_hit(const iso_limit_scene *s,int32_t x,int32_t y,int observe_arrow) {
    const unsigned first=s->focus?ISO_LIMIT_LOWER:ISO_LIMIT_ENTRY;
    const unsigned stop=s->focus?ISO_LIMIT_ENTRY:ISO_LIMIT_NO_HIT;
    for (unsigned i=first;i<stop;++i) {
        const iso_limit_rect *rect=&iso_limit_rects[i];
        if (!iso_limit_rect_contains(rect,x,y)) continue;
        const point position={(float)x,(float)y};
        void *target=s->controls[i];
        const int observe=observe_arrow && i==ISO_LIMIT_ENTRY;
        if (observe) {
            iso_limit_arrow_probe.stage=ISO_ARROW_GEOMETRY_REFUSED;
            iso_limit_arrow_probe.layer=(uint32_t)(uintptr_t)s->layer;
            iso_limit_arrow_probe.arrow=(uint32_t)(uintptr_t)target;
            iso_limit_arrow_probe.x=(uint32_t)x;
            iso_limit_arrow_probe.y=(uint32_t)y;
        }
        if (!widget_hit(target,&position)) return ISO_LIMIT_NO_HIT;
        void *hit=state.ops.find_hit(s->system,position.x,position.y,0);
        /* The primary ISO AUTO arrow is a stock mode-2 icon. The verified
         * layer does not self-hit, and the original global walk skips that icon. */
        const int allowed=i==ISO_LIMIT_ENTRY?hit==NULL:
            hit==s->layer || detail_contains(target,hit);
        if (observe) {
            iso_limit_arrow_probe.stage=allowed?ISO_ARROW_HIT_ALLOWED:ISO_ARROW_HIT_REFUSED;
            iso_limit_arrow_probe.hit=(uint32_t)(uintptr_t)hit;
            iso_limit_arrow_probe.hit_vptr=hit?(uint32_t)(uintptr_t)detail_field(hit,0):0;
        }
        if (allowed) return (enum iso_limit_control)i;
    }
    return ISO_LIMIT_NO_HIT;
}

static void iso_limit_dispatch(const iso_limit_scene *s,enum iso_limit_control end,int dx,int dy) {
    const int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    const enum iso_limit_control origin=iso_limit_touch.origin;
    uint32_t action=0;
    if (!iso_limit_touch.dragged) {
        if (end!=origin) return;
        if (origin==ISO_LIMIT_ENTRY || (s->focus==1 && end==ISO_LIMIT_UPPER)) action=ISO_ACTION_RIGHT;
        else if (s->focus==2 && end==ISO_LIMIT_LOWER) action=ISO_ACTION_LEFT;
    } else if (s->focus && ax>ISO_LIMIT_SWIPE && ax>=2*ay) {
        action=dx>0?ISO_ACTION_RIGHT:ISO_ACTION_LEFT;
    } else if (s->focus && ay>ISO_LIMIT_SWIPE && ay>=2*ax &&
               (unsigned)origin+1u==s->focus && end==origin) {
        action=dy<0?ISO_ACTION_UP:ISO_ACTION_DOWN;
    }
    if (!action) return;
    /* Stock resolves all four physical presses to selector 21, then applies
     * the directional release. The press does not move focus or change a value. */
    s->action(s->view,ISO_ACTION_PRESS);
    iso_limit_scene prepared;
    if (!iso_limit_layout(&prepared,0) || prepared.horizontal_state!=0 ||
        !iso_limit_same_layout(s,&prepared)) return;
    if ((action==ISO_ACTION_LEFT || action==ISO_ACTION_RIGHT) &&
        !iso_limit_native_horizontal_allowed(s->view,s->view_base)) return;
    ++state.select_count;
    ++detail_diag[14];
    detail_diag[10]=action;
    s->action(s->view,action);
}

static int iso_limit_pointer(uint32_t phase,int32_t x,int32_t y) {
    const int32_t tid=native_tid();
    if (tid<=0 || tid!=detail_owner()) return 0;
    if (phase<1 || phase>3) {
        const int owned=iso_limit_touch.active;
        iso_limit_reset();
        return owned;
    }
    if (phase!=1 && !iso_limit_touch.active) return 0;
    if (phase==1) iso_limit_reset();
    iso_limit_scene current;
    const int observe_arrow=phase==1 && iso_limit_rect_contains(&iso_limit_rects[ISO_LIMIT_ENTRY],x,y);
    const int available=x>=0 && x<640 && y>=0 && y<480 && iso_limit_layout(&current,observe_arrow);
    const enum iso_limit_control end=available?iso_limit_hit(&current,x,y,observe_arrow):ISO_LIMIT_NO_HIT;
    if (phase==1) {
        if (end==ISO_LIMIT_NO_HIT) return 0;
        detail_reset();
        iso_limit_touch.scene=current;
        iso_limit_touch.origin=end;
        iso_limit_touch.x=x;
        iso_limit_touch.y=y;
        iso_limit_touch.active=1;
        iso_limit_touch.cancelled=0;
        iso_limit_touch.dragged=0;
        detail_diag[0]=phase;
        detail_diag[1]=150;
        detail_diag[2]=ISO_LIMIT_PAGE;
        detail_diag[3]=(uint32_t)(uintptr_t)current.view;
        detail_diag[4]=(uint32_t)end;
        detail_diag[6]=current.focus;
        detail_diag[10]=0;
        return 1;
    }
    if (end==ISO_LIMIT_NO_HIT || !iso_limit_same_layout(&iso_limit_touch.scene,&current) ||
        iso_limit_touch.scene.horizontal_state!=current.horizontal_state ||
        iso_limit_hit(&current,iso_limit_touch.x,iso_limit_touch.y,0)!=iso_limit_touch.origin)
        iso_limit_touch.cancelled=1;
    if (phase==2) iso_limit_reset();
    detail_diag[0]=phase;
    detail_diag[1]=iso_limit_touch.cancelled?152u:151u;
    if (iso_limit_touch.cancelled) return 1;

    const int dx=x-iso_limit_touch.x,dy=y-iso_limit_touch.y;
    if (dx>ISO_LIMIT_TAP_SLOP || dx<-ISO_LIMIT_TAP_SLOP ||
        dy>ISO_LIMIT_TAP_SLOP || dy<-ISO_LIMIT_TAP_SLOP) iso_limit_touch.dragged=1;
    if (phase==2) iso_limit_dispatch(&current,end,dx,dy);
    return 1;
}

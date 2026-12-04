/* Exact original 4.04 exposure/flash scale widgets.  Horizontal swipes
 * enqueue one original adjustment event; model values and bounds stay in
 * the original controller.  Taps and vertical drags do not confirm. */
typedef struct {
    void *view, *widget, *system;
    uint32_t page, generation, decrease, increase;
    int x, y, width, height;
} scale_scene;

static struct {
    scale_scene scene;
    int active, cancelled, x, y;
} scale_touch;

static void scale_reset(void) { scale_touch.active=0; }

static int scale_layout(scale_scene *s) {
    uint32_t page=0, widget_id, decrease, increase, confirm;
    const char *view_name, *widget_name;
    if (modal_blocks_base() || state.active_kind==FNQ_DIALOG) return 0;
    void *view=detail_scan_view(&page,2);
    if (page==UINT32_C(0x3a)) {
        view_name="24ViewExposureCompensation";
        widget_name="11PAS_ValueEV";
        widget_id=UINT32_C(0xcbc7dc8d);
        decrease=1;increase=2;confirm=4;
    } else if (page==UINT32_C(0x43)) {
        view_name="14ViewFlashLevel";
        widget_name="21PAS_FlashCompensation";
        widget_id=UINT32_C(0xac04f1ab);
        decrease=4;increase=5;confirm=1;
    } else return 0;
    if (!named(view,view_name) || read_u32(view,4)!=2) return 0;
    const uint32_t prefix=UINT32_C(0x13000000)+(page<<12);
    /* Normal native key A2 decreases and 92 increases in these two exact
     * controllers; their pure stock translators and visible steps agree. */
    if (detail_transform_event(view,UINT32_C(0x150100a2))!=prefix+decrease ||
        detail_transform_event(view,UINT32_C(0x15010092))!=prefix+increase ||
        detail_transform_event(view,UINT32_C(0x15010062))!=prefix+confirm) return 0;
    void *widget=view_widget(view,widget_id);
    if (!named(widget,widget_name) || detail_field(widget,0x1c)!=widget ||
        read_u32(widget,0x14c)!=page || ((unsigned char *)widget)[0x21]!=2 ||
        state.ops.get_display(widget)!=1) return 0;
    void *system=state.ops.widget_system();
    if (!system) return 0;
    for (unsigned char mouse=0;mouse<4;++mouse)
        if (state.ops.get_capture(system,mouse)) return 0;
    *s=(scale_scene){.view=view,.widget=widget,.system=system,.page=page,
        .generation=state.generation,.decrease=prefix+decrease,.increase=prefix+increase,
        .x=detail_pixel(widget,0x90,640),.y=detail_pixel(widget,0x94,480),
        .width=detail_pixel(widget,0x98,640),.height=detail_pixel(widget,0x9c,480)};
    return s->x>=0 && s->y>=0 && s->width>0 && s->height>0 &&
        s->x+s->width<=640 && s->y+s->height<=480;
}

static int scale_same(const scale_scene *a,const scale_scene *b) {
    return a->view==b->view && a->widget==b->widget && a->system==b->system &&
        a->page==b->page && a->generation==b->generation &&
        a->decrease==b->decrease && a->increase==b->increase &&
        a->x==b->x && a->y==b->y && a->width==b->width && a->height==b->height;
}

static int scale_hit(const scale_scene *s,int x,int y) {
    if (x<s->x || x>=s->x+s->width || y<s->y || y>=s->y+s->height) return 0;
    void *other=state.ops.find_hit(s->system,(float)x,(float)y,0);
    return !other || detail_contains(s->widget,other) || detail_contains(other,s->widget);
}

static int scale_pointer(uint32_t phase,int32_t x,int32_t y) {
    const int32_t tid=native_tid();
    if (tid<=0 || tid!=detail_owner()) return 0;
    if (phase==4 || phase<1 || phase>3) {
        int owned=scale_touch.active;scale_reset();return owned;
    }
    if (phase!=1 && !scale_touch.active) return 0;
    if (x<0 || x>=640 || y<0 || y>=480) {
        if (phase==1) return 0;
        scale_touch.cancelled=1;
        if (phase==2) scale_reset();
        return 1;
    }
    scale_scene current;
    int available=scale_layout(&current);
    if (phase==1) {
        scale_reset();
        if (!available || !scale_hit(&current,x,y)) return 0;
        detail_reset();
        scale_touch.scene=current;scale_touch.active=1;scale_touch.cancelled=0;
        scale_touch.x=x;scale_touch.y=y;
        return 1;
    }
    int dx=x-scale_touch.x,dy=y-scale_touch.y;
    int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if (!available || !scale_same(&scale_touch.scene,&current) ||
        !scale_hit(&current,x,y) || (ay>24 && ay>=ax)) scale_touch.cancelled=1;
    if (phase==3) return 1;
    scale_touch.active=0;
    if (scale_touch.cancelled || ax<=24 || ax<2*ay) return 1;
    uint32_t event=dx>0?current.increase:current.decrease;
    ++state.select_count;
    ++detail_diag[14];
    detail_diag[10]=event;
    state.ops.push_event(current.widget,event,NULL);
    return 1;
}

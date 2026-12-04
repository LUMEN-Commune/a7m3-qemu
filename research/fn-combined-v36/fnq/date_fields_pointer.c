/* Stock 4.04 ViewDateSet mode 1 owns the five editor columns and two
 * adjustment arrows. Date values and focus change through native events. */
enum {
    DATE_FIELDS=5, DATE_EDITOR_CONTROLS=7, DATE_FIELD_ARROW_UP=5,
    DATE_FIELD_ARROW_DOWN=6, DATE_FIELD_SLOP=24, DATE_FIELD_WAIT_US=1250000,
    DATE_FIELD_WAIT_TICKS=64, DATE_EDITOR_CAPTURE_SLOTS=4,
    DATE_FIELD_BLANK=-1, DATE_FIELD_OVERLAP=-2,
    DATE_BODY_TOP=54, DATE_BODY_BOTTOM=426
};

#define DATE_EDITOR_LEFT UINT32_C(0x13023003)
#define DATE_EDITOR_RIGHT UINT32_C(0x13023004)
#define DATE_EDITOR_LAYER UINT32_C(0x16477c65)
#define DATE_EMPTY_LAYER UINT32_C(0x35cc4d2e)
#define DATE_LOWER_SETTING_PAGE UINT32_C(0xaf)
#define DATE_LOWER_TAB_ID UINT32_C(0xa056f604)

/* The same stock PAS_MenuListTab slots used by the MENU receiver. */
enum { DATE_LOWER_ROW_BASE=0x9298, DATE_LOWER_ROW_STRIDE=0x10a8,
       DATE_LOWER_ROWS=6, DATE_LOWER_POPUP_OPEN=0xf7c8+0x630e };

static const uint32_t date_field_offsets[DATE_EDITOR_CONTROLS]={
    0x1d0,0xe90,0x1b50,0x24a0,0x3160,0x3e20,0x4040
};
static const uint32_t date_field_format[4]={0,2,2,1};

typedef struct { int x,y,w,h; } date_field_rect;
typedef struct {
    void *view,*widget,*system,*panel,*lower_list;
    uint32_t generation,format;
    int selected;
    date_field_rect rects[DATE_EDITOR_CONTROLS];
} date_field_scene;

static struct {
    date_field_scene scene;
    int x,y,control,active,cancelled,dragged;
} date_field_touch;
static struct {
    date_field_scene scene;
    detail_timeval start;
    uint32_t adjust;
    int previous,expected,target,direction,active;
    unsigned int ticks;
} date_field_wait;

static void date_fields_reset(void) {
    date_field_touch.active=0;
    date_field_wait.active=0;
}

static int date_field_coordinates(int32_t x,int32_t y) {
    return x>=0 && x<640 && y>=0 && y<480;
}

static int date_field_rect_valid(const date_field_rect *r) {
    return r->x>=0 && r->y>=0 && r->w>0 && r->h>0 &&
        r->x+r->w<=640 && r->y+r->h<=480;
}

static int date_field_keys(void *view) {
    return detail_transform_event(view,UINT32_C(0x15010072))==DATE_UP &&
        detail_transform_event(view,UINT32_C(0x15010082))==DATE_DOWN &&
        detail_transform_event(view,UINT32_C(0x150100a2))==DATE_EDITOR_LEFT &&
        detail_transform_event(view,UINT32_C(0x15010092))==DATE_EDITOR_RIGHT;
}

static date_field_rect date_field_widget_rect(void *widget) {
    return (date_field_rect){detail_pixel(widget,0x90,640),detail_pixel(widget,0x94,480),
        detail_pixel(widget,0x98,640),detail_pixel(widget,0x9c,480)};
}

static void *date_field_editor_panel(void *view,void *widget) {
    if (read_u32(view,0x80)!=DATE_EDITOR_LAYER) return NULL;
    for (uint32_t offset=0x84;offset<=0x94;offset+=4)
        if (read_u32(view,offset)!=DATE_EMPTY_LAYER) return NULL;
    void *panel=state.ops.widget_parent(widget);
    if (!named(panel,"N2ux6wgtsys10WidgetNodeE") || *((unsigned char *)panel+0x21)!=0) return NULL;
    date_field_rect rect=date_field_widget_rect(panel);
    return rect.x==0 && rect.y==0 && rect.w==640 && rect.h==480?panel:NULL;
}

static void *date_field_lower_list(void *menu) {
    if (!menu || read_u32(menu,4)!=1 || read_u32(menu,0x130)!=1 ||
        *((unsigned char *)menu+0x194)!=0) return NULL;
    void *list=view_widget(menu,DATE_LOWER_TAB_ID);
    if (!named(list,"15PAS_MenuListTab") || detail_field(list,0x1c)!=list ||
        read_u32(list,0x14c)!=DATE_LOWER_SETTING_PAGE || read_u32(list,0x1c4)!=2 ||
        *((unsigned char *)list+0x21)!=0 || state.ops.get_display(list)!=1 ||
        *((unsigned char *)list+DATE_LOWER_POPUP_OPEN)!=0) return NULL;
    return list;
}

static int date_field_layout(date_field_scene *s) {
    if (state.active_kind==FNQ_DIALOG || modal_blocks_base()) return 0;
    uint32_t page=0;
    void *menu=NULL;
    void *view=detail_scan_view_with_menu(&page,2,&menu);
    if (page!=DATE_PAGE || !named(view,"11ViewDateSet") ||
        read_u32(view,4)!=1 || read_u32(view,0x15c)!=1 || !date_field_keys(view)) return 0;
    DTRACE(110);
    void *popup=view_widget(view,UINT32_C(0x758c4faf));
    if (popup && (!named(popup,"13PAS_MenuPopup") || *((unsigned char *)popup+0x630e)!=0)) return 0;
    void *widget=view_widget(view,UINT32_C(0x3931ab29));
    if (!named(widget,"15PAS_BtnDateTime") || read_u32(widget,0x14c)!=DATE_PAGE ||
        *((unsigned char *)widget+0x1bc)!=1 || *((unsigned char *)widget+0x21)!=0 ||
        state.ops.get_display(widget)!=1) return 0;
    DTRACE(111);
    unsigned int format=*((unsigned char *)view+0x12c);
    unsigned int selected=*(const uint16_t *)((unsigned char *)view+0x126);
    if (format>=4 || selected>=DATE_FIELDS || read_u32(widget,0x1c0)!=date_field_format[format] ||
        read_u32(widget,0x1c4)!=selected) return 0;
    void *system=state.ops.widget_system();
    if (!system) return 0;
    for (unsigned char slot=0;slot<DATE_EDITOR_CAPTURE_SLOTS;++slot)
        if (state.ops.get_capture(system,slot)) return 0;
    void *panel=date_field_editor_panel(view,widget);
    *s=(date_field_scene){.view=view,.widget=widget,.system=system,.generation=state.generation,
        .format=format,.selected=(int)selected,.panel=panel,
        .lower_list=panel?date_field_lower_list(menu):NULL};
    for (int i=0;i<DATE_EDITOR_CONTROLS;++i) {
        void *child=(unsigned char *)widget+date_field_offsets[i];
        const unsigned int mode=*((unsigned char *)child+0x21);
        if (!named(child,i<DATE_FIELDS?"10GEN_Button":"8GEN_Icon") ||
            state.ops.widget_parent(child)!=widget) return 0;
        if (i<DATE_FIELDS) {
            /* The composite owns the enabled state. Its numeric children
             * are mode 0, with the selected child's highlight attribute set. */
            if (mode!=0 || date_button_attribute(child,2)!=(i==s->selected?1:0)) return 0;
        } else if (mode!=2) continue;
        s->rects[i]=date_field_widget_rect(child);
        if (!date_field_rect_valid(&s->rects[i])) {
            if (i<DATE_FIELDS) return 0;
            s->rects[i]=(date_field_rect){0};
        }
    }
    DTRACE(112);
    return read_u32(widget,0x1c4)==selected &&
        *(const uint16_t *)((unsigned char *)view+0x126)==selected && state.generation==s->generation;
}

static int date_field_same(const date_field_scene *before,const date_field_scene *now) {
    if (before->view!=now->view || before->widget!=now->widget || before->system!=now->system ||
        before->panel!=now->panel || before->lower_list!=now->lower_list ||
        before->generation!=now->generation ||
        before->format!=now->format) return 0;
    /* The arrows move with the stock selection. The numeric boxes stay in
     * place until the date format changes. */
    for (int i=0;i<DATE_FIELDS;++i) {
        const date_field_rect *a=&before->rects[i],*b=&now->rects[i];
        if (a->x!=b->x || a->y!=b->y || a->w!=b->w || a->h!=b->h) return 0;
    }
    return 1;
}

static int date_field_is_editor_hit(const date_field_scene *s,void *other) {
    return !other || detail_contains(s->widget,other) || detail_contains(other,s->widget);
}

static int date_field_foreground(const date_field_scene *s,int32_t x,int32_t y) {
    return date_field_is_editor_hit(s,state.ops.find_hit(s->system,(float)x,(float)y,0));
}

static int date_field_body(const date_field_scene *s,int32_t x,int32_t y) {
    /* The stock mode-1 surface lies between the title and footer lines. */
    return s->panel && date_field_coordinates(x,y) && y>=DATE_BODY_TOP && y<DATE_BODY_BOTTOM;
}

static int date_field_lower_hit(const date_field_scene *s,void *hit,int32_t x,int32_t y) {
    if (!s->lower_list) return 0;
    const unsigned char *first=(const unsigned char *)s->lower_list+DATE_LOWER_ROW_BASE;
    for (unsigned int index=0;index<DATE_LOWER_ROWS;++index) {
        if (hit!=first+index*DATE_LOWER_ROW_STRIDE) continue;
        if (!named(hit,"12PAS_BtnPopup") || detail_field(hit,0x1c)!=hit ||
            read_u32(hit,0x14c)!=DATE_LOWER_SETTING_PAGE ||
            *((unsigned char *)hit+0x21)!=0 || state.ops.get_display(hit)!=1) return 0;
        void *parent=state.ops.widget_parent(hit);
        date_field_rect rect=date_field_widget_rect(hit);
        return named(parent,"N2ux6wgtsys10WidgetNodeE") &&
            state.ops.widget_parent(parent)==s->lower_list && date_field_rect_valid(&rect) &&
            x>=rect.x && x<rect.x+rect.w && y>=rect.y && y<rect.y+rect.h;
    }
    return 0;
}

static int date_field_can_receive(const date_field_scene *s,int control,void *hit,int32_t x,int32_t y) {
    if (date_field_is_editor_hit(s,hit)) return 1;
    return control==DATE_FIELD_BLANK && date_field_body(s,x,y) && date_field_lower_hit(s,hit,x,y);
}

static int date_field_rect_hit(const date_field_scene *s,int32_t x,int32_t y) {
    if (!date_field_coordinates(x,y)) return DATE_FIELD_OVERLAP;
    int hit=DATE_FIELD_BLANK;
    for (int i=0;i<DATE_EDITOR_CONTROLS;++i) {
        const date_field_rect *r=&s->rects[i];
        if (x<r->x || x>=r->x+r->w || y<r->y || y>=r->y+r->h) continue;
        if (hit>=0) return DATE_FIELD_OVERLAP;
        hit=i;
    }
    return hit;
}

static int date_field_neighbor(int index,int direction) {
    return (index+direction+DATE_FIELDS)%DATE_FIELDS;
}

static void date_field_event(const date_field_scene *s,uint32_t event) {
    detail_diag[10]=event;
    DTRACE(event==DATE_EDITOR_RIGHT || event==DATE_EDITOR_LEFT?114:115);
    state.ops.push_event(s->widget,event,NULL);
}

static void date_field_step(const date_field_scene *s) {
    if (gettimeofday(&date_field_wait.start,NULL)!=0) {
        date_field_wait.active=0;
        return;
    }
    date_field_wait.previous=s->selected;
    date_field_wait.expected=date_field_neighbor(s->selected,date_field_wait.direction);
    date_field_wait.ticks=0;
    date_field_event(s,date_field_wait.direction>0?DATE_EDITOR_RIGHT:DATE_EDITOR_LEFT);
}

static void date_field_target(const date_field_scene *s,int target,uint32_t adjust) {
    if (target==s->selected) {
        if (adjust) date_field_event(s,adjust);
        return;
    }
    const int forward=(target-s->selected+DATE_FIELDS)%DATE_FIELDS;
    date_field_wait.scene=*s;
    date_field_wait.target=target;
    date_field_wait.direction=forward<=2?1:-1;
    date_field_wait.adjust=adjust;
    date_field_wait.active=1;
    date_field_step(s);
}

static void date_fields_tick(void) {
    if (!date_field_wait.active) return;
    date_field_scene scene;
    detail_timeval now;
    if (++date_field_wait.ticks>DATE_FIELD_WAIT_TICKS || gettimeofday(&now,NULL)!=0 ||
        now.sec<date_field_wait.start.sec || now.sec-date_field_wait.start.sec>2 ||
        !date_field_layout(&scene) || !date_field_same(&date_field_wait.scene,&scene)) {
        DTRACE(116);
        date_field_wait.active=0;
        return;
    }
    const long elapsed=(now.sec-date_field_wait.start.sec)*1000000L+now.usec-date_field_wait.start.usec;
    if (elapsed<0 || elapsed>DATE_FIELD_WAIT_US) {
        DTRACE(116);
        date_field_wait.active=0;
        return;
    }
    if (scene.selected==date_field_wait.previous) return;
    const int target=date_field_wait.target;
    const date_field_rect *r=&scene.rects[target];
    const int x=r->x+r->w/2,y=r->y+r->h/2;
    if (scene.selected!=date_field_wait.expected || date_field_rect_hit(&scene,x,y)!=target ||
        !date_field_foreground(&scene,x,y)) {
        DTRACE(116);
        date_field_wait.active=0;
        return;
    }
    if (scene.selected!=date_field_wait.target) {
        date_field_step(&scene);
        return;
    }
    date_field_wait.active=0;
    if (date_field_wait.adjust) date_field_event(&scene,date_field_wait.adjust);
}

static int date_fields_pointer(uint32_t phase,int32_t x,int32_t y) {
    if (phase==4) {
        int owned=date_field_touch.active;
        date_fields_reset();
        return owned;
    }
    date_field_scene scene;
    if (phase==1) {
        date_fields_reset();
        if (!date_field_layout(&scene)) return 0;
        const int control=date_field_rect_hit(&scene,x,y);
        if (control==DATE_FIELD_OVERLAP ||
            (control==DATE_FIELD_BLANK && !date_field_body(&scene,x,y))) return 0;
        void *other=state.ops.find_hit(scene.system,(float)x,(float)y,0);
        if (control==DATE_FIELD_BLANK) detail_diag[13]=(uint32_t)(uintptr_t)other;
        if (!date_field_can_receive(&scene,control,other,x,y)) {DTRACE(119);return 0;}
        date_field_touch.scene=scene;
        date_field_touch.x=x;
        date_field_touch.y=y;
        date_field_touch.control=control;
        date_field_touch.cancelled=0;
        date_field_touch.dragged=0;
        date_field_touch.active=1;
        detail_diag[4]=(uint32_t)scene.selected;
        detail_diag[5]=(uint32_t)control;
        DTRACE(control==DATE_FIELD_BLANK?117:113);
        return 1;
    }
    if (!date_field_touch.active) return 0;
    if (!date_field_touch.cancelled &&
        (!date_field_coordinates(x,y) || !date_field_layout(&scene) ||
         !date_field_same(&date_field_touch.scene,&scene) ||
         scene.selected!=date_field_touch.scene.selected)) date_field_touch.cancelled=1;
    if (phase!=3) date_field_touch.active=0;
    if (date_field_touch.cancelled) return 1;
    const int control=date_field_touch.control;
    if (control==DATE_FIELD_BLANK) {
        if (phase==2) DTRACE(118);
        return 1;
    }
    const int end=date_field_rect_hit(&scene,x,y);
    if (end==DATE_FIELD_OVERLAP ||
        ((scene.panel || end==DATE_FIELD_BLANK) && !date_field_body(&scene,x,y))) {
        date_field_touch.cancelled=1;
        return 1;
    }
    const int dx=x-date_field_touch.x,dy=y-date_field_touch.y;
    const int ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    const int outside_slop=ax>DATE_FIELD_SLOP || ay>DATE_FIELD_SLOP;
    if (outside_slop) date_field_touch.dragged=1;
    if (phase!=2) return 1;
    void *other=state.ops.find_hit(scene.system,(float)x,(float)y,0);
    if (end==DATE_FIELD_BLANK) detail_diag[13]=(uint32_t)(uintptr_t)other;
    if (!date_field_can_receive(&scene,end,other,x,y)) {DTRACE(119);return 1;}
    if (!date_field_touch.dragged) {
        if (end!=control) return 1;
        if (control==DATE_FIELD_ARROW_UP || control==DATE_FIELD_ARROW_DOWN)
            date_field_event(&scene,control==DATE_FIELD_ARROW_UP?DATE_UP:DATE_DOWN);
        else date_field_target(&scene,control,0);
    } else if (outside_slop && control<DATE_FIELDS) {
        if (ax>=2*ay) date_field_target(&scene,date_field_neighbor(scene.selected,dx>0?1:-1),0);
        else if (ay>=2*ax) date_field_target(&scene,control,dy<0?DATE_UP:DATE_DOWN);
    }
    return 1;
}

/* The original Date editor draws one localized instruction line. Admit only
 * the positively identified segments of the 640x480 Japanese profile. */
#define DATE_FOOTER_MASTER UINT32_C(0xd10b3927)
#define DATE_FOOTER_GUIDE UINT32_C(0x14c18bb8)
#define DATE_FOOTER_LABEL UINT32_C(0x53034e71)
#define DATE_FOOTER_TEXT UINT32_C(0x0204ea7e)
#define DATE_FOOTER_ENTER UINT32_C(0x13023009)
#define DATE_FOOTER_CANCEL UINT32_C(0x1302300f)

enum { DATE_FOOTER_TAP_SLOP=12 };

/* Exact UTF-8 from the stock 0x0204ea7e record, also read from the visible
 * original label. E801 marks Confirm and E80A marks Cancel. The two regions
 * cover the witnessed ink spans and exclude the inter-action gap. */
static const unsigned char date_footer_japanese[] =
    "\xee\xa0\x86\xe9\x81\xb8\xe6\x8a\x9e "
    "\xee\xa0\x87\xe8\xaa\xbf\xe6\x95\xb4 "
    "\xee\xa0\x81\xe6\xb1\xba\xe5\xae\x9a "
    "\xee\xa0\x8a\xe3\x82\xad\xe3\x83\xa3\xe3\x83\xb3\xe3\x82\xbb\xe3\x83\xab";

typedef struct {
    date_field_scene editor;
    void *stack[7];
    void *master,*guide,*wrapper,*label,*record,*hit,*menu_root;
    uint32_t value[7];
    uint32_t dst;
} date_footer_scene;

static struct {
    date_footer_scene scene;
    int x,y,active,cancelled;
    uint32_t action;
} date_footer_touch;

static void date_footer_reset(void) { date_footer_touch.active=0; }

static uint32_t date_footer_action(int32_t x,int32_t y) {
    if (y<434 || y>=468) return 0;
    if (x>=382 && x<460) return DATE_FOOTER_ENTER;
    if (x>=471 && x<631) return DATE_FOOTER_CANCEL;
    return 0;
}

static int date_footer_rect(void *widget,int x,int y,int w,int h) {
    date_field_rect rect=date_field_widget_rect(widget);
    return rect.x==x && rect.y==y && rect.w==w && rect.h==h;
}

static int date_footer_identity(void *widget,void *parent,unsigned mode,unsigned flags) {
    return widget && detail_field(widget,0x1c)==widget &&
        state.ops.widget_parent(widget)==parent &&
        ((const unsigned char *)widget)[0x20]==flags &&
        ((const unsigned char *)widget)[0x21]==mode;
}

static int date_footer_scene_slots(date_footer_scene *s,uintptr_t views2) {
    /* Exact scene seen in the original 39-slot ViewManager while editing. */
    static const unsigned slots[]={1,2,3,6,17,19,29};
    static const uint32_t pages[]={0x97,0x9a,0x98,0xbe,0x11,0xaf,DATE_PAGE};
    static const uint32_t vtables[]={0x87ba90,0x87d738,0x87c280,0x878328,0x87a0d8,0x87b600};
    static const uint32_t modes[]={2,1,1,0,1,1,1};
    void *manager=stock_detail_manager;
    if (!manager || read_u32(manager,0)!=39 || detail_field(s->editor.view,0x24)!=manager) return 0;
    unsigned char *rows=detail_field(manager,32);
    if (!rows) return 0;
    unsigned found=0;
    for (unsigned i=0;i<39;++i) {
        unsigned char *row=rows+16*i;
        void *entry=detail_field(row,4);
        if (!entry) continue;
        if (found>=7 || i!=slots[found] || read_u32(row,8)!=pages[found] || read_u32(entry,4)!=modes[found]) return 0;
        if (found<6) {
            if ((uintptr_t)detail_field(entry,0)!=views2+vtables[found]) return 0;
        } else if (entry!=s->editor.view) return 0;
        s->stack[found++]=entry;
    }
    return found==7;
}

static int date_footer_profile(date_footer_scene *s) {
    const unsigned char *label=s->label;
    const unsigned char *record=detail_field(s->label,0x204);
    const uintptr_t address=(uintptr_t)record;
    /* TextSprite+0x84 is a 16-bit flag field followed by a byte at +0x86.
     * Its alignment byte at +0x87 is outside the renderer profile. */
    const uint16_t flags=*(const uint16_t *)(label+0x1f0);
    if (read_u32(s->label,0x2dc)!=DATE_FOOTER_TEXT || detail_field(s->label,0x2d8) ||
        flags!=UINT16_C(0x0009) || label[0x1f2]!=0x80 || label[0x1ed]!=3 ||
        address<0x10000u || address>0x6fffff80u || (address&3u) ||
        read_u32(record,0)!=UINT32_C(0x1e04ea7e)) return 0;
    for (unsigned i=0;i<sizeof date_footer_japanese;++i)
        if (record[4+i]!=date_footer_japanese[i]) return 0;
    s->record=(void *)record;
    return 1;
}

static int date_footer_underlay(void *list,void *menu,uintptr_t views2) {
    /* Both stock footer contacts routed to this exact lower PAS_MenuListTab.
     * Its original root binds it to the sole enclosing SettingMenu even
     * while that view's active registry layer is empty. */
    if (!list || (uintptr_t)detail_field(list,0)!=views2+UINT32_C(0x8d5498) ||
        detail_field(list,0x1c)!=list || read_u32(list,0x14c)!=DATE_LOWER_SETTING_PAGE ||
        ((const unsigned char *)list)[0x20]!=8 || ((const unsigned char *)list)[0x21] ||
        state.ops.get_display(list)!=1 || read_u32(list,0x1c4)!=2 ||
        ((const unsigned char *)list)[DATE_LOWER_POPUP_OPEN] ||
        read_u32(menu,4)!=1 || read_u32(menu,0x130)!=1 || ((const unsigned char *)menu)[0x194] ||
        !date_footer_rect(list,0,0,640,480)) return 0;
    void *root=detail_field(menu,0x184);
    return root && detail_field(list,0x181ac)==root;
}

static int date_footer_layout(date_footer_scene *s,int32_t x,int32_t y) {
    if (state.busy || !date_field_layout(&s->editor) || !s->editor.panel) return 0;
    void *view=s->editor.view;
    const uintptr_t vtable=(uintptr_t)detail_field(view,0);
    const uintptr_t views6=vtable-UINT32_C(0x836a0);
    if (read_u32(view,0x18)!=DATE_PAGE || read_u32(view,0x74)!=UINT32_C(0x08c34287) ||
        (uintptr_t)detail_field(view,0x20)!=views6+UINT32_C(0x3c3cd) ||
        (uintptr_t)detail_field((void *)vtable,0xec)!=views6+UINT32_C(0x411e1) ||
        detail_transform_event(view,UINT32_C(0x15010062))!=DATE_FOOTER_ENTER ||
        detail_transform_event(view,UINT32_C(0x15010112))!=DATE_FOOTER_CANCEL) return 0;
    s->master=view_widget(view,DATE_FOOTER_MASTER);
    s->guide=view_widget(view,DATE_FOOTER_GUIDE);
    s->wrapper=view_widget(view,DATE_FOOTER_LABEL);
    if (!named(s->master,"N2ux6wgtlay12LayoutMasterE") || !named(s->guide,"15PAS_FooterGuide") ||
        !named(s->wrapper,"15PAS_LabelCustom")) return 0;
    const uintptr_t obj=(uintptr_t)detail_field(s->master,0)-UINT32_C(0x1248268);
    const uintptr_t views2=(uintptr_t)detail_field(s->wrapper,0)-UINT32_C(0x8d68d0);
    if (!date_footer_scene_slots(s,views2) ||
        detail_field(s->master,0x1c)!=s->master ||
        ((const unsigned char *)s->master)[0x20]!=10 || ((const unsigned char *)s->master)[0x21] ||
        read_u32(s->master,0x13c)!=UINT32_C(0xacffbc34) || read_u32(s->master,0x140)!=UINT32_C(0xdf1d08de) ||
        !date_footer_rect(s->master,0,0,640,480) ||
        (uintptr_t)detail_field(s->guide,0)!=views2+UINT32_C(0x8d03c8) ||
        !date_footer_identity(s->guide,s->master,2,8) || read_u32(s->guide,0x14c)!=DATE_PAGE ||
        state.ops.get_display(s->guide)!=1 || !date_footer_rect(s->guide,0,420,640,60) ||
        !date_footer_identity(s->wrapper,s->master,2,8) || read_u32(s->wrapper,0x14c)!=DATE_PAGE ||
        state.ops.get_display(s->wrapper)!=1 || !date_footer_rect(s->wrapper,8,432,624,40)) return 0;
    s->label=(unsigned char *)s->wrapper+0x1bc;
    if ((uintptr_t)detail_field(s->label,0)!=obj+UINT32_C(0x121d5d0) ||
        !date_footer_identity(s->label,s->wrapper,0,0) || read_u32(s->label,0x14c)!=DATE_PAGE ||
        !date_footer_rect(s->label,8,432,624,40) ||
        (uintptr_t)detail_field(s->label,0x16c)!=obj+UINT32_C(0x124b650) ||
        !date_footer_profile(s)) return 0;
    const point p={(float)x,(float)y};
    if (!widget_hit(s->label,&p)) return 0;
    s->hit=state.ops.find_hit(s->editor.system,p.x,p.y,0);
    if (s->hit!=s->guide && s->hit!=s->wrapper && s->hit!=s->label &&
        !date_footer_underlay(s->hit,s->stack[5],views2)) return 0;
    s->menu_root=detail_field(s->stack[5],0x184);
    for (unsigned i=0;i<7;++i) s->value[i]=read_u32(view,0x134+4*i);
    s->dst=((const unsigned char *)view)[0x12d];
    return state.generation==s->editor.generation;
}

static int date_footer_same(const date_footer_scene *a,const date_footer_scene *b) {
    if (!date_field_same(&a->editor,&b->editor) || a->editor.selected!=b->editor.selected ||
        a->menu_root!=b->menu_root || a->master!=b->master || a->guide!=b->guide || a->wrapper!=b->wrapper ||
        a->label!=b->label || a->record!=b->record || a->hit!=b->hit || a->dst!=b->dst) return 0;
    for (unsigned i=0;i<7;++i) if (a->value[i]!=b->value[i] || a->stack[i]!=b->stack[i]) return 0;
    return 1;
}

static int date_footer_pointer(uint32_t phase,int32_t x,int32_t y) {
    date_footer_scene scene;
    const uint32_t action=date_footer_action(x,y);
    if (phase==1) {
        date_footer_reset();
        if (!action || !date_footer_layout(&scene,x,y)) return 0;
        date_footer_touch.scene=scene;
        date_footer_touch.x=x;
        date_footer_touch.y=y;
        date_footer_touch.action=action;
        date_footer_touch.cancelled=0;
        date_footer_touch.active=1;
        DTRACE(120);
        return 1;
    }
    if (!date_footer_touch.active) return 0;
    if (phase!=3) date_footer_reset();
    if (phase==4) {DTRACE(121);return 1;}
    if (date_footer_touch.cancelled) return 1;
    if (!action || action!=date_footer_touch.action ||
        x-date_footer_touch.x>DATE_FOOTER_TAP_SLOP || date_footer_touch.x-x>DATE_FOOTER_TAP_SLOP ||
        y-date_footer_touch.y>DATE_FOOTER_TAP_SLOP || date_footer_touch.y-y>DATE_FOOTER_TAP_SLOP ||
        !date_footer_layout(&scene,x,y) || !date_footer_same(&date_footer_touch.scene,&scene)) {
        date_footer_touch.cancelled=1;
        DTRACE(121);
        return 1;
    }
    if (phase==2) {
        const uint32_t key=action==DATE_FOOTER_ENTER?UINT32_C(0x15010062):UINT32_C(0x15010112);
        if (detail_transform_event(scene.editor.view,key)!=action) return 1;
        detail_diag[10]=action;
        DTRACE(122);
        state.ops.push_event(scene.editor.widget,action,NULL);
    }
    return 1;
}

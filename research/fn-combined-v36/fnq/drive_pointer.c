enum { DRIVE_PAGE = 0x31, DRIVE_SWIPE = 32, DRIVE_OPTIONS = 32 };
#define DRIVE_EVENT UINT32_C(0x13031000)

typedef void (*drive_model_root)(void *,void **);
typedef void (*drive_native_action)(void *,uint32_t);

typedef struct {
    uintptr_t view_vtable,view_resolve,view_action,view_transform;
    uintptr_t model_vtable,model_root,model_cursor,model_count,model_branch,model_child;
} drive_method_offsets;

#ifdef FNQ_DRIVE_FIXTURE
/* The host fixture supplies its methods' RVAs so the same checks run on x86. */
static drive_method_offsets drive_methods;
#else
static const drive_method_offsets drive_methods={
    .view_vtable=UINT32_C(0x2957a8),.view_resolve=UINT32_C(0x1d82b1),
    .view_action=UINT32_C(0x1dcc9d),.view_transform=UINT32_C(0x1d7c9d),
    .model_vtable=UINT32_C(0x1222840),.model_root=UINT32_C(0x14df29),
    .model_cursor=UINT32_C(0x14f6a7),.model_count=UINT32_C(0x14f697),
    .model_branch=UINT32_C(0x14e12f),.model_child=UINT32_C(0x14e0ff)
};
#endif

typedef struct {
    void *node;
    int id,gray;
} drive_option;

typedef struct {
    void *manager,*slots,*underlay,*view_vtable;
    void *model,*model_vtable,*root,*item,*util,*util_vtable;
    drive_native_action action;
    int cursor,count;
    drive_option options[DRIVE_OPTIONS];
} drive_branch;

static struct {
    drive_branch start;
    int active,direction;
} drive_touch;

static void drive_reset(void) {
    drive_touch.active=0;
    drive_touch.direction=0;
}

static uintptr_t drive_image_base(const void *vtable,uintptr_t vtable_rva) {
    const uintptr_t address=(uintptr_t)vtable;
    if (address<=vtable_rva) return 0;
    const uintptr_t base=address-vtable_rva;
    return base&UINT32_C(0xfff)?0:base;
}

static int drive_branch_read(const detail_hit *row,drive_branch *out) {
    void *view=row->view;
    if (row->page!=DRIVE_PAGE || row->raw!=row->selected ||
        !named(view,"16ViewRecDriveMode") || read_u32(view,4)!=1 ||
        read_u32(view,0x18)!=DRIVE_PAGE || detail_field(view,0x12c)!=row->belt ||
        read_u32(view,0x80)!=UINT32_C(0x48ddc71a) ||
        (read_u32(view,0x130)&UINT32_C(0xffff)) || read_u32(view,0x168)) return 0;
    for (unsigned i=1;i<6;++i)
        if (read_u32(view,0x80+4*i)!=UINT32_C(0x35cc4d2e)) return 0;

    void *vtable=detail_field(view,0);
    const uintptr_t view_base=drive_image_base(vtable,drive_methods.view_vtable);
    if (!view_base) return 0;
    const drive_native_action action=(drive_native_action)detail_field(vtable,0xf8);
    if ((uintptr_t)action!=view_base+drive_methods.view_action ||
        (uintptr_t)detail_field(vtable,0xec)!=view_base+drive_methods.view_resolve ||
        (uintptr_t)detail_field(view,0x20)!=view_base+drive_methods.view_transform) return 0;

    void *underlay=NULL;
    uint32_t page=0;
    if (detail_scan_view_with_menu(&page,1,&underlay)!=view || page!=DRIVE_PAGE) return 0;
    void *model=detail_field(view,0x140);
    void *util=detail_field(view,0x144);
    if (!named(model,"15CmnViewMenuData") || model!=detail_field(row->belt,0x1428) ||
        !named(util,"15CmnZakoMenuUtil") || detail_field(util,4)!=model ||
        detail_field(util,0x2c)!=row->belt) return 0;
    void *methods=detail_field(model,0),*root=NULL,*item=NULL;
    const uintptr_t model_base=drive_image_base(methods,drive_methods.model_vtable);
    if (!model_base) return 0;
    const drive_model_root get_root=(drive_model_root)detail_field(methods,8);
    const detail_model_query cursor=(detail_model_query)detail_field(methods,0x1c);
    const detail_model_query count=(detail_model_query)detail_field(methods,0x20);
    const detail_model_query branch=(detail_model_query)detail_field(methods,0x60);
    const detail_model_child get_child=(detail_model_child)detail_field(methods,0x64);
    if ((uintptr_t)get_root!=model_base+drive_methods.model_root ||
        (uintptr_t)cursor!=model_base+drive_methods.model_cursor ||
        (uintptr_t)count!=model_base+drive_methods.model_count ||
        (uintptr_t)branch!=model_base+drive_methods.model_branch ||
        (uintptr_t)get_child!=model_base+drive_methods.model_child) return 0;
    get_root(model,&root);
    if (!root || root!=detail_field(row->belt,0x1420) || row->logical<0 || row->logical>=count(model,root) ||
        cursor(model,root)!=row->logical || !get_child(model,root,row->logical,&item) ||
        !item || root==item || !branch(model,item) || wb_gray(model,item)) return 0;

    const int selected=cursor(model,item);
    const int children=count(model,item);
    if (children<2 || children>DRIVE_OPTIONS || selected<0 || selected>=children) return 0;
    *out=(drive_branch){.manager=stock_detail_manager,.slots=detail_field(stock_detail_manager,32),
        .underlay=underlay,.view_vtable=vtable,.model=model,.model_vtable=methods,
        .root=root,.item=item,.util=util,.util_vtable=detail_field(util,0),
        .action=action,.cursor=selected,.count=children};
    int available=0;
    for (int i=0;i<children;++i) {
        void *option=NULL;
        if (!get_child(model,item,i,&option) || !option || option==root ||
            option==item || branch(model,option)) return 0;
        const int id=wb_id(model,option),gray=wb_gray(model,option)!=0;
        out->options[i]=(drive_option){option,id,gray};
        available+=id>=0 && !gray;
    }
    return available>=2 && out->options[selected].id>=0 && !out->options[selected].gray;
}

static int drive_same(const drive_branch *a,const drive_branch *b) {
    if (a->manager!=b->manager || a->slots!=b->slots || a->underlay!=b->underlay ||
        a->view_vtable!=b->view_vtable || a->action!=b->action || a->model!=b->model ||
        a->model_vtable!=b->model_vtable || a->root!=b->root || a->item!=b->item ||
        a->util!=b->util || a->util_vtable!=b->util_vtable || a->cursor!=b->cursor || a->count!=b->count) return 0;
    for (int i=0;i<a->count;++i) {
        const drive_option *old=&a->options[i],*live=&b->options[i];
        if (old->node!=live->node || old->id!=live->id || old->gray!=live->gray) return 0;
    }
    return 1;
}

static int drive_live(const detail_hit *base,void *system,int32_t x,int32_t y,detail_hit *row) {
    if (state.generation!=detail_touch.generation || state.ops.widget_system()!=system) return 0;
    for (unsigned char slot=0;slot<4;++slot)
        if (state.ops.get_capture(system,slot)) return 0;
    detail_hit hit;
    drive_branch live;
    return detail_hit_at(base->view,base->page,x,y,&hit) && detail_topmost(base,system,x,y) &&
        drive_branch_read(&hit,&live) && drive_same(&drive_touch.start,&live) &&
        detail_navigation_live(base,system,row) && detail_same_row(row,&hit);
}

static void drive_release(const detail_hit *base,void *system,int32_t x,int32_t y,detail_hit *row) {
    const int left=drive_touch.direction<0;
    const uint32_t release_key=left?UINT32_C(0x150100a2):UINT32_C(0x15010092);
    const uint32_t event=DRIVE_EVENT+(left?6u:7u),press=DRIVE_EVENT+(left?11u:14u);
    if (detail_transform_event(row->view,release_key-1)!=press ||
        detail_transform_event(row->view,release_key)!=event ||
        !drive_live(base,system,x,y,row)) return;
    /* Original selectors 18 and 14 only clear the four direction latches. */
    drive_touch.start.action(row->view,left?18u:14u);
    if (!drive_live(base,system,x,y,row) || detail_transform_event(row->view,release_key)!=event ||
        !drive_live(base,system,x,y,row)) return;
    ++state.select_count;
    ++detail_diag[14];
    detail_diag[10]=event;
    DTRACE(150);
    state.ops.push_event(row->icon,event,NULL);
}

static int drive_motion(uint32_t phase,const detail_hit *base,void *system,
                        int32_t x,int32_t y,int dx,int ax,int ay,int horizontal) {
    if (!drive_touch.active) return 0;
    detail_hit row;
    if (!drive_touch.direction && !horizontal) {
        if (ay>24 || !drive_live(base,system,x,y,&row)) drive_reset();
        return 0;
    }
    if (!drive_touch.direction) drive_touch.direction=dx<0?-1:1;
    if (dx*drive_touch.direction<=0 || ax<2*ay || !drive_live(base,system,x,y,&row)) {
        DTRACE(149);
        detail_touch.cancelled=1;
    }
    if (phase==2 && !detail_touch.cancelled && ax>=DRIVE_SWIPE)
        drive_release(base,system,x,y,&row);
    return 1;
}

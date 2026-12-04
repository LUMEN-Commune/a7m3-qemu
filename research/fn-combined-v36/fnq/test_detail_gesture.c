#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define A7M3_FNQ_EXPORT
#define FNQ_DIALOG 3
static int clock_sec=9,clock_us,modal,tid=1,blocked=-1,queued,queue_count,current_model;
static int moves,action=-1,stale_map;
static int footer_fixture,footer_local_miss,footer_wrong_release;
static int drive_case,drive_cursor,drive_count,drive_nested,drive_child_change,drive_prep_change;
static int drive_options[3];
static void *drive_model_root_ptr;
static uint32_t event_id;
static void *foreign_hit, *hidden_widget, *capture_widget, *event_source;
static unsigned char captured_slot;
static int shown(void *obj){return obj!=hidden_widget;}
static void *find_widget(void *s,float x,float y,uint32_t id){
    (void)s;(void)x;(void)y;(void)id;return foreign_hit;
}
static void *parent_widget(const void *obj);
static void *fixture_date_widget(void *view,uint32_t id);
static int fixture_footer_hit(void *widget);
static void *system_stub(void);
static void *captured(void *,unsigned char);
static void push(void *,uint32_t,void *);
static int native_tid(void){return tid;}
static int modal_blocks_base(void){return modal;}
static uint32_t read_u32(const void *v,uint32_t offset) {
    return *(const uint32_t *)((const unsigned char *)v+offset);
}
static struct {
    struct {void *(*widget_system)(void); void *(*get_capture)(void *,unsigned char);
            void (*push_event)(void *,uint32_t,void *); int (*get_display)(void *);
            void *(*find_hit)(void *,float,float,uint32_t); void *(*widget_parent)(const void *);} ops;
    uint32_t generation,confirm_count,confirm_ok,select_count;
    int active_kind,busy;
} state={{system_stub,captured,push,shown,find_widget,parent_widget},1,0,0,0,0,0};
#define gettimeofday fixture_time
#define FNQ_DRIVE_FIXTURE
#include "detail_pointer.c"
#undef FNQ_DRIVE_FIXTURE
#define DETAIL_BEHAVIOR_TEST
#define main test_hits
#include "test_detail_hit.c"
#undef main

static store date_widgets[4],date_panel;
static store footer_master,footer_guide,footer_label,footer_background[6];
static _Alignas(8) unsigned char footer_list[0x181b0];
static _Alignas(8) unsigned char footer_text[4+sizeof date_footer_japanese];
static _Alignas(8) unsigned char footer_obj[0x124c000],footer_views2[0x8dd000],footer_views6[0x83800];
static void *footer_types[6][2];
static int fixture_footer_hit(void *widget) {
    return footer_fixture && widget==footer_label.bytes+0x1bc;
}
static _Alignas(8) unsigned char date_editor_widget[0x4300];
static _Alignas(8) unsigned char lower_menu_list[0x15c00];
static store lower_menu_root,lower_menu_view,lower_menu_node,lower_menu_decoy;
static void *lower_types[4][2],*lower_vtables[4][2];
static void *date_registered[DATE_ROWS];
static int date_fixture,editor_fixture,wrong_parent;
static int lower_menu_fixture,lower_wrong_parent;
static void *lower_menu_row(unsigned int index) {
    return lower_menu_list+DATE_LOWER_ROW_BASE+index*DATE_LOWER_ROW_STRIDE;
}
static void *date_widget_button(void *row) { return (unsigned char *)row+0x1c8; }
static void *fixture_date_widget(void *v,uint32_t id) {
    if (lower_menu_fixture && v==lower_menu_view.bytes && id==DATE_LOWER_TAB_ID) return lower_menu_list;
    if (!date_fixture || v!=view.bytes) return NULL;
    if (footer_fixture) {
        if (id==DATE_FOOTER_MASTER) return footer_master.bytes;
        if (id==DATE_FOOTER_GUIDE) return footer_guide.bytes;
        if (id==DATE_FOOTER_LABEL) return footer_label.bytes;
    }
    if (id==UINT32_C(0x758c4faf)) return popup_fixture;
    if (editor_fixture && id==UINT32_C(0x3931ab29)) return date_editor_widget;
    for (int i=0;i<DATE_ROWS;++i)
        if (id==date_row_ids[i]) return date_registered[i];
    return NULL;
}
static void *parent_widget(const void *obj) {
    if (!date_fixture || wrong_parent) return NULL;
    if (footer_fixture) {
        if (obj==footer_label.bytes+0x1bc) return footer_label.bytes;
        if (obj==footer_guide.bytes || obj==footer_label.bytes) return footer_master.bytes;
    }
    if (lower_menu_fixture) {
        if (obj==lower_menu_node.bytes) return lower_menu_list;
        if (obj==lower_menu_decoy.bytes) return lower_menu_node.bytes;
        for (unsigned int index=0;index<DATE_LOWER_ROWS;++index)
            if (obj==lower_menu_row(index)) return lower_wrong_parent?date_panel.bytes:lower_menu_node.bytes;
    }
    if (editor_fixture) {
        for (int i=0;i<DATE_EDITOR_CONTROLS;++i)
            if (obj==date_editor_widget+date_field_offsets[i]) return date_editor_widget;
        if (obj==date_editor_widget) return &date_panel;
    }
    for (int i=0;i<DATE_ROWS;++i) {
        if (obj==date_widget_button(date_registered[i])) return date_registered[i];
        if (obj==date_registered[i]) return &date_panel;
    }
    return NULL;
}
int date_button_attribute(void *button,int attribute) {
    assert(attribute==0 || attribute==2);
    return *((unsigned char *)button+0x29d+attribute);
}

uint32_t detail_transform_event(void *v,uint32_t key) {
    const struct family_entry *e=family_entry_for(v);
    if (stale_map) return 0x11012004;
    if (popup_view_ok(v)) {
        int date=named(v,"11ViewDateSet");
        if (date && footer_fixture && (key==0x15010062 || key==0x15010112))
            return footer_wrong_release?0u:key==0x15010062?DATE_FOOTER_ENTER:DATE_FOOTER_CANCEL;
        if (date && key==0x150100a2) return DATE_EDITOR_LEFT;
        if (date && key==0x15010092) return DATE_EDITOR_RIGHT;
        uint32_t local=key==0x15010072?(date?1u:3u):key==0x15010082?(date?2u:4u):0xf09u;
        return 0x13000000u+(page<<12)+local;
    }
    assert(e);
    if (drive_case) {
        switch (key) {
        case 0x150100a1:return 0x1303100bu;
        case 0x150100a2:return 0x13031006u;
        case 0x15010091:return 0x1303100eu;
        case 0x15010092:return 0x13031007u;
        }
    }
    uint32_t local=key==0x15010072?e->up:key==0x15010082?e->down:e->confirm;
    return 0x13000000u+(page<<12)+local;
}
static store manager,slots,menu,util;
static int identifiers[18],wb_nested,leaf_id=300;
static int alternative_item,changed_data_child=-1;
static void *model_vt[33],*model_type[2]={NULL,(void *)"15CmnViewMenuData"};
void *stock_detail_manager=&manager;
static void *system_stub(void){return &manager;}
static void *captured(void *s,unsigned char id){(void)s;return id==captured_slot?capture_widget:NULL;}
static void push(void *v,uint32_t event,void *p){(void)p;++queued;event_id=event;event_source=v;}
int fixture_time(detail_timeval *t,void *unused){(void)unused;t->sec=clock_sec;t->usec=clock_us;return 0;}
int wb_get_id(void *u){assert(u==&util);return current_model;}
int wb_count(void *m,void *parent){
    assert(m==&menu);
    if (drive_case) return parent==identifiers?fake_count:parent==&identifiers[1]?drive_count:0;
    return popup_fixture_count?popup_fixture_count:date_fixture?DATE_ROWS:parent==identifiers?18:1;
}
int wb_subitem(void *m,void *p,int i,void **out){
    assert(m==&menu && i>=0 && i<18);
    if (drive_case && p==&identifiers[1]) {
        assert(i<drive_count && i<3);
        *out=i==drive_child_change?&alternative_item:&drive_options[i];
        return 1;
    }
    *out=i==changed_data_child?&alternative_item:p==identifiers?&identifiers[i]:&leaf_id;
    return 1;
}
static int model_cursor(void *m,void *p){
    assert(m==&menu);
    if (drive_case) return p==identifiers?raw_selected%fake_count:drive_cursor;
    return p==identifiers?raw_selected%18:0;
}
static int model_branch(void *m,void *p){
    assert(m==&menu);
    if (drive_case) return (p==&identifiers[1] && drive_count) || (drive_nested && p==&drive_options[0]);
    return wb_nested && p==&identifiers[1];
}
static void model_root(void *m,void **p){assert(m==&menu);*p=drive_model_root_ptr;}
int wb_id(void *m,void *v){assert(m==&menu);return *(int *)v;}
int wb_gray(void *m,void *v){assert(m==&menu);return *(int *)v==blocked;}
int iso_proc_for_node(void *u,void *n){(void)u;(void)n;return -1;}
int iso_proc_selected(void *u){(void)u;return -1;}
static void move(void *v,uint32_t a){assert(v==view.bytes && a<=1);action=(int)a;++moves;}
static void put_pointer(unsigned char *p,unsigned off,void *v){memcpy(p+off,&v,sizeof v);}
static void init(void){
    scene(0xd3);
    unsigned ids[]={0x97,0x9a,0x98,0xbe,0xd3};
    *(uint32_t *)manager.bytes=5; put_pointer(manager.bytes,32,&slots);
    for (int i=0;i<5;++i){
        put_pointer(slots.bytes,16u*(unsigned)i+4,i==4?(void *)&view:(void *)&menu);
        *(uint32_t *)(slots.bytes+16*i+8)=ids[i];
    }
    put_pointer(view.bytes,0x1a0,&menu);put_pointer(view.bytes,0x1a4,&util);
    put_pointer(util.bytes,0,&menu);put_pointer(menu.bytes,0,&model_vt[1]);
    model_vt[0]=model_type;
    model_vt[1+0x1c/4]=(void *)model_cursor;model_vt[1+0x20/4]=(void *)wb_count;
    model_vt[1+0x60/4]=(void *)model_branch;model_vt[1+0x64/4]=(void *)wb_subitem;
    put_pointer(belt.bytes,0x3f8+0x1030,&menu);put_pointer(belt.bytes,0x3f8+0x1028,identifiers);
    put_pointer((unsigned char *)&tables[0][1],0xf8,(void *)move);
    for(int i=0;i<18;++i)identifiers[i]=i;
    detail_tid=1; current_model=0; raw_selected=18; raw_start=15; blocked=-1; modal=0;tid=1;wb_nested=0;
    drive_case=0;
    changed_data_child=-1;
    moves=queued=queue_count=clock_us=0;action=-1;event_id=0;
    clock_sec=9;
    captured_slot=0;
    date_fixture=editor_fixture=wrong_parent=stale_map=0;
    lower_menu_fixture=lower_wrong_parent=0;
    hidden_widget=foreign_hit=capture_widget=event_source=NULL;
    state.active_kind=0;state.generation=1;
    detail_reset();date_reset();popup_reset();
}
static void test_popups(void) {
    for (size_t index=0;index<sizeof(popup_views)/sizeof(popup_views[0]);++index) {
        init();page=0x72;*(uint32_t *)(slots.bytes+16*4+8)=page;
        tag(view.bytes,0,popup_views[index]);tag(popup_fixture,1,"13PAS_MenuPopup");
        int date=named(view.bytes,"11ViewDateSet");
        /* DateSet popup uses the proven stock-compatible F09 path. Its live
         * confirm/close was checked separately with normal input. */
        if (date) continue;
        if (date) {
            page=DATE_PAGE;
            *(uint32_t *)(slots.bytes+16*4+8)=page;
            *(uint32_t *)(view.bytes+4)=2;
            *(uint32_t *)(view.bytes+0x15c)=2;
            put_pointer(view.bytes,0x168,&menu);
            *(uint32_t *)(view.bytes+0x16c)=0;
            *(uint32_t *)(view.bytes+0x170)=0;
        }
        uint32_t up=date?0x13023001u:0x13072003u,down=date?0x13023002u:0x13072004u;
        uint32_t commit=date?0x1302300au:named(view.bytes,"21ViewMonitorBrightness")?0x13072005u:0x13072f09u;
        popup_fixture_count=2;popup_fixture[0x6300]=6;popup_fixture[0x630e]=1;
        popup_fixture[0x630d]=0;popup_fixture[0x630c]=0;
        put_pointer(popup_fixture,0x6314,&menu);put_pointer(popup_fixture,0x6310,identifiers);
        for (int i=0;i<2;++i) {
            unsigned char *row=popup_fixture+0x1050+(unsigned)i*0x370;
            tag(row,3,"9GEN_Label");*(float *)(row+0x90)=180;*(float *)(row+0x94)=(float)(180+i*42);
            *(float *)(row+0x98)=265;*(float *)(row+0x9c)=40;
        }
        popup_reset();assert(!popup_pointer(1,50,200));
        assert(popup_pointer(1,320,237));assert(popup_pointer(3,320,207));assert(popup_pointer(2,320,170));
        assert(queued==1 && event_id==down && !popup_wait.active);
        popup_fixture[0x630d]=1;
        assert(popup_pointer(1,320,199));assert(popup_pointer(2,320,260));
        assert(queued==2 && event_id==up && !popup_wait.active);
        popup_fixture[0x630d]=0;
        assert(popup_pointer(1,320,237));assert(popup_pointer(2,320,237));
        assert(queued==3 && event_id==down && popup_wait.active);
        popup_tick();assert(queued==3);
        assert(popup_tick_trace.reason==POPUP_WAITING && popup_tick_trace.calls==1);
        popup_fixture[0x630d]=1;
        if (date) *(uint32_t *)(view.bytes+0x170)=1;
        popup_tick();assert(queued==4 && event_id==commit && !popup_wait.active);
        assert(popup_tick_trace.reason==POPUP_CONFIRM && popup_tick_trace.calls==2);
        assert(popup_pointer(1,320,237));assert(popup_pointer(2,320,237));
        assert(queued==5 && event_id==commit);
        if (date) {
            *(uint32_t *)(view.bytes+0x170)=0;
            assert(popup_pointer(1,320,237));assert(popup_pointer(2,320,237));
            assert(queued==5);
            *(uint32_t *)(view.bytes+0x170)=1;
            blocked=1;
            assert(popup_pointer(1,320,237));assert(popup_pointer(2,320,237));
            assert(queued==5);
            blocked=-1;
            *(uint32_t *)(view.bytes+0x16c)=2;
            assert(popup_pointer(1,320,237));assert(popup_pointer(2,320,237));
            assert(queued==6 && event_id==0x1302300bu);
        }
        int after_confirmations=date?6:5;
        assert(popup_pointer(1,320,237));assert(popup_pointer(3,410,237));assert(popup_pointer(2,320,174));
        assert(queued==after_confirmations);
        assert(popup_pointer(1,320,237));modal=1;assert(popup_pointer(2,320,170));assert(queued==after_confirmations);
        modal=0;
        assert(popup_pointer(1,320,199));assert(popup_pointer(2,320,199));
        clock_us+=800000;popup_tick();
        assert(!popup_wait.active && queued==after_confirmations+1);
        assert(popup_tick_trace.reason==POPUP_ELAPSED && popup_tick_trace.elapsed_us==800000);
        assert(popup_pointer(1,320,199));assert(popup_pointer(2,320,199));
        ++state.generation;popup_tick();
        assert(!popup_wait.active && queued==after_confirmations+2);
        assert(popup_tick_trace.reason==POPUP_SCENE_CHANGED && popup_tick_trace.a==(1u<<6));
        popup_fixture[0x630e]=0;assert(!popup_pointer(1,320,237));
        popup_fixture_count=0;
    }
    puts("11 generic native popup fixtures: unique row hit, bidirectional swipe, native confirm, modal and collapse");
}

static void date_select(uint32_t row) { *(uint32_t *)(view.bytes+0x16c)=row; }
static int date_y(int row) { return 98+row*50; }
static void date_fixture_setup(uint32_t selected) {
    init();
    date_fixture=1;page=DATE_PAGE;*(uint32_t *)(slots.bytes+16*4+8)=page;
    tag(view.bytes,0,"11ViewDateSet");
    tag(popup_fixture,1,"13PAS_MenuPopup");
    popup_fixture[0x630e]=0;
    *(uint32_t *)(view.bytes+4)=2;
    *(uint32_t *)(view.bytes+0x15c)=1;
    put_pointer(view.bytes,0x160,&menu);
    put_pointer(view.bytes,0x164,identifiers);
    date_select(selected);
    for (int i=0;i<4;++i) {
        unsigned char *owner=date_widgets[i].bytes;
        unsigned char *button=date_widget_button(owner);
        memset(owner,0,sizeof date_widgets[i].bytes);
        tag(owner,2,"12PAS_BtnPopup");
        tag(button,4,"10GEN_Button");
        if (i<DATE_ROWS) date_registered[i]=owner;
        *(uint32_t *)(owner+0x14c)=DATE_PAGE;
        owner[0x1bc]=1;
        if (i<DATE_ROWS) *(uint32_t *)(owner+0x1c4)=date_row_events[i];
        button[0x21]=2;
        button[0x29d]=1;
        *(float *)(button+0x90)=10;
        *(float *)(button+0x94)=(float)(76+i*50);
        *(float *)(button+0x98)=620;
        *(float *)(button+0x9c)=48;
    }
}

static void field_fixture_rect(unsigned char *w,int x,int y,int width,int height) {
    *(float *)(w+0x90)=(float)x;*(float *)(w+0x94)=(float)y;
    *(float *)(w+0x98)=(float)width;*(float *)(w+0x9c)=(float)height;
}

static void field_fixture_focus(int selected) {
    *(uint16_t *)(view.bytes+0x126)=(uint16_t)selected;
    *(uint32_t *)(date_editor_widget+0x1c4)=(uint32_t)selected;
    for (int i=0;i<DATE_FIELDS;++i) {
        unsigned char *button=date_editor_widget+date_field_offsets[i];
        button[0x29f]=(unsigned char)(i==selected);
    }
    const unsigned char *button=date_editor_widget+date_field_offsets[selected];
    int left=(int)*(const float *)(button+0x90)+(int)*(const float *)(button+0x98)/2-17;
    field_fixture_rect(date_editor_widget+0x3e20,left,186,34,18);
    field_fixture_rect(date_editor_widget+0x4040,left,276,34,18);
}

static void field_fixture_format(unsigned int format) {
    view.bytes[0x12c]=(unsigned char)format;
    *(uint32_t *)(date_editor_widget+0x1c0)=date_field_format[format];
}

static void field_fixture_setup(unsigned int format,int selected) {
    date_fixture_setup(0);
    editor_fixture=1;popup_fixture_count=0;
    memset(date_editor_widget,0,sizeof date_editor_widget);
    *(uint32_t *)(view.bytes+4)=1;
    *(uint32_t *)(view.bytes+0x80)=DATE_EDITOR_LAYER;
    for (unsigned int i=0x84;i<=0x94;i+=4) *(uint32_t *)(view.bytes+i)=DATE_EMPTY_LAYER;
    tag(date_editor_widget,2,"15PAS_BtnDateTime");
    *(uint32_t *)(date_editor_widget+0x14c)=DATE_PAGE;
    date_editor_widget[0x1bc]=1;
    field_fixture_format(format);
    static const int starts[DATE_FIELDS]={13,143,273,401,489};
    for (int i=0;i<DATE_FIELDS;++i) {
        unsigned char *button=date_editor_widget+date_field_offsets[i];
        tag(button,4,"10GEN_Button");
        field_fixture_rect(button,starts[i],211,i<3?112:70,58);
    }
    for (int i=DATE_FIELDS;i<DATE_EDITOR_CONTROLS;++i) {
        unsigned char *arrow=date_editor_widget+date_field_offsets[i];
        tag(arrow,5,"8GEN_Icon");arrow[0x21]=2;
    }
    tag(date_panel.bytes,3,"N2ux6wgtsys10WidgetNodeE");
    date_panel.bytes[0x21]=0;
    field_fixture_rect(date_panel.bytes,0,0,640,480);
    field_fixture_focus(selected);
}

static void footer_tag(unsigned char *object,unsigned char *vtable,unsigned type,const char *name) {
    footer_types[type][1]=(void *)name;
    put_pointer(vtable-4,0,footer_types[type]);
    put_pointer(object,0,vtable);
}

static void footer_widget(unsigned char *widget,unsigned page_id,unsigned char flags,unsigned char mode,
                          int x,int y,int width,int height) {
    put_pointer(widget,0x1c,widget);
    *(uint32_t *)(widget+0x14c)=page_id;
    widget[0x20]=flags;widget[0x21]=mode;
    field_fixture_rect(widget,x,y,width,height);
}

static void footer_fixture_setup(void) {
    footer_fixture=0;footer_local_miss=0;footer_wrong_release=0;state.busy=0;
    field_fixture_setup(0,0);
    footer_fixture=1;
    memset(footer_master.bytes,0,sizeof footer_master.bytes);
    memset(footer_guide.bytes,0,sizeof footer_guide.bytes);
    memset(footer_label.bytes,0,sizeof footer_label.bytes);
    memset(footer_background,0,sizeof footer_background);
    memset(footer_list,0,sizeof footer_list);
    memset(slots.bytes,0,sizeof slots.bytes);
    date_footer_reset();
    *(uint32_t *)manager.bytes=39;
    static const unsigned indexes[]={1,2,3,6,17,19,29};
    static const uint32_t ids[]={0x97,0x9a,0x98,0xbe,0x11,0xaf,DATE_PAGE};
    static const uint32_t modes[]={2,1,1,0,1,1};
    static const uint32_t tables2[]={0x87ba90,0x87d738,0x87c280,0x878328,0x87a0d8,0x87b600};
    for (unsigned i=0;i<7;++i) {
        unsigned char *object=i==6?view.bytes:footer_background[i].bytes;
        put_pointer(slots.bytes,16*indexes[i]+4,object);
        *(uint32_t *)(slots.bytes+16*indexes[i]+8)=ids[i];
        if (i<6) {
            put_pointer(object,0,footer_views2+tables2[i]);
            *(uint32_t *)(object+4)=modes[i];
        }
    }
    footer_tag(footer_background[4].bytes,footer_views2+0x87a0d8,0,"12ViewBaseMenu");
    footer_tag(footer_background[5].bytes,footer_views2+0x87b600,1,"15ViewSettingMenu");
    footer_tag(view.bytes,footer_views6+0x836a0,2,"11ViewDateSet");
    *(uint32_t *)(view.bytes+0x18)=DATE_PAGE;
    *(uint32_t *)(view.bytes+0x74)=UINT32_C(0x08c34287);
    put_pointer(view.bytes,0x20,footer_views6+0x3c3cd);
    put_pointer(view.bytes,0x24,manager.bytes);
    put_pointer(footer_views6+0x836a0,0xec,footer_views6+0x411e1);
    footer_tag(footer_master.bytes,footer_obj+0x1248268,3,"N2ux6wgtlay12LayoutMasterE");
    footer_widget(footer_master.bytes,DATE_PAGE,10,0,0,0,640,480);
    *(uint32_t *)(footer_master.bytes+0x13c)=UINT32_C(0xacffbc34);
    *(uint32_t *)(footer_master.bytes+0x140)=UINT32_C(0xdf1d08de);
    footer_tag(footer_guide.bytes,footer_views2+0x8d03c8,4,"15PAS_FooterGuide");
    footer_widget(footer_guide.bytes,DATE_PAGE,8,2,0,420,640,60);
    footer_tag(footer_label.bytes,footer_views2+0x8d68d0,5,"15PAS_LabelCustom");
    footer_widget(footer_label.bytes,DATE_PAGE,8,2,8,432,624,40);
    unsigned char *label=footer_label.bytes+0x1bc;
    put_pointer(label,0,footer_obj+0x121d5d0);
    put_pointer(label,0x16c,footer_obj+0x124b650);
    footer_widget(label,DATE_PAGE,0,0,8,432,624,40);
    *(uint32_t *)footer_text=UINT32_C(0x1e04ea7e);
    memcpy(footer_text+4,date_footer_japanese,sizeof date_footer_japanese);
    put_pointer(label,0x204,footer_text);
    *(uint32_t *)(label+0x2dc)=DATE_FOOTER_TEXT;
    *(uint32_t *)(label+0x1f0)=UINT32_C(0x00800009);
    label[0x1ed]=3;
    put_pointer(footer_list,0,footer_views2+0x8d5498);
    footer_widget(footer_list,DATE_LOWER_SETTING_PAGE,8,0,0,0,640,480);
    *(uint32_t *)(footer_list+0x1c4)=2;
    *(uint32_t *)(footer_background[5].bytes+0x130)=1;
    put_pointer(footer_background[5].bytes,0x184,identifiers);
    put_pointer(footer_list,0x181ac,identifiers);
    foreign_hit=footer_list;
}

static void test_date_footer(void) {
    for (int i=0;i<2;++i) {
        const int x=i?490:420;
        const uint32_t event=i?DATE_FOOTER_CANCEL:DATE_FOOTER_ENTER;
        footer_fixture_setup();
        assert(date_pointer(1,x,451) && queued==0);
        assert(date_pointer(3,x+4,453) && queued==0);
        assert(date_pointer(2,x+4,453) && queued==1);
        assert(event_id==event && event_source==date_editor_widget);
        assert(!date_pointer(2,x,451) && queued==1);
        assert(!a7m3_fnq_detail_has_pending());
    }
    footer_fixture_setup();
    field_fixture_focus(2);
    *(uint32_t *)(view.bytes+0x134)=2037;
    *(uint32_t *)(view.bytes+0x138)=1;
    *(uint32_t *)(view.bytes+0x13c)=1;
    unsigned char *label=footer_label.bytes+0x1bc;
    label[0x1f3]=0x11; /* Exact live Confirm failure state. */
    assert(date_pointer(1,420,450) && !queued);
    assert(date_pointer(2,420,450) && queued==1 && event_id==DATE_FOOTER_ENTER);

    for (unsigned padding=0;padding<=UINT8_MAX;++padding) {
        footer_fixture_setup();
        label[0x1f3]=(uint8_t)padding;
        assert(date_pointer(1,420,450) && !queued);
        label[0x1f3]=(uint8_t)(padding^0xffu);
        assert(date_pointer(3,420,450) && !queued);
        assert(date_pointer(2,420,450) && queued==1 && event_id==DATE_FOOTER_ENTER);
    }
    for (unsigned component=0;component<3;++component) {
        footer_fixture_setup();
        label[0x1f0+component]^=1u;
        assert(!date_pointer(1,420,450) && !queued);
        footer_fixture_setup();
        assert(date_pointer(1,420,450));
        label[0x1f0+component]^=1u;
        assert(date_pointer(3,420,450) && !queued);
        label[0x1f0+component]^=1u;
        assert(date_pointer(2,420,450) && !queued);
    }
    footer_fixture_setup();
    for (int x=0;x<640;++x) {
        if ((x>=382 && x<460) || (x>=471 && x<631)) continue;
        assert(!date_pointer(1,x,451) && !queued);
    }
    assert(!date_pointer(1,420,433) && !date_pointer(1,420,468));
    footer_fixture_setup();assert(date_pointer(1,420,451));
    assert(date_pointer(3,447,451));assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,459,451));
    assert(date_pointer(2,471,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    assert(date_pointer(4,0,0));assert(!date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    assert(date_pointer(2,INT32_MIN,INT32_MAX) && !queued);

    for (unsigned char slot=0;slot<4;++slot) {
        footer_fixture_setup();captured_slot=slot;capture_widget=footer_list;
        assert(!date_pointer(1,420,451) && !queued);
        footer_fixture_setup();assert(date_pointer(1,420,451));
        captured_slot=slot;capture_widget=footer_list;
        assert(date_pointer(2,420,451) && !queued);
    }
    footer_fixture_setup();footer_local_miss=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();footer_wrong_release=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();state.busy=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();foreign_hit=NULL;assert(!date_pointer(1,420,451));
    footer_fixture_setup();foreign_hit=lower_menu_decoy.bytes;assert(!date_pointer(1,420,451));
    footer_fixture_setup();put_pointer(footer_list,0x181ac,identifiers+1);
    assert(!date_pointer(1,420,451));
    footer_fixture_setup();footer_list[DATE_LOWER_POPUP_OPEN]=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();footer_text[7]^=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();footer_label.bytes[0x21]=0;assert(!date_pointer(1,420,451));
    footer_fixture_setup();hidden_widget=footer_label.bytes;assert(!date_pointer(1,420,451));
    footer_fixture_setup();wrong_parent=1;assert(!date_pointer(1,420,451));
    footer_fixture_setup();field_fixture_rect(footer_label.bytes,8,432,623,40);
    assert(!date_pointer(1,420,451));
    footer_fixture_setup();put_pointer(slots.bytes,16*32+4,footer_guide.bytes);
    *(uint32_t *)(slots.bytes+16*32+8)=0x57;assert(!date_pointer(1,420,451));
    footer_fixture_setup();assert(date_pointer(1,420,451));
    modal=1;assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    ++state.generation;assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    field_fixture_focus(1);assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    *(uint32_t *)(view.bytes+0x144)=9;
    assert(date_pointer(3,420,451));*(uint32_t *)(view.bytes+0x144)=0;
    assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();assert(date_pointer(1,420,451));
    foreign_hit=NULL;assert(date_pointer(2,420,451) && !queued);
    footer_fixture_setup();tid=2;assert(!date_pointer(1,420,451) && !queued);
    footer_fixture=0;state.busy=0;
    puts("Date footer localized commit/cancel, native MENU underlay, gap, slop and stale input passed");
}

static void field_fixture_tap(int x,int y) {
    assert(date_pointer(1,x,y));assert(date_pointer(2,x,y));
}

static void field_fixture_drag(int x,int y,int end_x,int end_y) {
    assert(date_pointer(1,x,y));assert(date_pointer(3,end_x,end_y));
    assert(date_pointer(2,end_x,end_y));
}

static void test_date_fields(void) {
    for (unsigned int format=0;format<4;++format) {
        field_fixture_setup(format,0);field_fixture_tap(60,239);
        assert(!queued && !a7m3_fnq_detail_has_pending());
        field_fixture_tap(325,239);
        assert(queued==1 && event_id==DATE_EDITOR_RIGHT && event_source==date_editor_widget);
        a7m3_fnq_detail_tick();assert(queued==1);
        field_fixture_focus(1);a7m3_fnq_detail_tick();
        assert(queued==2 && event_id==DATE_EDITOR_RIGHT);
        field_fixture_focus(2);a7m3_fnq_detail_tick();
        assert(queued==2 && !a7m3_fnq_detail_has_pending());
    }

    field_fixture_setup(0,0);field_fixture_tap(520,239);
    assert(queued==1 && event_id==DATE_EDITOR_LEFT);
    field_fixture_focus(4);a7m3_fnq_detail_tick();
    assert(!a7m3_fnq_detail_has_pending());
    field_fixture_drag(520,239,616,239);assert(queued==2 && event_id==DATE_EDITOR_RIGHT);
    field_fixture_focus(0);a7m3_fnq_detail_tick();assert(!a7m3_fnq_detail_has_pending());
    field_fixture_drag(60,239,8,239);assert(queued==3 && event_id==DATE_EDITOR_LEFT);
    field_fixture_focus(4);a7m3_fnq_detail_tick();assert(!a7m3_fnq_detail_has_pending());

    field_fixture_setup(0,1);field_fixture_drag(200,239,200,159);
    assert(queued==1 && event_id==DATE_UP && !a7m3_fnq_detail_has_pending());
    field_fixture_drag(200,239,200,319);assert(queued==2 && event_id==DATE_DOWN);
    field_fixture_tap(200,194);assert(queued==3 && event_id==DATE_UP);
    field_fixture_tap(200,284);assert(queued==4 && event_id==DATE_DOWN);
    field_fixture_drag(200,239,275,314);assert(queued==4);
    assert(date_pointer(1,325,239));assert(date_pointer(3,325,340));
    assert(date_pointer(2,325,239));assert(queued==4 && !a7m3_fnq_detail_has_pending());

    field_fixture_setup(0,0);field_fixture_drag(325,239,325,159);
    assert(queued==1 && event_id==DATE_EDITOR_RIGHT);
    field_fixture_focus(1);a7m3_fnq_detail_tick();
    assert(queued==2 && event_id==DATE_EDITOR_RIGHT);
    field_fixture_focus(2);a7m3_fnq_detail_tick();
    assert(queued==3 && event_id==DATE_UP && !a7m3_fnq_detail_has_pending());

    field_fixture_setup(0,0);foreign_hit=&menu;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);modal=1;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);wrong_parent=1;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);stale_map=1;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);hidden_widget=date_editor_widget;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);tid=2;assert(!date_pointer(1,200,239));
    field_fixture_setup(0,0);field_fixture_tap(591,239);assert(!queued); /* AM/PM label */

    field_fixture_setup(0,0);assert(date_pointer(1,200,239));++state.generation;
    assert(date_pointer(2,200,239));assert(!queued);
    field_fixture_setup(0,0);field_fixture_tap(325,239);field_fixture_focus(4);
    assert(queued==1 && date_field_wait.expected==1);
    a7m3_fnq_detail_tick();
    assert(queued==1);
    assert(!a7m3_fnq_detail_has_pending());
    field_fixture_setup(0,0);field_fixture_tap(325,239);assert(!date_pointer(4,0,0));
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());

    for (unsigned char i=0;i<4;++i) {
        field_fixture_setup(0,0);captured_slot=i;capture_widget=&date_panel;
        assert(!date_pointer(1,200,239));assert(!queued);
        field_fixture_setup(0,0);field_fixture_tap(325,239);field_fixture_focus(1);
        captured_slot=i;capture_widget=&date_panel;a7m3_fnq_detail_tick();
        assert(queued==1 && !a7m3_fnq_detail_has_pending());
    }

    field_fixture_setup(0,0);assert(date_pointer(1,200,239));
    field_fixture_format(1);assert(date_pointer(2,200,239));assert(!queued);
    field_fixture_setup(1,0);field_fixture_tap(325,239);field_fixture_focus(1);
    field_fixture_format(2);a7m3_fnq_detail_tick();
    assert(queued==1 && !a7m3_fnq_detail_has_pending());
    field_fixture_setup(0,0);assert(date_pointer(1,200,239));
    field_fixture_rect(date_editor_widget+date_field_offsets[1],145,211,112,58);
    assert(date_pointer(2,200,239));assert(!queued);
    field_fixture_setup(0,0);field_fixture_tap(325,239);field_fixture_focus(1);
    field_fixture_rect(date_editor_widget+date_field_offsets[2],275,211,112,58);
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    field_fixture_setup(0,0);field_fixture_drag(325,239,325,159);field_fixture_focus(1);
    a7m3_fnq_detail_tick();field_fixture_focus(2);foreign_hit=&menu;a7m3_fnq_detail_tick();
    assert(queued==2 && !a7m3_fnq_detail_has_pending());

    for (int rollover=0;rollover<=1;++rollover) {
        for (int late=0;late<=1;++late) {
            field_fixture_setup(0,0);clock_us=rollover?900000:0;
            field_fixture_tap(325,239);field_fixture_focus(1);
            clock_sec=rollover?11:10;clock_us=(rollover?150000:250000)+late;
            a7m3_fnq_detail_tick();
            assert(queued==2-late && a7m3_fnq_detail_has_pending()==!late);
        }
    }
    field_fixture_setup(0,0);field_fixture_tap(325,239);
    for (unsigned int i=0;i<63;++i) a7m3_fnq_detail_tick();
    field_fixture_focus(1);a7m3_fnq_detail_tick();
    assert(queued==2 && a7m3_fnq_detail_has_pending());
    field_fixture_setup(0,0);field_fixture_tap(325,239);
    for (unsigned int i=0;i<64;++i) a7m3_fnq_detail_tick();
    assert(queued==1 && a7m3_fnq_detail_has_pending());
    field_fixture_focus(1);a7m3_fnq_detail_tick();
    assert(queued==1 && !a7m3_fnq_detail_has_pending());
    puts("Date editor native focus/adjustment, format/wrap, all captures, elapsed/tick boundaries, and stale/cancel checks passed");
}

static void test_date_editor_blank(void) {
    field_fixture_setup(0,3);
    field_fixture_tap(436,159);assert(!queued && detail_diag[1]==118);
    foreign_hit=&date_panel;
    field_fixture_tap(436,319);assert(!queued && detail_diag[1]==118);
    field_fixture_drag(436,159,436,239);assert(!queued);
    field_fixture_drag(436,239,436,159);assert(queued==1 && event_id==DATE_UP);
    assert(date_pointer(1,436,239));assert(date_pointer(3,436,159));
    assert(date_pointer(3,329,239));assert(date_pointer(2,329,239));
    assert(queued==2 && event_id==DATE_EDITOR_LEFT);

    field_fixture_setup(0,3);
    assert(!date_pointer(1,436,53));assert(!date_pointer(1,436,426));
    assert(!date_pointer(1,640,159));assert(!queued);
    field_fixture_tap(436,54);field_fixture_tap(436,425);assert(!queued);
    field_fixture_setup(0,3);foreign_hit=&menu;
    assert(!date_pointer(1,436,159) && !queued);
    field_fixture_setup(0,3);assert(date_pointer(1,436,239));
    assert(date_pointer(3,436,159));foreign_hit=&menu;
    assert(date_pointer(2,436,159) && !queued);
    field_fixture_setup(0,3);modal=1;
    assert(!date_pointer(1,436,159) && !queued);
    for (unsigned char slot=0;slot<4;++slot) {
        field_fixture_setup(0,3);captured_slot=slot;capture_widget=&date_panel;
        assert(!date_pointer(1,436,159) && !queued);
    }

    field_fixture_setup(0,3);
    field_fixture_rect(date_editor_widget+date_field_offsets[4],401,211,70,58);
    assert(!date_pointer(1,436,239) && !queued);
    field_fixture_setup(0,3);*(uint32_t *)(view.bytes+0x84)=UINT32_C(0x148a5071);
    assert(!date_pointer(1,436,159));field_fixture_tap(329,239);
    assert(queued==1 && event_id==DATE_EDITOR_LEFT);
    field_fixture_setup(0,3);*(uint32_t *)(view.bytes+0x84)=UINT32_C(0x148a5071);
    field_fixture_drag(436,239,436,159);assert(!queued);
    field_fixture_drag(436,239,436,212);assert(queued==1 && event_id==DATE_UP);
    field_fixture_setup(0,3);assert(date_pointer(1,436,239));
    *(uint32_t *)(view.bytes+0x84)=UINT32_C(0x148a5071);
    assert(date_pointer(3,436,159));assert(date_pointer(2,436,159) && !queued);
    field_fixture_setup(0,3);assert(date_pointer(1,436,239));
    field_fixture_rect(date_panel.bytes,0,0,640,479);
    assert(date_pointer(2,436,159) && !queued);
    field_fixture_setup(0,3);assert(date_pointer(1,436,159));
    ++state.generation;assert(date_pointer(2,436,239) && !queued);
    field_fixture_setup(0,3);assert(date_pointer(1,436,159));
    assert(date_pointer(4,0,0));assert(!date_pointer(2,436,239) && !queued);
    field_fixture_setup(0,3);assert(date_pointer(1,436,239));
    assert(date_pointer(3,436,53));assert(date_pointer(2,436,159) && !queued);
    puts("Date editor blank interception, owned drag, true foreign/modal/capture, overlap, stale and cancel passed");
}

static void lower_menu_tag(void *object,unsigned int slot,const char *name) {
    lower_types[slot][1]=(void *)name;
    lower_vtables[slot][0]=lower_types[slot];
    *(void ***)object=&lower_vtables[slot][1];
}

static void field_lower_fixture(void) {
    field_fixture_setup(0,3);
    lower_menu_fixture=1;
    memset(lower_menu_list,0,sizeof lower_menu_list);
    memset(lower_menu_view.bytes,0,sizeof lower_menu_view.bytes);
    memset(lower_menu_decoy.bytes,0,sizeof lower_menu_decoy.bytes);
    lower_menu_tag(lower_menu_root.bytes,0,"12ViewBaseMenu");
    lower_menu_tag(lower_menu_view.bytes,1,"15ViewSettingMenu");
    lower_menu_tag(lower_menu_list,2,"15PAS_MenuListTab");
    *(uint32_t *)(lower_menu_view.bytes+4)=1;
    *(uint32_t *)(lower_menu_view.bytes+0x130)=1;
    put_pointer(lower_menu_list,0x1c,lower_menu_list);
    *(uint32_t *)(lower_menu_list+0x14c)=DATE_LOWER_SETTING_PAGE;
    *(uint32_t *)(lower_menu_list+0x1c4)=2;
    tag(lower_menu_node.bytes,3,"N2ux6wgtsys10WidgetNodeE");
    lower_menu_tag(lower_menu_decoy.bytes,3,"12PAS_BtnPopup");
    put_pointer(lower_menu_decoy.bytes,0x1c,lower_menu_decoy.bytes);
    *(uint32_t *)(lower_menu_decoy.bytes+0x14c)=DATE_LOWER_SETTING_PAGE;
    field_fixture_rect(lower_menu_decoy.bytes,17,126,606,48);
    for (unsigned int i=0;i<DATE_LOWER_ROWS;++i) {
        unsigned char *row=lower_menu_row(i);
        lower_menu_tag(row,3,"12PAS_BtnPopup");
        put_pointer(row,0x1c,row);
        *(uint32_t *)(row+0x14c)=DATE_LOWER_SETTING_PAGE;
        field_fixture_rect(row,17,126+50*(int)i,606,48);
    }
    *(uint32_t *)manager.bytes=7;
    put_pointer(slots.bytes,16*4+4,lower_menu_root.bytes);
    put_pointer(slots.bytes,16*5+4,lower_menu_view.bytes);
    put_pointer(slots.bytes,16*6+4,view.bytes);
    *(uint32_t *)(slots.bytes+16*4+8)=0x11;
    *(uint32_t *)(slots.bytes+16*5+8)=DATE_LOWER_SETTING_PAGE;
    *(uint32_t *)(slots.bytes+16*6+8)=DATE_PAGE;
}

static void test_date_editor_lower_menu(void) {
    for (int below=0;below<=1;++below) {
        const int y=below?319:159;
        const unsigned int slot=below?3u:0u;
        field_lower_fixture(); foreign_hit=lower_menu_row(slot);
        field_fixture_tap(436,y);
        assert(!queued && detail_diag[1]==118);

        foreign_hit=NULL;
        assert(date_pointer(1,436,239));assert(date_pointer(3,436,y));
        foreign_hit=lower_menu_row(slot);
        assert(date_pointer(2,436,y));
        assert(queued==1 && event_id==(below?DATE_DOWN:DATE_UP));
    }

    field_lower_fixture();foreign_hit=lower_menu_row(2);
    assert(!date_pointer(1,436,239) && !queued); /* Real date field. */
    field_lower_fixture();foreign_hit=lower_menu_decoy.bytes;
    assert(!date_pointer(1,436,159) && !queued); /* Same class and parent, wrong slot. */
    field_lower_fixture();foreign_hit=lower_menu_row(0);lower_wrong_parent=1;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);hidden_widget=lower_menu_list;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);hidden_widget=foreign_hit;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);put_pointer(lower_menu_list,0x1c,&menu);
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);*((unsigned char *)foreign_hit+0x21)=2;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);
    field_fixture_rect(foreign_hit,17,175,606,48);
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);
    *(uint32_t *)(lower_menu_view.bytes+0x130)=2;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);
    *(uint32_t *)(lower_menu_view.bytes+4)=2;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);
    *(uint32_t *)(lower_menu_list+0x1c4)=3;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);lower_menu_list[DATE_LOWER_POPUP_OPEN]=1;
    assert(!date_pointer(1,436,159) && !queued);
    field_lower_fixture();foreign_hit=lower_menu_row(0);modal=1;
    assert(!date_pointer(1,436,159) && !queued);
    for (unsigned char slot=0;slot<4;++slot) {
        field_lower_fixture();foreign_hit=lower_menu_row(0);captured_slot=slot;capture_widget=&menu;
        assert(!date_pointer(1,436,159) && !queued);
    }
    field_lower_fixture();foreign_hit=&menu;
    assert(!date_pointer(1,436,159) && !queued);

    field_lower_fixture();assert(date_pointer(1,436,239));
    lower_menu_list[DATE_LOWER_POPUP_OPEN]=1;foreign_hit=lower_menu_row(0);
    assert(date_pointer(2,436,159) && !queued);
    puts("Date editor occluded MENU row identity, blank ownership and exact foreground refusal passed");
}

static void date_tap(int row) {
    assert(date_pointer(1,220,date_y(row)));
    assert(date_pointer(2,220,date_y(row)));
}

static void date_popup_fixture(int selected,int base_row) {
    date_fixture_setup((uint32_t)base_row);
    popup_fixture_count=base_row==0?2:4;
    popup_fixture[0x6300]=6;
    popup_fixture[0x630e]=1;
    popup_fixture[0x630c]=0;
    popup_fixture[0x630d]=(unsigned char)selected;
    put_pointer(popup_fixture,0x6314,&menu);
    put_pointer(popup_fixture,0x6310,identifiers);
    for (int i=0;i<popup_fixture_count;++i) {
        unsigned char *row=popup_fixture+0x1050+(unsigned int)i*0x370;
        tag(row,3,"9GEN_Label");
        *(float *)(row+0x90)=124;
        *(float *)(row+0x94)=(float)(99+i*50);
        *(float *)(row+0x98)=402;
        *(float *)(row+0x9c)=46;
    }
}

static void date_popup_choose(int value) {
    int y=118+51*value;
    assert(popup_pointer(1,250,y));
    assert(popup_pointer(2,250,y));
    assert(popup_wait.active && queued==1);
}

static void test_dst_popup_timeout(void) {
    for (int selected=0;selected<=1;++selected) {
        int wanted=1-selected;
        date_popup_fixture(selected,0);
        clock_us=559946;
        date_popup_choose(wanted);
        assert(popup_wait.date_scope==POPUP_DATE_DST);
        assert(event_id==(wanted==0?UINT32_C(0x13023001):UINT32_C(0x13023002)));
        popup_fixture[0x630d]=(unsigned char)wanted;
        clock_sec=10;clock_us=370554;
        a7m3_fnq_detail_tick();
        assert(popup_tick_trace.elapsed_us==810608 && popup_tick_trace.reason==POPUP_CONFIRM);
        assert(!popup_wait.active && queued==2 && event_id==UINT32_C(0x13023f09));
    }

    for (int beyond=0;beyond<=1;++beyond) {
        date_popup_fixture(1,0);clock_us=900000;
        date_popup_choose(0);popup_fixture[0x630d]=0;
        clock_sec=11;clock_us=150000+beyond;
        a7m3_fnq_detail_tick();
        assert(popup_tick_trace.elapsed_us==1250000+beyond && !popup_wait.active);
        assert(popup_tick_trace.reason==(beyond?POPUP_ELAPSED:POPUP_CONFIRM));
        assert(queued==(beyond?1:2));
    }

    date_popup_fixture(1,1);date_popup_choose(0);popup_fixture[0x630d]=0;
    clock_us=810608;a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_ELAPSED);
    assert(popup_tick_trace.b==750000);

    date_popup_fixture(1,0);date_popup_choose(0);
    for (unsigned int i=0;i<DATE_POPUP_MAX_TICKS;++i) a7m3_fnq_detail_tick();
    assert(popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_WAITING);
    a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_DST_TICK_LIMIT);

    date_popup_fixture(1,0);date_popup_choose(0);popup_fixture[0x630d]=0;
    date_select(2);a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_DST_SCOPE);

    date_popup_fixture(1,0);date_popup_choose(0);popup_fixture[0x630d]=0;
    ++state.generation;a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_SCENE_CHANGED);
    assert(popup_tick_trace.a==(1u<<6));

    date_popup_fixture(1,0);date_popup_choose(0);popup_fixture[0x630d]=0;
    put_pointer(popup_fixture,0x6310,identifiers+1);a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_SCENE_CHANGED);
    assert(popup_tick_trace.a==(1u<<3));

    date_popup_fixture(1,0);date_popup_choose(0);popup_fixture[0x630d]=0;
    capture_widget=date_registered[1];a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_CAPTURE);

    date_popup_fixture(1,0);date_popup_choose(0);popup_fixture[0x630d]=0;
    tid=2;a7m3_fnq_detail_tick();
    assert(popup_wait.active && queued==1 && popup_tick_trace.calls==0);
    tid=1;assert(!popup_pointer(4,0,0));a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_RESET);
    puts("DateSet DST two directions, elapsed/rollover/tick bounds, and stale/capture/cancel guards passed");
}

static void test_date_format_popup(void) {
    for (int initial=1;initial<=2;++initial) {
        const int wanted=3-initial;
        const int elapsed=initial==1?933517:1068918;
        date_popup_fixture(initial,2);date_popup_choose(wanted);
        assert(popup_wait.date_scope==POPUP_DATE_FORMAT);
        assert(event_id==(wanted>initial?DATE_DOWN:DATE_UP));
        popup_fixture[0x630d]=(unsigned char)wanted;
        clock_sec=9+elapsed/1000000;clock_us=elapsed%1000000;
        a7m3_fnq_detail_tick();
        assert(popup_tick_trace.elapsed_us==elapsed && popup_tick_trace.reason==POPUP_CONFIRM);
        assert(queued==2 && event_id==DATE_ENTER_KEY && !popup_wait.active);
        a7m3_fnq_detail_tick();assert(queued==2);
    }

    for (int initial=0;initial<=3;initial+=3) {
        const int direction=initial==0?1:-1;
        const int wanted=3-initial;
        date_popup_fixture(initial,2);date_popup_choose(wanted);
        for (int step=1;step<=3;++step) {
            const int elapsed=933517*step;
            clock_sec=9+elapsed/1000000;clock_us=elapsed%1000000;
            popup_fixture[0x630d]=(unsigned char)(initial+direction*step);
            a7m3_fnq_detail_tick();
            assert(queued==step+1 && popup_tick_trace.elapsed_us==933517);
            if (step<3) {
                assert(event_id==(direction>0?DATE_DOWN:DATE_UP));
                assert(popup_wait.active && popup_tick_trace.reason==POPUP_NEXT_STEP);
            }
        }
        assert(!popup_wait.active && event_id==DATE_ENTER_KEY);
        a7m3_fnq_detail_tick();assert(queued==4);
    }

    for (int beyond=0;beyond<=1;++beyond) {
        date_popup_fixture(1,2);clock_us=900000;
        date_popup_choose(2);popup_fixture[0x630d]=2;
        clock_sec=11;clock_us=150000+beyond;
        a7m3_fnq_detail_tick();
        assert(popup_tick_trace.elapsed_us==1250000+beyond && !popup_wait.active);
        assert(popup_tick_trace.reason==(beyond?POPUP_ELAPSED:POPUP_CONFIRM));
        assert(queued==(beyond?1:2));
    }

    date_popup_fixture(0,2);date_popup_choose(3);
    for (unsigned int i=0;i<DATE_POPUP_MAX_TICKS;++i) a7m3_fnq_detail_tick();
    assert(popup_wait.active && queued==1);
    popup_fixture[0x630d]=1;a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_FORMAT_TICK_LIMIT);

    date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=2;
    a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_FORMAT_STEP);

    for (unsigned char slot=0;slot<4;++slot) {
        date_popup_fixture(0,2);captured_slot=slot;capture_widget=&date_panel;
        assert(!popup_pointer(1,250,168) && !queued);
        date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=1;
        captured_slot=slot;capture_widget=&date_panel;a7m3_fnq_detail_tick();
        assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_CAPTURE);
    }

    date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=1;
    ++state.generation;a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_SCENE_CHANGED);
    date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=1;
    date_select(0);a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_FORMAT_SCOPE);
    date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=1;
    modal=1;a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_MODAL);
    date_popup_fixture(0,2);date_popup_choose(3);popup_fixture[0x630d]=1;
    assert(!popup_pointer(4,0,0));a7m3_fnq_detail_tick();
    assert(!popup_wait.active && queued==1 && popup_tick_trace.reason==POPUP_RESET);

    puts("DateSet Format exact delayed confirmation, three-step bound, all captures, and stale/cancel passed");
}

static void test_date_rows(void) {
    static const uint32_t exact_confirm[]={0x1302300au,0x13023008u,0x1302300bu};
    for (uint32_t from=0;from<DATE_ROWS;++from) {
        for (int row=0;row<DATE_ROWS;++row) {
            date_fixture_setup(from);
            foreign_hit=&date_panel;
            date_tap(row);
            assert(queued==1);
            if (from!=(uint32_t)row) {
                assert(a7m3_fnq_detail_has_pending());
                assert(event_source==date_registered[from]);
                assert(event_id==((from+1u)%DATE_ROWS==(uint32_t)row?0x13023002u:0x13023001u));
                a7m3_fnq_detail_tick();assert(queued==1);
                date_select((uint32_t)row);
                clock_us+=15000;
                a7m3_fnq_detail_tick();assert(queued==2);
            }
            assert(event_source==date_registered[row] && event_id==exact_confirm[row]);
            assert(!a7m3_fnq_detail_has_pending());
            a7m3_fnq_detail_tick();assert(queued==(from==(uint32_t)row?1:2));
        }
    }
    date_fixture_setup(0);*(uint32_t *)(slots.bytes+16*4+8)=0x24;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);tag(view.bytes,0,"12DifferentObj");
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);
    put_pointer(slots.bytes,16*5+4,&date_panel);
    *(uint32_t *)(slots.bytes+16*5+8)=0x72;*(uint32_t *)manager.bytes=6;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);*(uint32_t *)(view.bytes+4)=1;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);*(uint32_t *)(view.bytes+0x15c)=2;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);popup_fixture[0x630e]=1;
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_POPUP_OPEN && date_trace[0].actual==1);
    date_fixture_setup(0);blocked=1;
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_DISABLED && date_trace[0].row==1);
    assert(date_trace[0].disabled_rows==0x50);
    date_fixture_setup(0);((unsigned char *)date_widget_button(date_registered[1]))[0x29d]=0;
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_DISABLED && date_trace[0].row==1);
    assert(date_trace[0].disabled_rows==0x40);
    date_fixture_setup(0);((unsigned char *)date_widget_button(date_registered[1]))[0x29d]=2;
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_DISABLED && date_trace[0].disabled_rows==0x40);
    date_fixture_setup(0);blocked=0;
    date_tap(1);
    assert(!queued && date_trace[1].reason==DATE_TRACE_PREVIOUS_DISABLED);
    date_fixture_setup(0);hidden_widget=date_registered[1];
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);((unsigned char *)date_widget_button(date_registered[1]))[0x21]=3;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);((unsigned char *)date_registered[1])[0x1bc]=0;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);((unsigned char *)date_registered[1])[0x14c]=0;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);((unsigned char *)date_registered[1])[0x1c4]=10;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);wrong_parent=1;
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_BUTTON_PARENT);
    assert(date_trace[0].actual!=date_trace[0].expected);
    date_fixture_setup(0);stale_map=1;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);tid=2;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);modal=1;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);state.active_kind=FNQ_DIALOG;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);capture_widget=date_registered[1];
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_CAPTURE);
    date_fixture_setup(0);foreign_hit=date_registered[0];
    assert(!date_pointer(1,220,date_y(1)));
    assert(date_trace[0].reason==DATE_TRACE_FOREIGN_HIT && date_trace[0].row==1);
    assert(!date_pointer(2,220,date_y(1)));
    assert(date_trace[1].reason==DATE_TRACE_NO_OWNED_TOUCH);
    assert(date_trace[0].reason==DATE_TRACE_FOREIGN_HIT);
    date_fixture_setup(0);assert(!date_pointer(1,0,date_y(1)));
    date_fixture_setup(0);
    *(float *)((unsigned char *)date_widget_button(date_registered[0])+0x94)=126;
    assert(!date_pointer(1,220,date_y(1)));
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));
    assert(date_pointer(3,246,date_y(1)));assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));
    assert(date_pointer(2,INT32_MIN,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));++state.generation;
    assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));modal=1;
    assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));capture_widget=date_registered[2];
    assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));date_registered[1]=date_widgets[3].bytes;
    assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));
    *(float *)((unsigned char *)date_widget_button(date_registered[1])+0x94)=127;
    assert(date_pointer(2,220,date_y(1)));assert(!queued);
    date_fixture_setup(0);assert(date_pointer(1,220,date_y(1)));assert(date_pointer(4,0,0));
    assert(!date_pointer(2,220,date_y(1)));assert(!queued);

    date_fixture_setup(0);date_tap(1);date_select(2);a7m3_fnq_detail_tick();
    assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);date_select(1);capture_widget=date_registered[1];
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);date_select(1);blocked=1;
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);date_select(1);clock_us=800000;
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);date_select(1);++state.generation;
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);date_select(1);modal=1;
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    date_fixture_setup(0);date_tap(1);assert(!date_pointer(1,0,0));date_select(1);
    a7m3_fnq_detail_tick();assert(queued==1 && !a7m3_fnq_detail_has_pending());
    puts("DateSet three-row selection and native edit/popup events, ownership, modal, grey, capture and drag refusal");
}

static void settle(void){
    raw_selected+=(action==1?1:-1); raw_start=raw_selected-3;
    current_model=raw_selected%18; clock_us+=10000; a7m3_fnq_detail_tick();
}
static void pointer(int ph,int x,int y){ assert(detail_handle((uint32_t)ph,x,y)==1); }

static store setting_root;
static void *setting_root_methods[13],*setting_row_methods[44];
static struct { void **methods; } setting_items[7];
static int setting_gray_serial,setting_changed_serial;

static bool setting_count(void *root,int *out){
    assert(root==&setting_root);*out=6;return true;
}
static bool setting_item(void *root,int serial,void **out){
    assert(root==&setting_root && serial>=1 && serial<=6);
    *out=&setting_items[serial==setting_changed_serial?0:serial];return true;
}
static bool setting_selectable(void *node){assert(node);return true;}
static bool setting_gray(void *node,bool *subtype){
    (void)subtype;return node==&setting_items[setting_gray_serial];
}
static bool setting_branch(void *node){assert(node);return false;}

static void generic_fixture(int setting,int selected){
    init();
    page=setting?0x4a:0x4b;
    *(uint32_t *)(slots.bytes+16*4+8)=page;
    tag(view.bytes,0,setting?"15ViewFocusArea_C":"13ViewFocusMode");
    if (setting) {
        tag(belt.bytes,1,"22PAS_MenuSelectBeltZako");
        tag(grid(),2,"12GEN_GridList");
        fake_count=8;
        put_pointer(belt.bytes,0x3ec,&setting_root);
        put_pointer(belt.bytes,0x3f0+0x1034,&setting_root);
        *(uint32_t *)(belt.bytes+0x3f0+0x1074)=2;
        put_pointer(setting_root.bytes,0,setting_root_methods);
        setting_root_methods[0x10/4]=(void *)setting_count;
        setting_root_methods[0x24/4]=(void *)setting_item;
        setting_row_methods[0x8c/4]=(void *)setting_selectable;
        setting_row_methods[0xa0/4]=(void *)setting_gray;
        setting_row_methods[0xac/4]=(void *)setting_branch;
        for (unsigned i=0;i<7;++i) setting_items[i].methods=setting_row_methods;
        setting_gray_serial=6;setting_changed_serial=-1;
    } else blocked=1;
    raw_selected=fake_count+selected;
    raw_start=raw_selected-3;
}

static void test_gray_navigation(void) {
    for (int setting=0;setting<=1;++setting) {
        int gray=setting?5:1;
        for (int direction=-1;direction<=1;direction+=2) {
            uint32_t local=direction<0?1u:2u;
            generic_fixture(setting,gray);
            uint32_t expected=UINT32_C(0x13000000)+(page<<12)+local;
            pointer(1,55,215);pointer(3,55,215-32*direction);pointer(2,55,215-67*direction);
            assert(queued==1 && event_id==expected && event_source==rows[3].bytes+0x37c &&
                   !detail_pending.active);
            generic_fixture(setting,gray-1);
            pointer(1,55,282);pointer(2,55,282-67*direction);
            assert(queued==1 && event_id==expected && event_source==rows[3].bytes+0x37c &&
                   !detail_pending.active);
        }
        generic_fixture(setting,gray);
        pointer(1,55,215);pointer(2,55,215);
        assert(!queued && !detail_pending.active);
        generic_fixture(setting,gray-1);
        pointer(1,55,282);pointer(2,55,282);
        assert(!queued && !detail_pending.active);
    }
    generic_fixture(0,1);pointer(1,55,215);blocked=-1;pointer(2,55,215);assert(!queued);
    generic_fixture(0,0);pointer(1,55,282);changed_data_child=1;pointer(2,55,215);assert(!queued);
    generic_fixture(0,1);pointer(1,55,282);changed_data_child=1;pointer(2,55,215);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);
    put_pointer(belt.bytes,0x3f8+0x1028,&leaf_id);pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);
    put_pointer(belt.bytes,0x3f8+0x1030,view.bytes);pointer(2,55,282);assert(!queued);
    generic_fixture(1,5);pointer(1,55,215);
    put_pointer(belt.bytes,0x3f0+0x1034,&menu);pointer(2,55,282);assert(!queued);
    generic_fixture(1,5);pointer(1,55,215);setting_changed_serial=6;pointer(2,55,282);assert(!queued);
    generic_fixture(1,5);assert(!detail_handle(1,103,215));assert(!detail_handle(2,55,282));
    generic_fixture(1,6);assert(!detail_handle(1,55,215));assert(!detail_handle(2,55,282));
    generic_fixture(0,1);pointer(1,55,215);
    *(float *)(rows[3].bytes+0x37c+0x94)=186.0f;pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);++state.generation;pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);modal=1;pointer(3,55,250);modal=0;pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);foreign_hit=&menu;pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);stale_map=1;pointer(2,55,282);assert(!queued);
    generic_fixture(0,1);pointer(1,55,215);pointer(4,55,215);assert(!detail_handle(2,55,282));assert(!queued);
    for (unsigned char slot=0;slot<4;++slot) {
        generic_fixture(1,5);captured_slot=slot;capture_widget=rows[3].bytes;
        assert(!detail_handle(1,55,215));
        generic_fixture(0,1);pointer(1,55,215);
        captured_slot=slot;capture_widget=rows[3].bytes;pointer(3,55,250);
        capture_widget=NULL;pointer(2,55,282);assert(!queued);
    }
    puts("Generic setting/data gray origins and current rows in both directions, strict taps and stale/capture refusal passed");
}

static void drive_prepare(void *v,uint32_t a) {
    assert(v==view.bytes && (a==14 || a==18));
    assert(!queued);
    action=(int)a;
    ++moves;
    *(uint32_t *)(view.bytes+0x168)=0;
    switch (drive_prep_change) {
    case 1: drive_cursor=0; break;
    case 2: *(uint32_t *)(view.bytes+0x168)=1; break;
    case 3: captured_slot=2; capture_widget=rows[3].bytes; break;
    case 4: stale_map=1; break;
    case 5: ++state.generation; break;
    case 6: drive_child_change=0; break;
    case 7: drive_options[0]=0x70; break;
    case 8: put_pointer((unsigned char *)&tables[0][1],0xec,&menu); break;
    default: break;
    }
}

static int drive_resolver_stub(void *v) {return v==view.bytes;}
static int drive_other_count(void *m,void *p) {return wb_count(m,p);}
static int drive_other_child(void *m,void *p,int i,void **out) {return wb_subitem(m,p,i,out);}

static void drive_fixture(int selected) {
    static void *util_type[2]={NULL,(void *)"15CmnZakoMenuUtil"};
    static void *util_methods[2];
    generic_fixture(0,selected);
    page=DRIVE_PAGE; drive_case=1; blocked=-1;
    drive_cursor=1;drive_count=3;drive_child_change=-1;drive_nested=0;drive_prep_change=0;
    for (int i=0;i<3;++i) drive_options[i]=0x60+i;
    drive_model_root_ptr=identifiers;
    *(uint32_t *)(slots.bytes+16*4+8)=page;
    tag(view.bytes,0,"16ViewRecDriveMode");
    *(uint32_t *)(view.bytes+0x18)=page;
    *(uint32_t *)(view.bytes+0x80)=UINT32_C(0x48ddc71a);
    for (unsigned i=1;i<6;++i) *(uint32_t *)(view.bytes+0x80+4*i)=UINT32_C(0x35cc4d2e);
    *(uint32_t *)(view.bytes+0x130)=UINT32_C(0x420000);
    *(uint32_t *)(view.bytes+0x168)=0;
    put_pointer(view.bytes,0x12c,belt.bytes);
    put_pointer(view.bytes,0x140,&menu);
    put_pointer(view.bytes,0x144,&util);
    put_pointer(view.bytes,0x20,(void *)detail_transform_event);
    put_pointer((unsigned char *)&tables[0][1],0xec,(void *)drive_resolver_stub);
    put_pointer((unsigned char *)&tables[0][1],0xf8,(void *)drive_prepare);
    util_methods[0]=util_type;
    put_pointer(util.bytes,0,&util_methods[1]);
    put_pointer(util.bytes,4,&menu);
    put_pointer(util.bytes,0x2c,belt.bytes);
    model_vt[1+8/4]=(void *)model_root;
    /* Test methods live in this host executable. Inject their offsets from an
     * aligned fixture origin, then use the real derived-base comparisons. */
    const uintptr_t image=UINT32_C(0x10000);
    drive_methods=(drive_method_offsets){
        .view_vtable=(uintptr_t)&tables[0][1]-image,
        .view_resolve=(uintptr_t)drive_resolver_stub-image,
        .view_action=(uintptr_t)drive_prepare-image,
        .view_transform=(uintptr_t)detail_transform_event-image,
        .model_vtable=(uintptr_t)&model_vt[1]-image,
        .model_root=(uintptr_t)model_root-image,
        .model_cursor=(uintptr_t)model_cursor-image,
        .model_count=(uintptr_t)wb_count-image,
        .model_branch=(uintptr_t)model_branch-image,
        .model_child=(uintptr_t)wb_subitem-image
    };
}

static void test_drive_sibling_snapshots(void) {
    int unexpected=0;
    for (int change=0;change<4;++change) {
        drive_fixture(1);
        pointer(1,55,215);pointer(3,82,215);
        if (change==0) drive_child_change=0;
        else if (change==1) drive_options[0]=0x70;
        else drive_prep_change=change+4;
        pointer(2,88,215);
        if (queued || moves!=(change>=2)) {
            fprintf(stderr,"unexpected Drive action after enabled sibling mutation %d: prep=%d release=%d\n",
                    change,moves,queued);
            ++unexpected;
        }
    }
    fflush(stderr);
    assert(!unexpected);
}

static void test_drive_abi(void) {
    for (int change=0;change<10;++change) {
        drive_fixture(1);
        switch (change) {
        case 0: ++drive_methods.view_vtable; break;
        case 1: put_pointer((unsigned char *)&tables[0][1],0xec,&menu); break;
        case 2: put_pointer((unsigned char *)&tables[0][1],0xf8,&menu); break;
        case 3: put_pointer(view.bytes,0x20,&menu); break;
        case 4: ++drive_methods.model_vtable; break;
        case 5: model_vt[1+8/4]=&view; break;
        case 6: model_vt[1+0x1c/4]=&view; break;
        case 7: model_vt[1+0x20/4]=(void *)drive_other_count; break;
        case 8: model_vt[1+0x60/4]=&view; break;
        case 9: model_vt[1+0x64/4]=(void *)drive_other_child; break;
        }
        /* Use the real input path for view mismatches. A direct branch
         * read checks model methods that the unchanged primary path calls. */
        if (change<=3) {
            pointer(1,55,215);pointer(2,88,215);
        } else {
            detail_hit row;
            drive_branch snapshot;
            assert(detail_hit_at(view.bytes,page,55,215,&row));
            assert(!drive_branch_read(&row,&snapshot));
        }
        assert(!queued && !moves);
    }

    drive_fixture(1);
    pointer(1,55,215);pointer(3,82,215);
    model_vt[1+0x64/4]=(void *)drive_other_child;
    pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);drive_prep_change=8;
    pointer(1,55,215);pointer(2,88,215);
    assert(!queued && moves==1);
    puts("Drive view and model RVA mismatches refuse before native action or release");
}

static void test_drive_horizontal(void) {
    for (int dir=-1;dir<=1;dir+=2) {
        drive_fixture(1);
        pointer(1,55,215); pointer(3,55+17*dir,216); pointer(3,55+27*dir,217);
        assert(!queued && !moves);
        pointer(2,55+32*dir,216);
        assert(queued==1 && moves==1 && action==(dir<0?18:14));
        assert(event_id==DRIVE_EVENT+(dir<0?6u:7u) && event_source==rows[3].bytes+0x37c);
        assert(!a7m3_fnq_detail_has_pending() && !detail_handle(2,55,215));
        drive_fixture(1);
        pointer(1,55,215); pointer(2,55+31*dir,215);
        assert(!queued && !moves);
    }

    drive_fixture(0);
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(0);
    pointer(1,55,282);pointer(2,88,282);assert(!queued && !moves);
    drive_fixture(1);drive_nested=1;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);blocked=0x61;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);drive_count=2;blocked=0x60;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);drive_model_root_ptr=&leaf_id;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);put_pointer(util.bytes,4,&view);
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);put_pointer(util.bytes,0x2c,&view);
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);*(uint32_t *)(view.bytes+0x84)=0;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    drive_fixture(1);*(uint32_t *)(view.bytes+0x168)=1;
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);

    for (int change=1;change<=12;++change) {
        drive_fixture(1);
        pointer(1,55,215);pointer(3,82,215);
        switch (change) {
        case 1: drive_cursor=2; break;
        case 2: drive_options[1]=0x70; break;
        case 3: drive_child_change=1; break;
        case 4: ++state.generation; break;
        case 5: foreign_hit=&menu; break;
        case 6: *(float *)(rows[3].bytes+0x37c+0x98)=69.0f; break;
        case 7: ++raw_selected; break;
        case 8: modal=1; break;
        case 9: stale_map=1; break;
        case 10: *(uint32_t *)(view.bytes+0x130)=UINT32_C(0x420001); break;
        case 11: blocked=0x62; break;
        case 12: *(uint32_t *)(view.bytes+4)=2; break;
        }
        pointer(2,88,215);
        assert(!queued && !moves);
    }
    for (int change=1;change<=5;++change) {
        drive_fixture(1);drive_prep_change=change;
        pointer(1,55,215);pointer(2,88,215);
        assert(!queued && moves==1 && !detail_handle(2,55,215));
    }
    for (unsigned char slot=0;slot<4;++slot) {
        drive_fixture(1);captured_slot=slot;capture_widget=rows[3].bytes;
        assert(!detail_handle(1,55,215));
        drive_fixture(1);pointer(1,55,215);pointer(3,82,215);
        captured_slot=slot;capture_widget=rows[3].bytes;pointer(3,83,215);
        capture_widget=NULL;pointer(2,88,215);assert(!queued && !moves);
    }
    drive_fixture(1);
    pointer(1,55,215);pointer(3,88,215);pointer(3,22,215);pointer(2,88,215);
    assert(!queued && !moves);
    drive_fixture(1);
    pointer(1,55,215);pointer(3,88,215);pointer(3,93,215);pointer(2,88,215);
    assert(!queued && !moves);
    drive_fixture(1);
    pointer(1,55,215);pointer(3,82,215);pointer(2,88,240);
    assert(!queued && !moves);
    drive_fixture(1);
    pointer(1,55,215);pointer(3,82,215);pointer(3,82,282);pointer(2,88,215);
    assert(!queued && !moves);
    drive_fixture(1);
    pointer(1,55,215);pointer(3,82,215);pointer(4,82,215);
    assert(!detail_handle(2,88,215) && !queued && !moves);
    drive_fixture(1);
    pointer(1,55,215);pointer(3,55,242);pointer(2,55,282);
    assert(queued==1 && event_id==DRIVE_EVENT+4u && !moves);
    generic_fixture(0,1);
    pointer(1,55,215);pointer(2,88,215);assert(!queued && !moves);
    puts("Drive exact selected-row horizontal preparation and release, separate primary navigation and cancellation passed");
}

int main(void) {
    assert(test_hits()==0);
    test_drive_sibling_snapshots();
    test_drive_abi();
    test_drive_horizontal();
    init();pointer(1,55,282);pointer(2,55,282);
    assert(moves==1 && action==1 && !queued && detail_pending.active);
    settle();assert(queued==1 && event_id==0x130d3003 && !detail_pending.active);
    a7m3_fnq_detail_tick();assert(queued==1);
    init();pointer(1,55,282);pointer(2,55,282);selected_style=1;
    raw_selected=1;raw_start=-2;current_model=1;clock_us+=10000;a7m3_fnq_detail_tick();
    assert(queued==1 && !detail_pending.active);selected_style=0;
    init();pointer(1,55,282);pointer(2,55,282);
    raw_selected=19;raw_start=16;current_model=2;a7m3_fnq_detail_tick();
    assert(!queued);current_model=1;a7m3_fnq_detail_tick();assert(queued==1);
    init();wb_nested=1;pointer(1,55,282);pointer(2,55,282);
    raw_selected=19;raw_start=16;current_model=1;a7m3_fnq_detail_tick();assert(!queued);
    current_model=leaf_id;a7m3_fnq_detail_tick();assert(queued==1);
    init();pointer(1,55,282);pointer(3,55,249);pointer(2,55,215);
    assert(moves==1 && action==1 && !queued && !detail_pending.active);
    settle();assert(!queued);pointer(1,55,215);pointer(2,55,282);assert(action==0 && moves==2);
    settle();assert(raw_selected==18 && !queued);
    init();pointer(1,102,288);pointer(2,102,200);assert(action==1 && !queued);
    init();pointer(1,55,282);pointer(3,200,255);pointer(2,55,212);assert(!moves && !queued);
    init();pointer(1,55,282);pointer(2,100,280);assert(!moves && !queued);
    init();blocked=1;assert(!detail_handle(1,55,282));pointer(1,55,215);pointer(2,55,144);assert(!moves);
    init();pointer(1,55,215);pointer(2,55,282);assert(!moves && !queued);
    init();pointer(1,55,282);pointer(2,55,282);modal=1;settle();assert(!queued && !detail_pending.active);
    init();pointer(1,55,282);pointer(2,55,282);clock_us=800000;settle();assert(!queued && !detail_pending.active);
    init();pointer(1,55,282);pointer(2,55,282);pointer(1,55,215);
    settle();assert(!queued && !detail_pending.active);
    init();page=0x4b;*(uint32_t *)(slots.bytes+16*4+8)=page;
    tag(view.bytes,0,"13ViewFocusMode");
    pointer(1,55,282);pointer(3,55,247);pointer(2,55,215);
    assert(!moves && queued==1 && event_id==0x1304b002 && !detail_pending.active);
    raw_selected=19;raw_start=16;pointer(1,55,215);pointer(2,55,282);
    assert(!moves && queued==2 && event_id==0x1304b001 && !detail_pending.active);
    raw_selected=18;raw_start=15;pointer(1,55,282);pointer(2,55,282);
    assert(queued==3 && event_id==0x1304b002 && detail_pending.active);
    raw_selected=19;raw_start=16;clock_us+=10000;a7m3_fnq_detail_tick();
    assert(queued==4 && event_id==0x1304b003 && !detail_pending.active);
    blocked=1;pointer(1,55,215);pointer(2,55,215);assert(queued==4);
    blocked=-1;tag(view.bytes,0,"7Unknown");assert(!detail_handle(1,55,215));
    page=0x99;*(uint32_t *)(slots.bytes+16*4+8)=page;tag(view.bytes,0,"17ViewCreativeStyle");
    pointer(1,55,215);pointer(2,55,282);assert(queued==5 && event_id==0x13099003);
    stale_map=1;pointer(1,55,215);pointer(2,55,282);assert(queued==5 && !detail_pending.active);stale_map=0;
    init();page=0x4b;*(uint32_t *)(slots.bytes+16*4+8)=page;tag(view.bytes,0,"13ViewFocusMode");
    blocked=1;pointer(1,55,215);pointer(2,55,145);assert(queued==1 && event_id==0x1304b002 && !detail_pending.active);
    pointer(1,55,282);pointer(2,55,282);assert(queued==1);
    pointer(1,55,215);pointer(2,55,282);assert(queued==2 && event_id==0x1304b001);
    init();detail_tid=0;assert(!detail_handle(1,55,215));a7m3_fnq_detail_tick();assert(detail_tid==tid);
    page=0x4b;*(uint32_t *)(slots.bytes+16*4+8)=page;tag(view.bytes,0,"13ViewFocusMode");
    foreign_hit=&menu;assert(!detail_handle(1,55,215));foreign_hit=&belt;
    pointer(1,55,282);pointer(2,55,215);assert(queued==1);foreign_hit=NULL;
    init();
    static store base_menu,setting_menu;
    static void *base_vt[2],*setting_vt[2],*base_type[2],*setting_type[2];
    base_type[1]="12ViewBaseMenu";setting_type[1]="15ViewSettingMenu";
    base_vt[0]=base_type;setting_vt[0]=setting_type;
    put_pointer(base_menu.bytes,0,&base_vt[1]);put_pointer(setting_menu.bytes,0,&setting_vt[1]);
    memcpy(slots.bytes+16*6,slots.bytes+16*4,16);
    put_pointer(slots.bytes,16*4+4,&base_menu);*(uint32_t *)(slots.bytes+16*4+8)=0x11;
    put_pointer(slots.bytes,16*5+4,&setting_menu);*(uint32_t *)(slots.bytes+16*5+8)=0xaf;
    *(uint32_t *)manager.bytes=7;
    pointer(1,55,282);pointer(2,55,215);assert(moves==1);
    setting_type[1]="11ViewUnknown";assert(!detail_handle(1,55,282));
    test_gray_navigation();
    test_popups();
    test_date_rows();
    test_dst_popup_timeout();
    test_date_format_popup();
    test_date_fields();
    test_date_footer();
    test_date_editor_blank();
    test_date_editor_lower_menu();
    puts("verified vertical row identity, native FocusMode and framework events, WB delayed confirmation, modal, gray and gesture refusal");
    return 0;
}

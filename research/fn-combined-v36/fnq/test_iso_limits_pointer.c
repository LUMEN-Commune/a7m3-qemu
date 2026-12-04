#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define FNQ_DIALOG 7

typedef struct { float x, y; } point;
typedef struct { void *view,*belt; uint32_t page; int logical; } detail_hit;
typedef struct { int value; void *node; } detail_key;

static _Alignas(8) unsigned char view[0x2b4],belt[0x400],util[0x50],layer[0x100];
static _Alignas(8) unsigned char widgets[7][0x1c8],system[8],root[8],foreign[8],child[8],auto_item[8];
static uintptr_t base;
static int tid,owner,modal,foreground,wrong_menu,wrong_class,bad_hit,hit_kind,bad_action,bad_resolver;
static int popup_seen,popup_claim,previous_resets,fallthrough,auto_proc,native_steps;
static int replace_arrow,replace_auto_node,bad_layer_class;
static int press_steps,horizontal_checks,deny_horizontal,press_does_not_clear,press_changes_focus,press_takes_capture;
static uint32_t active_page,bad_event_key,last_action,detail_diag[16];
static unsigned captures;

static uint32_t read_u32(const void *p,size_t off){
    uint32_t value;
    memcpy(&value,(const unsigned char *)p+off,sizeof value);
    return value;
}
static unsigned char read_u8(const void *p,size_t off){
    return *((const unsigned char *)p+off);
}
static void word(void *p,size_t off,uint32_t value){
    memcpy((unsigned char *)p+off,&value,sizeof value);
}
static void ptr(void *p,size_t off,void *value){
    memcpy((unsigned char *)p+off,&value,sizeof value);
}
static void pixels(void *p,float x,float y,float w,float h){
    const float rect[]={x,y,w,h};
    memcpy((unsigned char *)p+0x90,rect,sizeof rect);
}
static void set_focus(uint32_t focus){
    word(view,0x18c,focus);
    widgets[0][0x1c0]=focus==1;
    widgets[1][0x1c0]=focus==2;
}
static void stock_move(void *object,uint32_t action){
    assert(object==view && action);
    if(action==21){
        assert(!native_steps && !press_steps);
        ++press_steps;
        word(view,0x2a4,0);
        if(!press_does_not_clear) view[0x2a8]=0;
        if(press_changes_focus) set_focus(2);
        if(press_takes_capture) captures=4;
        return;
    }
    assert(press_steps==1 && !view[0x2a8]);
    ++native_steps;
    last_action=action;
    const uint32_t focus=read_u32(view,0x18c);
    if(action==22 || action==9){
        assert(horizontal_checks==1 && !deny_horizontal);
        view[0x2a8]=1;
        if(action==22) set_focus(focus==2?0:focus+1);
        else set_focus(focus==0?2:focus-1);
    }
    else {
        assert((focus==1 || focus==2) && (action==4 || action==5));
        void *w=widgets[focus-1];
        const uint32_t index=read_u32(w,0x1bc), count=read_u32(w,0x1c4);
        if(action==4 && index+1<count) word(w,0x1bc,index+1);
        if(action==5 && index) word(w,0x1bc,index-1);
    }
}
static void *detail_field(void *p,size_t off){
    if((uintptr_t)p==base+0x293b20){
        if(off==0xec) return bad_resolver?foreign:(void *)(base+0x1b826du);
        assert(off==0xf8);
        return bad_action?foreign:(void *)(uintptr_t)&stock_move;
    }
    void *value;
    memcpy(&value,(unsigned char *)p+off,sizeof value);
    return value;
}
static int native_tid(void){return tid;}
static int detail_owner(void){return owner;}
static int modal_blocks_base(void){return modal;}
static void detail_reset(void){++previous_resets;}
static void *detail_scan_view_with_menu(uint32_t *page,int scan,void **menu){
    assert(scan==1);
    *menu=wrong_menu?foreign:NULL;
    *page=active_page;
    return foreground?view:NULL;
}
static int named(void *p,const char *name){
    if(!p || (wrong_class && p==widgets[1])) return 0;
    if(p==view) return !strcmp(name,"18ViewIsoSensitivity");
    if((uintptr_t)p==base+0x2a4e58) return !strcmp(name,"21CmnViewProcessDataMgr");
    if(p==util) return !strcmp(name,"18CmnSettingNodeUtil");
    if(p==belt) return !strcmp(name,"22PAS_MenuSelectBeltZako");
    if(p==layer) return !bad_layer_class && !strcmp(name,"N2ux6wgtsys10WidgetNodeE");
    if(p==widgets[5] || p==widgets[6]) return !strcmp(name,"8PAS_Icon");
    for(unsigned i=0;i<5;++i)
        if(p==widgets[i]) return !strcmp(name,"17PAS_BtnComboLabel");
    return 0;
}
static uint32_t detail_transform_event(void *p,uint32_t key){
    assert(p==view);
    if(key==bad_event_key) return 0;
    switch(key){
    case 0x15010091:
    case 0x150100a1:
    case 0x15010071:
    case 0x15010081:return 0x13067013;
    case 0x15010092:return 0x13067003;
    case 0x150100a2:return 0x13067004;
    case 0x15010072:return 0x13067005;
    case 0x15010082:return 0x13067006;
    default:assert(0);return 0;
    }
}

static uint32_t wrong_widget_key;
static void *view_widget(void *p,uint32_t key){
    assert(p==view);
    if(key==wrong_widget_key) return widgets[2];
    switch(key){
    case 0x984516c0:return layer;
    case 0xdcaeb587:return belt;
    case 0x6b6dbbaf:return widgets[0];
    case 0x0e15304a:return widgets[1];
    case 0xc8c64714:return widgets[2];
    case 0xb0bca4e5:return widgets[3];
    case 0x3e2874a8:return widgets[4];
    case 0x807a1da9:return widgets[replace_arrow?6:5];
    default:assert(0);return 0;
    }
}
static int detail_layout(void *p,uint32_t page,detail_hit *out){
    assert(p==view && page==0x67 && out);
    *out=(detail_hit){view,belt,page,0};
    return 1;
}
static int detail_current_row(const detail_hit *layout,detail_hit *out){
    assert(layout->view==view);
    *out=*layout;
    return 1;
}
static int detail_key_for(const detail_hit *row,int selected,detail_key *out){
    assert(row->logical==0 && selected==1);
    *out=(detail_key){auto_proc,replace_auto_node?foreign:auto_item};
    return 1;
}
static int detail_selected_visible(const detail_hit *row){return row->view==view;}
static void *widget_system(void){return system;}
static void *wrong_parent;
static void *widget_parent(void *p){
    if(p==child) return widgets[0];
    if(p==wrong_parent) return foreign;
    for(unsigned i=0;i<7;++i)
        if(p==widgets[i]) return layer;
    return NULL;
}
static int widget_hit(void *p,const point *pos){
    float r[4];memcpy(r,(unsigned char *)p+0x90,sizeof r);
    return !bad_hit && pos->x>=r[0] && pos->x<r[0]+r[2] &&
        pos->y>=r[1] && pos->y<r[1]+r[3];
}
static int detail_contains(void *parent,void *p){
    while(p){
        if(p==parent) return 1;
        p=widget_parent(p);
    }
    return 0;
}
static int get_display(void *p){return read_u8(p,0x15c);}
static void *get_capture(void *p,unsigned char slot){
    assert(p==system && slot<4);
    return (captures&(1u<<slot))?foreign:NULL;
}
static void *find_hit(void *p,float x,float y,uint32_t slot){
    assert(p==system && slot==0);
    if(hit_kind==1) return layer;
    if(hit_kind==2) return child;
    if(hit_kind==3) return foreign;
    if(hit_kind==4) return widgets[2];
    if(hit_kind==5) return NULL;
    if(y>=350) return x<381?widgets[0]:widgets[1];
    return NULL;
}
static struct {
    struct {
        void *(*widget_system)(void);
        void *(*widget_parent)(void *);
        int (*get_display)(void *);
        void *(*get_capture)(void *,unsigned char);
        void *(*find_hit)(void *,float,float,uint32_t);
    } ops;
    uint32_t generation,select_count;
    int active_kind;
} state={{widget_system,widget_parent,get_display,get_capture,find_hit},1,0,0};

static int iso_limit_native_horizontal_allowed(void *p,uintptr_t view_module_base){
    assert(p==view && view_module_base==base && press_steps==1 && !view[0x2a8]);
    ++horizontal_checks;
    return !deny_horizontal;
}

#include "iso_limits_pointer.c"

static void date_reset(void){}
static void wb_reset(void){}
static int wb_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static void style_reset(void){}
static int style_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static void scale_reset(void){}
static int popup_pointer(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;
    return popup_claim && tid==owner;
}
static int date_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static int scale_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static int detail_handle(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;++fallthrough;return 0;
}
static int caution_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
#include "detail_dispatch.h"

static void fixture(uint32_t focus){
    base=(uintptr_t)&stock_move-0x1bb733u;
    memset(view,0,sizeof view);
    memset(widgets,0,sizeof widgets);
    active_page=0x67;
    tid=owner=foreground=1;
    modal=wrong_menu=wrong_class=bad_hit=hit_kind=bad_action=bad_resolver=popup_seen=popup_claim=0;
    replace_arrow=replace_auto_node=bad_layer_class=0;
    previous_resets=fallthrough=native_steps=0;
    press_steps=horizontal_checks=deny_horizontal=press_does_not_clear=press_changes_focus=press_takes_capture=0;
    last_action=wrong_widget_key=bad_event_key=captures=0;
    wrong_parent=NULL;
    auto_proc=125;
    state.generation=100;
    state.select_count=0;
    state.active_kind=0;
    ptr(view,0,(void *)(base+0x293b20u));
    word(view,4,1);
    word(view,0x18,0x67);
    ptr(view,0x20,(void *)(base+0x1b7a31u));
    ptr(view,0x184,belt);
    ptr(view,0x290,(void *)(base+0x2a7608u));
    ptr(view,0x294,util);
    ptr(view,0x2ac,(void *)(base+0x2a4e58u));
    ptr(util,0xc,root);
    ptr(belt,0x3ec,root);
    ptr(layer,0x1c,layer);
    layer[0x20]=0x0a;
    layer[0x21]=0;
    pixels(layer,0,0,640,480);
    for(unsigned i=0;i<7;++i){
        ptr(widgets[i],0x1c,widgets[i]);
        word(widgets[i],0x14c,0x67);
        widgets[i][0x21]=i<2?0:i<5?3:2;
        widgets[i][0x15c]=i<2 || i>=5;
        word(widgets[i],0x1c4,34);
    }
    pixels(widgets[0],137,350,244,76);
    pixels(widgets[1],381,350,244,76);
    pixels(widgets[5],118,195,21,38);
    pixels(widgets[6],118,195,21,38);
    widgets[5][0x20]=widgets[6][0x20]=0x08;
    word(widgets[0],0x1bc,1);
    word(widgets[1],0x1bc,21);
    set_focus(focus);
    iso_limit_reset();
}

static void contact(int x0,int y0,int x1,int y1,uint32_t action){
    assert(component_detail_pointer(1,x0,y0));
    assert(component_detail_pointer(3,x1,y1));
    assert(!native_steps && !press_steps && !horizontal_checks);
    assert(component_detail_pointer(2,x1,y1));
    assert(!iso_limit_touch.active);
    assert(last_action==action && native_steps==(action!=0) && state.select_count==(action!=0));
    assert(press_steps==(action!=0) && horizontal_checks==(action==9 || action==22));
    assert(!component_detail_pointer(2,x1,y1) && native_steps==(action!=0));
}

static void refuse(int scenario){
    switch(scenario){
    case 0:active_page=0x66;break;
    case 1:tid=2;break;
    case 2:modal=1;break;
    case 3:foreground=0;break;
    case 4:wrong_menu=1;break;
    case 5:state.active_kind=FNQ_DIALOG;break;
    case 6:popup_seen=1;break;
    case 7:word(view,4,2);break;
    case 8:word(view,0x18c,3);break;
    case 9:wrong_class=1;break;
    case 10:bad_event_key=0x15010092;break;
    case 11:bad_hit=1;break;
    case 12:hit_kind=3;break;
    case 13:hit_kind=4;break;
    case 14:hit_kind=5;break;
    case 15:wrong_widget_key=0xe15304a;break;
    case 16:wrong_parent=widgets[1];break;
    case 17:ptr(view,0x2ac,foreign);break;
    case 18:ptr(view,0x290,foreign);break;
    case 19:ptr(belt,0x3ec,foreign);break;
    case 20:widgets[0][0x1c0]=0;break;
    case 21:widgets[1][0x15c]=0;break;
    case 22:widgets[2][0x15c]=1;break;
    case 23:pixels(widgets[1],380.9f,350,244,76);break;
    case 24:word(widgets[1],0x1bc,34);break;
    case 25:widgets[0][0x21]=2;break;
    case 26:ptr(widgets[0],0x1c,widgets[1]);break;
    case 27:word(view,0x2a4,1);break;
    case 28:word(view,0x18,0x99);break;
    case 29:pixels(layer,0,0,639,480);break;
    case 30:bad_action=1;break;
    case 31:bad_resolver=1;break;
    case 32:bad_event_key=0x15010091;break;
    case 33:view[0x2a8]=2;break;
    case 34:view[0x2a7]=1;break;
    case 35:view[0x2a9]=1;break;
    case 36:view[0x2b0]=1;break;
    default:assert(0);
    }
}

static void verify_arrow(void){
    /* This exact mode-2 arrow passed local stock hit, with a NULL global hit. */
    fixture(0);
    const uint32_t first_probe=iso_limit_arrow_probe.serial;
    contact(129,215,129,215,22);
    assert(read_u32(view,0x18c)==1 && view[0x2a8]==1);
    assert(read_u32(widgets[0],0x1bc)==1 && read_u32(widgets[1],0x1bc)==21);
    assert(iso_limit_arrow_probe.serial==first_probe+1 && iso_limit_arrow_probe.stage==ISO_ARROW_HIT_ALLOWED);
    assert(iso_limit_arrow_probe.hit==0 && iso_limit_arrow_probe.arrow==(uint32_t)(uintptr_t)widgets[5]);
    fixture(0);view[0x2a8]=1;contact(129,215,129,215,22);
    assert(read_u32(view,0x18c)==1 && view[0x2a8]==1);
    fixture(0);contact(125,214,132,218,22);
    assert(read_u32(view,0x18c)==1 && view[0x2a8]==1);

    for(int conflicting_hit=1;conflicting_hit<=4;++conflicting_hit){
        fixture(0);hit_kind=conflicting_hit;
        assert(!component_detail_pointer(1,129,215) && !native_steps && !press_steps);
        assert(iso_limit_arrow_probe.hit!=0 && iso_limit_arrow_probe.stage==ISO_ARROW_HIT_REFUSED);
    }
    fixture(0);hit_kind=3;
    assert(!component_detail_pointer(1,129,215) && !native_steps && !press_steps);
    assert(iso_limit_arrow_probe.hit==(uint32_t)(uintptr_t)foreign &&
           iso_limit_arrow_probe.stage==ISO_ARROW_HIT_REFUSED);
    fixture(0);bad_hit=1;
    assert(!component_detail_pointer(1,129,215) && !press_steps);
    assert(iso_limit_arrow_probe.stage==ISO_ARROW_GEOMETRY_REFUSED);
    fixture(0);auto_proc=50;
    assert(!component_detail_pointer(1,129,215) && !native_steps);
    assert(iso_limit_arrow_probe.stage==ISO_ARROW_LAYOUT);
    fixture(0);assert(!component_detail_pointer(1,480,391));

    for(int reason=0;reason<18;++reason){
        fixture(0);
        assert(component_detail_pointer(1,129,215));
        switch(reason){
        case 0:hit_kind=3;break;
        case 1:hit_kind=4;break;
        case 2:layer[0x20]=0x08;break;
        case 3:layer[0x21]=2;break;
        case 4:ptr(layer,0x1c,foreign);break;
        case 5:bad_layer_class=1;break;
        case 6:replace_arrow=1;break;
        case 7:wrong_parent=widgets[5];break;
        case 8:widgets[5][0x15c]=0;break;
        case 9:widgets[5][0x20]=0;break;
        case 10:wrong_menu=1;break;
        case 11:popup_seen=1;break;
        case 12:modal=1;break;
        case 13:replace_auto_node=1;break;
        case 14:++state.generation;break;
        case 15:foreground=0;break;
        case 16:pixels(widgets[5],118,195,22,38);break;
        case 17:set_focus(1);break;
        }
        assert(component_detail_pointer(2,129,215) && !native_steps && !press_steps);
    }
    fixture(0);assert(component_detail_pointer(1,129,215));
    hit_kind=3;assert(component_detail_pointer(3,129,215));
    hit_kind=0;assert(component_detail_pointer(2,129,215) && !native_steps && !press_steps);
    fixture(0);assert(component_detail_pointer(1,129,215));
    assert(component_detail_pointer(3,140,215));
    assert(component_detail_pointer(2,129,215) && !native_steps && !press_steps);
    for(unsigned capture=0;capture<4;++capture){
        fixture(0);captures=1u<<capture;
        assert(!component_detail_pointer(1,129,215) && !native_steps && !press_steps);
        fixture(0);assert(component_detail_pointer(1,129,215));
        captures=1u<<capture;
        assert(component_detail_pointer(2,129,215) && !native_steps && !press_steps);
    }
    fixture(0);assert(component_detail_pointer(1,129,215));
    assert(component_detail_pointer(4,129,215));
    assert(!component_detail_pointer(2,129,215) && !native_steps && !press_steps);
    fixture(0);layer[0x20]=0x08;
    assert(!component_detail_pointer(1,129,215) && !native_steps && !press_steps);
    fixture(0);widgets[5][0x21]=1;
    assert(!component_detail_pointer(1,129,215) && !native_steps && !press_steps);
}

int main(void){
    verify_arrow();
    fixture(1);contact(480,390,480,390,22);assert(read_u32(view,0x18c)==2);
    assert(read_u32(widgets[0],0x1bc)==1 && read_u32(widgets[1],0x1bc)==21);
    fixture(2);contact(275,390,275,390,9);assert(read_u32(view,0x18c)==1);
    fixture(1);view[0x2a8]=1;contact(480,390,480,390,22);
    assert(read_u32(view,0x18c)==2 && view[0x2a8]==1);
    fixture(2);view[0x2a8]=1;contact(275,390,275,390,9);
    assert(read_u32(view,0x18c)==1 && view[0x2a8]==1);
    fixture(1);contact(275,390,275,390,0);
    fixture(1);view[0x2a8]=1;contact(275,390,275,390,0);
    assert(view[0x2a8]==1 && read_u32(widgets[0],0x1bc)==1);
    fixture(2);contact(480,390,480,390,0);
    fixture(1);hit_kind=1;contact(381,390,381,390,22);
    fixture(2);hit_kind=2;contact(275,390,275,390,9);
    fixture(1);contact(320,390,425,390,22);assert(read_u32(view,0x18c)==2);
    fixture(2);contact(460,390,365,390,9);assert(read_u32(view,0x18c)==1);
    fixture(1);contact(330,390,245,390,9);assert(!read_u32(view,0x18c));
    fixture(2);contact(480,390,545,390,22);assert(!read_u32(view,0x18c));
    for(uint32_t focus=1;focus<=2;++focus){
        const int x=focus==1?265:500;
        fixture(focus);view[0x2a8]=1;contact(x,405,x,370,5);
        assert(read_u32(widgets[focus-1],0x1bc)==(focus==1?0u:20u));
        fixture(focus);view[0x2a8]=1;contact(x,370,x,405,4);
        assert(read_u32(widgets[focus-1],0x1bc)==(focus==1?2u:22u));
    }
    fixture(1);word(widgets[0],0x1bc,0);contact(280,405,280,370,5);
    assert(read_u32(widgets[0],0x1bc)==0);
    fixture(2);word(widgets[1],0x1bc,33);contact(500,370,500,405,4);
    assert(read_u32(widgets[1],0x1bc)==33);
    fixture(1);contact(480,405,480,370,0);
    fixture(1);contact(280,372,318,409,0);
    fixture(1);contact(280,390,303,390,0);

    for(int scenario=0;scenario<37;++scenario){
        fixture(1);refuse(scenario);
        assert(!component_detail_pointer(1,280,390) && !native_steps && !press_steps);
    }
    for(unsigned capture=0;capture<4;++capture){
        fixture(1);captures=1u<<capture;
        assert(!component_detail_pointer(1,280,390) && !native_steps);
        fixture(1);assert(component_detail_pointer(1,280,390));
        captures=1u<<capture;assert(component_detail_pointer(3,320,390));
        captures=0;assert(component_detail_pointer(2,320,390) && !native_steps);
    }
    for(int scenario=2;scenario<37;++scenario){
        fixture(1);assert(component_detail_pointer(1,280,390));
        refuse(scenario);
        assert(component_detail_pointer(2,430,390) && !native_steps && !press_steps);
    }
    for(unsigned char original=0;original<2;++original){
        fixture(1);view[0x2a8]=original;assert(component_detail_pointer(1,280,390));
        view[0x2a8]=1u-original;
        assert(component_detail_pointer(3,320,390));
        view[0x2a8]=original;
        assert(component_detail_pointer(2,430,390) && !native_steps && !press_steps);
    }
    fixture(1);deny_horizontal=1;view[0x2a8]=1;
    assert(component_detail_pointer(1,480,390) && component_detail_pointer(2,480,390));
    assert(press_steps==1 && horizontal_checks==1 && !native_steps && read_u32(view,0x18c)==1 && !view[0x2a8]);
    fixture(1);press_does_not_clear=1;view[0x2a8]=1;
    assert(component_detail_pointer(1,480,390) && component_detail_pointer(2,480,390));
    assert(press_steps==1 && !horizontal_checks && !native_steps && !state.select_count);
    fixture(1);press_changes_focus=1;
    assert(component_detail_pointer(1,480,390) && component_detail_pointer(2,480,390));
    assert(press_steps==1 && !horizontal_checks && !native_steps && !state.select_count);
    fixture(1);press_takes_capture=1;
    assert(component_detail_pointer(1,480,390) && component_detail_pointer(2,480,390));
    assert(press_steps==1 && !horizontal_checks && !native_steps && !state.select_count);
    fixture(1);assert(component_detail_pointer(1,280,390));
    ++state.generation;assert(component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    set_focus(2);assert(component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    word(widgets[0],0x1bc,2);assert(component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    assert(component_detail_pointer(3,640,390));
    assert(component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    assert(component_detail_pointer(4,430,390));
    assert(!component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    popup_claim=popup_seen=1;
    assert(component_detail_pointer(3,430,390) && !iso_limit_touch.active);
    popup_claim=popup_seen=0;
    assert(!component_detail_pointer(2,430,390) && !native_steps);
    fixture(1);assert(component_detail_pointer(1,280,390));
    tid=2;assert(!component_detail_pointer(2,430,390) && !native_steps && iso_limit_touch.active);
    tid=1;assert(component_detail_pointer(4,430,390) && !iso_limit_touch.active);

    puts("ISO AUTO arrow: original local hit plus stable NULL global hit, sibling/foreign/modal/capture "
         "refusal, layer flags and identity, replacement and cancellation passed");
    puts("ISO limits: original press/predicate/release order, stable transient 0/1, exactly one effect, "
         "two taps, four native directions, both edges, 37 start guards, captures 0-3, "
         "cancellation passed");
    return 0;
}

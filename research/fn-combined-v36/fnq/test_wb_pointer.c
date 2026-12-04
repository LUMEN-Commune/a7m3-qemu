#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FNQ_DIALOG 7
typedef struct {float x,y;} point;
typedef struct {void *view,*belt;uint32_t page;int logical;} detail_hit;
typedef struct {int value;void *node;} detail_key;
static _Alignas(8) unsigned char view[0x200],vt[0x100],model[8],util[8],layer[0x200];
static _Alignas(8) unsigned char widgets[9][0x200],system[8],foreign[8],belt[8],selected[8];
static int tid,owner,modal,popup_seen,popup_claim,foreground,menu,wrong_class,wrong_parent;
static int bad_local_hit,hit_kind,stale_transform,selected_ok,resets,queued;
static unsigned captures;
static uint32_t detail_diag[16],last_event;
static void *last_widget;
static uint32_t read_u32(const void *p,size_t off){uint32_t n;memcpy(&n,(const char *)p+off,4);return n;}
static unsigned char read_u8(const void *p,size_t off){return *((const unsigned char *)p+off);}
static void word(void *p,size_t off,uint32_t n){memcpy((char *)p+off,&n,4);}
static void ptr(void *p,size_t off,void *q){memcpy((char *)p+off,&q,sizeof q);}
static void *detail_field(void *p,size_t off){void *q;memcpy(&q,(char *)p+off,sizeof q);return q;}
static void rect(void *p,float x,float y,float w,float h){float r[]={x,y,w,h};memcpy((char *)p+0x90,r,sizeof r);}
static int native_tid(void){return tid;}
static int detail_owner(void){return owner;}
static int modal_blocks_base(void){return modal;}
static void detail_reset(void){++resets;}
static void *detail_scan_view_with_menu(uint32_t *page,int kind,void **outer){
    assert(kind==1);*page=0xd3;*outer=menu?foreign:NULL;return foreground?view:NULL;
}
static int named(void *p,const char *name){
    if(!p || (wrong_class && p==layer))return 0;
    if(p==view)return !strcmp(name,"16ViewWhiteBalance");
    if(p==model)return !strcmp(name,"15CmnViewMenuData");
    if(p==layer)return !strcmp(name,"N2ux6wgtsys10WidgetNodeE");
    if(p==widgets[1])return !strcmp(name,"17PAS_BtnComboLabel");
    if(p==widgets[3] || p==widgets[8])return !strcmp(name,"11PAS_WbShift");
    for(unsigned i=0;i<8;++i)if(p==widgets[i])return !strcmp(name,"8PAS_Icon");
    return 0;
}
static uint32_t detail_transform_event(void *p,uint32_t key){
    assert(p==view);if(stale_transform)return 0;
    switch(key){case 0x15010072:return 0x130d3001;case 0x15010082:return 0x130d3002;
    case 0x150100a2:return 0x130d3004;case 0x15010092:return 0x130d3005;default:assert(0);return 0;}
}
static void *view_widget(void *p,uint32_t key){
    assert(p==view);
    switch(key){case 0x984516c0:return layer;
    case 0x90e28155:case 0x3ab065b7:case 0xa7f353c1:return NULL;
    case 0x807c1da9:return widgets[0];case 0xc8c64714:return widgets[1];
    case 0x1b4ad21c:return widgets[read_u32(view,4)==2?2:5];
    case 0xd2edab45:return widgets[3];case 0x48901923:return widgets[4];
    case 0xeb378dbe:return widgets[6];case 0x03412fed:return widgets[7];case 0xd2edab44:return widgets[8];
    default:assert(0);return NULL;}
}
static int detail_layout(void *p,uint32_t page,detail_hit *out){assert(p==view && page==0xd3);*out=(detail_hit){view,belt,page,0};return 1;}
static int detail_current_row(const detail_hit *a,detail_hit *b){*b=*a;return 1;}
static int detail_key_for(const detail_hit *p,int is_selected,detail_key *out){assert(p->view==view && is_selected);*out=(detail_key){123,selected};return selected_ok;}
static int detail_selected_visible(const detail_hit *p){return p->view==view && selected_ok;}
static void *widget_system(void){return system;}
static void *widget_parent(void *p){for(unsigned i=0;i<9;++i)if(p==widgets[i])return wrong_parent?foreign:layer;return NULL;}
static int get_display(void *p){return read_u8(p,0x15c);}
static void *get_capture(void *p,unsigned char slot){assert(p==system && slot<4);return captures&(1u<<slot)?foreign:NULL;}
static int widget_hit(void *p,const point *q){float r[4];memcpy(r,(char *)p+0x90,sizeof r);return !bad_local_hit && q->x>=r[0] && q->x<r[0]+r[2] && q->y>=r[1] && q->y<r[1]+r[3];}
static void *find_hit(void *p,float x,float y,uint32_t slot){
    (void)x;(void)y;assert(p==system && slot==0);
    if(hit_kind==1)return foreign;if(hit_kind==2)return layer;
    if(hit_kind==3)return NULL;
    return read_u32(view,4)==2 && x<358?widgets[1]:NULL;
}
static int detail_contains(void *a,void *b){return a==b;}
static void post(void *p,uint32_t event,void *data){assert(!data);++queued;last_event=event;last_widget=p;}
static struct {
    struct {void *(*widget_system)(void);void *(*widget_parent)(void *);int (*get_display)(void *);
        void *(*get_capture)(void *,unsigned char);void *(*find_hit)(void *,float,float,uint32_t);
        void (*push_event)(void *,uint32_t,void *);} ops;
    uint32_t generation,select_count;int active_kind;
} state={{widget_system,widget_parent,get_display,get_capture,find_hit,post},1,0,0};
#include "wb_pointer.c"
static void date_reset(void){}
static void scale_reset(void){}
static void iso_limit_reset(void){}
static void style_reset(void){}
static int style_pointer(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return 0;}
static int popup_pointer(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return popup_claim && tid==owner;}
static int iso_limit_pointer(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return 0;}
static int date_pointer(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return 0;}
static int scale_pointer(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return 0;}
static int detail_handle(uint32_t ph,int32_t x,int32_t y){(void)ph;(void)x;(void)y;return 0;}
static int caution_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
#include "detail_dispatch.h"
static void fixture(unsigned mode){
    assert(sizeof(void *)==4);
    memset(view,0,sizeof view);memset(vt,0,sizeof vt);memset(layer,0,sizeof layer);memset(widgets,0,sizeof widgets);
    tid=owner=foreground=selected_ok=1;modal=popup_seen=popup_claim=menu=wrong_class=wrong_parent=0;
    bad_local_hit=hit_kind=stale_transform=resets=queued=0;captures=last_event=0;last_widget=NULL;
    state.generation=1;state.select_count=0;state.active_kind=0;
    uintptr_t base=(uintptr_t)vt-0x7e188u;
    ptr(view,0,vt);word(view,4,mode);word(view,0x18,0xd3);
    ptr(vt,0xec,(void *)(base+0x315e9u));ptr(vt,0xf8,(void *)(base+0x34addu));
    const uint32_t transforms[]={0,0x2eb5d,0x2ec5d,0x2e9cd};
    ptr(view,0x20,(void *)(base+transforms[mode]));ptr(view,0x1a0,model);ptr(view,0x1a4,util);ptr(util,0,model);
    const uint32_t layerkeys[]={0,0x90e28155u,0x3ab065b7u,0xa7f353c1u};
    word(view,0x80,layerkeys[mode]);for(unsigned i=1;i<6;++i)word(view,0x80+4*i,0x35cc4d2eu);
    word(view,0x1c0,mode==1?0:mode==2?0x101u:0x10000u);
    ptr(layer,0x1c,layer);layer[0x20]=0x0a;rect(layer,0,0,640,480);
    for(unsigned i=0;i<8;++i){
        const wb_rect *r=&wb_rects[i];ptr(widgets[i],0x1c,widgets[i]);word(widgets[i],0x14c,0xd3);
        widgets[i][0x20]=8;widgets[i][0x21]=r->mode;widgets[i][0x15c]=1;
        rect(widgets[i],(float)r->x,(float)r->y,(float)r->w,(float)r->h);
    }
    ptr(widgets[8],0x1c,widgets[8]);word(widgets[8],0x14c,0xd3);widgets[8][0x21]=3;
    widgets[1][0x1c0]=1;word(widgets[1],0x1bc,44);word(widgets[1],0x1c4,75);
    wb_reset();
}
static void contact(int x,int y,int xx,int yy){
    assert(component_detail_pointer(1,x,y));assert(component_detail_pointer(3,xx,yy));
    assert(component_detail_pointer(2,xx,yy));assert(!wb_touch.active);
    assert(!component_detail_pointer(2,xx,yy));
}
int main(void){
    fixture(1);contact(128,214,128,214);assert(queued==1 && last_event==0x130d3005u && last_widget==widgets[0]);
    fixture(1);selected_ok=0;assert(!wb_pointer(1,128,214));
    fixture(2);contact(369,389,369,389);assert(queued==1 && last_event==0x130d3005u);
    fixture(2);contact(270,405,270,365);assert(queued==1 && last_event==0x130d3001u);
    fixture(2);contact(270,365,270,405);assert(queued==1 && last_event==0x130d3002u);
    fixture(2);contact(220,385,320,385);assert(!queued);
    fixture(2);contact(270,385,270,385);assert(!queued);
    fixture(2);hit_kind=2;contact(270,405,270,365);assert(queued==1);
    fixture(2);hit_kind=3;assert(!wb_pointer(1,270,385));
    const int coords[4][4]={{500,320,570,320},{570,320,500,320},{535,365,535,275},{535,275,535,365}};
    const uint32_t events[]={5,4,1,2};
    for(unsigned i=0;i<4;++i){fixture(3);contact(coords[i][0],coords[i][1],coords[i][2],coords[i][3]);assert(queued==1 && last_event==0x130d3000u+events[i]);}
    const int arrows[4][2]={{440,321},{629,321},{535,227},{535,414}};
    const uint32_t arrow_events[]={4,5,1,2};
    for(unsigned i=0;i<4;++i){fixture(3);contact(arrows[i][0],arrows[i][1],arrows[i][0],arrows[i][1]);assert(queued==1 && last_event==0x130d3000u+arrow_events[i]);}
    fixture(3);contact(535,320,535,320);assert(!queued);
    fixture(3);contact(500,275,570,365);assert(!queued);
    for(unsigned mode=1;mode<=3;++mode){
        int x=mode==1?128:mode==2?270:535,y=mode==1?214:mode==2?385:320;
        for(unsigned reject=0;reject<18;++reject){fixture(mode);
            switch(reject){case 0:tid=2;break;case 1:owner=0;break;case 2:modal=1;break;case 3:popup_seen=1;break;
            case 4:foreground=0;break;case 5:menu=1;break;case 6:wrong_class=1;break;case 7:wrong_parent=1;break;
            case 8:bad_local_hit=1;break;case 9:hit_kind=1;break;case 10:stale_transform=1;break;
            case 11:layer[0x20]=8;break;case 12:layer[0x21]=2;break;case 13:ptr(layer,0x1c,foreign);break;
            case 14:captures=1;break;case 15:captures=2;break;case 16:captures=4;break;case 17:captures=8;break;}
            assert(!wb_pointer(1,x,y) && !queued);
        }
        for(unsigned stale=0;stale<8;++stale){fixture(mode);assert(wb_pointer(1,x,y));
            switch(stale){case 0:++state.generation;break;case 1:word(view,0x1c8,1);break;case 2:modal=1;break;
            case 3:hit_kind=1;break;case 4:stale_transform=1;break;case 5:captures=8;break;
            case 6:word(view,4,4);break;case 7:ptr(view,0x1a0,foreign);break;}
            assert(wb_pointer(3,x,y));hit_kind=0;assert(wb_pointer(2,x,y) && !queued);
        }
        for(unsigned stale=0;stale<8;++stale){fixture(mode);
            unsigned i=mode==1?0u:mode==2?1u:3u;
            assert(wb_pointer(1,x,y));
            switch(stale){case 0:widgets[i][0x21]=3;break;case 1:widgets[i][0x15c]=0;break;
            case 2:ptr(widgets[i],0x1c,foreign);break;case 3:word(widgets[i],0x14c,0);break;
            case 4:rect(widgets[i],0,0,640,480);break;case 5:word(view,0x1c0,0xffffffffu);break;
            case 6:ptr(view,0x20,foreign);break;case 7:ptr(view,0x1a4,foreign);break;}
            assert(wb_pointer(2,x,y) && !queued);
        }
        fixture(mode);assert(wb_pointer(1,x,y));assert(wb_pointer(4,x,y));assert(!wb_pointer(2,x,y) && !queued);
        fixture(mode);word(view,0x80,0);assert(!wb_pointer(1,x,y) && !queued);
        for(unsigned i=1;i<6;++i){fixture(mode);word(view,0x80+4*i,0x90e28155u);assert(!wb_pointer(1,x,y) && !queued);}
        fixture(mode);assert(wb_pointer(1,x,y));assert(wb_pointer(3,INT32_MIN,y));assert(wb_pointer(2,x,y) && !queued);
        fixture(mode);assert(component_detail_pointer(1,x,y));popup_claim=popup_seen=1;
        assert(component_detail_pointer(3,x,y));popup_claim=popup_seen=0;assert(!component_detail_pointer(2,x,y) && !queued);
    }
    puts("WB original entry/filter arrows, fine axes, CCT one-step swipes, no-op taps, cancellation and stale/foreign/overlay refusal passed");
    return 0;
}

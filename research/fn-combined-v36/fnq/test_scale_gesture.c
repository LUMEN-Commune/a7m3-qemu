#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FNQ_DIALOG 7
static _Alignas(8) unsigned char view[512],widget[512],system[8],foreign[8];
static const char *view_type,*widget_type;
static uint32_t page,last_event;
static int tid,owner,modal,foreground,display,stale_keys,capture_id,queued,resets;
static void *hit;
static uint32_t detail_diag[16];
static int native_tid(void){return tid;}
static int detail_owner(void){return owner;}
static int modal_blocks_base(void){return modal;}
static void *detail_scan_view(uint32_t *p,int kind){assert(kind==2);*p=page;return foreground?view:NULL;}
static int named(const void *p,const char *n){
    return (p==view && !strcmp(view_type,n)) || (p==widget && !strcmp(widget_type,n));
}
static uint32_t read_u32(const void *p,uint32_t off){uint32_t v;memcpy(&v,(const unsigned char *)p+off,4);return v;}
static void *detail_field(void *p,size_t off){void *v;memcpy(&v,(unsigned char *)p+off,sizeof v);return v;}
static void put32(void *p,uint32_t off,uint32_t v){memcpy((unsigned char *)p+off,&v,4);}
static void pointer(void *p,size_t off,void *v){memcpy((unsigned char *)p+off,&v,sizeof v);}
static void pixel(uint32_t off,float value){memcpy(widget+off,&value,sizeof value);}
static int detail_pixel(const void *p,uint32_t off,int maximum){
    float value;memcpy(&value,(const unsigned char *)p+off,4);
    return value>=0 && value<=(float)maximum?(int)value:-1;
}
static int detail_contains(void *parent,void *child){return parent==child;}
static uint32_t detail_transform_event(void *p,uint32_t key){
    assert(p==view);
    if(stale_keys)return 0x11012004;
    uint32_t event=0;
    if(key==0x150100a2u)event=page==0x3au?1u:4u;
    if(key==0x15010092u)event=page==0x3au?2u:5u;
    if(key==0x15010062u)event=page==0x3au?4u:1u;
    return 0x13000000u+(page<<12)+event;
}
static void *view_widget(void *p,uint32_t id){
    return p==view && id==(page==0x3au?0xcbc7dc8du:0xac04f1abu)?widget:NULL;
}
static void *get_system(void){return system;}
static int get_display(void *p){assert(p==widget);return display;}
static void *get_capture(void *p,unsigned char mouse){assert(p==system);return (int)mouse==capture_id?foreign:NULL;}
static void *find_hit(void *p,float x,float y,uint32_t mouse){(void)x;(void)y;assert(p==system && !mouse);return hit;}
static void post(void *p,uint32_t event,void *data){assert(p==widget && !data);++queued;last_event=event;}
static void detail_reset(void){++resets;}
static struct {
    struct {void *(*widget_system)(void);int (*get_display)(void *);
        void *(*get_capture)(void *,unsigned char);void *(*find_hit)(void *,float,float,uint32_t);
        void (*push_event)(void *,uint32_t,void *);} ops;
    uint32_t generation,select_count;
    int active_kind;
} state={{get_system,get_display,get_capture,find_hit,post},1,0,0};
#include "scale_pointer.c"

static int popup_seen,popup_claim,date_claim,date_resets,detail_calls;
static void date_reset(void){++date_resets;}
static int popup_pointer(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;
    return tid==owner && popup_claim;
}
static int date_pointer(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;return date_claim;
}
static void iso_limit_reset(void){}
static void wb_reset(void){}
static int wb_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static void style_reset(void){}
static int style_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
static int iso_limit_pointer(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;return 0;
}
static int detail_handle(uint32_t phase,int32_t x,int32_t y){
    (void)phase;(void)x;(void)y;++detail_calls;return 0;
}
static int caution_pointer(uint32_t phase,int32_t x,int32_t y){(void)phase;(void)x;(void)y;return 0;}
#include "detail_dispatch.h"

static void fixture(int flash){
    memset(view,0,sizeof view);memset(widget,0,sizeof widget);
    page=flash?0x43u:0x3au;
    view_type=flash?"14ViewFlashLevel":"24ViewExposureCompensation";
    widget_type=flash?"21PAS_FlashCompensation":"11PAS_ValueEV";
    tid=owner=foreground=display=1;modal=stale_keys=queued=resets=0;capture_id=-1;
    hit=NULL;state.generation=1;state.select_count=0;state.active_kind=0;
    popup_seen=popup_claim=date_claim=date_resets=detail_calls=0;
    put32(view,4,2);put32(widget,0x14c,page);pointer(widget,0x1c,widget);widget[0x21]=2;
    pixel(0x90,flash?145.0f:85.0f);pixel(0x94,339);pixel(0x98,flash?380.0f:470.0f);pixel(0x9c,flash?76.0f:60.0f);
    scale_reset();
}
static void drag(int first,int last){
    assert(scale_pointer(1,first,375));
    assert(scale_pointer(3,last,375));
    assert(scale_pointer(2,last,375));
    assert(!scale_touch.active);
}
int main(void){
    for(int flash=0;flash<2;++flash){
        fixture(flash);drag(220,420);
        assert(queued==1 && state.select_count==1 && last_event==0x13000000u+(page<<12)+(flash?5u:2u));
        assert(!scale_pointer(2,420,375) && queued==1);
        fixture(flash);drag(420,220);
        assert(queued==1 && state.select_count==1 && last_event==0x13000000u+(page<<12)+(flash?4u:1u));
        fixture(flash);drag(320,340);assert(!queued && !state.select_count);
        fixture(flash);assert(scale_pointer(1,320,370));assert(scale_pointer(3,320,398));
        assert(scale_pointer(2,320,398) && !queued && !scale_touch.active);
        fixture(flash);assert(scale_pointer(1,320,375));assert(scale_pointer(3,639,375));
        assert(scale_pointer(2,420,375) && !queued && !scale_touch.active);
        fixture(flash);assert(scale_pointer(1,320,375));assert(scale_pointer(4,320,375));
        assert(!scale_pointer(2,420,375) && !queued);
        for(int reject=0;reject<13;++reject){
            fixture(flash);
            switch(reject){
            case 0:tid=2;break;case 1:owner=0;break;case 2:modal=1;break;
            case 3:foreground=0;break;case 4:display=0;break;case 5:stale_keys=1;break;
            case 6:capture_id=3;break;case 7:hit=foreign;break;case 8:widget[0x21]=3;break;
            case 9:put32(view,4,3);break;case 10:put32(widget,0x14c,0);break;
            case 11:pointer(widget,0x1c,foreign);break;case 12:widget_type="11PAS_Unknown";break;
            }
            assert(!scale_pointer(1,320,375) && !queued && !scale_touch.active);
        }
        for(int stale=0;stale<5;++stale){
            fixture(flash);assert(scale_pointer(1,220,375));
            switch(stale){case 0:++state.generation;break;case 1:pixel(0x90,100);break;
            case 2:modal=1;break;case 3:capture_id=0;break;case 4:stale_keys=1;break;}
            assert(scale_pointer(2,420,375) && !queued && !scale_touch.active);
        }
        fixture(flash);assert(!scale_pointer(1,639,375));
        assert(!scale_pointer(1,320,338));
        fixture(flash);assert(scale_pointer(1,220,375));
        assert(scale_pointer(3,INT32_MIN,375));
        assert(scale_pointer(2,420,375) && !queued && !scale_touch.active);
        /* Real dispatch function: a popup taking ownership of any phase
         * consumes/cancels the earlier scale contact. Its later UP cannot
         * accidentally adjust a scale when the popup has disappeared. */
        for(uint32_t phase=1;phase<=4;++phase){
            fixture(flash);assert(component_detail_pointer(1,220,375));
            assert(scale_touch.active);popup_claim=popup_seen=1;
            const int resets_before=date_resets;
            assert(component_detail_pointer(phase,420,375));
            assert(!scale_touch.active && !queued && !detail_calls);
            assert(date_resets==resets_before+(phase==1?2:1));
            popup_claim=popup_seen=0;
            assert(!component_detail_pointer(2,420,375) && !queued);
        }
        fixture(flash);assert(component_detail_pointer(1,220,375));
        popup_claim=popup_seen=1;tid=2;
        assert(!component_detail_pointer(4,420,375));
        assert(scale_touch.active && !queued); /* wrong owner cannot reset */
        tid=owner;assert(component_detail_pointer(4,420,375));
        assert(!scale_touch.active && !queued);
        fixture(flash);assert(component_detail_pointer(1,220,375));
        assert(component_detail_pointer(3,420,375));
        assert(component_detail_pointer(2,420,375));
        assert(queued==1 && state.select_count==1 && !scale_touch.active);
    }
    puts("two original scale families: one native step per horizontal swipe; vertical, tap, cancel, stale scene, hidden/foreign capture and wrong-owner refusal passed");
    return 0;
}

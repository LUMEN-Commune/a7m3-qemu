#include "fnq_mode_manager.h"
#include "native_detail_input.h"
#include <stdint.h>
#include <string.h>

/* Link the copied, unmodified v8 native_detail_input.c. This fixture proves
 * its eligible press calls the FnQ callback before ordinary stock dispatch. */
static union { uint32_t align; unsigned char bytes[0x500]; } system_mem;
static union { uint32_t align; unsigned char bytes[0x100]; } view,root,button;
static uint32_t view_vtable,button_vtable;
static fnq_mode_manager modes;
static int32_t tid=101,owner=101;
static int committed=1,widget_visible,detail_calls,stock_calls,stock_mode;
static const uint32_t button_id=UINT32_C(0xa50e7508);
static void put_ptr(void *p,unsigned offset,const void *value) {
    memcpy((unsigned char *)p+offset,&value,sizeof value);
}
static void *get_widget(void *p,uint32_t id) {
    return p==view.bytes && id==button_id && widget_visible ? button.bytes : 0;
}
static void *parent(const void *p) {return p==button.bytes ? root.bytes : 0;}
static int display(void *p) {return p==button.bytes ? 1 : 0;}
static void set_mode(void *p,unsigned char value) {((unsigned char *)p)[0x21]=value;}
static int32_t current_tid(void) {return tid;}
static uint32_t generation(enum fnq_mode_kind kind,void *p) {
    return kind==FNQ_MODE_FN && p==view.bytes && tid==101 ? 9u : 0u;
}
int32_t a7_detail_input_test_tid(void) {return tid;}
int32_t a7_detail_poll_owner_tid(void) {return owner;}
int a7native_route_committed_v7(void) {return committed;}
void *a7_input_v7_get_system(void) {return system_mem.bytes;}
void a7_input_v7_get_pos(void *system,uint8_t mouse,int16_t *x,int16_t *y) {
    (void)system;(void)mouse;*x=100;*y=120;
}
void a7_input_v7_stock_move(void *system,const void *event) {(void)system;(void)event;}
void a7_input_v7_stock_press(void *system,const void *event) {
    (void)system;(void)event;++stock_calls;stock_mode=button.bytes[0x21];
}
void a7_input_v7_stock_release(void *system,const void *event) {(void)system;(void)event;}
static int detail(uint32_t phase,int32_t x,int32_t y) {
    if (phase==1 && x==100 && y==120) {
        ++detail_calls;
        if (!fnq_mode_refresh(&modes,FNQ_MODE_FN,view.bytes)) return 0;
    }
    return 0; /* Ordinary Fn button remains a stock native MouseEvent. */
}
static int drag(uint32_t phase,int32_t x,int32_t y) {
    (void)phase;(void)x;(void)y;return 0;
}
static int replay(int32_t x,int32_t y) {(void)x;(void)y;return 0;}
static void event(unsigned char out[28],uint32_t kind) {
    memset(out,0,28);memcpy(out+0x10,&kind,4);
    out[0x16]=100;out[0x18]=120;
}
#define CHECK(x,n) do {if (!(x)) return n;} while (0)
int main(void) {
    fnq_mode_ops ops={0};
    unsigned char move[28],press[28],release[28];
    memset(&view,0,sizeof view);memset(&root,0,sizeof root);
    memset(&button,0,sizeof button);memset(&system_mem,0,sizeof system_mem);
    put_ptr(view.bytes,0,&view_vtable);
    put_ptr(button.bytes,0,&button_vtable);
    put_ptr(button.bytes,0x1c,button.bytes);
    button.bytes[0x21]=2;button.bytes[0x30]=1;
    ops.get_widget=get_widget;ops.get_parent=parent;ops.get_display=display;
    ops.set_mode=set_mode;ops.current_tid=current_tid;ops.current_generation=generation;
    ops.fn_view_vtable=&view_vtable;ops.fn_button_vtable=&button_vtable;
    CHECK(fnq_mode_init(&modes,&ops)==1,1);
    CHECK(fnq_mode_enter(&modes,FNQ_MODE_FN,view.bytes,101)==1,2);
    CHECK(modes.base.record_count==0 && button.bytes[0x21]==2,3);
    widget_visible=1;
    event(move,0);event(press,1);event(release,2);
    CHECK(a7_detail_input_init(1,detail)==1,4);
    CHECK(a7_detail_input_set_drag(drag,replay)==1,5);
    a7_detail_input_enable(1);
    a7_detail_input_move(system_mem.bytes,move);
    a7_detail_input_press(system_mem.bytes,press);
    CHECK(detail_calls==1 && stock_calls==1 && stock_mode==0,6);
    a7_detail_input_release(system_mem.bytes,release);
    CHECK(fnq_mode_exit(&modes,FNQ_MODE_FN,view.bytes)==1 && button.bytes[0x21]==2,7);
    /* The proposed callback has a strict coverage boundary: an unbound
     * poll owner takes the stock path and cannot normalize this first press. */
    widget_visible=0;
    CHECK(fnq_mode_enter(&modes,FNQ_MODE_FN,view.bytes,101)==1,8);
    widget_visible=1;owner=0;
    a7_detail_input_move(system_mem.bytes,move);
    a7_detail_input_press(system_mem.bytes,press);
    CHECK(detail_calls==1 && stock_calls==2 && stock_mode==2,9);
    owner=101;
    CHECK(fnq_mode_exit(&modes,FNQ_MODE_FN,view.bytes)==1,10);
    return 0;
}

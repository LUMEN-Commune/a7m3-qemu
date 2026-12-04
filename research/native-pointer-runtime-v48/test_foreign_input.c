#include <stdint.h>
#include "native_detail_input.h"

static int32_t tid=101,owner;
static int committed;
static uint8_t system_bytes[0x500];
static int16_t x=100,y=120;
static unsigned stock_move,stock_press,stock_release;
static unsigned detail_down,detail_move,detail_up;
static unsigned menu_return_calls;

int32_t a7_detail_input_test_tid(void) {return tid;}
int32_t a7_detail_poll_owner_tid(void) {return owner;}
int a7native_route_committed_v7(void) {return committed;}
void *a7_input_v7_get_system(void) {return system_bytes;}
void a7_input_v7_get_pos(void *system,uint8_t mouse,int16_t *out_x,int16_t *out_y) {
    (void)system;(void)mouse;*out_x=x;*out_y=y;
}
void a7_input_v7_stock_move(void *system,const void *message) {
    (void)system;(void)message;++stock_move;
}
void a7_input_v7_stock_press(void *system,const void *message) {
    (void)system;(void)message;++stock_press;
}
void a7_input_v7_stock_release(void *system,const void *message) {
    (void)system;(void)message;++stock_release;
}
static int detail(uint32_t phase,int32_t point_x,int32_t point_y) {
    if(point_x!=x||point_y!=y)return 0;
    if(phase==1){++detail_down;return 1;}
    if(phase==3){++detail_move;return 1;}
    if(phase==2){++detail_up;return 1;}
    return 0;
}
static int drag(uint32_t phase,int32_t point_x,int32_t point_y) {
    (void)phase;(void)point_x;(void)point_y;return 0;
}
static int replay(int32_t point_x,int32_t point_y) {
    (void)point_x;(void)point_y;return 0;
}
static int menu_return(int32_t point_x,int32_t point_y) {
    if (point_x!=x || point_y!=y || stock_press!=0 || detail_down!=0)
        return 0;
    ++menu_return_calls;
    return 1;
}
static void put32(uint8_t *at,uint32_t value) {
    for(unsigned i=0;i<4;i++)at[i]=(uint8_t)(value>>(8*i));
}
static void put16(uint8_t *at,int16_t value) {
    at[0]=(uint8_t)value;at[1]=(uint8_t)((uint16_t)value>>8);
}
static void event(uint8_t record[28],uint32_t kind) {
    for(unsigned i=0;i<28;i++)record[i]=0;
    put32(record+0x10,kind);
    put16(record+0x16,x);put16(record+0x18,y);
}
#define REQUIRE(value,code) do{if(!(value))return (code);}while(0)
int main(void) {
    uint8_t move[28],press[28],release[28];
    event(move,0);event(press,1);event(release,2);
    REQUIRE(a7_detail_input_init(1,detail),1);
    REQUIRE(a7_detail_input_set_drag(drag,replay),2);
    REQUIRE(a7_detail_input_set_menu_return(menu_return),9);
    /* A valid owner move/press before enable must stay stock only. */
    owner=101;
    committed=1;
    a7_detail_input_move(system_bytes,move);
    a7_detail_input_press(system_bytes,press);
    REQUIRE(menu_return_calls==0 && stock_press==1,12);
    stock_move=stock_press=0;
    committed=0;
    owner=0;
    a7_detail_input_enable(1);

    /* Before commit and before owner proof, every path is stock only. */
    a7_detail_input_move(system_bytes,move);
    REQUIRE(stock_move==1,3);
    committed=1;
    a7_detail_input_move(system_bytes,move);
    REQUIRE(stock_move==2,4);
    owner=101;
    a7_detail_input_move(system_bytes,move);
    REQUIRE(stock_move==3,5);
    a7_detail_input_press(system_bytes,press);
    REQUIRE(menu_return_calls==1,10);
    a7_detail_input_status snapshot;
    a7_detail_input_status_copy(&snapshot);
    REQUIRE(snapshot.owned_press==1&&snapshot.active==1&&
            snapshot.owner_tid==101&&detail_down==1&&
            (*(uint32_t *)(system_bytes+0x4b0)&1u),6);

    /* A foreign caller may use stock but cannot inspect or cancel the owner
     * gesture. The owner continues its move and paired release afterward. */
    tid=202;
    a7_detail_input_move(system_bytes,move);
    a7_detail_input_press(system_bytes,press);
    a7_detail_input_release(system_bytes,release);
    a7_detail_input_status_copy(&snapshot);
    REQUIRE(snapshot.active==1&&snapshot.owned_press==1&&
            snapshot.owned_cancel==0&&snapshot.owner_tid==101&&
            stock_move==4&&stock_press==1&&stock_release==1&&
            detail_down==1&&detail_move==0&&detail_up==0,7);
    REQUIRE(menu_return_calls==1,11);

    tid=101;
    a7_detail_input_move(system_bytes,move);
    a7_detail_input_release(system_bytes,release);
    a7_detail_input_status_copy(&snapshot);
    REQUIRE(snapshot.active==0&&snapshot.owned_release==1&&
            snapshot.owned_cancel==0&&detail_down==1&&
            detail_move==1&&detail_up==1&&
            !(*(uint32_t *)(system_bytes+0x4b0)&1u),8);
    return 0;
}

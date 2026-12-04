#include "../popup/popup_mode_normalizer.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TAB_POPUP ((void *)(list+TAB_POPUP_OFFSET))
#define TAB_PARENT ((void *)(list+TAB_POPUP_PARENT_OFFSET))
#define TAB_NODE ((void *)(list+TAB_POPUP_OFFSET+POPUP_WIDGET_NODE_OFFSET))
#define TAB_CALC ((void *)(list+TAB_POPUP_OFFSET+POPUP_CALC_OFFSET))

static unsigned char view[0x200],list[0x20000],model[0x40];
static unsigned char setting_vptr,tab_vptr,cat_vptr,popup_vptr,node_vptr,label_vptr,calc_vptr;
static int writes,calc_writes,fail_calc_set,fail_label_set,wrong_calc_parent;

static void put_ptr(void *base,unsigned off,const void *value) {
    memcpy((unsigned char *)base+off,&value,sizeof(value));
}
static void put_u32(void *base,unsigned off,uint32_t value) {
    memcpy((unsigned char *)base+off,&value,sizeof(value));
}
static void put_rect(void *base,float x,float y,float w,float h) {
    float rect[4]={x,y,w,h};memcpy((unsigned char *)base+0x90,rect,sizeof rect);
}
static void init_widget(void *base,const void *vptr,unsigned mode) {
    put_ptr(base,0,vptr);put_ptr(base,0x1c,base);
    ((unsigned char *)base)[0x21]=(unsigned char)mode;
}
static void *get_widget(void *owner,uint32_t id) {
    return owner==view && id==SETTING_WIDGET_ID ? list:NULL;
}
static void *cast_tab(void *widget) {return widget==list?list:NULL;}
static void *cast_cat(void *widget) {(void)widget;return NULL;}
static int get_display(void *widget) {(void)widget;return 1;}
static void *get_parent(const void *widget) {
    if (widget==TAB_PARENT)return list;
    if (widget==TAB_POPUP)return TAB_PARENT;
    if (widget==TAB_NODE)return TAB_POPUP;
    if (widget==TAB_CALC)return wrong_calc_parent?TAB_POPUP:TAB_NODE;
    for (unsigned i=0;i<POPUP_SLOTS;i++)
        if (widget==label_at(TAB_POPUP,i))return TAB_NODE;
    return NULL;
}
static int node_count(void *node,uint32_t *count) {
    if (node!=model)return 0;*count=3;return 1;
}
static void set_mode(void *widget,uint32_t mode) {
    ++writes;
    if (widget==TAB_CALC) ++calc_writes;
    if (widget==TAB_CALC && mode==2 && fail_calc_set)return;
    if (widget==label_at(TAB_POPUP,1) && mode==0 && fail_label_set)return;
    ((unsigned char *)widget)[0x21]=(unsigned char)mode;
}
static const a7m3_popup_v8_mode_ops ops={
    get_widget,cast_tab,cast_cat,get_display,get_parent,node_count,set_mode,
    &setting_vptr,&tab_vptr,&cat_vptr,&popup_vptr,&node_vptr,&label_vptr,&calc_vptr
};

static void setup(void) {
    memset(view,0,sizeof view);memset(list,0,sizeof list);memset(model,0,sizeof model);
    writes=calc_writes=fail_calc_set=fail_label_set=wrong_calc_parent=0;
    init_widget(view,&setting_vptr,0);put_u32(view,0x130,2);
    init_widget(list,&tab_vptr,0);
    init_widget(TAB_PARENT,&node_vptr,2);
    init_widget(TAB_POPUP,&popup_vptr,2);
    init_widget(TAB_NODE,&node_vptr,2);
    for (unsigned i=0;i<POPUP_SLOTS;i++) {
        void *label=label_at(TAB_POPUP,i);
        init_widget(label,&label_vptr,i<3?2:3);
        put_rect(label,124.0f,95.0f+50.0f*(float)i,400.0f,48.0f);
    }
    init_widget(TAB_CALC,&calc_vptr,0);put_rect(TAB_CALC,124,50,436,126);
    ((unsigned char *)TAB_POPUP)[POPUP_STATE_OFFSET]=6;
    ((unsigned char *)TAB_POPUP)[POPUP_STATE_OFFSET+0x0c]=0;
    ((unsigned char *)TAB_POPUP)[POPUP_STATE_OFFSET+0x0e]=1;
    put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,model);
}
static void check_stock(void) {
    assert(read_u8(TAB_PARENT,0x21)==2 && read_u8(TAB_POPUP,0x21)==2 &&
           read_u8(TAB_NODE,0x21)==2 && read_u8(TAB_CALC,0x21)==0);
    for (unsigned i=0;i<3;i++)assert(read_u8(label_at(TAB_POPUP,i),0x21)==2);
}
static void check_touch(void) {
    assert(read_u8(TAB_PARENT,0x21)==0 && read_u8(TAB_POPUP,0x21)==0 &&
           read_u8(TAB_NODE,0x21)==0 && read_u8(TAB_CALC,0x21)==2);
    for (unsigned i=0;i<3;i++)assert(read_u8(label_at(TAB_POPUP,i),0x21)==0);
}
static void check_touch_base(void) {
    assert(read_u8(TAB_PARENT,0x21)==0 && read_u8(TAB_POPUP,0x21)==0 &&
           read_u8(TAB_NODE,0x21)==0 && read_u8(TAB_CALC,0x21)==0);
    for (unsigned i=0;i<3;i++)assert(read_u8(label_at(TAB_POPUP,i),0x21)==0);
}
static void fresh_bind(a7m3_popup_v8_mode_state *state) {
    memset(state,0,sizeof *state);
    assert(a7m3_popup_v8_bind(state,&ops,view));
}

int main(void) {
    a7m3_popup_v8_mode_state state;
    setup();fresh_bind(&state);
    put_u32(view,0x130,1);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));check_touch_base();
    put_u32(view,0x130,2);
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch();
    /* Stock navigation may reset label and calculator modes; refresh only
     * reclaims exact members, then normal close restores their old modes. */
    set_mode(label_at(TAB_POPUP,0),2);set_mode(TAB_CALC,0);
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch();
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();
    assert(a7m3_popup_v8_unbind(&state,&ops,view));

    setup();fresh_bind(&state);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));
    int before=writes;wrong_calc_parent=1;
    assert(!a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));assert(writes==before);
    wrong_calc_parent=0;assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();
    setup();fresh_bind(&state);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));
    before=writes;put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,view);
    assert(!a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));assert(writes==before);
    put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,model);
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();

    setup();fresh_bind(&state);put_ptr(TAB_CALC,0,&label_vptr);
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);wrong_calc_parent=1;
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);((unsigned char *)TAB_CALC)[0x21]=3;
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);put_rect(TAB_CALC,1,1,10,10);
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,view);
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);put_u32(view,0x130,0);
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    setup();fresh_bind(&state);fail_label_set=1;
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));check_stock();
    setup();fresh_bind(&state);fail_calc_set=1;
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));check_touch_base();
    assert(!a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch_base();
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();

    setup();fresh_bind(&state);wrong_calc_parent=1;put_rect(TAB_CALC,0,0,0,0);
    put_u32(view,0x130,1);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));check_touch_base();
    put_u32(view,0x130,2);
    assert(!a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch_base();
    wrong_calc_parent=0;put_rect(TAB_CALC,124,50,436,126);
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch();
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();

    setup();fresh_bind(&state);wrong_calc_parent=1;put_rect(TAB_CALC,0,0,0,0);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));check_touch_base();
    assert(!a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();

    setup();fresh_bind(&state);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));check_touch();
    before=writes;wrong_calc_parent=1;
    assert(!a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));
    assert(writes>before && read_u8(TAB_PARENT,0x21)==2 &&
           read_u8(TAB_POPUP,0x21)==2 && read_u8(TAB_NODE,0x21)==2 &&
           read_u8(TAB_CALC,0x21)==2 && state.calc_owned==0);

    setup();fresh_bind(&state);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));
    before=writes;put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,view);
    assert(!a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));
    assert(writes==before && state.calc_owned==1);
    put_ptr(TAB_POPUP,POPUP_STATE_OFFSET+0x10,model);
    assert(a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));check_stock();

    setup();fresh_bind(&state);
    assert(a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));
    assert(a7m3_popup_v8_refresh(&state,&ops,TAB_POPUP,model));
    before=calc_writes;put_ptr(TAB_CALC,0,&label_vptr);
    assert(!a7m3_popup_v8_closing(&state,&ops,TAB_POPUP));
    assert(calc_writes==before && read_u8(TAB_CALC,0x21)==2 &&
           read_u8(TAB_PARENT,0x21)==2 && read_u8(TAB_POPUP,0x21)==2);

    setup();fresh_bind(&state);((unsigned char *)TAB_CALC)[0x21]=2;
    assert(!a7m3_popup_v8_opened(&state,&ops,TAB_POPUP,model));assert(writes==0);
    assert(read_u8(TAB_CALC,0x21)==2);
    puts("PASS popup calculator staged bootstrap, acquisition and owned rollback");
    return 0;
}

#define main receiver_fixture_main
#include "test_receiver.c"
#undef main
#include "../mode/mode.h"

static unsigned char node_table, popup_table;
static unsigned mode_writes, default_writes, hit_calls, mutate_at, mutation;
static int post_setter_mutation;
static int local_miss, hidden_slot;

static unsigned char *categorized_group(void) {
    return fake_list+CATEGORIZED_GROUP_OFFSET;
}

static void *categorized_parent(const void *widget) {
    if (widget==categorized_group()) return fake_list;
    for (uint32_t i=0;i<CATEGORIZED_VISIBLE_ROWS;++i) {
        void *row=row_container(3,i);
        if (widget==row) return refresh_wrong_parent?fake_view:categorized_group();
        if (widget==row_button(3,i)) return row;
    }
    return fake_parent(widget);
}

static int categorized_display(void *widget) {
    if (hidden_slot>=0 && widget==row_container(3,(uint32_t)hidden_slot)) return 0;
    return fake_display(widget);
}

static void shift_row(unsigned slot, float delta) {
    ((float *)((unsigned char *)row_container(3,slot)+0x90u))[0]+=delta;
    ((float *)((unsigned char *)row_button(3,slot)+0x90u))[0]+=delta;
}

static int categorized_local_hit(void *widget, const float *point) {
    if (++hit_calls==mutate_at) {
        if (mutation==1) shift_row(0,1.0f);
        if (mutation==2) parent_node.child[0]=&row_nodes[6];
        if (mutation==3) ++state.generation;
        if (mutation==4) forced_capture_mouse=3;
        if (mutation==5) fixture_extra_view(1);
        if (mutation==6) *(uint32_t *)(fake_view+0x130u)=4u;
        if (mutation==7) fixture_popup(3)[POPUP_STATE_OFFSET+0xeu]=1;
    }
    const float *rect=(const float *)((unsigned char *)widget+0x90u);
    return !local_miss && point[0]>=rect[0] && point[0]<rect[0]+rect[2] &&
        point[1]>=rect[1] && point[1]<rect[1]+rect[3];
}

void set_mode(void *widget, unsigned char value) {
    if (widget!=categorized_group()) abort();
    ++mode_writes;
    ((unsigned char *)widget)[0x21]=value;
    if (post_setter_mutation==1) shift_row(0,1.0f);
    if (post_setter_mutation==2) ++parent_node.selected;
}

static void set_default(void *widget, uint32_t value) {
    if (widget!=fake_list) abort();
    ++default_writes;
    *(uint32_t *)(fake_list+0x180u)=value;
    fake_list[0x21]=0;
}

static const menu_mode_ops modes={
    .set_mode=set_mode,.set_default=set_default,.get_display=categorized_display,
    .parent=categorized_parent,.get_widget=fake_get_widget,.tab_vtable=&vtable_tab,
    .categorized_vtable=&vtable_categorized,.row_vtable=&vtable_container
};

static int prepress(int32_t x, int32_t y) {
    return menu_mode_categorized_prepress(fake_view,fake_list,state.generation,x,y,&modes);
}

static int pending_prepress(int32_t x, int32_t y) {
    return menu_mode_categorized_pending_prepress(fake_view,state.generation,x,y,&modes);
}

static int prepare_open(void) {
    setup_popup(4,0,2);
    mode_writes=default_writes=hit_calls=mutate_at=mutation=0;
    post_setter_mutation=0;
    local_miss=0;
    hidden_slot=-1;
    gray_result=0;
    gray_write=1;
    parent_node.count=3;
    row_nodes[0].count=2;
    unsigned char *popup=fixture_popup(4);
    init_widget(categorized_group(),&node_table,2);
    init_widget(fake_list+0xb968u,&node_table,2);
    init_widget(popup,&popup_table,0);
    state.ops.vtable_widget_node=&node_table;
    state.ops.vtable_row_button=&vtable_button;
    state.ops.vtable_popup_list=&popup_table;
    state.ops.widget_parent=categorized_parent;
    state.ops.widget_is_hit=categorized_local_hit;
    state.ops.get_display=categorized_display;
    for (uint32_t i=0;i<CATEGORIZED_VISIBLE_ROWS;++i) {
        float *wrapper=(float *)((unsigned char *)row_container(3,i)+0x90u);
        float *button=(float *)((unsigned char *)row_button(3,i)+0x90u);
        wrapper[0]=17.0f;wrapper[1]=126.0f+50.0f*(float)i;wrapper[2]=606.0f;wrapper[3]=48.0f;
        memcpy(button,wrapper,4*sizeof(float));
    }
    return activate_pending(fake_view,popup+POPUP_LABEL_OFFSET);
}

static int prepare_back(void) {
    if (!prepare_open()) return 0;
    /* Observed stock Back poststate: exact same categorized list and group,
     * family 4 -> 3, list state 2 -> 1, popup closed and visible group mode 2. */
    *(uint32_t *)(fake_view+0x130u)=3;
    *(uint32_t *)(fake_list+0x1c0u)=1;
    fixture_popup(3)[POPUP_STATE_OFFSET+0xeu]=0;
    return 1;
}

static int prepare_pending_return(void) {
    if (!prepare_back()) return 0;
    /* Real post-key witness: pending 1, attached 0, list null while the
     * original categorized view/list/model remain current and group mode 2. */
    state.pending=1;
    state.attached=0;
    state.list=NULL;
    return 1;
}

static void modeled_stock_hit(int32_t x, int32_t y) {
    /* Original libObj 0x5e6138 skips a subtree before entering its children
     * when the parent's mode exceeds 1. The guarded repair never dispatches. */
    if (categorized_group()[0x21]>1 || x!=320 || y!=150) return;
    send_container(3,0,5);
    send_container(3,0,6);
}

int main(void) {
    CHECK(prepare_open());
    CHECK(!prepress(320,150) && !mode_writes && !default_writes);
    CHECK(prepare_back());
    modeled_stock_hit(320,150);
    CHECK(!event_push_calls && !mode_writes && !default_writes);
    CHECK(prepress(320,150) && mode_writes==1 && default_writes==1 && categorized_group()[0x21]==0);
    CHECK(!event_push_calls && !select_calls && !capture_set_calls);
    modeled_stock_hit(320,150);
    CHECK(event_push_calls==1 && display_on_button_calls==0);
    CHECK(!prepress(320,150) && mode_writes==1 && default_writes==1);

    CHECK(prepare_back());
    CHECK(!prepress(320,302) && !prepress(320,124) && !prepress(-1,150));
    CHECK(!menu_mode_categorized_prepress(fake_view,fake_list,state.generation+1,320,150,&modes));
    CHECK(!menu_mode_categorized_prepress(fake_view,fake_manager,state.generation,320,150,&modes));
    CHECK(!menu_mode_categorized_prepress(fake_manager,fake_list,state.generation,320,150,&modes));
    receiver_host_tid=2;
    CHECK(!prepress(320,150));
    receiver_host_tid=1;
    caution_active=1;
    CHECK(!prepress(320,150));
    caution_active=0;
    feedback_caution_active=1;
    CHECK(!prepress(320,150));
    feedback_caution_active=0;
    fixture_extra_view(1);
    CHECK(!prepress(320,150));
    fixture_extra_view(0);
    for (int mouse=0;mouse<4;++mouse) {
        forced_capture_mouse=mouse;
        CHECK(!prepress(320,150));
    }
    forced_capture_mouse=-1;
    category_contact.active=1;
    CHECK(!prepress(320,150));
    category_contact.active=0;
    state.tap.active=1;
    CHECK(!prepress(320,150));
    state.tap.active=0;
    state.swipe.active=1;
    CHECK(!prepress(320,150));
    state.swipe.active=0;
    state.header.active=1;
    CHECK(!prepress(320,150));
    state.header.active=0;
    state.busy=1;
    CHECK(!prepress(320,150));
    state.busy=0;
    fixture_popup(3)[POPUP_STATE_OFFSET+0xeu]=1;
    CHECK(!prepress(320,150));
    fixture_popup(3)[POPUP_STATE_OFFSET+0xeu]=0;
    categorized_group()[0x21]=3;
    CHECK(!prepress(320,150));
    categorized_group()[0x21]=2;
    ((unsigned char *)row_container(3,0))[0x21]=3;
    CHECK(!prepress(320,150));
    ((unsigned char *)row_container(3,0))[0x21]=0;
    hidden_slot=0;
    CHECK(!prepress(320,150));
    hidden_slot=-1;
    row_nodes[0].gray=1;
    CHECK(!prepress(320,150));
    row_nodes[0].gray=0;
    gray_result=1;
    CHECK(!prepress(320,150));
    gray_result=0;
    gray_write=0;
    CHECK(!prepress(320,150));
    gray_write=1;
    receiver_host_tid=1;
    refresh_wrong_parent=1;
    CHECK(!prepress(320,150));
    refresh_wrong_parent=0;
    *(void **)categorized_group()=&vtable_button;
    CHECK(!prepress(320,150));
    *(void **)categorized_group()=&node_table;
    *(void **)row_button(3,0)=&node_table;
    CHECK(!prepress(320,150));
    *(void **)row_button(3,0)=&vtable_button;
    *(void **)fixture_popup(3)=&node_table;
    CHECK(!prepress(320,150));
    *(void **)fixture_popup(3)=&popup_table;
    *(void **)(fake_view+0x188u)=&level_node;
    CHECK(!prepress(320,150));
    *(void **)(fake_view+0x188u)=&root_node;
    local_miss=1;
    CHECK(!prepress(320,150));
    local_miss=0;
    float *button1=(float *)((unsigned char *)row_button(3,1)+0x90u);
    float *row1=(float *)((unsigned char *)row_container(3,1)+0x90u);
    button1[1]=126.0f;
    CHECK(!prepress(320,150));
    row1[1]=126.0f;
    CHECK(!prepress(320,150));
    CHECK(!mode_writes && !default_writes && !event_push_calls && !capture_set_calls);

    for (unsigned change=1;change<=7;++change) {
        CHECK(prepare_back());
        mutate_at=change<=2?3u:6u;
        mutation=change;
        CHECK(!prepress(320,150));
        CHECK(!mode_writes && !default_writes && !event_push_calls && !capture_set_calls);
    }
    CHECK(prepare_pending_return());
    uint32_t pending_generation=state.generation;
    CHECK(!pending_prepress(320,302) && !pending_prepress(320,124));
    CHECK(!mode_writes && !default_writes && state.pending && !state.attached);
    receiver_host_tid=2;
    CHECK(!pending_prepress(320,150));
    receiver_host_tid=1;
    capture_owner=fake_manager;
    CHECK(!pending_prepress(320,150));
    capture_owner=NULL;
    caution_active=1;
    CHECK(!pending_prepress(320,150));
    caution_active=0;
    row_nodes[0].gray=1;
    CHECK(!pending_prepress(320,150));
    row_nodes[0].gray=0;
    fixture_extra_view(1);
    CHECK(!pending_prepress(320,150));
    fixture_extra_view(0);
    CHECK(!mode_writes && !default_writes && state.pending && !state.attached);
    CHECK(pending_prepress(320,150));
    CHECK(mode_writes==1 && default_writes==1 &&
          categorized_group()[0x21]==0 && *(uint32_t *)(fake_list+0x180u)==0);
    CHECK(!state.pending && state.attached && state.list==fake_list &&
          state.generation==pending_generation+1u);
    CHECK(!event_push_calls && !select_calls && !capture_set_calls);
    modeled_stock_hit(320,150);
    CHECK(event_push_calls==1);
    CHECK(!pending_prepress(320,150) && mode_writes==1 && default_writes==1);

    CHECK(prepare_pending_return());
    for (unsigned change=1;change<=7;++change) {
        CHECK(prepare_pending_return());
        mutate_at=change<=2?3u:6u;
        mutation=change;
        CHECK(!pending_prepress(320,150));
        CHECK(!mode_writes && !default_writes && state.pending && !state.attached);
    }
    for (int change=1;change<=2;++change) {
        CHECK(prepare_pending_return());
        post_setter_mutation=change;
        CHECK(!pending_prepress(320,150));
        CHECK(mode_writes==1 && default_writes==1 &&
              state.pending && !state.attached && !state.list);
    }
    puts("OK categorized Back and pending-return recovery: exact two-read row, original setters, publish-once, native delivery and negative no-write guards");
    return 0;
}

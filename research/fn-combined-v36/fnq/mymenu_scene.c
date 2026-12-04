#include "mymenu_scene.h"

/* Standalone pure-helper users retain the original 0 return; the PC
 * diagnostic build supplies the local first-rejection recorder. */
#ifndef MYMENU_PROBE_FAIL
#define MYMENU_PROBE_FAIL(reason,a,b,c,d) 0
#endif

#define MYMENU_WIDGET_RVA UINT32_C(0x008d24d8)
#define OPTIONS_MODEL_RVA UINT32_C(0x0089f158)
#define SELECTION_MODEL_RVA UINT32_C(0x0089f068)
#define ADD_WIDGET_ID UINT32_C(0x1687fca0)
#define SELECTION_WIDGET_ID UINT32_C(0xb81b3bec)
#define SORT_TARGET_WIDGET_ID UINT32_C(0x5a4a3bec)
#define ICON_VTABLE_RVA UINT32_C(0x0121e848)
#define ICON_FIRST_OFFSET UINT32_C(0x000038d0)
#define ICON_STRIDE UINT32_C(0x00000220)
#define EVENT_UP UINT32_C(0x15010072)
#define EVENT_DOWN UINT32_C(0x15010082)
#define EVENT_ENTER UINT32_C(0x15010062)

static uint32_t read_word(const void *base, size_t offset) {
    const unsigned char *p=(const unsigned char *)base+offset;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}

enum mymenu_kind mymenu_classify(const mymenu_scene *s,
                                uint32_t *selected_slot) {
    enum mymenu_kind kind = MYMENU_NONE;
    uint32_t selected = 0;
    if (!s || !selected_slot || !s->view2_base || !s->widget_address ||
        !s->model_address || s->widget_self != s->widget_address ||
        s->widget_vtable != s->view2_base + MYMENU_WIDGET_RVA ||
        s->page != UINT32_C(0xaf) || s->family != 1 ||
        !s->root_present || s->root188 != 0 ||
        s->widget_mode != 2 || s->widget_display != 1) return MYMENU_NONE;

    if (s->mode == 7 && s->widget_id == ADD_WIDGET_ID &&
        s->field60 == 0 && s->field64 == 5 &&
        s->model_vtable == s->view2_base + OPTIONS_MODEL_RVA) {
        kind = MYMENU_ADD_ITEMS;
        selected = s->options_word8;
    } else if (s->mode == 8 && s->widget_id == SELECTION_WIDGET_ID &&
               s->model_vtable == s->view2_base + SELECTION_MODEL_RVA) {
        if (s->field60 == 1 && s->field64 == 0)
            kind = MYMENU_ADD_TARGET;
        else if (s->field60 == 2 && s->field64 == 1)
            kind = MYMENU_SORT_SOURCE;
        selected = s->selection_word24;
    } else if (s->mode == 11 && s->widget_id == SORT_TARGET_WIDGET_ID &&
               s->field60 == 3 && s->field64 == 5 &&
               s->model_vtable == s->view2_base + SELECTION_MODEL_RVA) {
        kind = MYMENU_SORT_TARGET;
        selected = s->selection_word24;
    }
    /* This only validates the raw local cursor's visual capacity. The
     * current model window and rendered row count are checked separately. */
    if (kind == MYMENU_NONE || selected >= 6) return MYMENU_NONE;
    *selected_slot = selected;
    return kind;
}

int mymenu_derive_rows(const mymenu_scene *s,
                       const mymenu_model_window *m,
                       mymenu_row_window *rows) {
    uint32_t selected=0,first=0,total=0,occupied=0,visible=0;
    enum mymenu_kind kind=mymenu_classify(s,&selected);
    if (!m || !rows || kind==MYMENU_NONE) return 0;
    if (kind==MYMENU_ADD_ITEMS) {
        if (!m->options_group_count || m->options_group_count>64 ||
            s->options_word4>=m->options_group_count) return 0;
        for (uint32_t i=0;i<m->options_group_count;++i) {
            uint32_t count=m->options_group_lengths[i];
            if (!count || count>6) return 0;
            if (i<s->options_word4) first+=count;
            if (i==s->options_word4) visible=count;
            total+=count;
        }
    } else {
        if (!m->selection_page_count || m->selection_page_count>5 ||
            s->selection_word20>=m->selection_page_count) return 0;
        for (uint32_t page=0;page<m->selection_page_count;++page) {
            uint32_t used=0;
            int empty_seen=0;
            for (uint32_t slot=0;slot<6;++slot) {
                uint32_t value=m->selection_slot_word8[page][slot];
                int empty=value==UINT32_C(0xff);
                /* Actual empty records have three ff words. A torn or
                 * partial source snapshot cannot authorize a touch. */
                if ((m->selection_slot_word0[page][slot]==UINT32_C(0xff))!=empty ||
                    (m->selection_slot_word4[page][slot]==UINT32_C(0xff))!=empty)
                    return 0;
                if (empty) empty_seen=1;
                else {
                    if (empty_seen) return 0;
                    ++used;
                }
            }
            if (page<s->selection_word20) first+=used;
            if (page==s->selection_word20) occupied=used;
            total+=used;
        }
        if (kind==MYMENU_SORT_SOURCE) {
            if (!occupied) return 0;
            visible=occupied;
        } else {
            /* The empty insertion position is one actionable row. Full
             * pages need a separate witness because seven positions exceed
             * the six constructor-linked visuals. */
            if (occupied>=6) return 0;
            visible=occupied+1;
        }
    }
    if (!visible || visible>6 || selected>=visible) return 0;
    rows->total_items=total;
    rows->first_absolute=first;
    rows->visible_count=visible;
    rows->selected_absolute=first+selected;
    rows->occupied_count=occupied;
    return 1;
}

enum mymenu_step mymenu_plan_one(const mymenu_scene *s,
                                uint32_t target_slot,
                                const mymenu_model_window *m,
                                int verified_hit_witness,
                                int verified_dispatch_witness) {
    uint32_t selected=0;
    mymenu_row_window rows;
    enum mymenu_kind kind=mymenu_classify(s,&selected);
    if (kind==MYMENU_NONE || kind==MYMENU_SORT_TARGET ||
        !mymenu_derive_rows(s,m,&rows) || !verified_hit_witness ||
        !verified_dispatch_witness || target_slot>=rows.visible_count)
        return MYMENU_STEP_REFUSE;
    /* One original key release per plan; re-read model before another. */
    if (target_slot < selected) return MYMENU_STEP_UP;
    if (target_slot > selected) return MYMENU_STEP_DOWN;
    return MYMENU_STEP_ENTER;
}

int mymenu_hit_slot(const mymenu_scene *s, void *widget,
                   uintptr_t libobj_base, const mymenu_model_window *m,
                   const float point[2], const mymenu_hit_ops *ops,
                   uint32_t *hit_slot) {
    uint32_t selected=0,found=UINT32_MAX;
    mymenu_row_window rows;
    if (!s || !widget || !libobj_base || !point || !ops || !hit_slot)
        return MYMENU_PROBE_FAIL(180,(uintptr_t)s,(uintptr_t)widget,libobj_base,(uintptr_t)ops);
    if (!ops->stock_is_hit || !ops->stock_parent)
        return MYMENU_PROBE_FAIL(181,(uintptr_t)ops->stock_is_hit,(uintptr_t)ops->stock_parent,0,0);
    if (mymenu_classify(s,&selected)==MYMENU_NONE)
        return MYMENU_PROBE_FAIL(182,s->mode,s->widget_id,s->widget_mode,s->widget_display);
    if (s->mode==11)
        return MYMENU_PROBE_FAIL(183,s->mode,0,0,0);
    if ((uintptr_t)widget != s->widget_address)
        return MYMENU_PROBE_FAIL(184,(uintptr_t)widget,s->widget_address,0,0);
    if (!mymenu_derive_rows(s,m,&rows))
        return MYMENU_PROBE_FAIL(185,s->mode,selected,0,0);
    if (!ops->stock_is_hit(widget,point))
        return MYMENU_PROBE_FAIL(186,(uintptr_t)widget,0,0,0);
    for (uint32_t i=0;i<6;++i) {
        unsigned char *row=(unsigned char *)widget+ICON_FIRST_OFFSET+i*ICON_STRIDE;
        if ((uintptr_t)read_word(row,0)!=libobj_base+ICON_VTABLE_RVA)
            return MYMENU_PROBE_FAIL(187,i,read_word(row,0),libobj_base+ICON_VTABLE_RVA,0);
        if (read_word(row,0x1c)!=(uint32_t)(uintptr_t)row)
            return MYMENU_PROBE_FAIL(188,i,read_word(row,0x1c),(uintptr_t)row,0);
        if (row[0x21]!=2)
            return MYMENU_PROBE_FAIL(189,i,row[0x21],2,0);
        void *parent=ops->stock_parent(row);
        if (parent!=widget)
            return MYMENU_PROBE_FAIL(190,i,(uintptr_t)parent,(uintptr_t)widget,0);
        if (i<rows.visible_count && ops->stock_is_hit(row,point)) {
            if (found!=UINT32_MAX)
                return MYMENU_PROBE_FAIL(191,i,found,rows.visible_count,0);
            found=i;
        }
    }
    if (found==UINT32_MAX)
        return MYMENU_PROBE_FAIL(192,rows.visible_count,0,0,0);
    *hit_slot=found;
    return 1;
}

int mymenu_emit_one(enum mymenu_step step,
                   int current_owner,int same_generation,
                   int capture_clear,const mymenu_event_ops *ops) {
    uint32_t key;
    void *event;
    if (!current_owner || !same_generation || !capture_clear ||
        !ops || !ops->stock_event_factory || !ops->stock_event_push)
        return 0;
    if (step==MYMENU_STEP_UP) key=EVENT_UP;
    else if (step==MYMENU_STEP_DOWN) key=EVENT_DOWN;
    else if (step==MYMENU_STEP_ENTER) key=EVENT_ENTER;
    else return 0;
    event=ops->stock_event_factory(key,4);
    if (!event) return 0;
    ops->stock_event_push(event);
    return 1;
}

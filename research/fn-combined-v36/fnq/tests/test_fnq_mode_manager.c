#include "fnq_mode_manager.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef union blob {
    uintptr_t align;
    unsigned char bytes[0x100];
} blob;

static blob fn_view, quick_view, dialog_view;
static blob fn_root, quick_root, dialog_root;
static blob foreign_root;
static blob fn_widgets[12], quick_widgets[21], dialog_widgets[2];
static uint32_t fn_vtable, quick_vtable, dialog_vtable;
static uint32_t fn_button_vtable, quick_button_vtable, dialog_button_vtable;
static int32_t fake_tid = 77;
static uint32_t fake_generation = 1;
static unsigned fn_root_cycle;
static unsigned fn_wrong_root;
static unsigned checks;
static uint32_t missing_fn_mask, override_id;
static void *override_widget;
static fnq_mode_manager *reenter_manager;
static int reenter_requested, reenter_result, set_noop;

static const uint32_t fn_ids[12] = {
    0xa50e7508,0x0267006d,0x5fbf8bd2,0xbd181737,0x2fac4774,0x8d04d2d9,
    0xea5d5e3e,0x47b5e9a3,0xba4a19e0,0x17a2a545,0xb8b7006d,0x441c006d
};
static const uint32_t quick_unique[21] = {
    0x4a2e1e99,0x4a831e80,0x4a831e81,0x4a841e80,0x4a841e81,
    0x4a851e80,0x4a851e81,0x4a861e80,0x4a861e81,0x4a871e80,
    0x4a871e81,0x4a881e80,0x4a881e81,0x4a891e80,0x4a891e81,
    0x4a8a1e80,0x4a8a1e81,0x4a8d1e80,0x4a8d1e81,0x4a8e1e80,
    0x4a8e1e81
};
static const uint32_t dialog_ids[2] = {0x9b9fd79f,0x9b9fd7a0};

static void fail(const char *expr, int line) {
    fprintf(stderr,"mode check failed line %d: %s\n",line,expr);
}
#define CHECK(x) do { ++checks; if (!(x)) { fail(#x,__LINE__); return 1; } } while (0)

static void put_ptr(void *base, uint32_t offset, const void *value) {
    memcpy((unsigned char *)base + offset, &value, sizeof value);
}
static unsigned char mode(const blob *widget) { return widget->bytes[0x21]; }

static void *lookup(const uint32_t *ids, blob *widgets, unsigned count,
                    uint32_t id) {
    unsigned i;
    for (i=0;i<count;++i) if (ids[i]==id) return widgets[i].bytes;
    return NULL;
}
static void *get_widget(void *view, uint32_t id) {
    if (view==fn_view.bytes) {
        for (unsigned i=0;i<12;++i) if (fn_ids[i]==id) {
            if (missing_fn_mask & (1u<<i)) return NULL;
            if (override_widget && override_id==id) return override_widget;
            return fn_widgets[i].bytes;
        }
    }
    if (view==quick_view.bytes) return lookup(quick_unique,quick_widgets,21,id);
    if (view==dialog_view.bytes) return lookup(dialog_ids,dialog_widgets,2,id);
    return NULL;
}
static void *get_parent(const void *widget) {
    unsigned i;
    for(i=0;i<12;++i)if(widget==fn_widgets[i].bytes)return (fn_wrong_root && i==1) ? foreign_root.bytes : fn_root.bytes;
    for(i=0;i<21;++i)if(widget==quick_widgets[i].bytes)return quick_root.bytes;
    for(i=0;i<2;++i)if(widget==dialog_widgets[i].bytes)return dialog_root.bytes;
    if(widget==fn_root.bytes)return fn_root_cycle ? fn_root.bytes : NULL;
    if(widget==quick_root.bytes || widget==dialog_root.bytes || widget==foreign_root.bytes)return NULL;
    return NULL;
}
static int get_display(void *widget) { return ((unsigned char *)widget)[0x30]; }
static void set_mode(void *widget,unsigned char value){
    if (!set_noop) ((unsigned char *)widget)[0x21]=value;
    if (reenter_requested) {
        reenter_requested=0;
        reenter_result=fnq_mode_refresh(reenter_manager,FNQ_MODE_FN,fn_view.bytes);
    }
}
static int32_t current_tid(void){return fake_tid;}
static uint32_t current_generation(enum fnq_mode_kind kind,void *view){
    if ((kind==FNQ_MODE_FN && view==fn_view.bytes) ||
        (kind==FNQ_MODE_QUICK && view==quick_view.bytes) ||
        (kind==FNQ_MODE_DIALOG && view==dialog_view.bytes))
        return fake_generation;
    return 0;
}

static void setup_widget(blob *widget, const void *vtable, unsigned char value,
                         unsigned char display) {
    memset(widget,0,sizeof *widget);
    put_ptr(widget->bytes,0,vtable);
    put_ptr(widget->bytes,0x1c,widget->bytes);
    widget->bytes[0x21]=value;
    widget->bytes[0x30]=display;
}
static void setup_all(void) {
    unsigned i;
    memset(&fn_view,0,sizeof fn_view);memset(&quick_view,0,sizeof quick_view);
    memset(&dialog_view,0,sizeof dialog_view);
    memset(&fn_root,0,sizeof fn_root);memset(&quick_root,0,sizeof quick_root);
    memset(&dialog_root,0,sizeof dialog_root); fn_root_cycle=0;
    memset(&foreign_root,0,sizeof foreign_root); fn_wrong_root=0;
    missing_fn_mask=0;override_widget=NULL;override_id=0;
    reenter_manager=NULL;reenter_requested=0;reenter_result=-1;set_noop=0;
    fake_generation=1;fake_tid=77;
    put_ptr(fn_view.bytes,0,&fn_vtable);put_ptr(quick_view.bytes,0,&quick_vtable);
    put_ptr(dialog_view.bytes,0,&dialog_vtable);
    for(i=0;i<12;++i)setup_widget(&fn_widgets[i],&fn_button_vtable,2,1);
    for(i=0;i<21;++i)setup_widget(&quick_widgets[i],&quick_button_vtable,2,1);
    for(i=0;i<2;++i)setup_widget(&dialog_widgets[i],&dialog_button_vtable,2,1);
}

int main(void) {
    fnq_mode_manager manager;
    fnq_mode_ops ops;
    fnq_mode_status status;
    unsigned i;
    memset(&ops,0,sizeof ops);
    ops.get_widget=get_widget;ops.get_parent=get_parent;ops.get_display=get_display;
    ops.set_mode=set_mode;ops.current_tid=current_tid;
    ops.current_generation=current_generation;
    ops.fn_view_vtable=&fn_vtable;ops.quick_view_vtable=&quick_vtable;
    ops.dialog_view_vtable=&dialog_vtable;ops.fn_button_vtable=&fn_button_vtable;
    ops.quick_button_vtable=&quick_button_vtable;ops.dialog_button_vtable=&dialog_button_vtable;
    CHECK(fnq_mode_init(&manager,&ops)==1);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.deployable==0 && status.policy_mode2_to_0==1);

    setup_all(); fn_widgets[10].bytes[0x30]=0; fn_widgets[11].bytes[0x21]=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    for(i=0;i<10;++i)CHECK(mode(&fn_widgets[i])==0);
    CHECK(mode(&fn_widgets[10])==2 && mode(&fn_widgets[11])==1);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.changed_mode2_to_0==10 && status.hidden_widgets==1 && status.skipped_other_mode==1);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    for(i=0;i<11;++i)CHECK(mode(&fn_widgets[i])==2);
    CHECK(mode(&fn_widgets[11])==1);

    setup_all(); fake_tid=78;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    fake_tid=77;

    /* A ViewBase pointer is not in Widget::getParent() ancestry.  A different
     * view must still be rejected by the native view-scoped getWidget lookup
     * and expected View vtable before any widget mode can change. */
    setup_all();
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,quick_view.bytes,77)==0);
    CHECK(mode(&quick_widgets[0])==2);

    /* getWidget may return an exact button only when its Widget ancestry has a
     * terminating layout root.  A parent cycle is not an owned layout tree. */
    setup_all(); fn_root_cycle=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    CHECK(mode(&fn_widgets[0])==2);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.last_error==FNQ_MODE_ERROR_OWNER);

    /* A different, terminating root is still foreign: every lookup resolved
     * through this ViewBase must share the first resolved widget's root. */
    setup_all(); fn_wrong_root=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    CHECK(mode(&fn_widgets[0])==2 && mode(&fn_widgets[1])==2);

    setup_all();
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_QUICK,quick_view.bytes,77)==1);
    for(i=0;i<21;++i)CHECK(mode(&quick_widgets[i])==0);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.duplicate_widget_ids==21);
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_DIALOG,dialog_view.bytes,77)==1);
    CHECK(mode(&dialog_widgets[0])==0 && mode(&dialog_widgets[1])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_DIALOG,dialog_view.bytes)==1);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_QUICK,quick_view.bytes)==1);

    setup_all(); put_ptr(fn_widgets[1].bytes,0,&quick_button_vtable);
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    CHECK(mode(&fn_widgets[0])==2);

    setup_all();
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_QUICK,quick_view.bytes,77)==1);
    quick_widgets[0].bytes[0x21]=1;
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_QUICK,quick_view.bytes)==0);
    CHECK(mode(&quick_widgets[0])==1);
    for(i=1;i<21;++i)CHECK(mode(&quick_widgets[i])==2);
    CHECK(manager.base.kind==FNQ_MODE_QUICK && manager.base.records[0].changed==1);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.restore_failures==1 && status.last_error==FNQ_MODE_ERROR_RESTORE_DRIFT);
    CHECK(fnq_mode_init(&manager,&ops)==1); /* isolated late-widget fixture */

    /* The entry can precede construction of ordinary Fn children. Refresh
     * sees the exact live view and normalizes only after they appear. */
    CHECK(fnq_mode_init(&manager,&ops)==1);
    setup_all(); missing_fn_mask=3; fn_widgets[2].bytes[0x30]=0;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    CHECK(mode(&fn_widgets[0])==2 && mode(&fn_widgets[1])==2 && mode(&fn_widgets[2])==2);
    missing_fn_mask=0; fn_widgets[2].bytes[0x30]=1;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    for(i=0;i<12;++i)CHECK(mode(&fn_widgets[i])==0);
    CHECK(fnq_mode_get_status(&manager,&status,sizeof status)==1);
    CHECK(status.hidden_widgets==0 && status.changed_mode2_to_0>=12);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    for(i=0;i<12;++i)CHECK(mode(&fn_widgets[i])==2);

    /* Wrong thread and generation never touch a newly visible button. */
    setup_all(); missing_fn_mask=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    missing_fn_mask=0; fake_tid=78;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==0);
    CHECK(mode(&fn_widgets[0])==2);
    fake_tid=77;fake_generation=2;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==0);
    CHECK(mode(&fn_widgets[0])==2);
    fake_generation=1;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    CHECK(mode(&fn_widgets[0])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);

    /* Failure on a later newly created child undoes this refresh's first
     * mode change but preserves the earlier entry snapshot. */
    setup_all();missing_fn_mask=3;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    missing_fn_mask=0;override_id=fn_ids[1];override_widget=foreign_root.bytes;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==0);
    CHECK(mode(&fn_widgets[0])==2 && mode(&fn_widgets[2])==0);
    override_widget=NULL;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    CHECK(mode(&fn_widgets[0])==0 && mode(&fn_widgets[1])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);

    /* A setter that reports no change leaves the original slot usable. */
    setup_all();missing_fn_mask=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    missing_fn_mask=0;set_noop=1;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==0);
    CHECK(mode(&fn_widgets[0])==2);
    set_noop=0;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);

    /* The same UI callback cannot recursively refresh an in-flight slot. */
    setup_all();missing_fn_mask=1;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    missing_fn_mask=0;reenter_manager=&manager;reenter_requested=1;
    CHECK(fnq_mode_refresh(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    CHECK(reenter_result==0 && mode(&fn_widgets[0])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);

    /* A saved pointer is never dereferenced after getWidget stops naming it. */
    setup_all();
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    manager.base.records[0].widget=(void *)(uintptr_t)0x10u;
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==0);
    CHECK(mode(&fn_widgets[0])==0 && mode(&fn_widgets[1])==2);
    CHECK(manager.base.kind==FNQ_MODE_FN && manager.base.records[0].changed==1);
    CHECK(fnq_mode_init(&manager,&ops)==1); /* isolated next fixture */

    /* Same-view core reentry may bump generation before the manager gets an
     * exit. The old mode snapshot must not be discarded un-restored. */
    setup_all();
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    fake_generation=2;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==0);
    CHECK(manager.base.generation==1 && manager.base.record_count==12);
    CHECK(mode(&fn_widgets[0])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);
    CHECK(mode(&fn_widgets[0])==2);

    /* Stale all-absent generation has no changed mode to abandon and can be
     * replaced once an exact new entry is observed. */
    setup_all();missing_fn_mask=(1u<<12)-1u;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    CHECK(manager.base.record_count==0);
    fake_generation=2;missing_fn_mask=0;
    CHECK(fnq_mode_enter(&manager,FNQ_MODE_FN,fn_view.bytes,77)==1);
    CHECK(manager.base.generation==2 && mode(&fn_widgets[0])==0);
    CHECK(fnq_mode_exit(&manager,FNQ_MODE_FN,fn_view.bytes)==1);

    printf("fnq mode manager host fixture: %u checks passed\n",checks);
    return 0;
}

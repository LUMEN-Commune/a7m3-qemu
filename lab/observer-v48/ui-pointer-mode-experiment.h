#ifndef A7_PC_POINTER_MODE_EXPERIMENT_H
#define A7_PC_POINTER_MODE_EXPERIMENT_H

/* Explicit disposable-PC experiment. Normal Widget::setMode only. */
static struct {
    uintptr_t view, widgets[8];
    uint32_t generation;
    int enabled;
} pc_pointer_mode;

static void pc_pointer_mode_command(int enable)
{
    a7m3_menu_receiver_status status;
    ui_touch_get_status_fn get_status = dlsym(RTLD_DEFAULT, "a7m3_menu_receiver_get_status");
    void *(*get_widget)(void *, uint32_t) = dlsym(RTLD_DEFAULT, "_ZN8ViewBase9getWidgetEj");
    void *(*cast_list)(void *) = dlsym(RTLD_DEFAULT, "_ZN15PAS_MenuListTab4castEPN2ux6wgtsys6WidgetE");
    void *(*get_parent)(const void *) = dlsym(RTLD_DEFAULT, "_ZNK2ux6wgtsys6Widget9getParentEv");
    void (*set_mode)(void *, unsigned char) = dlsym(RTLD_DEFAULT, "_ZN2ux6wgtsys6Widget7setModeENS0_10WidgetModeE");
    uintptr_t expected_view = (uintptr_t)dlsym(RTLD_DEFAULT, "a7m3_view_vtable_setting");
    uintptr_t expected_list = (uintptr_t)dlsym(RTLD_DEFAULT, "a7m3_view_vtable_tab_list");
    uintptr_t widgets[8], system, parent;
    unsigned i, depth;
    int ok=0, length;
    const char *reason="preflight";
    char line[256];
    memset(&status, 0, sizeof status);
    if (!get_status || !get_widget || !cast_list || !set_mode || !get_parent ||
        !expected_view || !expected_list || !object_base || !ui_touch_resolve()) goto done;
    if (!get_status(&status,sizeof status) || status.version!=1 || status.bytes!=sizeof status ||
        status.ui_tid!=syscall(224) || status.view<4096 ||
        pc_layout_word(status.view,0)!=expected_view ||
        pc_layout_word(status.view,0x130)!=1 || pc_layout_word(status.view,4)!=1) goto done;
    system=(uintptr_t)touch_api.get_system();
    if (!system || pc_layout_word(system,0x4b8)) { reason="capture"; goto done; }
    widgets[0]=(uintptr_t)get_widget((void *)status.view,0xa056f604);
    if (widgets[0]<4096 || (uintptr_t)cast_list((void *)widgets[0])!=widgets[0] ||
        pc_layout_word(widgets[0],0)!=expected_list ||
        pc_layout_word(widgets[0],0x1c)!=widgets[0]) goto done;
    parent=(uintptr_t)get_parent((const void *)widgets[0]);
    for(depth=0;parent && depth<16;++depth) {
        if (*(const unsigned char *)(parent+0x21)!=0) { reason="ancestor-mode"; goto done; }
        parent=(uintptr_t)get_parent((const void *)parent);
    }
    if(parent) { reason="ancestry-depth"; goto done; }
    for(i=1;i<7;++i) {
        widgets[i]=widgets[0]+0x9298+(i-1)*0x10a8+0x1c8;
        if(pc_layout_word(widgets[i],0)!=object_base+0x12201e0 ||
           pc_layout_word(widgets[i],0x1c)!=widgets[i] ||
           pc_layout_word(object_base+0x12201e0,0x68)!=object_base+0x13b877) {
            reason="button-identity"; goto done;
        }
    }
    /* Actual parent chain observed on the running original UI. */
    widgets[7]=widgets[0]+0x82a0;
    if(pc_layout_word(widgets[7],0x1c)!=widgets[7] ||
       (uintptr_t)get_parent((const void *)widgets[7])!=widgets[0]) {
        reason="row-group-identity"; goto done;
    }
    for(i=1;i<7;++i) {
        uintptr_t row=widgets[i]-0x1c8;
        if((uintptr_t)get_parent((const void *)widgets[i])!=row ||
           (uintptr_t)get_parent((const void *)row)!=widgets[7]) {
            reason="row-group-chain"; goto done;
        }
    }
    if(enable==pc_pointer_mode.enabled) { reason="state"; goto done; }
    if(!enable && (pc_pointer_mode.view!=status.view ||
        pc_pointer_mode.generation!=status.generation)) { reason="owner-changed"; goto done; }
    for(i=0;i<8;++i) {
        if((!enable && pc_pointer_mode.widgets[i]!=widgets[i]) ||
           *(const unsigned char *)(widgets[i]+0x21)!=(enable ? 2 : 0)) {
            reason="mode-drift"; goto done;
        }
    }
    /* All eight identities and preimages checked before the first mutation. */
    for(i=0;i<8;++i) set_mode((void *)widgets[i],enable ? 0 : 2);
    for(i=0;i<8;++i) {
        if(*(const unsigned char *)(widgets[i]+0x21)!=(enable ? 0 : 2)) {
            reason="readback"; goto done;
        }
    }
    memcpy(pc_pointer_mode.widgets,widgets,sizeof widgets);
    pc_pointer_mode.view=status.view;
    pc_pointer_mode.generation=status.generation;
    pc_pointer_mode.enabled=enable;
    ok=1; reason="verified";
done:
    length=snprintf(line,sizeof line,"UI_POINTER_MODE {\"enable\":%s,\"ok\":%s,"
        "\"reason\":\"%s\",\"widgets\":%u,\"scope\":\"PC-only\"}\n",
        enable ? "true":"false",ok ? "true":"false",reason,ok ? 8u:0u);
    if(length>0 && length<(int)sizeof line) write(2,line,length);
}
#endif

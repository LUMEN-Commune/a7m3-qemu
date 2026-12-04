#include "../receiver/receiver.h"
#include "../popup/popup_mode_normalizer.h"

#include <stddef.h>
#include <stdint.h>

extern void *get_widget(void *, uint32_t) __asm__("_ZN8ViewBase9getWidgetEj");
extern void *cast_tab(void *) __asm__("_ZN15PAS_MenuListTab4castEPN2ux6wgtsys6WidgetE");
extern void *cast_categorized(void *) __asm__("_ZN27PAS_MenuListCategorizedItem4castEPN2ux6wgtsys6WidgetE");
extern int get_display(void *) __asm__("_ZN20LayoutableWidgetBase12getDispStateEv");
extern void *get_parent(const void *) __asm__("_ZNK2ux6wgtsys6Widget9getParentEv");
extern int node_count(void *, uint32_t *) __asm__("_ZN18CmnViewSettingNode18getCountSelectableERi");
extern void set_mode(void *, uint32_t) __asm__("_ZN2ux6wgtsys6Widget7setModeENS0_10WidgetModeE");
extern const unsigned char setting_vptr __asm__("a7m3_view_vtable_setting");
extern const unsigned char tab_vptr __asm__("a7m3_view_vtable_tab_list");
extern const unsigned char cat_vptr __asm__("a7m3_view_vtable_categorized_list");
extern const unsigned char popup_vptr __asm__("a7m3_view_vtable_popup");
extern const unsigned char node_vptr __asm__("a7m3_obj_vtable_popup_node");
extern const unsigned char label_vptr __asm__("a7m3_obj_vtable_popup_label");
extern const unsigned char calc_vptr __asm__("a7m3_obj_vtable_popup_calc");

static a7m3_popup_v8_mode_state popup_state;
static const a7m3_popup_v8_mode_ops popup_ops={get_widget,cast_tab,
    cast_categorized,get_display,get_parent,node_count,set_mode,&setting_vptr,&tab_vptr,
    &cat_vptr,&popup_vptr,&node_vptr,&label_vptr,&calc_vptr};

static int owner_status(a7m3_menu_receiver_status *status) {
    register int32_t tid __asm__("r0");
    register int32_t number __asm__("r7")=224;
    __asm__ volatile("svc 0":"=r"(tid):"r"(number):"memory","cc");
    return a7m3_menu_receiver_get_status(status,sizeof *status) &&
        status->version==A7M3_MENU_RECEIVER_STATUS_VERSION &&
        status->bytes==sizeof *status && status->initialized &&
        status->view && status->ui_tid==tid;
}

void a7m3_menu_receiver_popup_opened(void *popup,void *model_node) {
    a7m3_menu_receiver_status status;
    if (!owner_status(&status)) return;
    if (popup_state.bound) return;
    if (!a7m3_popup_v8_bind(&popup_state,&popup_ops,(void *)status.view)) return;
    if (!a7m3_popup_v8_opened(&popup_state,&popup_ops,popup,model_node))
        (void)a7m3_popup_v8_unbind(&popup_state,&popup_ops,(void *)status.view);
}

void a7m3_menu_receiver_popup_closing(void *popup) {
    a7m3_menu_receiver_status status;
    if (!owner_status(&status) || popup_state.view!=(void *)status.view ||
        popup_state.popup!=popup) return;
    (void)a7m3_menu_receiver_cancel_input((void *)status.view);
    (void)a7m3_popup_v8_unbind(&popup_state,&popup_ops,(void *)status.view);
}

void a7m3_menu_popup_prepare_exit(void *view) {
    a7m3_menu_receiver_status status;
    if (!owner_status(&status) || (void *)status.view!=view ||
        popup_state.view!=view) return;
    (void)a7m3_menu_receiver_cancel_input(view);
    (void)a7m3_popup_v8_unbind(&popup_state,&popup_ops,view);
}

void a7m3_menu_popup_refresh(void *view) {
    a7m3_menu_receiver_status status;
    if (!owner_status(&status) || (void *)status.view!=view ||
        popup_state.view!=view || !popup_state.normalized) return;
    (void)a7m3_popup_v8_refresh(&popup_state,&popup_ops,
        popup_state.popup,popup_state.model_node);
}

/* Original physical keys can restore visible label mode 2 while this popup
 * remains bound. The resident calls this only from its validated native
 * prepress, before stock hit testing. All scene, geometry and four-capture
 * checks are repeated here on the MENU UI thread. */
int a7m3_menu_popup_prepress_rearm(int32_t x,int32_t y) {
    a7m3_menu_receiver_status status;
    void *popup=NULL,*model=NULL;
    if (!owner_status(&status) || !status.active || status.captured ||
        !popup_state.bound || !popup_state.normalized ||
        popup_state.view!=(void *)status.view ||
        popup_state.list!=(void *)status.list ||
        !menu_receiver_popup_prepress_eligible((void *)status.view,
            (void *)status.list,status.generation,x,y,&popup,&model) ||
        popup!=popup_state.popup || model!=popup_state.model_node) return 0;
    return a7m3_popup_v8_refresh(&popup_state,&popup_ops,popup,model);
}

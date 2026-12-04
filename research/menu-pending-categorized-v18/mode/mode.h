#ifndef A7_MENU_MODE_CATEGORY_INTEGRATION_H
#define A7_MENU_MODE_CATEGORY_INTEGRATION_H

#include <stdint.h>
#include "../receiver/receiver.h"

typedef struct menu_mode_ops {
    void (*original_show)(void *, unsigned char);
    void (*set_mode)(void *, unsigned char);
    void (*set_default)(void *, uint32_t);
    int (*get_display)(void *);
    void *(*parent)(const void *);
    void *(*get_widget)(void *, uint32_t);
    const void *tab_vtable;
    const void *categorized_vtable;
    const void *row_vtable;
    const void *header_group_vtable;
    const void *header_icon_vtable;
} menu_mode_ops;

int menu_mode_tab_normalize(void *list, const menu_mode_ops *ops);
int menu_mode_tab_restore(void *list, const menu_mode_ops *ops);
int menu_mode_categorized_normalize(void *list, const menu_mode_ops *ops);
int menu_mode_categorized_restore(void *list, const menu_mode_ops *ops);
static inline int menu_mode_categorized_prepress(void *view, void *list,
    uint32_t generation, int32_t x, int32_t y, const menu_mode_ops *ops) {
    return menu_receiver_categorized_prepress_eligible(view,list,generation,x,y) &&
        menu_mode_categorized_normalize(list,ops);
}
static inline int menu_mode_categorized_pending_prepress(void *view,
    uint32_t generation, int32_t x, int32_t y, const menu_mode_ops *ops) {
    a7m3_menu_categorized_pending receipt={0};
    return menu_receiver_categorized_pending_eligible(view,generation,x,y,&receipt) &&
        menu_mode_categorized_normalize(receipt.list,ops) &&
        menu_receiver_categorized_pending_publish(&receipt);
}
/* The Tab header is a separate group of six proven paired visual children.
 * It uses Widget::setMode only; no Layoutable default-mode call is legal for
 * these icons.  Hidden mode-3 children are validated then left untouched. */
int menu_mode_tab_header_normalize(void *list, const menu_mode_ops *ops);
int menu_mode_tab_header_restore(void *list, const menu_mode_ops *ops);
/* Family-specific ViewBase lookup; it never retries the other widget ID. */
void *menu_mode_owned_list(void *view, uint32_t family,
                           const menu_mode_ops *ops);

/* Testable cores: original_show is invoked exactly once before any decision. */
int menu_mode_tab_after_layout_checked(
    void *list, unsigned char hidden, int current_owner, const menu_mode_ops *ops);
int menu_mode_categorized_after_layout_checked(
    void *list, unsigned char hidden, int current_owner, const menu_mode_ops *ops);

/* Call after the original one-argument stock refresh returns. */
int menu_mode_after_refresh_checked(void *view, void *list, uint32_t family,
                                    const menu_mode_ops *ops);

typedef struct menu_popup_return {
    void *view, *list, *popup;
    void *status_view, *status_list;
    uint32_t family, app_state, normal_state, popup_open;
    int current_owner, active, foreground, capture_clear;
} menu_popup_return;

/* Purely checked post-stock-close gate; testable with exact widget graph. */
int menu_mode_after_popup_close_checked(const menu_popup_return *state,
                                        const menu_mode_ops *ops);
typedef struct menu_return_token {
    void *view, *list, *popup;
    a7m3_menu_return_model model;
    uint32_t generation, armed;
} menu_return_token;
int menu_return_arm_checked(menu_return_token *token,
                            const menu_popup_return *closed,
                            const a7m3_menu_return_model *model,
                            uint32_t generation,const menu_mode_ops *ops);
int menu_return_preserve_refresh_checked(const menu_return_token *token,
                                         void *status_view,void *status_list,
                                         uint32_t generation,int active,
                                         int capture_clear,void *refresh_list,
                                         uint32_t refresh_family,
                                         const menu_mode_ops *ops);
int menu_return_refresh_gate(menu_return_token *token,
                             void *status_view,void *status_list,
                             uint32_t generation,int active,
                             int capture_clear,void *refresh_list,
                             uint32_t refresh_family,
                             const menu_mode_ops *ops);
/* Eligibility: -1 invalid scene, 0 same scene/non-row or gray, 1 row. */
int menu_return_prepress_checked(menu_return_token *token,
                                 void *status_view,void *status_list,
                                 uint32_t generation,int active,int capture_clear,
                                 int eligibility,
                                 const a7m3_menu_return_model *model,
                                 const menu_mode_ops *ops);
typedef struct menu_warning_prepress {
    void *view, *list, *status_view, *status_list;
    uint32_t family, app_state, normal_state, popup_open;
    uint32_t generation, status_generation;
    int current_owner, active, capture_clear, eligibility;
    a7m3_menu_return_model first_model, current_model;
} menu_warning_prepress;
int menu_warning_prepress_checked(const menu_warning_prepress *state,
                                  const menu_mode_ops *ops);
int a7m3_menu_mode_after_refresh(void *list, uint32_t family);
int a7m3_menu_mode_prepress_return(int32_t x, int32_t y);
void a7m3_menu_mode_cancel_return(void);

void a7m3_menu_mode_tab_after_layout(void *list, unsigned char hidden);
void a7m3_menu_mode_categorized_after_layout(void *list, unsigned char hidden);
void a7m3_menu_mode_setting_exit(void *view);

#endif

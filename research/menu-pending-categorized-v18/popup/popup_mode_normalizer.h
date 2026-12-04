#ifndef A7M3_POPUP_V8_MODE_NORMALIZER_H
#define A7M3_POPUP_V8_MODE_NORMALIZER_H

#include <stdint.h>

typedef struct a7m3_popup_v8_mode_ops {
    void *(*get_widget)(void *view, uint32_t widget_id);
    void *(*cast_tab)(void *widget);
    void *(*cast_categorized)(void *widget);
    int (*get_display)(void *layoutable_widget);
    void *(*get_parent)(const void *widget);
    int (*node_count)(void *node, uint32_t *count);
    void (*set_mode)(void *widget, uint32_t mode);
    const void *setting_vptr;
    const void *tab_list_vptr;
    const void *categorized_list_vptr;
    const void *popup_vptr;
    const void *widget_node_vptr;
    const void *label_vptr;
    const void *calc_hlt_vptr;
} a7m3_popup_v8_mode_ops;

typedef struct a7m3_popup_v8_mode_state {
    void *view;
    void *list;
    void *popup_parent;
    void *popup;
    void *model_node;
    uint32_t categorized;
    uint32_t visible_labels;
    uint32_t bound;
    uint32_t normalized;
    uint32_t parent_original_mode;
    uint32_t parent_owned;
    uint32_t calc_original_mode;
    uint32_t calc_owned;
} a7m3_popup_v8_mode_state;

int a7m3_popup_v8_bind(a7m3_popup_v8_mode_state *state,
                       const a7m3_popup_v8_mode_ops *ops, void *view);
int a7m3_popup_v8_opened(a7m3_popup_v8_mode_state *state,
                         const a7m3_popup_v8_mode_ops *ops,
                         void *popup, void *model_node);
int a7m3_popup_v8_refresh(a7m3_popup_v8_mode_state *state,
                          const a7m3_popup_v8_mode_ops *ops,
                          void *popup, void *model_node);
int a7m3_popup_v8_closing(a7m3_popup_v8_mode_state *state,
                          const a7m3_popup_v8_mode_ops *ops, void *popup);
int a7m3_popup_v8_unbind(a7m3_popup_v8_mode_state *state,
                         const a7m3_popup_v8_mode_ops *ops, void *view);

#endif

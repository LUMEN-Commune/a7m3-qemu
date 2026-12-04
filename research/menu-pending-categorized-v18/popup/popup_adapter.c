#include "popup_adapter.h"

#include <stddef.h>

#if defined(POPUP_ADAPTER_HOST_TEST)
void popup_adapter_host_stock_on_mouse(void *, const void *);
int popup_adapter_host_stock_open(void *, void *, void *);
int popup_adapter_host_stock_close(void *);
#define STOCK_ON_MOUSE popup_adapter_host_stock_on_mouse
#define STOCK_OPEN popup_adapter_host_stock_open
#define STOCK_CLOSE popup_adapter_host_stock_close
#else
extern void stock_widgetbase_on_mouse(void *, const void *)
    __asm__("_ZN2ux6wgtsys10WidgetBase12onMouseEventERKNS0_10MouseEventE");
#define STOCK_ON_MOUSE stock_widgetbase_on_mouse
extern int stock_popup_open(void *, void *, void *)
    __asm__("a7m3_view_popup_open_original");
extern int stock_popup_close(void *)
    __asm__("a7m3_view_popup_close_original");
#define STOCK_OPEN stock_popup_open
#define STOCK_CLOSE stock_popup_close
#endif

extern int a7m3_menu_receiver_header_icon_claim(void *receiver,
                                                 const void *event);
extern int a7m3_menu_mode_after_popup_close(void *popup);
extern void a7m3_menu_mode_cancel_return(void);

static void dispatch(void *receiver, const void *event, uint32_t kind) {
    int claimed;

    /* A framework virtual call supplies both values. Avoid manufacturing a
     * stock C++ reference call for malformed direct callers. */
    if (receiver == NULL || event == NULL) return;

    claimed = a7m3_menu_receiver_popup_claim(receiver, event, kind);
    if (claimed != 1 && kind == A7M3_POPUP_RECEIVER_ICON)
        claimed = a7m3_menu_receiver_header_icon_claim(receiver, event);
    if (claimed != 1) STOCK_ON_MOUSE(receiver, event);
}

void a7m3_popup_v8_label_event(void *receiver, const void *event) {
    dispatch(receiver, event, A7M3_POPUP_RECEIVER_LABEL);
}

void a7m3_popup_v8_icon_event(void *receiver, const void *event) {
    dispatch(receiver, event, A7M3_POPUP_RECEIVER_ICON);
}

int a7m3_popup_v8_open_wrapper(void *popup, void *open_info, void *node) {
    int result = STOCK_OPEN(popup, open_info, node);
    if (result == 1) {
        a7m3_menu_mode_cancel_return();
        a7m3_menu_receiver_popup_opened(popup, node);
    }
    return result;
}

int a7m3_popup_v8_close_wrapper(void *popup) {
    a7m3_menu_mode_cancel_return();
    a7m3_menu_receiver_popup_closing(popup);
    int result = STOCK_CLOSE(popup);
    /* The stock close hides the ordinary row group without refreshing its
     * layout. Restore touch mode only after the original close completed. */
    if (result == 1) (void)a7m3_menu_mode_after_popup_close(popup);
    return result;
}

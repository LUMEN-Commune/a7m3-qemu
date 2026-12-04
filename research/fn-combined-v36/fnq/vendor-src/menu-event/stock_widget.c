#include "menu_event.h"

/* Normal ELF imports of existing ARM EABI widget methods. 'self' is the
 * implicit C++ this pointer. No addresses are looked up or changed at runtime. */
extern uint32_t stock_kind(const void *) __asm__("_ZNK2ux6wgtsys10MouseEvent12getEventTypeEv");
extern uint32_t stock_mouse(const void *) __asm__("_ZNK2ux6wgtsys10MouseEvent8getMouseEv");
extern uint32_t stock_button(const void *) __asm__("_ZNK2ux6wgtsys10MouseEvent9getButtonEv");
extern void *stock_widget_system(void) __asm__("_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
extern void stock_framebuffer_position(const void *, unsigned char, int16_t *, int16_t *)
    __asm__("_ZNK2ux6wgtsys12WidgetSystem24getMousePosInFramebufferEhRsS2_");

uint32_t menu_native_kind(const void *event) { return stock_kind(event); }
uint32_t menu_native_mouse(const void *event) { return stock_mouse(event); }
uint32_t menu_native_button(const void *event) { return stock_button(event); }

static int framebuffer_position(void *ui, uint32_t mouse, int32_t *x, int32_t *y) {
    (void)ui;
    void *system = stock_widget_system();
    if (!system || mouse >= 4) return 0;
    int16_t sx, sy;
    stock_framebuffer_position(system, (unsigned char)mouse, &sx, &sy);
    *x = sx;
    *y = sy;
    return 1;
}

enum tap_result menu_widget_event_404(tap_state *state, const tap_menu_ops *ops,
                                     menu_event_resolve resolve, uint32_t receiver,
                                     const void *record, size_t record_bytes,
                                     int native_handled, uint32_t threshold) {
    return menu_event_404(state, ops, resolve, framebuffer_position, receiver,
                          record, record_bytes, native_handled, threshold);
}

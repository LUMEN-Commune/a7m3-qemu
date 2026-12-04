#ifndef A7M3_POPUP_V8_ADAPTER_H
#define A7M3_POPUP_V8_ADAPTER_H

#include <stdint.h>

#if defined(__GNUC__)
#define A7M3_POPUP_EXPORT __attribute__((visibility("default")))
#else
#define A7M3_POPUP_EXPORT
#endif

enum a7m3_popup_receiver_kind {
    A7M3_POPUP_RECEIVER_LABEL = 1,
    A7M3_POPUP_RECEIVER_ICON = 2
};

/* Implemented by the receiver integration. Return exactly 1 only when the
 * event belongs to an exact live popup object and has been claimed. */
int a7m3_menu_receiver_popup_claim(void *receiver, const void *event,
                                   uint32_t receiver_kind);

/* Implemented by the completed header receiver.  The icon adapter consults
 * it only after popup ownership returns other than 1.  Labels never call it. */
int a7m3_menu_receiver_header_icon_claim(void *receiver, const void *event);

/* Called only after/before the exact stock open/close bodies.  The receiver
 * owns exact-view validation and bounded mode normalization. */
void a7m3_menu_receiver_popup_opened(void *popup, void *model_node);
void a7m3_menu_receiver_popup_closing(void *popup);

/* These two entry points are normal link targets for the original class
 * vtable relocations. They do not edit a vtable or install a runtime hook. */
A7M3_POPUP_EXPORT void a7m3_popup_v8_label_event(
    void *receiver, const void *event);
A7M3_POPUP_EXPORT void a7m3_popup_v8_icon_event(
    void *receiver, const void *event);

/* Normal-import wrappers for the two stock PAS_MenuListPopup PLT slots. */
A7M3_POPUP_EXPORT int a7m3_popup_v8_open_wrapper(
    void *popup, void *open_info, void *node);
A7M3_POPUP_EXPORT int a7m3_popup_v8_close_wrapper(void *popup);

#endif

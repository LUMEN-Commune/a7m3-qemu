#ifndef A7M3_MENU_DIRECT_RECEIVER_H
#define A7M3_MENU_DIRECT_RECEIVER_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#if defined(__GNUC__)
#define A7M3_RECEIVER_EXPORT __attribute__((visibility("default")))
#else
#define A7M3_RECEIVER_EXPORT
#endif

/* The component remains a non-deployable offline candidate until integrated
 * load/UI/hardware gates pass.  Popup selection itself uses only the proved
 * stock view-level physical-navigation wrappers; it performs no cache writes. */
#define A7M3_MENU_RECEIVER_DEPLOYABLE 0
#define A7M3_MENU_RECEIVER_STATUS_VERSION UINT32_C(1)

typedef void (*a7m3_touch_bridge_callback)(void *owner, void *receiver,
                                           const void *event);

/* These three functions are the only view/libObj call sites introduced by the
 * offline rewriter.  Entry and exit always forward to their stock bodies. */
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_setting_entry(void *view);
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_setting_exit(void *view);
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_row_event(void *receiver,
                                                       const void *event);

/* Registered with the libObj bridge while one exact ViewSettingMenu instance
 * is active.  The bridge supplies its private owner context; this function
 * accepts only the matching active owner and exact popup label/icon objects. */
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_popup_event(
    void *owner, void *receiver, const void *event);

typedef struct a7m3_menu_receiver_status {
    uint32_t version;
    uint32_t bytes;
    uint32_t initialized;
    uint32_t active;
    uint32_t generation;
    int32_t ui_tid;
    uintptr_t view;
    uintptr_t list;
    uintptr_t captured;
    uint32_t deployable;
    uint32_t ordinary_enabled;
    uint32_t popup_selection_native_equivalent;
    uint32_t popup_current_selection_only;
    uint32_t entry_count;
    uint32_t exit_count;
    uint32_t receiver_event_count;
    uint32_t receiver_reject_count;
    uint32_t mouse_down_count;
    uint32_t mouse_up_count;
    uint32_t select_count;
    uint32_t select_ok_count;
    uint32_t commit_count;
    uint32_t commit_ok_count;
    uint32_t commit_reject_count;
    uint32_t last_tap_result;
} a7m3_menu_receiver_status;

/* Observational counters only; this function does not traverse UI state. */
A7M3_RECEIVER_EXPORT int a7m3_menu_receiver_get_status(
    a7m3_menu_receiver_status *out, size_t out_size);

extern A7M3_RECEIVER_EXPORT const uint32_t a7m3_menu_receiver_deployable;

#ifdef __cplusplus
}
#endif

#endif

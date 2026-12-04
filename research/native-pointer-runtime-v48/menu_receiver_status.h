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

/* NOT_INSTALLABLE: this is an isolated ordinary-menu row-container prototype.
 * It has no camera load/hardware-touch evidence and makes no popup/Fn/Quick
 * claim.  Final firmware integration is deliberately outside this source. */
#define A7M3_MENU_RECEIVER_DEPLOYABLE 0
#define A7M3_MENU_RECEIVER_STATUS_VERSION UINT32_C(2)

/* Entry and exit always forward to their stock bodies. */
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_setting_entry(void *view);
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_setting_exit(void *view);

/* Normally linked narrow entry for the observed PAS_BtnPopup row container.
 * It claims only an exact row owned by the current ViewSettingMenu/UI thread.
 * Every unclaimed path calls stock WidgetBase::onMouseEvent exactly once. */
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_container_event(
    void *row, const void *event);

/* Optional PAS_MenuListTab class-receiver bridge for verified header-child
 * hits.  The claim form returns 1 only after this component has consumed the
 * event; callers must retain stock list onMouse handling when it returns 0. */
A7M3_RECEIVER_EXPORT int a7m3_menu_receiver_list_header_claim(
    void *list, const void *event);
A7M3_RECEIVER_EXPORT void a7m3_menu_receiver_list_header_event(
    void *list, const void *event);

/* Called by the already-relocated generic GEN_Icon bridge only after its
 * exact popup claim returned 0.  It recognizes current normalized header
 * icons and retains capture on the exact native hit icon. */
A7M3_RECEIVER_EXPORT int a7m3_menu_receiver_header_icon_claim(
    void *receiver, const void *event);

/* Narrow lifecycle bridge for the popup owner.  It only cancels this
 * receiver's active input when called on the current menu UI thread. */
A7M3_RECEIVER_EXPORT int a7m3_menu_receiver_cancel_input(void *view);

/* The PC dispatcher owns all phases after an accepted down. */
A7M3_RECEIVER_EXPORT int a7m3_menu_categorized_pointer(
    uint32_t phase, int32_t x, int32_t y);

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

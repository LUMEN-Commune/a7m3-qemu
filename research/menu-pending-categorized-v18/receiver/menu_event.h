#ifndef MENU_EVENT_H
#define MENU_EVENT_H

#include <stddef.h>
#include "menu_tap.h"

/* UI-thread event consumer for controls that delegate menu activation. The
 * application owns state for the current view and resets it on exit, model
 * replacement, focus loss or capture cancellation. resolve returns the actual
 * enabled topmost menu target in the current view at screen (x,y); the
 * receiver supplied by the native dispatcher may be the captured control. */
typedef int (*menu_event_resolve)(void *ui, uint32_t receiver, int32_t x,
                                  int32_t y, tap_target *resolved);
typedef int (*menu_event_position)(void *ui, uint32_t mouse, int32_t *x, int32_t *y);

/* record starts at the native widget's MouseEvent argument. native_handled is
 * true if the native UI already owns the semantic action. tap_result reports
 * gesture progress only; it is not a native dispatch return value. */
enum tap_result menu_event_404(tap_state *state, const tap_menu_ops *ops,
                               menu_event_resolve resolve, menu_event_position position,
                               uint32_t receiver,
                               const void *record, size_t record_bytes,
                               int native_handled, uint32_t threshold);

/* Application-facing entry: obtains current framebuffer coordinates through
 * the stock WidgetSystem. Call from the owning menu's UI event handler. */
enum tap_result menu_widget_event_404(tap_state *state, const tap_menu_ops *ops,
                                     menu_event_resolve resolve, uint32_t receiver,
                                     const void *record, size_t record_bytes,
                                     int native_handled, uint32_t threshold);

#endif

#ifndef A7_NATIVE_DETAIL_INPUT_H
#define A7_NATIVE_DETAIL_INPUT_H

#include <stdint.h>

typedef int (*a7_detail_pointer_fn)(uint32_t, int32_t, int32_t);
typedef int (*a7_drag_replay_safe_fn)(int32_t, int32_t);
typedef int (*a7_menu_return_prepress_fn)(int32_t, int32_t);

typedef struct {
    uint32_t stock_move, stock_press, stock_release;
    uint32_t owned_press, owned_move, owned_release, owned_cancel;
    uint32_t refused_stale, refused_foreign;
    uint32_t active;
    int32_t owner_tid;
} a7_detail_input_status;

/* The caller pins code and verifies the three stock member-function pairs
 * before publishing these callbacks. No camera or file access occurs here. */
int a7_detail_input_init(uintptr_t obj_bias, a7_detail_pointer_fn pointer);
int a7_detail_input_set_drag(a7_detail_pointer_fn drag,
                             a7_drag_replay_safe_fn replay_safe);
int a7_detail_input_set_menu_return(a7_menu_return_prepress_fn prepress);
void a7_detail_input_enable(int enabled);
void a7_detail_input_move(void *system, const void *message);
void a7_detail_input_press(void *system, const void *message);
void a7_detail_input_release(void *system, const void *message);
void a7_detail_input_status_copy(a7_detail_input_status *out);

#endif

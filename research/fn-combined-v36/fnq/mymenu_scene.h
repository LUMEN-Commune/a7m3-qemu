#ifndef A7M3_MYMENU_SCENE_H
#define A7M3_MYMENU_SCENE_H

#include <stdint.h>
#include <stddef.h>

/* Isolated offline contract. No receiver or runtime links to this module. */
#define A7M3_MYMENU_TOUCH_DEPLOYABLE 0

enum mymenu_kind {
    MYMENU_NONE = 0,
    MYMENU_ADD_ITEMS = 1,
    MYMENU_ADD_TARGET = 2,
    MYMENU_SORT_SOURCE = 3,
    MYMENU_SORT_TARGET = 4
};

enum mymenu_step {
    MYMENU_STEP_REFUSE = 0,
    MYMENU_STEP_UP = 1,
    MYMENU_STEP_DOWN = 2,
    MYMENU_STEP_ENTER = 3
};

/* MENU17 already binds these exact original Widget methods. A future owner
 * must bind them only after its current UI-thread/capture/scene checks. */
typedef struct mymenu_hit_ops {
    int (*stock_is_hit)(void *widget, const float *point);
    void *(*stock_parent)(const void *widget);
} mymenu_hit_ops;

typedef struct mymenu_event_ops {
    void *(*stock_event_factory)(uint32_t event, unsigned char phase);
    void (*stock_event_push)(void *event);
} mymenu_event_ops;

/* A future scene reader must fill this from one current original View and
 * exact indexed widget. It must check current ownership and capture itself.
 * The raw GEN_Icon quartet is intentionally absent. */
typedef struct mymenu_scene {
    uintptr_t view2_base;
    uintptr_t widget_vtable;
    uintptr_t model_vtable;
    uintptr_t widget_self;
    uintptr_t widget_address;
    uintptr_t model_address;
    uint32_t page;
    uint32_t mode;
    uint32_t family;
    uint32_t root_present;
    uint32_t root188;
    uint32_t widget_id;
    uint32_t widget_mode;
    uint32_t widget_display;
    uint32_t field60;
    uint32_t field64;
    uint32_t options_word4;
    uint32_t options_word8;
    uint32_t selection_word20;
    uint32_t selection_word24;
} mymenu_scene;

/* A caller must snapshot these from the current original model. Options
 * groups are nested 12-byte vectors; selection pages each hold six 12-byte
 * records. All three words are ff in the observed empty records. A partial
 * sentinel mismatch is rejected. The model's +0x24 getter counts nonempty
 * pages, not visible rows. */
typedef struct mymenu_model_window {
    uint32_t options_group_count;
    uint32_t options_group_lengths[64];
    uint32_t selection_page_count;
    uint32_t selection_slot_word0[5][6];
    uint32_t selection_slot_word4[5][6];
    uint32_t selection_slot_word8[5][6];
} mymenu_model_window;

typedef struct mymenu_row_window {
    uint32_t total_items;
    uint32_t first_absolute;
    uint32_t visible_count;
    uint32_t selected_absolute;
    uint32_t occupied_count;
} mymenu_row_window;

/* Derive the current row window from source-backed model vectors. The
 * window's total, first and absolute cursor are distinct from six visuals. */
int mymenu_derive_rows(const mymenu_scene *scene,
                       const mymenu_model_window *model,
                       mymenu_row_window *rows);

/* Positive only for observed exact classes and mode/ID/state pairings.
 * This never proves a point lies in an actionable hit area. */
enum mymenu_kind mymenu_classify(const mymenu_scene *scene,
                                uint32_t *selected_slot);

/* No action is emitted until a later verified hit provider supplies a slot.
 * Even then, only one original key intent is planned; the caller must re-read
 * the original model before planning another key. No key is sent here. */
enum mymenu_step mymenu_plan_one(const mymenu_scene *scene,
                                uint32_t target_slot,
                                const mymenu_model_window *model,
                                int verified_hit_witness,
                                int verified_dispatch_witness);

/* Uses stock Widget::isHit for all six constructor-linked GEN_Icon visuals.
 * Sort insertion geometry remains unverified and is refused here. The icon's
 * mode-2 state is preserved; no renderer or hit-mode mutation. */
int mymenu_hit_slot(const mymenu_scene *scene, void *widget,
                   uintptr_t libobj_base, const mymenu_model_window *model,
                   const float point[2], const mymenu_hit_ops *ops,
                   uint32_t *hit_slot);

/* Emits one original release event only after the owner has revalidated
 * identity, generation, current scene, UI thread and capture. */
int mymenu_emit_one(enum mymenu_step step,
                   int current_owner, int same_generation,
                   int capture_clear, const mymenu_event_ops *ops);

#endif

#ifndef A7M3_FNQ_MODE_MANAGER_H
#define A7M3_FNQ_MODE_MANAGER_H

#include <stddef.h>
#include <stdint.h>

#define FNQ_MODE_MAX_WIDGETS 42u
#define FNQ_MODE_STATUS_VERSION UINT32_C(1)

enum fnq_mode_kind {
    FNQ_MODE_NONE = 0,
    FNQ_MODE_FN = 1,
    FNQ_MODE_QUICK = 2,
    FNQ_MODE_DIALOG = 3
};

enum fnq_mode_error {
    FNQ_MODE_ERROR_NONE = 0,
    FNQ_MODE_ERROR_ARGUMENT = 1,
    FNQ_MODE_ERROR_THREAD = 2,
    FNQ_MODE_ERROR_VIEW_IDENTITY = 3,
    FNQ_MODE_ERROR_WIDGET_IDENTITY = 4,
    FNQ_MODE_ERROR_OWNER = 5,
    FNQ_MODE_ERROR_SET_READBACK = 6,
    FNQ_MODE_ERROR_ACTIVE_CONFLICT = 7,
    FNQ_MODE_ERROR_RESTORE_DRIFT = 8
};

typedef struct fnq_mode_ops {
    void *(*get_widget)(void *view, uint32_t id);
    void *(*get_parent)(const void *widget);
    int (*get_display)(void *widget);
    void (*set_mode)(void *widget, unsigned char mode);
    int32_t (*current_tid)(void);
    /* Zero unless the exact kind/view is still the active core view. */
    uint32_t (*current_generation)(enum fnq_mode_kind kind, void *view);
    const void *fn_view_vtable;
    const void *quick_view_vtable;
    const void *dialog_view_vtable;
    const void *fn_button_vtable;
    const void *quick_button_vtable;
    const void *dialog_button_vtable;
} fnq_mode_ops;

typedef struct fnq_mode_record {
    void *widget;
    uint32_t id;
    uint8_t before;
    uint8_t changed;
    uint8_t visible_seen;
    uint8_t reserved;
} fnq_mode_record;

typedef struct fnq_mode_slot {
    void *view;
    void *layout_root;
    enum fnq_mode_kind kind;
    int32_t ui_tid;
    uint32_t generation;
    uint32_t busy;
    uint32_t record_count;
    fnq_mode_record records[FNQ_MODE_MAX_WIDGETS];
} fnq_mode_slot;

typedef struct fnq_mode_status {
    uint32_t version;
    uint32_t bytes;
    uint32_t deployable;
    uint32_t policy_mode2_to_0;
    uint32_t base_kind;
    uint32_t dialog_active;
    uintptr_t base_view;
    uintptr_t dialog_view;
    int32_t base_ui_tid;
    int32_t dialog_ui_tid;
    uint32_t enter_attempts;
    uint32_t enter_ok;
    uint32_t exit_attempts;
    uint32_t exit_ok;
    uint32_t visible_widgets;
    uint32_t hidden_widgets;
    uint32_t already_mode0;
    uint32_t changed_mode2_to_0;
    uint32_t skipped_other_mode;
    uint32_t duplicate_widget_ids;
    uint32_t rollback_count;
    uint32_t restore_count;
    uint32_t restore_failures;
    uint32_t identity_failures;
    uint32_t thread_failures;
    uint32_t last_error;
} fnq_mode_status;

typedef struct fnq_mode_manager {
    fnq_mode_ops ops;
    fnq_mode_slot base;
    fnq_mode_slot dialog;
    fnq_mode_status status;
} fnq_mode_manager;

int fnq_mode_init(fnq_mode_manager *manager, const fnq_mode_ops *ops);
int fnq_mode_enter(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                   void *view, int32_t ui_tid);
int fnq_mode_exit(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                  void *view);
int fnq_mode_refresh(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                     void *view);
int fnq_mode_get_status(const fnq_mode_manager *manager,
                        fnq_mode_status *out, size_t out_size);

#endif

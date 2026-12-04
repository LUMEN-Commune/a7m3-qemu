#include "fnq_mode_manager.h"

#include <stddef.h>
#include <stdint.h>

static const uint32_t fn_ids[12] = {
    UINT32_C(0xa50e7508), UINT32_C(0x0267006d), UINT32_C(0x5fbf8bd2),
    UINT32_C(0xbd181737), UINT32_C(0x2fac4774), UINT32_C(0x8d04d2d9),
    UINT32_C(0xea5d5e3e), UINT32_C(0x47b5e9a3), UINT32_C(0xba4a19e0),
    UINT32_C(0x17a2a545), UINT32_C(0xb8b7006d), UINT32_C(0x441c006d)
};

static const uint32_t quick_ids[42] = {
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a861e81),UINT32_C(0x4a871e81),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a851e81),UINT32_C(0x4a8e1e81),
    UINT32_C(0x4a8a1e80),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a841e81),UINT32_C(0x4a8d1e81),
    UINT32_C(0x4a891e80),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a831e81),UINT32_C(0x4a861e80),
    UINT32_C(0x4a881e80),UINT32_C(0x4a871e80),UINT32_C(0x4a8e1e80),UINT32_C(0x4a8d1e80),UINT32_C(0x4a8a1e81),UINT32_C(0x4a851e80),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a891e81),UINT32_C(0x4a841e80),
    UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a2e1e99),UINT32_C(0x4a881e81),UINT32_C(0x4a831e80)
};

static const uint32_t dialog_ids[2] = {
    UINT32_C(0x9b9fd79f), UINT32_C(0x9b9fd7a0)
};

static uint8_t read_u8(const void *base, uint32_t offset) {
    return *((const volatile uint8_t *)base + offset);
}

static void *read_ptr(const void *base, uint32_t offset) {
    return *(void *const volatile *)((const uint8_t *)base + offset);
}

static void zero_bytes(void *base, size_t bytes) {
    uint8_t *p = base;
    while (bytes != 0) { *p++ = 0; --bytes; }
}

static const void *view_vtable(const fnq_mode_manager *manager,
                               enum fnq_mode_kind kind) {
    if (kind == FNQ_MODE_FN) return manager->ops.fn_view_vtable;
    if (kind == FNQ_MODE_QUICK) return manager->ops.quick_view_vtable;
    if (kind == FNQ_MODE_DIALOG) return manager->ops.dialog_view_vtable;
    return NULL;
}

static const void *button_vtable(const fnq_mode_manager *manager,
                                 enum fnq_mode_kind kind) {
    if (kind == FNQ_MODE_FN) return manager->ops.fn_button_vtable;
    if (kind == FNQ_MODE_QUICK) return manager->ops.quick_button_vtable;
    if (kind == FNQ_MODE_DIALOG) return manager->ops.dialog_button_vtable;
    return NULL;
}

static const uint32_t *ids_for(enum fnq_mode_kind kind, uint32_t *count) {
    if (kind == FNQ_MODE_FN) { *count = 12; return fn_ids; }
    if (kind == FNQ_MODE_QUICK) { *count = 42; return quick_ids; }
    if (kind == FNQ_MODE_DIALOG) { *count = 2; return dialog_ids; }
    *count = 0;
    return NULL;
}

/*
 * ViewBase is not a Widget.  In particular, Widget::getParent() walks the
 * layout tree and terminates at its layout root; it must never be compared to
 * a ViewBase address.  ViewBase::getWidget(view, id) is the native
 * view-scoped layout lookup, so equality with that result is the ownership
 * proof.  The Widget parent walk is retained only as a structural check of
 * the returned layout object.
 */
static void *widget_layout_root(const fnq_mode_manager *manager, void *widget) {
    void *cursor = widget;
    unsigned depth;
    for (depth = 0; depth < 16; ++depth) {
        void *parent = manager->ops.get_parent(cursor);
        if (parent == NULL) return depth != 0 ? cursor : NULL;
        if (parent == cursor) return NULL;
        cursor = parent;
    }
    return NULL;
}

static int exact_owner(const fnq_mode_manager *manager, void *widget,
                       void *view, uint32_t id, void **layout_root) {
    void *root;
    if (manager->ops.get_widget(view, id) != widget) return 0;
    root = widget_layout_root(manager, widget);
    if (root == NULL) return 0;
    if (*layout_root == NULL) *layout_root = root;
    return *layout_root == root;
}

static int duplicate_record(const fnq_mode_slot *slot, void *widget) {
    uint32_t index;
    for (index = 0; index < slot->record_count; ++index)
        if (slot->records[index].widget == widget) return 1;
    return 0;
}

static fnq_mode_record *record_for_id(fnq_mode_slot *slot, uint32_t id) {
    for (uint32_t i = 0; i < slot->record_count; ++i)
        if (slot->records[i].id == id) return &slot->records[i];
    return NULL;
}

static int current_slot(const fnq_mode_manager *manager,
                        const fnq_mode_slot *slot, int same_generation) {
    uint32_t generation;
    if (slot->kind == FNQ_MODE_NONE || slot->busy ||
        manager->ops.current_tid() != slot->ui_tid) return 0;
    generation = manager->ops.current_generation(slot->kind, slot->view);
    return generation != 0 && (!same_generation || generation == slot->generation);
}

/* Consult the fresh view lookup before dereferencing a saved widget pointer. */
static int record_live(const fnq_mode_manager *manager, fnq_mode_slot *slot,
                       fnq_mode_record *record, void **root) {
    void *widget = manager->ops.get_widget(slot->view, record->id);
    if (widget != record->widget ||
        read_ptr(widget, 0) != button_vtable(manager, slot->kind) ||
        read_ptr(widget, UINT32_C(0x1c)) != widget) return 0;
    return exact_owner(manager, widget, slot->view, record->id, root);
}

static void update_active_status(fnq_mode_manager *manager) {
    manager->status.base_kind = (uint32_t)manager->base.kind;
    manager->status.dialog_active = manager->dialog.kind == FNQ_MODE_DIALOG;
    manager->status.base_view = (uintptr_t)manager->base.view;
    manager->status.dialog_view = (uintptr_t)manager->dialog.view;
    manager->status.base_ui_tid = manager->base.ui_tid;
    manager->status.dialog_ui_tid = manager->dialog.ui_tid;
}

static void rollback(fnq_mode_manager *manager, fnq_mode_slot *slot) {
    uint32_t index;
    for (index = 0; index < slot->record_count; ++index) {
        fnq_mode_record *record = &slot->records[index];
        void *root = slot->layout_root;
        if (record->changed && current_slot(manager, slot, 0) &&
            record_live(manager, slot, record, &root) &&
            read_u8(record->widget, UINT32_C(0x21)) == 0) {
            manager->ops.set_mode(record->widget, record->before);
            ++manager->status.rollback_count;
        }
    }
}

int fnq_mode_init(fnq_mode_manager *manager, const fnq_mode_ops *ops) {
    if (manager == NULL || ops == NULL || ops->get_widget == NULL ||
        ops->get_parent == NULL || ops->get_display == NULL ||
        ops->set_mode == NULL || ops->current_tid == NULL ||
        ops->current_generation == NULL)
        return 0;
    zero_bytes(manager, sizeof *manager);
    manager->ops = *ops;
    manager->status.version = FNQ_MODE_STATUS_VERSION;
    manager->status.bytes = (uint32_t)sizeof manager->status;
    manager->status.deployable = 0;
    manager->status.policy_mode2_to_0 = 1;
    return 1;
}

int fnq_mode_enter(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                   void *view, int32_t ui_tid) {
    fnq_mode_slot *slot;
    const uint32_t *ids;
    const void *expected_view;
    const void *expected_button;
    uint32_t count;
    uint32_t index;
    void *layout_root = NULL;
    if (manager == NULL || view == NULL) return 0;
    ++manager->status.enter_attempts;
    manager->status.last_error = FNQ_MODE_ERROR_NONE;
    slot = kind == FNQ_MODE_DIALOG ? &manager->dialog : &manager->base;
    if (slot->kind != FNQ_MODE_NONE) {
        if (slot->busy || (manager->ops.current_generation(slot->kind,slot->view) ==
                           slot->generation && slot->generation != 0)) {
            manager->status.last_error = FNQ_MODE_ERROR_ACTIVE_CONFLICT;
            return 0;
        }
        /* A new generation must never abandon an un-restored mode snapshot.
         * A later exact exit can still validate and restore the same view.
         * If it cannot, preserve this slot as evidence and fail closed. */
        for (uint32_t i = 0; i < slot->record_count; ++i)
            if (slot->records[i].changed) {
                manager->status.last_error = FNQ_MODE_ERROR_ACTIVE_CONFLICT;
                return 0;
            }
        zero_bytes(slot, sizeof *slot);
    }
    if (manager->ops.current_tid() != ui_tid) {
        ++manager->status.thread_failures;
        manager->status.last_error = FNQ_MODE_ERROR_THREAD;
        return 0;
    }
    expected_view = view_vtable(manager, kind);
    expected_button = button_vtable(manager, kind);
    ids = ids_for(kind, &count);
    if (ids == NULL || expected_view == NULL || expected_button == NULL ||
        manager->ops.current_generation(kind, view) == 0 ||
        read_ptr(view, 0) != expected_view) {
        ++manager->status.identity_failures;
        manager->status.last_error = FNQ_MODE_ERROR_VIEW_IDENTITY;
        return 0;
    }
    zero_bytes(slot, sizeof *slot);
    slot->view = view;
    slot->kind = kind;
    slot->ui_tid = ui_tid;
    slot->generation = manager->ops.current_generation(kind, view);
    if (slot->generation == 0) {
        ++manager->status.identity_failures;
        manager->status.last_error = FNQ_MODE_ERROR_VIEW_IDENTITY;
        zero_bytes(slot,sizeof *slot);
        update_active_status(manager);
        return 0;
    }
    for (index = 0; index < count; ++index) {
        void *widget = manager->ops.get_widget(view, ids[index]);
        fnq_mode_record *record;
        uint8_t mode;
        if (widget == NULL) continue;
        if (duplicate_record(slot, widget)) {
            ++manager->status.duplicate_widget_ids;
            continue;
        }
        if (slot->record_count == FNQ_MODE_MAX_WIDGETS ||
            read_ptr(widget, 0) != expected_button ||
            read_ptr(widget, UINT32_C(0x1c)) != widget) {
            ++manager->status.identity_failures;
            manager->status.last_error = FNQ_MODE_ERROR_WIDGET_IDENTITY;
            rollback(manager, slot);
            zero_bytes(slot, sizeof *slot);
            update_active_status(manager);
            return 0;
        }
        if (!exact_owner(manager, widget, view, ids[index], &layout_root)) {
            ++manager->status.identity_failures;
            manager->status.last_error = FNQ_MODE_ERROR_OWNER;
            rollback(manager, slot);
            zero_bytes(slot, sizeof *slot);
            update_active_status(manager);
            return 0;
        }
        record = &slot->records[slot->record_count++];
        slot->layout_root = layout_root;
        record->widget = widget;
        record->id = ids[index];
        mode = read_u8(widget, UINT32_C(0x21));
        record->before = mode;
        if (manager->ops.get_display(widget) != 1) {
            ++manager->status.hidden_widgets;
            continue;
        }
        record->visible_seen = 1;
        ++manager->status.visible_widgets;
        if (mode == 0) {
            ++manager->status.already_mode0;
        } else if (mode == 2) {
            manager->ops.set_mode(widget, 0);
            if (!current_slot(manager, slot, 1) ||
                read_ptr(view,0) != expected_view ||
                !record_live(manager,slot,record,&layout_root) ||
                read_u8(widget, UINT32_C(0x21)) != 0) {
                manager->status.last_error = FNQ_MODE_ERROR_SET_READBACK;
                rollback(manager, slot);
                zero_bytes(slot, sizeof *slot);
                update_active_status(manager);
                return 0;
            }
            record->changed = 1;
            ++manager->status.changed_mode2_to_0;
        } else {
            ++manager->status.skipped_other_mode;
        }
    }
    ++manager->status.enter_ok;
    update_active_status(manager);
    return 1;
}

/* Called only before native stock press dispatch on the verified UI thread.
 * A missing widget is retried; no saved pointer is read until getWidget
 * returns that same pointer for this view/id and the layout root matches. */
int fnq_mode_refresh(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                     void *view) {
    fnq_mode_slot *slot;
    fnq_mode_slot snapshot;
    const uint32_t *ids;
    const void *button;
    uint32_t count, changed = 0, newly_visible = 0, newly_hidden = 0;
    uint32_t became_visible = 0, applied[FNQ_MODE_MAX_WIDGETS], applied_count = 0;
    void *root;
    if (manager == NULL || view == NULL) return 0;
    slot = kind == FNQ_MODE_DIALOG ? &manager->dialog : &manager->base;
    if (slot->kind != kind || slot->view != view ||
        !current_slot(manager, slot, 1) ||
        read_ptr(view, 0) != view_vtable(manager, kind)) {
        ++manager->status.identity_failures;
        manager->status.last_error = FNQ_MODE_ERROR_VIEW_IDENTITY;
        return 0;
    }
    ids = ids_for(kind, &count);
    button = button_vtable(manager, kind);
    if (ids == NULL || button == NULL) return 0;
    snapshot = *slot;
    slot->busy = 1;
    root = slot->layout_root;
    for (uint32_t i = 0; i < count; ++i) {
        void *widget;
        fnq_mode_record *record;
        uint8_t mode;
        int visible, is_new;
        if (manager->ops.current_tid() != slot->ui_tid ||
            manager->ops.current_generation(kind,view) != slot->generation)
            goto identity_failure;
        widget = manager->ops.get_widget(view, ids[i]);
        if (widget == NULL) continue;
        record = record_for_id(slot, ids[i]);
        if ((record && record->widget != widget) ||
            read_ptr(widget, 0) != button ||
            read_ptr(widget, UINT32_C(0x1c)) != widget ||
            !exact_owner(manager, widget, view, ids[i], &root))
            goto identity_failure;
        if (record == NULL && duplicate_record(slot,widget)) {
            ++manager->status.duplicate_widget_ids;
            continue;
        }
        is_new = record == NULL;
        if (record == NULL) {
            if (slot->record_count == FNQ_MODE_MAX_WIDGETS) goto identity_failure;
            record = &slot->records[slot->record_count++];
            zero_bytes(record, sizeof *record);
            record->widget = widget;
            record->id = ids[i];
        }
        slot->layout_root = root;
        visible = manager->ops.get_display(widget) == 1;
        if (!visible) {
            if (is_new) ++newly_hidden;
            continue;
        }
        if (!record->visible_seen) {
            record->visible_seen = 1;
            if (is_new) ++newly_visible;
            else ++became_visible;
        }
        mode = read_u8(widget, UINT32_C(0x21));
        if (record->changed) {
            if (mode != 0) goto drift_failure;
            continue;
        }
        if (mode == 0) continue;
        if (mode != 2) continue;
        record->before = mode;
        record->changed = 1;
        applied[applied_count++] = (uint32_t)(record - slot->records);
        manager->ops.set_mode(widget, 0);
        if (manager->ops.current_tid() != slot->ui_tid ||
            manager->ops.current_generation(kind,view) != slot->generation ||
            read_ptr(view,0) != view_vtable(manager,kind) ||
            !record_live(manager,slot,record,&root))
            goto identity_failure;
        if (read_u8(widget, UINT32_C(0x21)) != 0) goto set_failure;
        ++changed;
    }
    slot->busy = 0;
    manager->status.changed_mode2_to_0 += changed;
    manager->status.visible_widgets += newly_visible + became_visible;
    manager->status.hidden_widgets += newly_hidden;
    manager->status.hidden_widgets -= became_visible;
    manager->status.last_error = FNQ_MODE_ERROR_NONE;
    return 1;
identity_failure:
    ++manager->status.identity_failures;
    manager->status.last_error = FNQ_MODE_ERROR_WIDGET_IDENTITY;
    goto undo;
drift_failure:
    manager->status.last_error = FNQ_MODE_ERROR_RESTORE_DRIFT;
    goto undo;
set_failure:
    manager->status.last_error = FNQ_MODE_ERROR_SET_READBACK;
undo:;
    int undone = 1;
    for (uint32_t j = applied_count; j > 0; --j) {
        fnq_mode_record *record = &slot->records[applied[j-1]];
        void *check_root = slot->layout_root;
        if (manager->ops.current_tid() != slot->ui_tid ||
            manager->ops.current_generation(kind,view) != slot->generation ||
            !record_live(manager,slot,record,&check_root)) { undone = 0; continue; }
        if (read_u8(record->widget, UINT32_C(0x21)) == 0) {
            manager->ops.set_mode(record->widget,record->before);
            if (manager->ops.current_generation(kind,view) != slot->generation ||
                read_ptr(view,0) != view_vtable(manager,kind) ||
                !record_live(manager,slot,record,&check_root) ||
                read_u8(record->widget, UINT32_C(0x21)) != record->before)
                undone = 0;
            else ++manager->status.rollback_count;
        } else if (read_u8(record->widget, UINT32_C(0x21)) != record->before)
            undone = 0;
    }
    if (undone) *slot = snapshot;
    else { ++manager->status.restore_failures; slot->busy = 0; }
    return 0;
}

int fnq_mode_exit(fnq_mode_manager *manager, enum fnq_mode_kind kind,
                  void *view) {
    fnq_mode_slot *slot;
    uint32_t index;
    int ok = 1;
    if (manager == NULL || view == NULL) return 0;
    ++manager->status.exit_attempts;
    manager->status.last_error = FNQ_MODE_ERROR_NONE;
    slot = kind == FNQ_MODE_DIALOG ? &manager->dialog : &manager->base;
    if (slot->kind != kind || slot->view != view || slot->busy ||
        manager->ops.current_tid() != slot->ui_tid ||
        manager->ops.current_generation(kind,view) == 0) {
        ++manager->status.thread_failures;
        manager->status.last_error = FNQ_MODE_ERROR_THREAD;
        return 0;
    }
    for (index = 0; index < slot->record_count; ++index) {
        fnq_mode_record *record = &slot->records[index];
        if (!record->changed) continue;
        if (!record_live(manager, slot, record, &slot->layout_root) ||
            read_u8(record->widget, UINT32_C(0x21)) != 0) {
            ++manager->status.restore_failures;
            manager->status.last_error = FNQ_MODE_ERROR_RESTORE_DRIFT;
            ok = 0;
            continue;
        }
        manager->ops.set_mode(record->widget, record->before);
        if (manager->ops.current_generation(kind,view) == 0 ||
            read_ptr(view,0) != view_vtable(manager,kind) ||
            !record_live(manager,slot,record,&slot->layout_root) ||
            read_u8(record->widget, UINT32_C(0x21)) != record->before) {
            ++manager->status.restore_failures;
            manager->status.last_error = FNQ_MODE_ERROR_RESTORE_DRIFT;
            ok = 0;
        } else {
            record->changed = 0;
            ++manager->status.restore_count;
        }
    }
    if (ok) {
        zero_bytes(slot, sizeof *slot);
        ++manager->status.exit_ok;
    }
    /* Preserve unresolved snapshots if a widget changed or vanished. */
    update_active_status(manager);
    return ok;
}

int fnq_mode_get_status(const fnq_mode_manager *manager,
                        fnq_mode_status *out, size_t out_size) {
    if (manager == NULL || out == NULL || out_size < sizeof *out) return 0;
    *out = manager->status;
    return 1;
}

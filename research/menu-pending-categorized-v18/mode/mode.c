#include "mode.h"

#include <stddef.h>

#define TAB_GROUP 0x82a0u
#define TAB_ROW 0x9298u
#define TAB_ROWS 6u
#define CAT_GROUP 0x2bc0u
#define CAT_ROW 0x3118u
#define CAT_ROWS 7u
#define ROW_STRIDE 0x10a8u
#define BUTTON_IN_ROW 0x1c8u
#define HEADER_GROUP 0x628u
#define HEADER_COUNT 0x1c8u
#define HEADER_CATEGORY 0x1d4u
#define HEADER_ICON_A 0xb80u
#define HEADER_ICON_B 0x1a60u
#define HEADER_ICON_STRIDE 0x220u
#define HEADER_PAIRS 6u
#define SETTING_WIDGET_ID UINT32_C(0xa056f604)
#define CATEGORIZED_WIDGET_ID UINT32_C(0xdabd8bcb)
#define EXPORT __attribute__((visibility("default")))

typedef struct menu_family_spec {
    size_t group_offset;
    size_t row_offset;
    size_t state_offset;
    uint32_t normal_state;
    unsigned row_count;
    const void *root_vtable;
} menu_family_spec;

typedef struct header_restore_record {
    void *list;
    unsigned char group_changed;
    uint16_t child_changed;
} header_restore_record;

/* There is only one current Setting-menu owner on its UI thread.  The record
 * is not a UI cache: it tracks exactly the mode-2 objects this module changed
 * so restoration cannot turn an independently mode-0 object back to mode 2. */
static header_restore_record header_record;

static uint32_t word(const void *base, size_t offset) {
    const unsigned char *p = (const unsigned char *)base + offset;
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static const void *pointer(const void *base, size_t offset) {
    return (const void *)(uintptr_t)word(base, offset);
}

void *menu_mode_owned_list(void *view, uint32_t family,
                           const menu_mode_ops *ops) {
    uint32_t id;
    const void *expected;
    void *list;
    if (!view || !ops || !ops->get_widget || family < 1 || family > 4)
        return NULL;
    id = family >= 3 ? CATEGORIZED_WIDGET_ID : SETTING_WIDGET_ID;
    expected = family >= 3 ? ops->categorized_vtable : ops->tab_vtable;
    if (expected == NULL) return NULL;
    list = ops->get_widget(view, id);
    return list && pointer(list, 0) == expected && pointer(list, 0x1c) == list ?
        list : NULL;
}

static unsigned mode(const void *object) {
    return ((const unsigned char *)object)[0x21];
}

static void *header_icon(void *list, unsigned pair, unsigned member) {
    size_t offset = member == 0 ? HEADER_ICON_A : HEADER_ICON_B;
    return (unsigned char *)list + offset + (size_t)pair * HEADER_ICON_STRIDE;
}

static menu_family_spec tab_spec(const menu_mode_ops *ops) {
    menu_family_spec spec = {
        TAB_GROUP, TAB_ROW, 0x1c4u, UINT32_C(2), TAB_ROWS, ops->tab_vtable
    };
    return spec;
}

static menu_family_spec categorized_spec(const menu_mode_ops *ops) {
    menu_family_spec spec = {
        CAT_GROUP, CAT_ROW, 0x1c0u, UINT32_C(1), CAT_ROWS,
        ops->categorized_vtable
    };
    return spec;
}

/* Rows are validated but never mode-written. The receiver owns the stock
 * PAS_BtnPopup container while all row children remain under stock control. */
static int object_graph(
    void *list, const menu_mode_ops *ops, const menu_family_spec *spec,
    void **group_out) {
    unsigned i;
    void *group;

    if (!list || !ops || !spec || !group_out || !ops->parent ||
        !spec->root_vtable || !ops->row_vtable ||
        pointer(list, 0) != spec->root_vtable ||
        pointer(list, 0x1c) != list ||
        (word(list, 0x180) != UINT32_C(2) &&
         word(list, 0x180) != UINT32_C(0))) {
        return 0;
    }

    group = (unsigned char *)list + spec->group_offset;
    if (pointer(group, 0x1c) != group || ops->parent(group) != list) {
        return 0;
    }

    for (i = 0; i < spec->row_count; ++i) {
        void *row = (unsigned char *)list + spec->row_offset +
                    (size_t)i * ROW_STRIDE;
        if (pointer(row, 0) != ops->row_vtable ||
            pointer(row, 0x1c) != row || ops->parent(row) != group) {
            return 0;
        }
    }

    *group_out = group;
    return 1;
}

static int normalize_family(
    void *list, const menu_mode_ops *ops, const menu_family_spec *spec) {
    void *group;

    if (!object_graph(list, ops, spec, &group) || !ops->get_display ||
        !ops->set_default || !ops->set_mode ||
        word(list, spec->state_offset) != spec->normal_state ||
        ops->get_display(list) != 1 ||
        (mode(list) != 0 && mode(list) != 2) ||
        (mode(group) != 0 && mode(group) != 2)) {
        return 0;
    }

    /* Type boundary: root is LayoutableWidgetBase; group is WidgetNode. */
    ops->set_default(list, UINT32_C(0));
    ops->set_mode(group, 0);
    return word(list, 0x180) == UINT32_C(0) && mode(list) == 0 &&
           mode(group) == 0;
}

static int restore_family(
    void *list, const menu_mode_ops *ops, const menu_family_spec *spec) {
    void *group;

    if (!object_graph(list, ops, spec, &group) || !ops->set_default ||
        !ops->set_mode) {
        return 0;
    }
    if (word(list, 0x180) == UINT32_C(0)) {
        ops->set_default(list, UINT32_C(2));
    }
    if (mode(group) == 0) {
        ops->set_mode(group, 2);
    }
    return word(list, 0x180) == UINT32_C(2);
}

int menu_mode_tab_normalize(void *list, const menu_mode_ops *ops) {
    menu_family_spec spec;
    if (!ops) {
        return 0;
    }
    spec = tab_spec(ops);
    return normalize_family(list, ops, &spec);
}

int menu_mode_tab_restore(void *list, const menu_mode_ops *ops) {
    menu_family_spec spec;
    if (!ops) {
        return 0;
    }
    spec = tab_spec(ops);
    return restore_family(list, ops, &spec);
}

int menu_mode_categorized_normalize(void *list, const menu_mode_ops *ops) {
    menu_family_spec spec;
    if (!ops) {
        return 0;
    }
    spec = categorized_spec(ops);
    return normalize_family(list, ops, &spec);
}

int menu_mode_categorized_restore(void *list, const menu_mode_ops *ops) {
    menu_family_spec spec;
    if (!ops) {
        return 0;
    }
    spec = categorized_spec(ops);
    return restore_family(list, ops, &spec);
}

static int header_graph(void *list, const menu_mode_ops *ops,
                        void **group_out, uint16_t *mode2_out) {
    unsigned pair, member;
    uint32_t count, category;
    uint16_t mode2 = 0;
    void *group;

    if (!list || !ops || !group_out || !mode2_out || !ops->parent ||
        !ops->get_display || !ops->tab_vtable || !ops->header_group_vtable ||
        !ops->header_icon_vtable || pointer(list, 0) != ops->tab_vtable ||
        pointer(list, 0x1c) != list || word(list, 0x1c4) != UINT32_C(2) ||
        ops->get_display(list) != 1) return 0;
    count = word(list, HEADER_COUNT);
    category = word(list, HEADER_CATEGORY);
    if (count != HEADER_PAIRS || category == 0 || category > count) return 0;
    group = (unsigned char *)list + HEADER_GROUP;
    if (pointer(group, 0) != ops->header_group_vtable ||
        pointer(group, 0x1c) != group || ops->parent(group) != list ||
        (mode(group) != 0 && mode(group) != 2 && mode(group) != 3)) return 0;
    for (pair = 0; pair < HEADER_PAIRS; ++pair) {
        for (member = 0; member < 2; ++member) {
            void *icon = header_icon(list, pair, member);
            unsigned value;
            if (pointer(icon, 0) != ops->header_icon_vtable ||
                pointer(icon, 0x1c) != icon || ops->parent(icon) != group)
                return 0;
            value = mode(icon);
            /* Stock may hide a currently unavailable visual pair.  It stays
             * mode 3 and is neither display-queried nor resurrected. */
            if (value == 3) continue;
            /* GEN_Icon is a Widget, not a LayoutableWidgetBase.  Its stock
             * display/clip state is resolved by Widget::isHit at claim time;
             * never call getDispState (which has a different object ABI).
             * Modes 0/2 are the only visible candidates here; 3 was handled
             * above as a preserved hidden child. */
            if (value != 0 && value != 2) return 0;
            if (value == 2)
                mode2 |= (uint16_t)(UINT32_C(1) << (pair * 2 + member));
        }
    }
    *group_out = group;
    *mode2_out = mode2;
    return 1;
}

int menu_mode_tab_header_normalize(void *list, const menu_mode_ops *ops) {
    void *group;
    uint16_t mode2;
    unsigned pair, member;
    int group_changed;

    if (!ops || !ops->set_mode || !header_graph(list, ops, &group, &mode2) ||
        mode(group) == 3)
        return 0;
    /* A stock refresh can reset only some icons to mode 2 while the group
     * and other owned icons stay mode 0. Merge those changes until the
     * owning lifecycle exit; do not discard their restoration ownership. */
    group_changed = mode(group) == 2;
    if (group_changed) ops->set_mode(group, 0);
    for (pair = 0; pair < HEADER_PAIRS; ++pair) {
        for (member = 0; member < 2; ++member) {
            unsigned bit = pair * 2 + member;
            if ((mode2 & (uint16_t)(UINT32_C(1) << bit)) != 0)
                ops->set_mode(header_icon(list, pair, member), 0);
        }
    }
    if (mode(group) != 0) return 0;
    for (pair = 0; pair < HEADER_PAIRS; ++pair) {
        for (member = 0; member < 2; ++member) {
            unsigned bit = pair * 2 + member;
            if ((mode2 & (uint16_t)(UINT32_C(1) << bit)) != 0 &&
                mode(header_icon(list, pair, member)) != 0) return 0;
        }
    }
    if (header_record.list != list) header_record = (header_restore_record){0};
    header_record.list = list;
    if (group_changed) header_record.group_changed = 1;
    header_record.child_changed |= mode2;
    return 1;
}

int menu_mode_tab_header_restore(void *list, const menu_mode_ops *ops) {
    void *group;
    unsigned pair, member;
    uint16_t unused;

    if (!ops || !ops->set_mode || header_record.list != list ||
        !header_graph(list, ops, &group, &unused)) return 0;
    for (pair = 0; pair < HEADER_PAIRS; ++pair) {
        for (member = 0; member < 2; ++member) {
            unsigned bit = pair * 2 + member;
            void *icon = header_icon(list, pair, member);
            if ((header_record.child_changed & (uint16_t)(UINT32_C(1) << bit)) != 0 &&
                mode(icon) == 0) ops->set_mode(icon, 2);
        }
    }
    if (header_record.group_changed && mode(group) == 0) ops->set_mode(group, 2);
    header_record = (header_restore_record){0};
    return 1;
}

static int after_layout_checked(
    void *list, unsigned char hidden, int current_owner,
    const menu_mode_ops *ops, int categorized) {
    if (!ops || !ops->original_show) {
        return 0;
    }

    /* The stock helper always executes exactly once, including hidden/error
     * paths. Normalization is strictly post-show and normal-owner only. */
    ops->original_show(list, hidden);
    if (hidden || !current_owner) {
        return 0;
    }
    return categorized ? menu_mode_categorized_normalize(list, ops)
                       : menu_mode_tab_normalize(list, ops);
}

int menu_mode_tab_after_layout_checked(
    void *list, unsigned char hidden, int current_owner,
    const menu_mode_ops *ops) {
    return after_layout_checked(list, hidden, current_owner, ops, 0);
}

int menu_mode_categorized_after_layout_checked(
    void *list, unsigned char hidden, int current_owner,
    const menu_mode_ops *ops) {
    return after_layout_checked(list, hidden, current_owner, ops, 1);
}

int menu_mode_after_refresh_checked(void *view, void *list, uint32_t family,
                                    const menu_mode_ops *ops) {
    if (!view || !list || (family != 1 && family != 3) ||
        word(view, 0x130) != family ||
        menu_mode_owned_list(view, family, ops) != list) return 0;
    /* A stock-hidden subtree has a mode-3 group. The family normalizers
     * check the live group, display, and ownership before changing modes. */
    if (family == 3) return menu_mode_categorized_normalize(list, ops);
    if (!menu_mode_tab_normalize(list, ops)) return 0;
    (void)menu_mode_tab_header_normalize(list, ops);
    return 1;
}

int menu_mode_after_popup_close_checked(const menu_popup_return *s,
                                        const menu_mode_ops *ops) {
    size_t popup_offset;
    uint32_t required_app, required_normal;
    if (!s || !ops || !s->view || !s->list || !s->popup ||
        !s->current_owner || !s->active || !s->foreground ||
        !s->capture_clear || s->status_view != s->view ||
        s->status_list != s->list || s->popup_open != 0u) return 0;
    if (s->family == 1u || s->family == 2u) {
        popup_offset = 0xf7c8u;
        required_app = 1u;
        required_normal = s->family == 1u ? 2u : 3u;
    } else if (s->family == 3u) {
        popup_offset = 0xbaa8u;
        required_app = 5u;
        required_normal = 1u;
    } else return 0;
    if (s->popup != (unsigned char *)s->list + popup_offset ||
        s->app_state != required_app || s->normal_state != required_normal)
        return 0;
    if (s->family == 2u) {
        menu_family_spec spec = tab_spec(ops);
        spec.normal_state = 3u;
        return normalize_family(s->list,ops,&spec);
    }
    return menu_mode_after_refresh_checked(s->view, s->list, s->family, ops);
}

/* Shared production/host state machine. The close hook arms only the exact
 * family-2 transient; the stock continuation is expected to overwrite the
 * group afterward. The later owner press must revalidate before consuming. */
int menu_return_arm_checked(menu_return_token *token,
                            const menu_popup_return *closed,
                            const a7m3_menu_return_model *model,
                            uint32_t generation,const menu_mode_ops *ops) {
    int normalized;
    if (!token) return 0;
    token->armed=0;
    normalized=menu_mode_after_popup_close_checked(closed,ops);
    if (normalized && closed->family==2u && model && model->root &&
        model->parent && model->item && model->selected)
        *token=(menu_return_token){closed->view,closed->list,closed->popup,
                                   *model,generation,1u};
    return normalized;
}

/* Stock's tab refresh during popup close sees family 2 after the close hook
 * has armed its token. Its private layout then restores normal state/group 2.
 * Preserve the token only for that exact same-owner continuation; any real
 * next refresh, changed scene, or stale identity cancels it. */
int menu_return_preserve_refresh_checked(const menu_return_token *token,
                                         void *status_view,void *status_list,
                                         uint32_t generation,int active,
                                         int capture_clear,void *refresh_list,
                                         uint32_t refresh_family,
                                         const menu_mode_ops *ops) {
    if (!token || !token->armed || !ops || !token->view || !token->list ||
        !token->popup || status_view!=token->view ||
        status_list!=token->list || refresh_list!=token->list ||
        generation!=token->generation || !active || !capture_clear ||
        refresh_family!=1u || word(token->view,0x130u)!=2u ||
        word(token->view,4u)!=1u ||
        menu_mode_owned_list(token->view,2u,ops)!=token->list ||
        word(token->list,0x1c4u)!=2u ||
        token->popup!=(unsigned char *)token->list+0xf7c8u ||
        ((unsigned char *)token->popup)[0x630eu]!=0u ||
        mode((unsigned char *)token->list+TAB_GROUP)!=2u) return 0;
    return 1;
}

int menu_return_refresh_gate(menu_return_token *token,
                             void *status_view,void *status_list,
                             uint32_t generation,int active,
                             int capture_clear,void *refresh_list,
                             uint32_t refresh_family,
                             const menu_mode_ops *ops) {
    if (menu_return_preserve_refresh_checked(token,status_view,status_list,
            generation,active,capture_clear,refresh_list,refresh_family,ops))
        return 1;
    if (token) token->armed=0;
    return 0;
}

int menu_return_prepress_checked(menu_return_token *token,
                                 void *status_view,void *status_list,
                                 uint32_t generation,int active,int capture_clear,
                                 int eligibility,
                                 const a7m3_menu_return_model *model,
                                 const menu_mode_ops *ops) {
    menu_return_token saved;
    if (!token || !token->armed) return 0;
    saved=*token;
    if (!ops || !saved.view || !saved.list || !saved.popup ||
        status_view!=saved.view || status_list!=saved.list ||
        generation!=saved.generation || !active || !capture_clear ||
        eligibility<0 || !model ||
        model->root!=saved.model.root ||
        model->parent!=saved.model.parent ||
        model->item!=saved.model.item ||
        model->selected!=saved.model.selected ||
        word(saved.view,0x130u)!=1u || word(saved.view,4u)!=1u ||
        menu_mode_owned_list(saved.view,1u,ops)!=saved.list ||
        word(saved.list,0x1c4u)!=2u ||
        saved.popup!=(unsigned char *)saved.list+0xf7c8u ||
        ((unsigned char *)saved.popup)[0x630eu]!=0u ||
        mode((unsigned char *)saved.list+TAB_GROUP)!=2u) {
        token->armed=0;
        return 0;
    }
    if (eligibility==0) return 0;
    token->armed=0;
    return menu_mode_tab_normalize(saved.list,ops);
}

/* A stock warning scene returns to the ordinary MENU without calling the
 * popup-close hook. Its exact row group can be left in mode 2. Repair it
 * only on one enabled native row press after the live model is read twice on
 * the owning UI thread; no warning-history token or broad menu write. */
int menu_warning_prepress_checked(const menu_warning_prepress *s,
                                  const menu_mode_ops *ops) {
    void *group;
    if (!s || !ops || !ops->header_group_vtable || !ops->parent ||
        !s->view || !s->list || !s->current_owner || !s->active ||
        !s->capture_clear || s->eligibility!=1 ||
        s->status_view!=s->view || s->status_list!=s->list ||
        s->generation!=s->status_generation ||
        s->family!=1u || s->app_state!=1u || s->normal_state!=2u ||
        s->popup_open!=0u ||
        !s->first_model.root || !s->first_model.parent ||
        !s->first_model.item || !s->first_model.selected ||
        word(s->view,0x130u)!=1u || word(s->view,4u)!=1u ||
        menu_mode_owned_list(s->view,1u,ops)!=s->list ||
        word(s->list,0x1c4u)!=2u ||
        ((unsigned char *)s->list+0xf7c8u)[0x630eu]!=0u ||
        mode(s->list)!=0u) return 0;
    group=(unsigned char *)s->list+TAB_GROUP;
    if (pointer(group,0)!=ops->header_group_vtable ||
        pointer(group,0x1cu)!=group || ops->parent(group)!=s->list ||
        mode(group)!=2u) return 0;
    /* This equality is the final check before the bounded setter on the same
     * UI thread. The caller just reread the complete live row model. */
    if (s->first_model.root!=s->current_model.root ||
        s->first_model.parent!=s->current_model.parent ||
        s->first_model.item!=s->current_model.item ||
        s->first_model.selected!=s->current_model.selected) return 0;
    return menu_mode_tab_normalize(s->list,ops);
}

/* Shared production/test field collection. Check the exact popup pointer
 * before dereferencing it; both tab families use the list's 0x1c4 state. */
static int menu_popup_observe(menu_popup_return *out, void *view, void *list,
                              void *popup, uint32_t family) {
    size_t popup_offset;
    if (!out || !view || !list || !popup) return 0;
    if (family == 1u || family == 2u) popup_offset=0xf7c8u;
    else if (family == 3u) popup_offset=0xbaa8u;
    else return 0;
    if (popup != (unsigned char *)list + popup_offset) return 0;
    out->view=view;
    out->list=list;
    out->popup=popup;
    out->family=family;
    out->app_state=word(view,4);
    out->normal_state=word(list,family <= 2u ? 0x1c4u : 0x1c0u);
    out->popup_open=((unsigned char *)popup)[0x630eu];
    return 1;
}

/* The documented layout contract maps any nonzero hidden value to mode 3. */
static unsigned char layout_group_mode(unsigned char hidden) {
    return hidden ? 3u : 2u;
}

#ifdef MENU_MODE_HOST_TEST
extern void set_mode(void *, unsigned char);
#else
extern void set_mode(void *, unsigned char)
    __asm__("_ZN2ux6wgtsys6Widget7setModeENS0_10WidgetModeE");
#endif

/* The stock tab and categorized layout helpers are both small group-mode
 * setters.  Reproduce that documented source-level contract through the
 * ordinary exported Widget::setMode API, with the existing family offsets. */
static void set_layout_group_mode(void *list, size_t group_offset,
                                  unsigned char hidden) {
    set_mode((unsigned char *)list + group_offset, layout_group_mode(hidden));
}

#ifndef MENU_MODE_HOST_TEST
#include "../receiver/receiver.h"


extern void set_default(void *, uint32_t)
    __asm__("_ZN20LayoutableWidgetBase16setDefWidgetModeEN2ux6wgtsys6Widget10WidgetModeE");
extern int get_display(void *)
    __asm__("_ZN20LayoutableWidgetBase12getDispStateEv");
extern void *get_parent(const void *)
    __asm__("_ZNK2ux6wgtsys6Widget9getParentEv");
extern void *get_widget(void *, uint32_t)
    __asm__("_ZN8ViewBase9getWidgetEj");
extern const unsigned char tab_vtable
    __asm__("a7m3_view_vtable_tab_list");
extern const unsigned char categorized_vtable
    __asm__("a7m3_view_vtable_categorized_list");
extern const unsigned char row_vtable
    __asm__("a7m3_view_vtable_ordinary_row_container");
extern const unsigned char header_group_vtable
    __asm__("a7m3_obj_vtable_header_group");
extern const unsigned char header_icon_vtable
    __asm__("a7m3_obj_vtable_header_icon");
extern void a7m3_menu_receiver_setting_exit(void *);
extern void a7m3_menu_popup_prepare_exit(void *);

static const menu_mode_ops tab_stock = {
    .original_show = NULL, .set_mode = set_mode, .set_default = set_default,
    .get_display = get_display, .parent = get_parent, .get_widget = get_widget,
    .tab_vtable = &tab_vtable, .categorized_vtable = &categorized_vtable,
    .row_vtable = &row_vtable, .header_group_vtable = &header_group_vtable,
    .header_icon_vtable = &header_icon_vtable
};
static const menu_mode_ops categorized_stock = {
    .original_show = NULL, .set_mode = set_mode, .set_default = set_default,
    .get_display = get_display, .parent = get_parent, .get_widget = get_widget,
    .tab_vtable = &tab_vtable, .categorized_vtable = &categorized_vtable,
    .row_vtable = &row_vtable, .header_group_vtable = &header_group_vtable,
    .header_icon_vtable = &header_icon_vtable
};

static menu_return_token return_pending;

EXPORT void a7m3_menu_mode_cancel_return(void) {
    return_pending.armed=0;
}

static int status_on_owner_thread(a7m3_menu_receiver_status *status) {
    register int32_t tid __asm__("r0");
    register int32_t number __asm__("r7") = 224;
    __asm__ volatile("svc 0" : "=r"(tid) : "r"(number) : "memory", "cc");
    return a7m3_menu_receiver_get_status(status, sizeof *status) &&
           status->version == A7M3_MENU_RECEIVER_STATUS_VERSION &&
           status->bytes == sizeof *status && status->view &&
           status->ui_tid == tid;
}

EXPORT void a7m3_menu_mode_tab_after_layout(
    void *list, unsigned char hidden) {
    a7m3_menu_receiver_status status;
    set_layout_group_mode(list, TAB_GROUP, hidden);
    if (!hidden && status_on_owner_thread(&status) &&
        word((void *)status.view, 0x130) < 3 &&
        menu_mode_owned_list((void *)status.view, word((void *)status.view, 0x130),
                             &tab_stock) == list &&
        menu_mode_tab_normalize(list, &tab_stock)) {
        (void)menu_mode_tab_header_normalize(list, &tab_stock);
    }
}

EXPORT void a7m3_menu_mode_categorized_after_layout(
    void *list, unsigned char hidden) {
    a7m3_menu_receiver_status status;
    set_layout_group_mode(list, CAT_GROUP, hidden);
    if (!hidden && status_on_owner_thread(&status) &&
        word((void *)status.view, 0x130) >= 3 &&
        menu_mode_owned_list((void *)status.view, word((void *)status.view, 0x130),
                             &categorized_stock) == list) {
        (void)menu_mode_categorized_normalize(list, &categorized_stock);
    }
}

EXPORT int a7m3_menu_mode_after_refresh(void *list, uint32_t family) {
    a7m3_menu_receiver_status status;
    if (!status_on_owner_thread(&status)) {
        a7m3_menu_mode_cancel_return();
        return 0;
    }
    const menu_mode_ops *ops = family == 3 ? &categorized_stock : &tab_stock;
    void *view = (void *)status.view;
    (void)menu_return_refresh_gate(&return_pending,view,(void *)status.list,
            status.generation,status.active!=0,status.captured==0,
            list,family,ops);
    int normalized = menu_mode_after_refresh_checked(view, list, family, ops);
    if (normalized) {
        a7m3_menu_mode_cancel_return();
        (void)menu_receiver_activate_after_refresh(view, list, family, status.generation);
    }
    return normalized;
}

/* Stock closes the popup into the same ViewSettingMenu instance.  It restores
 * the ordinary row group to mode 2 without another normal-layout callback,
 * so native hit testing falls through to the list.  Reapply the existing
 * verified group normalizer only for the exact closed, visible owner. */
int a7m3_menu_mode_after_popup_close(void *popup) {
    a7m3_menu_receiver_status status;
    uint32_t family;
    void *view, *list;
    const menu_mode_ops *ops;
    menu_popup_return observed = {0};
    a7m3_menu_return_model model = {0};
    int normalized;
    a7m3_menu_mode_cancel_return();
    if (!popup || !status_on_owner_thread(&status) || !status.list) return 0;
    view = (void *)status.view;
    family = word(view, 0x130);
    if (family == 1 || family == 2) {
        ops = &tab_stock;
    } else if (family == 3) {
        ops = &categorized_stock;
    } else return 0;
    list = menu_mode_owned_list(view, family, ops);
    if (!list) return 0;
    if (!menu_popup_observe(&observed,view,list,popup,family)) return 0;
    observed.status_view = (void *)status.view;
    observed.status_list = (void *)status.list;
    observed.current_owner = 1;
    observed.active = status.active != 0;
    observed.foreground = family == 2 ?
        menu_receiver_return_close_model(view,list,popup,status.generation,&model) :
        menu_receiver_return_foreground(view, list);
    observed.capture_clear = status.captured == 0;
    normalized=menu_return_arm_checked(&return_pending,&observed,
                                       family==2u?&model:NULL,
                                       status.generation,ops);
    return normalized;
}

/* The stock caller performs its final tab layout after close_wrapper returns.
 * Consume one exact closed-popup token immediately before native press hit
 * testing. A disabled or non-row point leaves the same-scene token pending;
 * any scene/model change invalidates it. Only the group and list default mode
 * are restored by the already verified family normalizer. */
EXPORT int a7m3_menu_mode_prepress_return(int32_t x, int32_t y) {
    a7m3_menu_receiver_status status;
    a7m3_menu_return_model model={0},current={0};
    menu_warning_prepress warning={0};
    int eligibility;
    int had_return_token=return_pending.armed!=0;
    extern int a7m3_menu_popup_prepress_rearm(int32_t,int32_t);
    if (return_pending.armed) {
        if (!status_on_owner_thread(&status) ||
            (void *)status.view!=return_pending.view ||
            (void *)status.list!=return_pending.list ||
            status.generation!=return_pending.generation) {
            a7m3_menu_mode_cancel_return();
        } else {
            eligibility=menu_receiver_return_stable_row(return_pending.view,
                             return_pending.list,return_pending.generation,x,y,&model);
            if (menu_return_prepress_checked(&return_pending,(void *)status.view,
                (void *)status.list,status.generation,status.active!=0,
                status.captured==0,eligibility,&model,&tab_stock)) return 1;
        }
    }
    if (status_on_owner_thread(&status) && status.active && !status.captured && status.list) {
        void *view=(void *)status.view,*list=(void *)status.list;
        if (menu_receiver_header_prepress_eligible(view,list,status.generation,x,y,
                tab_stock.header_group_vtable) && menu_mode_tab_header_normalize(list,&tab_stock)) return 1;
        if (menu_mode_categorized_prepress(view,list,status.generation,x,y,&categorized_stock)) return 1;
    }
    if (status_on_owner_thread(&status) && !status.active && !status.list &&
        !status.captured && menu_mode_categorized_pending_prepress(
            (void *)status.view,status.generation,x,y,&categorized_stock)) return 1;
    if (!had_return_token && status_on_owner_thread(&status) &&
        status.active && !status.captured && status.list) {
        void *view=(void *)status.view,*list=(void *)status.list;
        void *group=(unsigned char *)list+TAB_GROUP;
        if (word(view,0x130u)==1u && word(view,4u)==1u &&
            menu_mode_owned_list(view,1u,&tab_stock)==list &&
            word(list,0x1c4u)==2u && mode(group)==2u)
            eligibility=menu_receiver_return_stable_row(view,list,
                                                         status.generation,x,y,&model);
        else eligibility=0;
        if (eligibility==1 &&
            menu_receiver_return_stable_row(view,list,status.generation,
                                            x,y,&current)==1) {
            warning=(menu_warning_prepress){
                .view=view,.list=list,.status_view=(void *)status.view,
                .status_list=(void *)status.list,
                .family=word(view,0x130u),.app_state=word(view,4u),
                .normal_state=word(list,0x1c4u),
                .popup_open=((unsigned char *)list+0xf7c8u)[0x630eu],
                .generation=status.generation,
                .status_generation=status.generation,
                .current_owner=1,.active=status.active!=0,
                .capture_clear=status.captured==0,.eligibility=1,
                .first_model=model,.current_model=current
            };
            if (menu_warning_prepress_checked(&warning,&tab_stock)) return 1;
        }
    }
    return a7m3_menu_popup_prepress_rearm(x,y);
}

EXPORT void a7m3_menu_mode_setting_exit(void *view) {
    a7m3_menu_receiver_status status;
    a7m3_menu_mode_cancel_return();
    if (status_on_owner_thread(&status) && status.view == (uintptr_t)view) {
        uint32_t family;
        void *list;
        a7m3_menu_popup_prepare_exit(view);
        family = word(view, 0x130);
        list = menu_mode_owned_list(view, family,
            family >= 3 ? &categorized_stock : &tab_stock);
        if (family < 3 && list) {
            (void)menu_mode_tab_header_restore(list, &tab_stock);
            (void)menu_mode_tab_restore(list, &tab_stock);
        } else if (family >= 3 && family <= 4 && list) {
            (void)menu_mode_categorized_restore(list, &categorized_stock);
        }
    }
    a7m3_menu_receiver_setting_exit(view);
}
#endif

#ifndef A7_ISO_MODEL_H
#define A7_ISO_MODEL_H

#include <stdbool.h>
#include "detail_diag.h"

/* Call only for a previously validated, live 4.04 ViewIsoSensitivity and its
 * PAS_MenuSelectBeltZako first-level grid on the UI thread. No UI mutations. */
extern int iso_proc_for_node(void *, void *)
    __asm__("_ZN18CmnSettingNodeUtil19getProcValIdForItemEP18CmnViewSettingNode");
extern int iso_proc_selected(void *)
    __asm__("_ZN18CmnSettingNodeUtil10getProcValEv");

typedef struct {
    void *node;
    void *value_node;
    int serial;
    int process_value;
} iso_choice;

static inline void *iso_field(const void *object, unsigned offset) {
    return *(void *const *)((const unsigned char *)object + offset);
}

static inline void *iso_method(void *object, unsigned offset) {
    return iso_field(iso_field(object, 0), offset);
}

static inline bool iso_enabled(void *node) {
    typedef bool (*check)(void *);
    typedef bool (*check_gray)(void *, bool *);
    return node && ((check)iso_method(node, 0x8c))(node) &&
           !((check_gray)iso_method(node, 0xa0))(node, 0);
}

/* Resolve the stock first-level SR without testing whether it can be
 * confirmed. A gray current item is still an origin for stock navigation. */
static inline bool setting_row_node(void *belt, int logical, int grid_count,
                                    void **model, void **item) {
    typedef bool (*read_number)(void *, int *);
    typedef bool (*read_serial)(void *, int, void **);
    DTRACE(40);
    if (!belt || logical < 0 || logical >= grid_count) return false;
    void *root = iso_field(belt,0x3ec);
    DTRACE(41);
    if (!root || root != iso_field(belt, 0x3ec) ||
        root != iso_field(belt, 0x3f0 + 0x1034)) return false;
    int count = -1, serial = logical + 1;
    void *node = 0;
    DTRACE(42);
    bool got_count=((read_number)iso_method(root,0x10))(root,&count);
    detail_diag[8]=(uint32_t)count;
    /* The grid contains 40 positions in the observed 4.04 ISO scene,
     * including positions outside the 38 selectable SR numbers. The native
     * row filler checks this one row's one-based SR against the root count. */
    if (!got_count || count<=0 || count>grid_count || serial>count) return false;
    const uint32_t separators=*(const uint32_t *)((const unsigned char *)belt+0x3f0+0x1074);
    if (separators!=(uint32_t)(grid_count-count)) return false;
    DTRACE(43);
    if (!((read_serial)iso_method(root,0x24))(root,serial,&node) || !node) return false;
    *model=root;
    *item=node;
    return true;
}

static inline bool setting_read_choice(void *belt, int logical,
                                   int grid_count, bool require_selected,
                                   iso_choice *out) {
    typedef bool (*read_number)(void *, int *);
    typedef bool (*read_current)(void *, void **);
    typedef bool (*has_children)(void *);
    void *root, *node;
    if (!out || !setting_row_node(belt,logical,grid_count,&root,&node)) return false;
    int serial=logical+1;
    DTRACE(44);
    if (!iso_enabled(node)) return false;
    void *value_node = node;
    if (((has_children)iso_method(node,0xac))(node)) {
        value_node = 0;
        DTRACE(45);
        if (!((read_current)iso_method(node,0x28))(node,&value_node) ||
            !iso_enabled(value_node)) return false;
    }
    if (require_selected) {
        int selected_serial = -1;
        void *selected_node = 0;
        DTRACE(47);
        if (!((read_number)iso_method(root,0x30))(root,&selected_serial) ||
            selected_serial != serial ||
            !((read_current)iso_method(root,0x28))(root,&selected_node) ||
            selected_node != node)
            return false;
    }
    *out = (iso_choice){node,value_node,serial,-1};
    return true;
}
static inline bool iso_read_choice(void *view, void *belt, int logical,
                                   int grid_count, bool require_selected,
                                   iso_choice *out) {
    if (!view || !belt || iso_field(view,0x184)!=belt) return false;
    void *util=iso_field(view,0x294);
    if (!util || iso_field(util,0x0c)!=iso_field(belt,0x3ec) ||
        !setting_read_choice(belt,logical,grid_count,require_selected,out)) return false;
    int proc=iso_proc_for_node(util,out->value_node);
    DTRACE(46);
    detail_diag[9]=(uint32_t)proc;
    if (proc==-1 || (require_selected && iso_proc_selected(util)!=proc)) return false;
    out->process_value=proc;
    return true;
}
#endif

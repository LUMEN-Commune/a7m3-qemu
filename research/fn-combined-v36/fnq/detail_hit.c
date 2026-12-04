#include "detail_hit.h"
#include "detail_diag.h"
#include <stddef.h>

typedef struct { float x, y; } point;
extern void *view_widget(void *, uint32_t) __asm__("_ZN8ViewBase9getWidgetEj");
extern int32_t cache_start(void *) __asm__("_ZN12GEN_GridList18getCacheStartIndexEv");
extern int32_t cache_end(void *) __asm__("_ZN12GEN_GridList16getCacheEndIndexEv");
extern int32_t row_count(void *) __asm__("_ZN12GEN_GridList14getListItemNumEv");
extern int32_t selected_pos(void *) __asm__("_ZNK12GEN_GridList18getSingleSelectPosEv");
extern int32_t logical_index(void *,int32_t) __asm__("_ZN12GEN_GridList13calcItemIndexEi");
extern void *list_item(void *,int32_t) __asm__("_ZN12GEN_GridList11getListItemEi");
extern int32_t item_id(void *) __asm__("_ZN13AppWidgetBase9getItemIDEv");
extern uint32_t icon_image(void *) __asm__("_ZN8GEN_Icon8getImageEv");
extern int widget_hit(void *, const point *) __asm__("_ZN2ux6wgtsys6Widget5isHitERKNS_4core7Vector2E");

static void *field(void *instance, size_t offset) {
    return *(void *const *)((const unsigned char *)instance + offset);
}
static int named(void *obj, const char *want) {
    if (!obj) return 0;
    void *const *vtable = *(void *const **)obj;
    if (!vtable || !vtable[-1]) return 0;
    const char *name = ((const char *const *)vtable[-1])[1];
    if (!name) return 0;
    while (*want && *name == *want) { ++name; ++want; }
    return !*name && !*want;
}

#include "detail_family.h"

static int detail_layout(void *view, uint32_t page, detail_hit *out) {
    DTRACE(10);
    if (!out || !view) return 0;
    const struct family_entry *entry=family_entry_for(view);
    if (!entry || !entry->up || page>=0x1000u) return 0;
    int setting=entry->family==BELT_SETTING;
    if ((page==0x67 && !named(view,"18ViewIsoSensitivity")) ||
        (page==0xd3 && !named(view,"16ViewWhiteBalance"))) return 0;
    DTRACE(11);
    if (*(const uint32_t *)((unsigned char *)view + 4) != 1) return 0;
    void *belt = view_widget(view, setting ? UINT32_C(0xdcaeb587) : UINT32_C(0x3d0f068e));
    DTRACE(12);
    if ((page==0x67 && field(view,0x184)!=belt) ||
        (page==0xd3 && field(view,0x194)!=belt) ||
        !named(belt, setting ? "22PAS_MenuSelectBeltZako" : "22PAS_MenuDataSelectBelt")) return 0;
    void *grid = (unsigned char *)belt + (setting ? 0x7d0 : 0x7d8);
    DTRACE(13);
    if (!named(grid, "12GEN_GridList")) return 0;
    *out=(detail_hit){.view=view,.belt=belt,.grid=grid,.page=page};
    return 1;
}

int detail_hit_at(void *view, uint32_t page, int32_t x, int32_t y, detail_hit *out) {
    detail_hit base;
    if (!out || x<0 || x>=640 || y<0 || y>=480 || !detail_layout(view,page,&base)) return 0;
    void *grid=base.grid,*belt=base.belt;
    const int32_t start = cache_start(grid), end = cache_end(grid), count = row_count(grid);
    const int32_t selected = selected_pos(grid);
    DTRACE(20);
    if (count <= 0 || start >= end || (int64_t)end - start > 32 ||
        selected < start || selected >= end) return 0;
    point pos = {(float)x, (float)y};
    detail_hit found = {0};
    for (int32_t raw = start; raw < end; ++raw) {
        void *row = list_item(grid, raw);
        if (!row) continue;
        if (!named(row, "26PAS_MenuSelectBeltBaseItem") || item_id(row) != raw) {DTRACE(21);return 0;}
        void *wrapper = (unsigned char *)row + 0x1bc;
        void *icon = (unsigned char *)wrapper + 0x1c0;
        if (!named(wrapper, "8PAS_Icon") || !named(icon, "8GEN_Icon")) {DTRACE(22);return 0;}
        if (!widget_hit(icon, &pos)) continue;
        int32_t logical = logical_index(grid, raw);
        uint32_t image = icon_image(icon);
        if (found.row || !image || image == UINT32_MAX || logical < 0 || logical >= count) {DTRACE(23);return 0;}
        found = (detail_hit){view,belt,grid,row,icon,page,image,raw,logical,selected};
    }
    DTRACE(found.row ? 25 : 24);
    if (!found.row || start != cache_start(grid) || end != cache_end(grid) ||
        selected != selected_pos(grid) || row_count(grid) != count) return 0;
    *out = found;
    return 1;
}

static int detail_row_at(const detail_hit *old, int32_t index, detail_hit *out) {
    if (!old || !out || !old->grid || !old->view) return 0;
    void *grid = old->grid;
    int32_t initial = selected_pos(grid);
    if (index < cache_start(grid) || index >= cache_end(grid)) return 0;
    void *row = list_item(grid, index);
    if (!named(row,"26PAS_MenuSelectBeltBaseItem") || item_id(row)!=index) return 0;
    void *wrapper=(unsigned char *)row+0x1bc;
    void *icon=(unsigned char *)wrapper+0x1c0;
    if (!named(wrapper,"8PAS_Icon") || !named(icon,"8GEN_Icon")) return 0;
    uint32_t image=icon_image(icon);
    int32_t logical=logical_index(grid,index);
    if (image==0 || image==UINT32_MAX || logical<0 || logical>=row_count(grid) ||
        selected_pos(grid)!=initial) return 0;
    *out=(detail_hit){old->view,old->belt,grid,row,icon,old->page,image,index,logical,initial};
    return 1;
}

int detail_current_row(const detail_hit *old, detail_hit *out) {
    return old && old->grid && detail_row_at(old,selected_pos(old->grid),out);
}

int detail_same_row(const detail_hit *a, const detail_hit *b) {
    return a && b && a->row && a->page == b->page && a->view == b->view &&
        a->belt == b->belt && a->grid == b->grid && a->row == b->row && a->icon == b->icon &&
        a->image == b->image && a->raw == b->raw && a->logical == b->logical;
}

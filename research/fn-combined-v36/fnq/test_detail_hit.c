#include <assert.h>
#include <stdio.h>
#include <string.h>
#if !defined(DETAIL_BEHAVIOR_TEST)
#include "detail_hit.c"
#endif

typedef union { uintptr_t align; unsigned char bytes[6144]; } store;
static store view, belt, rows[7];
static _Alignas(8) unsigned char popup_fixture[0x6400];
static int popup_fixture_count;
static void *tables[6][72], *types[6][2];
static int raw_start, raw_selected, fake_count, corrupt, overlap, drift, selected_style;
static uint32_t page;

static void tag(void *obj, int t, const char *name) {
    types[t][1]=(void *)name; tables[t][0]=types[t]; *(void ***)obj=&tables[t][1];
}
static int setting_belt(void) {return page==0x67 || page==0x4a;}
static void *grid(void) {return belt.bytes+(setting_belt()?0x7d0:0x7d8);}
void *view_widget(void *v, uint32_t id) {
#if defined(DETAIL_BEHAVIOR_TEST)
    void *date=fixture_date_widget(v,id);
    if (date) return date;
#endif
    if (popup_fixture_count && v==view.bytes && id==0x758c4faf) return popup_fixture;
    return v==view.bytes && id==(setting_belt()?0xdcaeb587u:0x3d0f068eu)?belt.bytes:NULL;
}
int32_t cache_start(void *g) {assert(g==grid()); return raw_start;}
int32_t cache_end(void *g) {assert(g==grid()); return raw_start+7;}
int32_t selected_pos(void *g) {assert(g==grid()); return raw_selected;}
int32_t row_count(void *g) {assert(g==grid()); return fake_count;}
int32_t logical_index(void *g,int32_t raw) {assert(g==grid()); return raw%fake_count;}
void *list_item(void *g,int32_t raw) {
    assert(g==grid()); return raw>=raw_start && raw<raw_start+7?rows[raw-raw_start].bytes:NULL;
}
int32_t item_id(void *row) {
    for (int i=0;i<7;++i) if (row==rows[i].bytes) return raw_start+i+corrupt;
    return -1;
}
int widget_hit(void *icon,const point *p) {
#if defined(DETAIL_BEHAVIOR_TEST)
    if (fixture_footer_hit(icon)) return !footer_local_miss && p->x>=8 && p->x<632 && p->y>=432 && p->y<472;
#endif
    if (popup_fixture_count) for (int i=0;i<6;++i) {
        const unsigned char *label=popup_fixture+0x1050+(unsigned)i*0x370u;
        if (icon==label)
            return p->x>=180 && p->x<445 && p->y>=(float)(180+i*42) && p->y<(float)(220+i*42);
    }
    if (icon==belt.bytes) return p->x>=0 && p->x<114 && p->y>=0 && p->y<426;
    for (int i=0;i<7;++i) if (icon==rows[i].bytes+0x37c) {
        int top=185+(i-3)*67;
        if (overlap && i==3) top+=67;
        return p->x>=21 && p->x<91 && p->y>=(float)top && p->y<(float)(top+60);
    }
    return 0;
}
uint32_t icon_image(void *icon) {
    if (drift) ++raw_selected;
    for (uint32_t i=0;i<7;++i) if (icon==rows[i].bytes+0x37c) {
        int raw=raw_start+(int)i;
        if (selected_style && raw==raw_selected) return 0x20ce648;
        return raw%fake_count==1 ? (page==0x67?0x205c3bfu:0x205c67bu) :
            (uint32_t)((raw%fake_count)+1);
    }
    return 0;
}
static void scene(uint32_t id) {
    page=id; fake_count=id==0x67?40:18; raw_selected=fake_count; raw_start=raw_selected-3;
    tag(view.bytes,0,id==0x67?"18ViewIsoSensitivity":"16ViewWhiteBalance");
    *(uint32_t *)(view.bytes+4)=1;
    *(void **)(view.bytes+(id==0x67?0x184:0x194))=belt.bytes;
    tag(belt.bytes,1,id==0x67?"22PAS_MenuSelectBeltZako":"22PAS_MenuDataSelectBelt");
    tag(grid(),2,"12GEN_GridList");
    for(int i=0;i<7;++i){
        tag(rows[i].bytes,3,"26PAS_MenuSelectBeltBaseItem");
        tag(rows[i].bytes+0x1bc,4,"8PAS_Icon");
        tag(rows[i].bytes+0x37c,5,"8GEN_Icon");
        *(float *)(rows[i].bytes+0x37c+0x90)=21.0f;
        *(float *)(rows[i].bytes+0x37c+0x94)=(float)(185+(i-3)*67);
        *(float *)(rows[i].bytes+0x37c+0x98)=70.0f;
        *(float *)(rows[i].bytes+0x37c+0x9c)=60.0f;
    }
}
int main(void) {
    for(int which=0;which<2;++which) {
        detail_hit first={0}, second={0};
        scene(which?0xd3:0x67);
        assert(detail_hit_at(view.bytes,page,55,282,&first));
        assert(first.raw==fake_count+1 && first.logical==1 && first.selected==fake_count);
        assert(first.image==(which?0x205c67bu:0x205c3bfu));
        assert(detail_hit_at(view.bytes,page,54,281,&second) && detail_same_row(&first,&second));
        assert(!detail_hit_at(view.bytes,page,110,282,&second));
        assert(!detail_hit_at(view.bytes,page,55,250,&second));
        assert(!detail_hit_at(view.bytes,page,55,480,&second));
        assert(detail_hit_at(view.bytes,page,55,216,&second) && !detail_same_row(&first,&second));
        overlap=1;assert(!detail_hit_at(view.bytes,page,55,282,&second));overlap=0;
        corrupt=1;assert(!detail_hit_at(view.bytes,page,55,282,&second));corrupt=0;
        drift=1;assert(!detail_hit_at(view.bytes,page,55,282,&second));drift=0;
        *(uint32_t *)(view.bytes+4)=2;assert(!detail_hit_at(view.bytes,page,55,282,&second));
    }
    puts("verified ISO and WB cache-row identity, clipping and stale/ambiguous hit refusal");
    return 0;
}

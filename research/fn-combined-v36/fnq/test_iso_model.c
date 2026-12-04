#include "iso_model.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct node {
    void **vt;
    int serial;
    int value;
    bool enabled;
    bool gray;
    struct node *child;
} node;

static void *vt[64];
static node root, rows[2], sub;
static void *view[256], *belt[1536], *util[8];
static int selected, nrows, selected_proc;

static bool count(void *n, int *out) { assert(n == &root); *out=nrows; return true; }
static bool number(void *n, int *out) { assert(n == &root); *out=selected; return true; }
static bool by_serial(void *n, int s, void **out) {
    assert(n == &root);
    if (s < 1 || s > 2) return false;
    *out = &rows[s-1]; return true;
}
static bool current(void *n, void **out) {
    if (n == &root) return by_serial(n,selected,out);
    *out=((node*)n)->child; return *out != NULL;
}
static bool selectable(void *n) { return ((node*)n)->enabled; }
static bool grayed(void *n,bool *subtype) {
    assert(subtype == NULL);
    return ((node*)n)->gray;
}
static bool has(void *n) { return ((node*)n)->child != NULL; }
int iso_proc_for_node(void *u,void *n) { assert(u==util);return ((node*)n)->value; }
int iso_proc_selected(void *u) { assert(u==util);return selected_proc; }

int main(void) {
    _Static_assert(sizeof(void*) == 4,"32-bit ABI");
    vt[0x10/4]=count;vt[0x30/4]=number;vt[0x24/4]=by_serial;vt[0x28/4]=current;
    vt[0x8c/4]=selectable;vt[0xa0/4]=grayed;vt[0xac/4]=has;
    root=(node){.vt=vt};rows[0]=(node){vt,1,7,true,false,NULL};
    rows[1]=(node){vt,2,12,true,false,NULL};sub=(node){vt,1,99,true,false,NULL};
    selected=1;nrows=2;selected_proc=7;view[0x184/4]=belt;view[0x294/4]=util;
    util[3]=&root;belt[0x3ec/4]=&root;belt[(0x3f0+0x1034)/4]=&root;
    iso_choice c;
    assert(iso_read_choice(view,belt,0,2,true,&c)&&c.node==&rows[0]&&c.serial==1);
    assert(iso_read_choice(view,belt,1,2,false,&c)&&c.process_value==12);
    assert(!iso_read_choice(view,belt,1,2,true,&c));
    selected=2;selected_proc=12;
    assert(iso_read_choice(view,belt,1,2,true,&c));
    rows[1].gray=true;assert(!iso_read_choice(view,belt,1,2,false,&c));
    rows[1].gray=false;rows[1].enabled=false;
    assert(!iso_read_choice(view,belt,1,2,false,&c));
    rows[1].enabled=true;rows[1].child=&sub;
    assert(!iso_read_choice(view,belt,1,2,true,&c));
    selected_proc=99;assert(iso_read_choice(view,belt,1,2,true,&c)&&c.value_node==&sub);
    sub.gray=true;assert(!iso_read_choice(view,belt,1,2,false,&c));
    sub.gray=false;sub.value=-1;assert(!iso_read_choice(view,belt,1,2,false,&c));
    sub.value=99;assert(!iso_read_choice(view,belt,1,3,false,&c));
    *(int *)((unsigned char *)belt + 0x3f0 + 0x1074) = 2;
    assert(iso_read_choice(view,belt,1,4,true,&c));
    assert(!iso_read_choice(view,belt,2,4,false,&c));
    assert(!iso_read_choice(view,belt,3,4,false,&c));
    assert(!iso_read_choice(view,belt,1,5,false,&c));
    *(int *)((unsigned char *)belt + 0x3f0 + 0x1074) = 0;
    belt[(0x3f0+0x1034)/4]=NULL;assert(!iso_read_choice(view,belt,1,2,false,&c));
    puts("ISO model readback fixtures passed");
    return 0;
}

#include <stddef.h>

static void *last_object;
static unsigned char last_mode;
void set_mode(void *object, unsigned char mode) {
    last_object = object;
    last_mode = mode;
}

#define MENU_MODE_HOST_TEST 1
#include "../mode/mode.c"

int main(void) {
    if (layout_group_mode(0u) != 2u) return 1;
    if (layout_group_mode(1u) != 3u) return 2;
    if (layout_group_mode(2u) != 3u) return 3;
    if (layout_group_mode(255u) != 3u) return 4;
    {
        unsigned char tab[TAB_GROUP + 1u];
        unsigned char category[CAT_GROUP + 1u];
        set_layout_group_mode(tab, TAB_GROUP, 0u);
        if (last_object != tab + TAB_GROUP || last_mode != 2u) return 5;
        set_layout_group_mode(tab, TAB_GROUP, 1u);
        if (last_object != tab + TAB_GROUP || last_mode != 3u) return 6;
        set_layout_group_mode(category, CAT_GROUP, 2u);
        if (last_object != category + CAT_GROUP || last_mode != 3u) return 7;
    }
    return 0;
}

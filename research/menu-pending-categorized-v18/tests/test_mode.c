#define MENU_MODE_HOST_TEST 1
#include "../mode/mode.c"

#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

_Static_assert(sizeof(void *) == 4, "Tests require actual 32-bit object layout");

typedef enum test_family {
    TEST_TAB,
    TEST_CATEGORIZED
} test_family;

static unsigned char root[0x20000];
static uint32_t tables[6];
static unsigned writes;
static unsigned default_writes;
static unsigned show_calls;
static unsigned bad_write;
static unsigned bad_parent;
static unsigned fail_group_set;
static unsigned root_display;
static uint32_t last_widget_id;
static test_family family;
static unsigned char expected_button_modes[CAT_ROWS];

static void put(void *p, unsigned offset, uintptr_t value) {
    uint32_t v = (uint32_t)value;
    memcpy((unsigned char *)p + offset, &v, sizeof v);
}

static unsigned row_count(void) {
    return family == TEST_TAB ? TAB_ROWS : CAT_ROWS;
}

static size_t group_offset(void) {
    return family == TEST_TAB ? TAB_GROUP : CAT_GROUP;
}

static size_t row_offset(void) {
    return family == TEST_TAB ? TAB_ROW : CAT_ROW;
}

static void *group(void) {
    return root + group_offset();
}

static void *row(unsigned index) {
    return root + row_offset() + (size_t)index * ROW_STRIDE;
}

static void *button(unsigned index) {
    return (unsigned char *)row(index) + BUTTON_IN_ROW;
}

static void *header_group(void) { return root + HEADER_GROUP; }

static void *header_fixture_icon(unsigned pair, unsigned member) {
    size_t offset = member == 0 ? HEADER_ICON_A : HEADER_ICON_B;
    return root + offset + (size_t)pair * HEADER_ICON_STRIDE;
}

static void *parent_of(const void *object) {
    unsigned i;
    if (object == group()) {
        return root;
    }
    if (object == header_group()) return root;
    for (i = 0; i < row_count(); ++i) {
        if (object == row(i)) {
            return bad_parent && i + 1u == row_count() ? root : group();
        }
        if (object == button(i)) {
            return row(i);
        }
    }
    for (i = 0; i < HEADER_PAIRS; ++i) {
        if (object == header_fixture_icon(i, 0) || object == header_fixture_icon(i, 1))
            return header_group();
    }
    return NULL;
}

static void setmode(void *object, unsigned char value) {
    unsigned i;
    int allowed = object == root || object == group() || object == header_group();
    for (i = 0; i < HEADER_PAIRS; ++i) {
        if (object == header_fixture_icon(i, 0) || object == header_fixture_icon(i, 1))
            allowed = 1;
    }
    if (!allowed) {
        bad_write = 1;
    }
    ++writes;
    if (object==group() && value==0 && fail_group_set) return;
    ((unsigned char *)object)[0x21] = value;
}

void set_mode(void *object, unsigned char value) {
    setmode(object, value);
}

static void setdefault(void *object, uint32_t value) {
    assert(object == root);
    put(object, 0x180, value);
    ++default_writes;
    if (mode(object) != 3) {
        setmode(object, (unsigned char)value);
    }
}

static int display(void *object) {
    if (object == root) return (int)root_display;
    /* A GEN_Icon is not LayoutableWidgetBase.  Any header child access here
     * is a typed-ABI regression, not an invisible-widget condition. */
    abort();
    return 0;
}

static void *get_widget(void *view, uint32_t id) {
    last_widget_id = id;
    if (view != root) return NULL;
    if (family < TEST_CATEGORIZED) return id == SETTING_WIDGET_ID ? root : NULL;
    return id == CATEGORIZED_WIDGET_ID ? root : NULL;
}

static void original_show(void *object, unsigned char hidden) {
    size_t offset;
    (void)object;
    assert(object == root);
    ++show_calls;
    offset = pointer(root, 0) == &tables[0] ? TAB_GROUP : CAT_GROUP;
    root[offset + 0x21] = hidden ? 3 : 2;
}

static const menu_mode_ops ops = {
    .original_show = original_show, .set_mode = setmode,
    .set_default = setdefault, .get_display = display, .parent = parent_of,
    .get_widget = get_widget, .tab_vtable = &tables[0],
    .categorized_vtable = &tables[1], .row_vtable = &tables[2],
    .header_group_vtable = &tables[4], .header_icon_vtable = &tables[5]
};

static void reset(test_family selected) {
    unsigned i;
    family = selected;
    memset(root, 0, sizeof root);
    writes = 0;
    default_writes = 0;
    show_calls = 0;
    bad_write = 0;
    bad_parent = 0;
    fail_group_set = 0;
    root_display = 1;
    last_widget_id = 0;

    put(root, 0, (uintptr_t)(selected == TEST_TAB ? ops.tab_vtable :
                                                   ops.categorized_vtable));
    put(root, 0x1c, (uintptr_t)root);
    put(root, 0x180, 2);
    put(root, 0x1c4, selected == TEST_TAB ? 2 : UINT32_C(0xa5a5a5a5));
    put(root, 0x1c0, selected == TEST_CATEGORIZED ? 1 : UINT32_C(0x5a5a5a5a));
    root[0x21] = 2;

    put(group(), 0x1c, (uintptr_t)group());
    put(group(), 0, (uintptr_t)ops.header_group_vtable);
    ((unsigned char *)group())[0x21] = 2;
    put(group(), 0x180, UINT32_C(0x11223344));

    put(header_group(), 0, (uintptr_t)ops.header_group_vtable);
    put(header_group(), 0x1c, (uintptr_t)header_group());
    ((unsigned char *)header_group())[0x21] = 2;
    put(root, HEADER_COUNT, HEADER_PAIRS);
    put(root, HEADER_CATEGORY, 1);
    for (i = 0; i < HEADER_PAIRS; ++i) {
        unsigned member;
        for (member = 0; member < 2; ++member) {
            void *icon = header_fixture_icon(i, member);
            put(icon, 0, (uintptr_t)ops.header_icon_vtable);
            put(icon, 0x1c, (uintptr_t)icon);
            ((unsigned char *)icon)[0x21] = 2;
        }
    }

    for (i = 0; i < row_count(); ++i) {
        put(row(i), 0, (uintptr_t)ops.row_vtable);
        put(row(i), 0x1c, (uintptr_t)row(i));
        ((unsigned char *)row(i))[0x21] = 0;
        put(button(i), 0, (uintptr_t)&tables[3]);
        put(button(i), 0x1c, (uintptr_t)button(i));
        expected_button_modes[i] = (unsigned char)(i % 4u);
        ((unsigned char *)button(i))[0x21] = expected_button_modes[i];
        put(button(i), 0x180, UINT32_C(0x55667788) + i);
    }
}

static void children_unchanged(void) {
    unsigned i;
    assert(word(group(), 0x180) == UINT32_C(0x11223344));
    for (i = 0; i < row_count(); ++i) {
        assert(mode(row(i)) == 0);
        assert(mode(button(i)) == expected_button_modes[i]);
        assert(word(button(i), 0x180) == UINT32_C(0x55667788) + i);
    }
    assert(!bad_write);
}

static void header_modes(unsigned char expected, int keep_hidden) {
    unsigned pair, member;
    for (pair = 0; pair < HEADER_PAIRS; ++pair) {
        for (member = 0; member < 2; ++member) {
            unsigned char actual = (unsigned char)mode(header_fixture_icon(pair, member));
            if (keep_hidden && pair == 2 && member == 1) {
                if (actual != 3) abort();
            } else if (actual != expected) {
                abort();
            }
        }
    }
}

static void test_after_refresh(test_family selected, uint32_t family_id) {
    reset(selected);
    put(root, 0x130, family_id);
    assert(mode(root) == 2 && mode(group()) == 2);
    original_show(root, 0);
    assert(menu_mode_after_refresh_checked(root, root, family_id, &ops));
    assert(show_calls == 1 && mode(root) == 0 && mode(group()) == 0);
    if (selected == TEST_TAB) {
        assert(mode(header_group()) == 0);
        header_modes(0, 0);
    } else {
        assert(mode(header_group()) == 2);
    }
    children_unchanged();

    /* The same live list can republish a visible mode-2 group on refresh. */
    original_show(root, 0);
    assert(mode(group()) == 2);
    assert(menu_mode_after_refresh_checked(root, root, family_id, &ops));
    assert(show_calls == 2 && mode(group()) == 0);

    /* Hidden stock state and a supplied stale list do not trigger writes. */
    original_show(root, 1);
    unsigned previous_writes = writes;
    assert(!menu_mode_after_refresh_checked(root, root, family_id, &ops));
    assert(mode(group()) == 3 && writes == previous_writes);
    original_show(root, 0);
    assert(!menu_mode_after_refresh_checked(root, root + 4, family_id, &ops));
    assert(!menu_mode_after_refresh_checked(NULL, root, family_id, &ops));
    assert(writes == previous_writes);
    assert(!menu_mode_after_refresh_checked(root, root, family_id + 1, &ops));
    put(root, 0x130, family_id + 1);
    assert(!menu_mode_after_refresh_checked(root, root, family_id, &ops));
    assert(!menu_mode_after_refresh_checked(root, root, family_id + 1, &ops));
    assert(writes == previous_writes && mode(group()) == 2);
}

static void test_after_popup_close(test_family selected, uint32_t family_id) {
    reset(selected);
    put(root, 0x130, family_id);
    menu_popup_return s = {
        .view=root, .list=root,
        .popup=root+(selected==TEST_TAB?0xf7c8u:0xbaa8u),
        .status_view=root, .status_list=root,
        .family=family_id, .app_state=selected==TEST_TAB?1u:5u,
        .normal_state=selected==TEST_TAB?2u:1u,
        .popup_open=0, .current_owner=1, .active=1,
        .foreground=1, .capture_clear=1
    };
#define REJECT(field,value) do { \
    __typeof__(s.field) prior=s.field; s.field=(value); \
    assert(!menu_mode_after_popup_close_checked(&s,&ops)); \
    assert(writes==0 && default_writes==0 && mode(group())==2); \
    s.field=prior; \
} while(0)
    REJECT(current_owner,0); /* wrong UI TID */
    REJECT(active,0);
    REJECT(foreground,0); /* another child/overlay is topmost */
    REJECT(capture_clear,0); /* foreign or active contact */
    REJECT(status_view,root+4);
    REJECT(status_list,root+4);
    REJECT(popup,root+8);
    REJECT(app_state,99u);
    REJECT(normal_state,99u);
    REJECT(popup_open,1u);
    REJECT(family,99u);
#undef REJECT
    ((unsigned char *)group())[0x21]=3;
    assert(!menu_mode_after_popup_close_checked(&s,&ops));
    assert(writes==0 && default_writes==0);
    ((unsigned char *)group())[0x21]=2;
    assert(menu_mode_after_popup_close_checked(&s,&ops));
    assert(mode(root)==0 && mode(group())==0 && default_writes==1);
    children_unchanged();
}

static void test_after_popup_close_transition(void) {
    reset(TEST_TAB);
    put(root,0x130,2u);
    put(root,0x1c4,3u);
    menu_popup_return s = {
        .view=root,.list=root,.popup=root+0xf7c8u,
        .status_view=root,.status_list=root,.family=2u,
        .app_state=1u,.normal_state=3u,.popup_open=0u,
        .current_owner=1,.active=1,.foreground=1,.capture_clear=1
    };
    s.foreground=0;
    assert(!menu_mode_after_popup_close_checked(&s,&ops));
    s.foreground=1;
    s.popup_open=1;
    assert(!menu_mode_after_popup_close_checked(&s,&ops));
    s.popup_open=0;
    s.normal_state=2;
    assert(!menu_mode_after_popup_close_checked(&s,&ops));
    s.normal_state=3;
    assert(menu_mode_after_popup_close_checked(&s,&ops));
    assert(mode(root)==0 && mode(group())==0 && default_writes==1);
    children_unchanged();
}

static a7m3_menu_return_model return_model(void) {
    a7m3_menu_return_model model={
        (uintptr_t)(root+0x1000u),(uintptr_t)(root+0x2000u),
        (uintptr_t)(root+0x3000u),1u
    };
    return model;
}

static void arm_stock_return(menu_return_token *token,
                             a7m3_menu_return_model *model) {
    menu_popup_return closed;
    reset(TEST_TAB);
    put(root,0x130u,2u);
    put(root,4u,1u);
    put(root,0x1c4u,3u);
    *model=return_model();
    closed=(menu_popup_return){
        .view=root,.list=root,.popup=root+0xf7c8u,
        .status_view=root,.status_list=root,.family=2u,.app_state=1u,
        .normal_state=3u,.popup_open=0u,.current_owner=1,.active=1,
        .foreground=1,.capture_clear=1
    };
    *token=(menu_return_token){0};
    assert(menu_return_arm_checked(token,&closed,model,7u,&ops));
    assert(token->armed && mode(group())==0);
    /* Exact live stock continuation: family 2→1, normal 3→2, then its
     * private layout helper overwrites group mode 0→2. */
    put(root,0x130u,1u);
    put(root,0x1c4u,2u);
    setmode(group(),2);
    assert(mode(group())==2);
}

static void test_one_shot_return(void) {
    menu_return_token token;
    a7m3_menu_return_model model,wrong;
    unsigned before;
    arm_stock_return(&token,&model);
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,7u,1,1,0,
                                         &model,&ops));
    assert(token.armed && mode(group())==2 && writes==before); /* gray/nonrow */
    assert(menu_return_prepress_checked(&token,root,root,7u,1,1,1,
                                        &model,&ops));
    assert(!token.armed && mode(group())==0 && mode(root)==0);
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,7u,1,1,1,
                                         &model,&ops));
    assert(writes==before); /* exactly once */
    children_unchanged();

    arm_stock_return(&token,&model);
    wrong=model; wrong.item++;
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,7u,1,1,1,
                                         &wrong,&ops));
    assert(!token.armed && mode(group())==2 && writes==before);
    arm_stock_return(&token,&model);
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,7u,1,1,-1,
                                         &model,&ops)); /* modal/capture scene */
    assert(!token.armed && mode(group())==2 && writes==before);
    arm_stock_return(&token,&model);
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,8u,1,1,1,
                                         &model,&ops)); /* owner generation */
    assert(!token.armed && mode(group())==2 && writes==before);
    arm_stock_return(&token,&model);
    ((unsigned char *)group())[0x21]=3;
    before=writes;
    assert(!menu_return_prepress_checked(&token,root,root,7u,1,1,1,
                                         &model,&ops)); /* legitimate hidden */
    assert(!token.armed && mode(group())==3 && writes==before);
}

static void test_warning_prepress(void) {
    menu_warning_prepress s;
    a7m3_menu_return_model model;
    unsigned before;
    reset(TEST_TAB);
    put(root,0x130u,1u);put(root,4u,1u);
    put(root,0x180u,0u);root[0x21]=0;
    model=return_model();
    s=(menu_warning_prepress){
        .view=root,.list=root,.status_view=root,.status_list=root,
        .family=1u,.app_state=1u,.normal_state=2u,.popup_open=0u,
        .generation=7u,.status_generation=7u,.current_owner=1,
        .active=1,.capture_clear=1,.eligibility=1,
        .first_model=model,.current_model=model
    };
#define WARN_REJECT(field,value) do { \
    __typeof__(s.field) old=s.field; s.field=(value); before=writes; \
    assert(!menu_warning_prepress_checked(&s,&ops)); \
    assert(writes==before && mode(group())==2u); s.field=old; \
} while(0)
    WARN_REJECT(status_view,root+4);
    WARN_REJECT(status_list,root+4);
    WARN_REJECT(current_owner,0);
    WARN_REJECT(active,0);
    WARN_REJECT(capture_clear,0);
    WARN_REJECT(eligibility,0); /* nonrow or grayed row */
    WARN_REJECT(eligibility,-1);
    WARN_REJECT(generation,8u);
    WARN_REJECT(family,2u);
    WARN_REJECT(app_state,5u);
    WARN_REJECT(normal_state,3u);
    WARN_REJECT(popup_open,1u);
    s.current_model.item++;
    before=writes;assert(!menu_warning_prepress_checked(&s,&ops));assert(writes==before);
    s.current_model=model;
    put(root+0xf7c8u,0x630eu,1u);
    before=writes;assert(!menu_warning_prepress_checked(&s,&ops));assert(writes==before);
    put(root+0xf7c8u,0x630eu,0u);
    put(group(),0,(uintptr_t)&tables[3]);
    before=writes;assert(!menu_warning_prepress_checked(&s,&ops));assert(writes==before);
    put(group(),0,(uintptr_t)ops.header_group_vtable);
    ((unsigned char *)group())[0x21]=3;
    before=writes;assert(!menu_warning_prepress_checked(&s,&ops));assert(writes==before);
    ((unsigned char *)group())[0x21]=2;
    fail_group_set=1;
    assert(!menu_warning_prepress_checked(&s,&ops));
    assert(mode(group())==2u);fail_group_set=0;
    assert(menu_warning_prepress_checked(&s,&ops));
    assert(mode(group())==0u && word(root,0x180u)==0u);
    children_unchanged();
#undef WARN_REJECT
}

static void test_refresh_preserve(void) {
    menu_return_token token;
    a7m3_menu_return_model model;
    arm_stock_return(&token,&model);
    /* The real close continuation invokes the tab refresh while the View
     * still reports family 2, after it has restored normal/group mode 2. */
    put(root,0x130u,2u);
    assert(menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                root,1u,&ops));
    assert(token.armed && mode(group())==2);
    assert(menu_return_refresh_gate(&token,root,root,7u,1,1,
                                    root,1u,&ops));
    assert(token.armed);
    assert(!menu_return_preserve_refresh_checked(&token,root+4,root,7u,1,1,
                                                 root,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root+4,7u,1,1,
                                                 root,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root,8u,1,1,
                                                 root,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,0,1,
                                                 root,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,0,
                                                 root,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root+4,1u,&ops));
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,3u,&ops));
    put(root,4u,2u);
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,1u,&ops));
    put(root,4u,1u);
    put(root,0x1c4u,3u);
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,1u,&ops));
    put(root,0x1c4u,2u);
    root[0xf7c8u+0x630eu]=1u;
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,1u,&ops));
    root[0xf7c8u+0x630eu]=0u;
    setmode(group(),3);
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,1u,&ops));
    setmode(group(),2);
    put(root,0x130u,1u);
    assert(!menu_return_preserve_refresh_checked(&token,root,root,7u,1,1,
                                                 root,1u,&ops));
    assert(token.armed); /* Predicate reads only. */
    assert(!menu_return_refresh_gate(&token,root,root,7u,1,1,
                                     root,1u,&ops));
    assert(!token.armed); /* Ordinary refresh cancels the one-shot token. */
    arm_stock_return(&token,&model);
    put(root,0x130u,2u);
    assert(!menu_return_refresh_gate(&token,root,root,8u,1,1,
                                     root,1u,&ops));
    assert(!token.armed); /* Stale generation cancels. */
}

static void test_popup_observe_fields(void) {
    menu_popup_return s = {0};
    reset(TEST_TAB);
    put(root,0x130,1u);
    put(root,0x1c4,2u);
    put(root,0x1c0,99u);
    assert(menu_popup_observe(&s,root,root,root+0xf7c8u,1u));
    assert(s.family==1u && s.normal_state==2u && s.popup_open==0u);
    put(root,0x130,2u);
    put(root,0x1c4,3u);
    assert(menu_popup_observe(&s,root,root,root+0xf7c8u,2u));
    assert(s.family==2u && s.normal_state==3u && s.popup_open==0u);
    assert(!menu_popup_observe(&s,root,root,root+8,2u));
    reset(TEST_CATEGORIZED);
    put(root,0x130,3u);
    put(root,0x1c0,1u);
    put(root,0x1c4,99u);
    assert(menu_popup_observe(&s,root,root,root+0xbaa8u,3u));
    assert(s.family==3u && s.normal_state==1u && s.popup_open==0u);
}

int main(void) {
    test_warning_prepress();
    unsigned checks = 0;

    reset(TEST_TAB);
    assert(menu_mode_tab_normalize(root, &ops));
    assert(default_writes == 1 && writes == 2);
    children_unchanged();
    ++checks;

    assert(menu_mode_tab_restore(root, &ops));
    assert(word(root, 0x180) == 2 && mode(group()) == 2);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(menu_mode_categorized_normalize(root, &ops));
    assert(default_writes == 1 && writes == 2);
    assert(mode(root) == 0 && mode(group()) == 0);
    children_unchanged();
    ++checks;

    assert(menu_mode_categorized_restore(root, &ops));
    assert(word(root, 0x180) == 2 && mode(group()) == 2);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    bad_parent = 1;
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes && !default_writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    put(row(6), 0, (uintptr_t)&tables[3]);
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    put(root, 0x1c0, 2);
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes && !default_writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    put(root, 0x1c0, 0);
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    root[0x21] = 3;
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    ((unsigned char *)group())[0x21] = 1;
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    root_display = 0;
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    put(root, 0, (uintptr_t)ops.tab_vtable);
    assert(!menu_mode_categorized_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(menu_mode_categorized_after_layout_checked(root, 0, 1, &ops));
    assert(show_calls == 1 && mode(group()) == 0 && default_writes == 1);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(!menu_mode_categorized_after_layout_checked(root, 1, 1, &ops));
    assert(show_calls == 1 && mode(group()) == 3);
    assert(!writes && !default_writes);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(!menu_mode_categorized_after_layout_checked(root, 0, 0, &ops));
    assert(show_calls == 1 && mode(group()) == 2);
    assert(!writes && !default_writes);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    put(root, 0x1c0, 2);
    assert(!menu_mode_categorized_after_layout_checked(root, 0, 1, &ops));
    assert(show_calls == 1 && mode(group()) == 2);
    assert(!writes && !default_writes);
    children_unchanged();
    ++checks;

    reset(TEST_TAB);
    assert(menu_mode_tab_after_layout_checked(root, 0, 1, &ops));
    assert(show_calls == 1 && mode(group()) == 0 && default_writes == 1);
    children_unchanged();
    ++checks;

    reset(TEST_TAB);
    put(root, 0x1c4, 3);
    assert(!menu_mode_tab_after_layout_checked(root, 0, 1, &ops));
    assert(show_calls == 1 && !writes && !default_writes);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(menu_mode_categorized_normalize(root, &ops));
    root[0x21] = 3;
    ((unsigned char *)group())[0x21] = 3;
    assert(menu_mode_categorized_restore(root, &ops));
    assert(mode(root) == 3 && mode(group()) == 3);
    children_unchanged();
    ++checks;

    reset(TEST_CATEGORIZED);
    assert(menu_mode_categorized_normalize(root, &ops));
    assert(menu_mode_categorized_normalize(root, &ops));
    children_unchanged();
    ++checks;

    /* Header children are a distinct current Tab graph.  They receive only
     * Widget::setMode; the Layoutable root/default mode and old root group
     * remain untouched by this narrow normalizer. */
    reset(TEST_TAB);
    assert(menu_mode_tab_header_normalize(root, &ops));
    assert(default_writes == 0 && writes == 13 && mode(header_group()) == 0);
    assert(mode(root) == 2 && mode(group()) == 2);
    header_modes(0, 0);
    children_unchanged();
    ++checks;

    assert(menu_mode_tab_header_restore(root, &ops));
    assert(mode(header_group()) == 2);
    header_modes(2, 0);
    children_unchanged();
    ++checks;

    reset(TEST_TAB);
    assert(menu_mode_tab_header_normalize(root, &ops));
    ((unsigned char *)header_fixture_icon(3, 1))[0x21] = 2;
    assert(menu_mode_tab_header_normalize(root, &ops));
    assert(menu_mode_tab_header_restore(root, &ops));
    assert(mode(header_group()) == 2);
    header_modes(2, 0);
    ++checks;

    reset(TEST_TAB);
    ((unsigned char *)header_fixture_icon(2, 1))[0x21] = 3;
    assert(menu_mode_tab_header_normalize(root, &ops));
    assert(writes == 12 && mode(header_group()) == 0);
    header_modes(0, 1);
    assert(menu_mode_tab_header_restore(root, &ops));
    assert(mode(header_group()) == 2);
    header_modes(2, 1);
    ++checks;

    reset(TEST_TAB);
    put(root, HEADER_COUNT, 5);
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes && !default_writes);
    ++checks;

    reset(TEST_TAB);
    put(root, HEADER_CATEGORY, HEADER_PAIRS);
    assert(menu_mode_tab_header_normalize(root, &ops));
    assert(menu_mode_tab_header_restore(root, &ops));
    ++checks;

    reset(TEST_TAB);
    put(root, HEADER_CATEGORY, 0);
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_TAB);
    put(root, HEADER_CATEGORY, HEADER_PAIRS + 1);
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_TAB);
    put(header_fixture_icon(5, 1), 0, (uintptr_t)&tables[3]);
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_TAB);
    ((unsigned char *)header_group())[0x21] = 3;
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes);
    ++checks;

    reset(TEST_TAB);
    ((unsigned char *)header_fixture_icon(4, 0))[0x21] = 1;
    assert(!menu_mode_tab_header_normalize(root, &ops));
    assert(!writes && !default_writes);
    ++checks;

    reset(TEST_TAB);
    assert(menu_mode_owned_list(root, 1, &ops) == root);
    assert(last_widget_id == SETTING_WIDGET_ID);
    assert(menu_mode_owned_list(root, 3, &ops) == NULL);
    assert(last_widget_id == CATEGORIZED_WIDGET_ID);
    reset(TEST_CATEGORIZED);
    assert(menu_mode_owned_list(root, 3, &ops) == root);
    assert(last_widget_id == CATEGORIZED_WIDGET_ID);
    assert(menu_mode_owned_list(root, 1, &ops) == NULL);
    assert(last_widget_id == SETTING_WIDGET_ID);
    ++checks;

    test_after_refresh(TEST_TAB, 1);
    test_after_refresh(TEST_CATEGORIZED, 3);
    test_after_popup_close(TEST_TAB, 1);
    test_after_popup_close(TEST_CATEGORIZED, 3);
    test_after_popup_close_transition();
    test_one_shot_return();
    test_refresh_preserve();
    test_popup_observe_fields();
    puts("PASS post-refresh normalization, rebuild, hidden and wrong-family gates");
    printf("%u tab/category/header graph, state, exact-show, hidden, restore, lookup and untouched-child checks passed\n", checks);
    return 0;
}

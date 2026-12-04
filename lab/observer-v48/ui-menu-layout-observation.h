#ifndef A7_PC_MENU_LAYOUT_OBSERVATION_H
#define A7_PC_MENU_LAYOUT_OBSERVATION_H

/* PC-only, read-only layout evidence on the owning UI thread. */
static uintptr_t pc_layout_word(uintptr_t base, unsigned offset)
{
    uintptr_t result;
    memcpy(&result, (const void *)(base + offset), sizeof result);
    return result;
}

static void pc_observe_menu_model(uintptr_t view, uintptr_t list)
{
    int (*count)(void *,uint32_t *)=dlsym(RTLD_DEFAULT,"_ZN18CmnViewSettingNode18getCountSelectableERi");
    void (*selected)(void *,uint32_t *)=dlsym(RTLD_DEFAULT,"_ZN18CmnViewSettingNode20getSRNumSelectedItemERi");
    void (*child)(void *,uint32_t,void **)=dlsym(RTLD_DEFAULT,"_ZN18CmnViewSettingNode17getSubItemBySRNumEiPPS_");
    int (*grayout)(void *,unsigned char *)=dlsym(RTLD_DEFAULT,"_ZN18CmnViewSettingNode13isItemGrayoutEPb");
    void *node=(void *)pc_layout_word(list,0x181ac),*next=NULL;
    uint32_t n=0,s=0,i,depth;
    char line[256]; int length,result; unsigned char gray;
    if(!count || !selected || !child || !grayout || !node ||
       (uintptr_t)node!=pc_layout_word(view,0x184)) return;
    length=snprintf(line,sizeof line,"UI_MENU_HEADER {\"count_raw\":%lu,"
        "\"category_raw\":%lu,\"view_current_raw\":%lu}\n",
        (unsigned long)pc_layout_word(list,0x1c8),
        (unsigned long)pc_layout_word(list,0x1d4),
        (unsigned long)pc_layout_word(view,0x140));
    if(length>0 && length<(int)sizeof line)write(2,line,length);
    for(depth=0;depth<3;++depth) {
        n=0;s=0;
        if(count(node,&n)!=1 || n==0 || n>65535) return;
        selected(node,&s);
        length=snprintf(line,sizeof line,"UI_MENU_LEVEL {\"depth\":%u,"
            "\"node\":\"0x%08lx\",\"count\":%u,\"selected_sr\":%u}\n",
            depth,(unsigned long)node,n,s);
        if(length>0 && length<(int)sizeof line)write(2,line,length);
        if(depth==2)break;
        if(s==0 || s>n) return;
        next=NULL;child(node,s,&next);if(!next)return;node=next;
    }
    n=0;if(count(node,&n)!=1 || n==0 || n>65535)return;
    for(i=1;i<=n && i<=6;++i) {
        next=NULL;child(node,i,&next);if(!next)return;
        gray=255;result=grayout(next,&gray);
        length=snprintf(line,sizeof line,"UI_MENU_MODEL {\"row\":%u,\"count\":%u,"
            "\"gray_query_result\":%d,\"gray\":%u}\n",i-1,n,result,(unsigned)gray);
        if(length>0 && length<(int)sizeof line)write(2,line,length);
    }
}

static void pc_observe_menu_layout(const a7m3_menu_receiver_status *status)
{
    uintptr_t view = status->view, list, row, table, self, handler;
    unsigned family, appstate, index, flags;
    int length, display;
    char line[512];
    void *(*get_widget)(void *, uint32_t);
    void *(*cast_list)(void *);
    int (*get_display)(void *);
    void *expected_view, *expected_list, *expected_row, *expected_handler;
    if (status->ui_tid != syscall(224) || view < 4096) return;
    expected_view = dlsym(RTLD_DEFAULT, "a7m3_view_vtable_setting");
    if (!expected_view || pc_layout_word(view, 0) != (uintptr_t)expected_view) return;
    family = (unsigned)pc_layout_word(view, 0x130);
    appstate = (unsigned)pc_layout_word(view, 4);
    if (family < 1 || family > 4) return;
    get_widget = dlsym(RTLD_DEFAULT, "_ZN8ViewBase9getWidgetEj");
    get_display = dlsym(RTLD_DEFAULT, "_ZN20LayoutableWidgetBase12getDispStateEv");
    cast_list = dlsym(RTLD_DEFAULT, family < 3 ?
        "_ZN15PAS_MenuListTab4castEPN2ux6wgtsys6WidgetE" :
        "_ZN27PAS_MenuListCategorizedItem4castEPN2ux6wgtsys6WidgetE");
    expected_list = dlsym(RTLD_DEFAULT, family < 3 ?
        "a7m3_view_vtable_tab_list" : "a7m3_view_vtable_categorized_list");
    expected_row = dlsym(RTLD_DEFAULT, "a7m3_view_vtable_ordinary_row");
    expected_handler = dlsym(RTLD_DEFAULT, "a7m3_menu_receiver_row_event");
    if (!expected_row) expected_row = dlsym(RTLD_DEFAULT,
        "a7m3_view_vtable_ordinary_row_container");
    if (!expected_handler) expected_handler = dlsym(RTLD_DEFAULT,
        "_ZN2ux6wgtsys10WidgetBase12onMouseEventERKNS0_10MouseEventE");
    if (!get_widget || !get_display || !cast_list || !expected_list ||
        !expected_row || !expected_handler) return;
    list = (uintptr_t)get_widget((void *)view, family < 3 ? 0xa056f604 : 0xdabd8bcb);
    if (list < 4096 || (uintptr_t)cast_list((void *)list) != list ||
        pc_layout_word(list, 0) != (uintptr_t)expected_list ||
        pc_layout_word(list, 0x1c) != list) return;
    length = snprintf(line, sizeof line,
        "UI_MENU_LAYOUT {\"view\":\"0x%08lx\",\"family\":%u,\"appstate\":%u,"
        "\"list\":\"0x%08lx\",\"display\":%d,\"list_flags\":\"0x%08lx\"}\n",
        (unsigned long)view, family, appstate, (unsigned long)list,
        get_display((void *)list), (unsigned long)pc_layout_word(list, 0x20));
    if (length > 0 && length < (int)sizeof line) write(2, line, length);
    if(family==1 && appstate==1)pc_observe_menu_model(view,list);
    if (ui_touch_resolve()) {
        uintptr_t system = (uintptr_t)touch_api.get_system();
        if (system) {
            length = snprintf(line, sizeof line,
                "UI_MENU_POINTER {\"hit\":\"0x%08lx\",\"capture\":\"0x%08lx\","
                "\"last_dispatch\":\"0x%08lx\"}\n",
                (unsigned long)pc_layout_word(system, 0x4b4),
                (unsigned long)pc_layout_word(system, 0x4b8),
                (unsigned long)pc_layout_word(system, 0x4fc));
            if (length > 0 && length < (int)sizeof line) write(2, line, length);
        }
    }
    {
        void *(*get_parent)(const void *) = dlsym(
            RTLD_DEFAULT, "_ZNK2ux6wgtsys6Widget9getParentEv");
        uintptr_t parent = list;
        unsigned depth;
        for (depth=0; get_parent && parent && depth<16; ++depth) {
            uintptr_t parent_table = pc_layout_word(parent, 0);
            length = snprintf(line, sizeof line,
                "UI_MENU_ANCESTRY {\"depth\":%u,\"widget\":\"0x%08lx\","
                "\"vtable\":\"0x%08lx\",\"flags\":\"0x%08lx\"}\n",
                depth, (unsigned long)parent, (unsigned long)parent_table,
                (unsigned long)pc_layout_word(parent, 0x20));
            if (length > 0 && length < (int)sizeof line) write(2, line, length);
            parent = (uintptr_t)get_parent((const void *)parent);
        }
    }
    for (index = 0; index < (family < 3 ? 6u : 7u); ++index) {
        row = list + (family < 3 ? 0x9298 : 0x3118) + index * 0x10a8;
        table = pc_layout_word(row, 0);
        self = pc_layout_word(row, 0x1c);
        flags = (unsigned)pc_layout_word(row, 0x20);
        display = -1;
        handler = 0;
        if (table == (uintptr_t)expected_row && self == row) {
            display = get_display((void *)row);
            handler = pc_layout_word(table, 0x68);
        }
        length = snprintf(line, sizeof line,
            "UI_MENU_ROW {\"index\":%u,\"row\":\"0x%08lx\",\"self_ok\":%s,"
            "\"class_ok\":%s,\"handler_ok\":%s,\"display\":%d,\"flags\":\"0x%08x\"}\n",
            index, (unsigned long)row, self == row ? "true" : "false",
            table == (uintptr_t)expected_row ? "true" : "false",
            handler == (uintptr_t)expected_handler ? "true" : "false", display, flags);
        if (length > 0 && length < (int)sizeof line) write(2, line, length);
        {
            uintptr_t child = row + 0x1c8;
            uintptr_t child_table = pc_layout_word(child, 0);
            /* Pinned ELF: address point 0x12201e0, RELATIVE +0x68 = 0x13b877. */
            void *button_vtable = object_base ? (void *)(object_base+0x12201e0-8) : NULL;
            int class_ok = button_vtable &&
                child_table == (uintptr_t)button_vtable + 8;
            uintptr_t child_self = pc_layout_word(child, 0x1c);
            uintptr_t child_handler = class_ok ? pc_layout_word(child_table, 0x68) : 0;
            length = snprintf(line, sizeof line,
                "UI_MENU_BUTTON {\"index\":%u,\"button\":\"0x%08lx\","
                "\"vtable\":\"0x%08lx\",\"expected_vtable\":\"0x%08lx\","
                "\"self_ok\":%s,\"class_ok\":%s,\"flags\":\"0x%08lx\","
                "\"handler_rva\":\"0x%08lx\"}\n",
                index, (unsigned long)child, (unsigned long)child_table,
                (unsigned long)(button_vtable ? (uintptr_t)button_vtable + 8 : 0),
                child_self == child ? "true" : "false", class_ok ? "true" : "false",
                (unsigned long)pc_layout_word(child, 0x20),
                (unsigned long)(child_handler && object_base ? child_handler-object_base : 0));
            if (length > 0 && length < (int)sizeof line) write(2, line, length);
            if(index==0 && class_ok && child_self==child) {
                void *(*get_parent)(const void *)=dlsym(RTLD_DEFAULT,"_ZNK2ux6wgtsys6Widget9getParentEv");
                uintptr_t parent=child;
                unsigned depth;
                for(depth=0;get_parent && parent && depth<16;++depth) {
                    length=snprintf(line,sizeof line,"UI_MENU_BUTTON_PARENT {\"depth\":%u,"
                        "\"widget\":\"0x%08lx\",\"list_delta\":%ld,\"flags\":\"0x%08lx\"}\n",
                        depth,(unsigned long)parent,(long)(parent-list),(unsigned long)pc_layout_word(parent,0x20));
                    if(length>0 && length<(int)sizeof line)write(2,line,length);
                    parent=(uintptr_t)get_parent((const void *)parent);
                }
            }
        }
    }
}
#endif

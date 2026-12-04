#ifndef A7M3_UI_TOUCH_INSTRUMENT_H
#define A7M3_UI_TOUCH_INSTRUMENT_H

/* Included by ui-observe.c after record() and the capture declaration. */
#include "a7m3-menu-receiver-status.h"

#if UINTPTR_MAX != UINT32_MAX
#error "A7M3 touch instrumentation requires the 32-bit camera userspace ABI"
#endif

typedef char a7m3_receiver_status_v1_must_be_100_bytes[
    sizeof(a7m3_menu_receiver_status) == 100 ? 1 : -1];

#define UI_TOUCH_QUEUE_CAPACITY 8u
#define UI_TOUCH_DRAG_STEPS 8u

typedef void *(*ui_touch_get_system_fn)(void);
typedef void (*ui_touch_move_fn)(void *, unsigned char, int16_t, int16_t,
                                 const uint64_t *);
typedef void (*ui_touch_button_fn)(void *, unsigned char, unsigned char,
                                   const uint64_t *);
typedef int (*ui_touch_get_status_fn)(a7m3_menu_receiver_status *, size_t);

typedef struct ui_touch_api {
    ui_touch_get_system_fn get_system;
    ui_touch_move_fn move;
    ui_touch_button_fn press;
    ui_touch_button_fn release;
    int resolved;
} ui_touch_api;

typedef struct ui_touch_queue_state {
    pthread_mutex_t lock;
    ui_input_command items[UI_TOUCH_QUEUE_CAPACITY];
    unsigned head;
    unsigned count;
    uint32_t accepted;
    uint32_t rejected;
    uint32_t executed;
} ui_touch_queue_state;

static ui_touch_api touch_api;
static ui_touch_queue_state touch_queue = {
    .lock = PTHREAD_MUTEX_INITIALIZER
};

static int ui_touch_enqueue(const ui_input_command *command)
{
    unsigned slot;
    int accepted = 0;
    if (command == NULL || (command->kind != UI_COMMAND_TAP &&
                            command->kind != UI_COMMAND_DRAG &&
                            command->kind != UI_COMMAND_STATUS &&
                            command->kind != UI_COMMAND_POINTER_ON &&
                            command->kind != UI_COMMAND_POINTER_OFF &&
                            command->kind != UI_COMMAND_NATIVE_INSTALL &&
                            command->kind != UI_COMMAND_NATIVE_STATUS &&
                            command->kind != UI_COMMAND_NATIVE_TRACE &&
                            command->kind != UI_COMMAND_NATIVE_WARM))
        return 0;
    pthread_mutex_lock(&touch_queue.lock);
    if (touch_queue.count < UI_TOUCH_QUEUE_CAPACITY) {
        slot = (touch_queue.head + touch_queue.count) % UI_TOUCH_QUEUE_CAPACITY;
        touch_queue.items[slot] = *command;
        ++touch_queue.count;
        ++touch_queue.accepted;
        accepted = 1;
    } else {
        ++touch_queue.rejected;
    }
    pthread_mutex_unlock(&touch_queue.lock);
    return accepted;
}

static int ui_touch_dequeue(ui_input_command *command)
{
    int available = 0;
    pthread_mutex_lock(&touch_queue.lock);
    if (touch_queue.count != 0) {
        *command = touch_queue.items[touch_queue.head];
        touch_queue.head = (touch_queue.head + 1) % UI_TOUCH_QUEUE_CAPACITY;
        --touch_queue.count;
        available = 1;
    }
    pthread_mutex_unlock(&touch_queue.lock);
    return available;
}

static int ui_touch_resolve(void)
{
    if (touch_api.resolved) return touch_api.resolved > 0;
    touch_api.get_system = (ui_touch_get_system_fn)dlsym(
        RTLD_DEFAULT, "_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
    touch_api.move = (ui_touch_move_fn)dlsym(
        RTLD_DEFAULT, "_ZN2ux6wgtsys12WidgetSystem13postMouseMoveEhssNS_4core8MsecTimeE");
    touch_api.press = (ui_touch_button_fn)dlsym(
        RTLD_DEFAULT, "_ZN2ux6wgtsys12WidgetSystem14postMousePressEhhNS_4core8MsecTimeE");
    touch_api.release = (ui_touch_button_fn)dlsym(
        RTLD_DEFAULT, "_ZN2ux6wgtsys12WidgetSystem16postMouseReleaseEhhNS_4core8MsecTimeE");
    touch_api.resolved = touch_api.get_system && touch_api.move &&
                         touch_api.press && touch_api.release ? 1 : -1;
    if (touch_api.resolved < 0) record("input.touch.symbol.error", 1);
    return touch_api.resolved > 0;
}

static void ui_touch_write_action(const char *kind, const ui_input_command *command,
                                  int posted)
{
    char line[320];
    int length = snprintf(line, sizeof line,
        "UI_TOUCH_ACTION {\"schema\":1,\"kind\":\"%s\","
        "\"x1\":%u,\"y1\":%u,\"x2\":%u,\"y2\":%u,"
        "\"posted\":%s,\"posting_tid\":%ld}\n",
        kind, command->x1, command->y1, command->x2, command->y2,
        posted ? "true" : "false", syscall(224));
    if (length > 0 && length < (int)sizeof line) write(2, line, length);
}

#include "ui-menu-layout-observation.h"
#include "ui-pointer-mode-experiment.h"

#include "fnq-status-api/component/fnq_component.h"

/* Normal read-only public status API of the PC menu component. */
static void pc_observe_fnq_status(void)
{
    a7m3_fnq_component_status state;
    int (*read_status)(a7m3_fnq_component_status *, size_t) =
        dlsym(RTLD_DEFAULT, "a7m3_fnq_component_get_status");
    if (!read_status || !read_status(&state, sizeof state) ||
        state.version != A7M3_FNQ_COMPONENT_STATUS_VERSION || state.bytes != sizeof state)
        return;
    char line[512];
    int n = snprintf(line, sizeof line,
        "UI_FNQ_STATUS {\"receiver_active\":%u,\"generation\":%u,\"events\":%u,"
        "\"rejects\":%u,\"fallback\":%u,\"selected\":%u,\"commit\":%u,\"ok\":%u,"
        "\"enter_attempts\":%u,\"enter_ok\":%u,\"hidden\":%u,\"visible\":%u,"
        "\"changed\":%u,\"identity_failures\":%u,\"last_error\":%u,"
        "\"mode0\":%u,\"other\":%u,\"base_view\":\"0x%08lx\",\"ui_tid\":%d}\n",
        state.receiver.active_kind, state.receiver.generation, state.receiver.receiver_events,
        state.receiver.receiver_rejects, state.receiver.fallback_count, state.receiver.select_count,
        state.receiver.confirm_count, state.receiver.confirm_ok, state.mode.enter_attempts,
        state.mode.enter_ok, state.mode.hidden_widgets, state.mode.visible_widgets,
        state.mode.changed_mode2_to_0, state.mode.identity_failures, state.mode.last_error,
        state.mode.already_mode0, state.mode.skipped_other_mode,
        (unsigned long)state.receiver.base_view, (int)state.receiver.ui_tid);
    if (n > 0 && n < (int)sizeof line) (void)write(2, line, (size_t)n);
    if (state.receiver.ui_tid != syscall(224) || !state.receiver.base_view ||
        (state.receiver.active_kind != 5 && state.receiver.active_kind != 6)) return;
    void *(*find_widget)(void *, uint32_t) = dlsym(RTLD_DEFAULT, "_ZN8ViewBase9getWidgetEj");
    const uint32_t *ids;
    static const uint32_t fn_ids[2] = {UINT32_C(0xa50e7508),UINT32_C(0x2fac4774)};
    static const uint32_t quick_ids[2] = {UINT32_C(0x4a861e81),UINT32_C(0x4a871e81)};
    ids = state.receiver.active_kind == 5 ? fn_ids : quick_ids;
    if (!find_widget) return;
    void *(*system_get)(void) = dlsym(RTLD_DEFAULT, "_ZN2ux6wgtsys12WidgetSystem15sys_getInstanceEv");
    void *(*find_hit)(void *, float, float, uint32_t) = dlsym(RTLD_DEFAULT, "a7m3_obj_find_hit");
    void *(*parent_of)(const void *) = dlsym(RTLD_DEFAULT, "_ZNK2ux6wgtsys6Widget9getParentEv");
    int (*is_hit)(void *,const float *) = dlsym(RTLD_DEFAULT, "_ZN2ux6wgtsys6Widget5isHitERKNS_4core7Vector2E");
    float point[] = {475.0f,338.0f};
    if (state.receiver.active_kind == 6) { point[0] = 589.0f; point[1] = 100.0f; }
    void *system = system_get ? system_get() : NULL;
    void *top = system && find_hit ? find_hit(system, point[0], point[1], 0) : NULL;
    for (unsigned i = 0; i < 2; ++i) {
        void *widget = find_widget((void *)state.receiver.base_view, ids[i]);
        unsigned depth = 0;
        void *ancestor = top;
        while (ancestor && ancestor != widget && parent_of && depth < 48) {
            ancestor = parent_of(ancestor);
            ++depth;
        }
        n = snprintf(line, sizeof line, "UI_FNQ_LAYOUT {\"id\":\"0x%08x\",\"present\":%u,\"geometric_hit\":%d,"
                     "\"top_present\":%u,\"top_within_widget\":%u,\"depth\":%u}\n",
                     ids[i], widget != NULL, widget && is_hit ? is_hit(widget,point) : -1,
                     top != NULL, widget && ancestor == widget, depth);
        if (n > 0 && n < (int)sizeof line) (void)write(2, line, (size_t)n);
    }
}

static void pc_observe_mode_component(void)
{
    int (*read_status)(uint32_t *,unsigned)=dlsym(RTLD_DEFAULT,"a7m3_menu_mode_diagnostic_get");
    uint32_t values[24];unsigned i;int size,added;char line[768];
    if(!read_status || !read_status(values,24))return;
    size=snprintf(line,sizeof line,"UI_MODE_COMPONENT {\"values\":[");
    if(size<0 || size>=(int)sizeof line)return;
    for(i=0;i<24;++i) {
        added=snprintf(line+size,sizeof line-(unsigned)size,"%s%u",i?",":"",values[i]);
        if(added<0 || added>=(int)sizeof line-size)return;
        size+=added;
    }
    if(size+3>=(int)sizeof line)return;
    line[size++]=']';line[size++]='}';line[size++]='\n';write(2,line,(size_t)size);
}

#include <link.h>
static int pc_library_map_callback(struct dl_phdr_info *info,size_t bytes,void *context)
{
    char line[384];
    int n;
    (void)bytes;(void)context;
    n=snprintf(line,sizeof line,"UI_LIBRARY_MAP {\"base\":\"0x%08lx\",\"name\":\"%s\"}\n",
        (unsigned long)info->dlpi_addr,info->dlpi_name ? info->dlpi_name:"");
    if(n>0 && n<(int)sizeof line)write(2,line,(size_t)n);
    return 0;
}

static void pc_observe_library_map(void)
{
    static int observed;
    int (*iterate)(int (*)(struct dl_phdr_info *,size_t,void *),void *)=
        dlsym(RTLD_DEFAULT,"dl_iterate_phdr");
    if(observed || !iterate)return;
    observed=1;
    iterate(pc_library_map_callback,NULL);
}

static void pc_observe_touch_properties(void)
{
    int (*read_property)(int,void *)=dlsym(RTLD_DEFAULT,"_ZN13BackupManager9Bkup_ReadEiPv");
    unsigned char pref=255,feature[1024],duration[3]={255,255,255};
    int a,b,c,d,e,n;char line[320];
    if(!read_property)return;
    memset(feature,255,sizeof feature);
    a=read_property(0x01070a50,&pref);b=read_property(0x00880000,feature);
    c=read_property(0x003c0373,duration);d=read_property(0x003c0374,duration+1);
    e=read_property(0x003c0375,duration+2);
    n=snprintf(line,sizeof line,"UI_TOUCH_PROPERTIES {\"scope\":\"PC guest only\","
        "\"read_status\":[%d,%d,%d,%d,%d],\"preference\":%u,\"feature_de\":%u,"
        "\"duration\":\"%02x%02x%02x\"}\n",a,b,c,d,e,(unsigned)pref,
        (unsigned)feature[0xde],(unsigned)duration[0],(unsigned)duration[1],(unsigned)duration[2]);
    if(n>0 && n<(int)sizeof line)write(2,line,(size_t)n);
}

static void pc_observe_touch_model(void)
{
    int (*display)(void)=dlsym(RTLD_DEFAULT,
        "_ZN36CmnViewModelWrpCameraToggleOperation15getTouchDispValEv");
    int (*range)(void)=dlsym(RTLD_DEFAULT,
        "_ZN36CmnViewModelWrpCameraToggleOperation20getTouchSettingRangeEv");
    char line[160];
    int n=snprintf(line,sizeof line,"UI_TOUCH_MODEL {\"available\":%s,\"display\":%d,\"range\":%d}\n",
        display && range ? "true":"false",display ? display():-1,range ? range():-1);
    if(n>0 && n<(int)sizeof line)write(2,line,(size_t)n);
}

static void pc_observe_caution(void)
{
    unsigned (*mode)(void)=dlsym(RTLD_DEFAULT,
        "_ZN27CmnForUseMultipleViewStatus20getCautionModeStatusEv");
    unsigned char (*feedback)(void)=dlsym(RTLD_DEFAULT,
        "_ZN27CmnForUseMultipleViewStatus28getUserFeedBackCautionStatusEv");
    char line[320];
    int length=snprintf(line,sizeof line,
        "UI_CAUTION_STATE {\"available\":%s,\"mode\":%u,\"feedback\":%u,"
        "\"object_base\":\"0x%08lx\",\"views_base\":\"0x%08lx\",\"tid\":%ld}\n",
        mode && feedback ? "true":"false",mode ? mode():0,
        feedback ? (unsigned)feedback():0,(unsigned long)object_base,
        (unsigned long)views_base,syscall(224));
    if(length>0 && length<(int)sizeof line)write(2,line,(size_t)length);
}

static void ui_touch_write_status(void)
{
    a7m3_menu_receiver_status status;
    ui_touch_get_status_fn get_status;
    uintptr_t view = 0, list = 0;
    uint32_t family = 0, appstate = 0, native_queue_depth = 0;
    int16_t pointer_x = 32767, pointer_y = 32767;
    uint32_t queue_accepted, queue_rejected, queue_executed;
    int available = 0, coherent = 0;
    char line[1280];
    int length;

    memset(&status, 0, sizeof status);
    get_status = (ui_touch_get_status_fn)dlsym(
        RTLD_DEFAULT, "a7m3_menu_receiver_get_status");
    if (get_status && get_status(&status, sizeof status) &&
        (status.version == UINT32_C(1) || status.version == UINT32_C(2)) &&
        status.bytes == sizeof status) {
        available = 1;
        view = status.view;
        list = status.list;
        /* Active owner pointers are read only on the same draw/UI thread. */
        if (status.active && view >= 4096 && view <= UINT32_MAX - UINT32_C(0x134)) {
            memcpy(&appstate, (const void *)(view + 4), sizeof appstate);
            memcpy(&family, (const void *)(view + UINT32_C(0x130)), sizeof family);
            coherent = family >= 1 && family <= 4 &&
                       ((family < 3 && appstate == 1) ||
                        (family >= 3 && appstate == 5));
        }
    }
    if (available) pc_observe_menu_layout(&status);
    if (available) pc_observe_mode_component();
    pc_observe_fnq_status();
    pc_observe_library_map();
    pc_observe_touch_properties();
    pc_observe_touch_model();
    pc_observe_caution();
    if (object_base) memcpy(&native_queue_depth, (const void *)(object_base + 0x12f32c0), 4);
    if (ui_touch_resolve()) {
        void *system = touch_api.get_system();
        void (*position)(void *, unsigned char, int16_t *, int16_t *) = dlsym(
            RTLD_DEFAULT, "_ZNK2ux6wgtsys12WidgetSystem24getMousePosInFramebufferEhRsS2_");
        if (system && position) position(system, 0, &pointer_x, &pointer_y);
    }
    pthread_mutex_lock(&touch_queue.lock);
    queue_accepted = touch_queue.accepted;
    queue_rejected = touch_queue.rejected;
    queue_executed = touch_queue.executed;
    pthread_mutex_unlock(&touch_queue.lock);
    length = snprintf(line, sizeof line,
        "UI_TOUCH_STATUS {\"schema\":1,\"available\":%s,\"active\":%u,"
        "\"view\":\"0x%08lx\",\"family\":%u,\"appstate\":%u,"
        "\"list\":\"0x%08lx\",\"coherent\":%s,"
        "\"generation\":%u,\"ui_tid\":%d,\"status_thread_tid\":%ld,"
        "\"captured\":\"0x%08lx\","
        "\"counters\":{\"entry\":%u,\"exit\":%u,"
        "\"receiver_event\":%u,\"receiver_reject\":%u,"
        "\"mouse_down\":%u,\"mouse_up\":%u,"
        "\"select\":%u,\"select_ok\":%u,\"commit\":%u,"
        "\"commit_ok\":%u,\"commit_reject\":%u,"
        "\"last_tap_result\":%u},"
        "\"instrumentation\":{\"accepted\":%u,\"rejected\":%u,"
        "\"executed\":%u},\"native_queue_depth\":%u,\"pointer_x\":%d,\"pointer_y\":%d}\n",
        available ? "true" : "false", available ? status.active : 0,
        (unsigned long)view, family, appstate, (unsigned long)list,
        coherent ? "true" : "false",
        available ? status.generation : 0, available ? status.ui_tid : 0,
        syscall(224), (unsigned long)(available ? status.captured : 0),
        available ? status.entry_count : 0, available ? status.exit_count : 0,
        available ? status.receiver_event_count : 0,
        available ? status.receiver_reject_count : 0,
        available ? status.mouse_down_count : 0,
        available ? status.mouse_up_count : 0,
        available ? status.select_count : 0,
        available ? status.select_ok_count : 0,
        available ? status.commit_count : 0,
        available ? status.commit_ok_count : 0,
        available ? status.commit_reject_count : 0,
        available ? status.last_tap_result : 0,
        queue_accepted, queue_rejected, queue_executed, native_queue_depth, (int)pointer_x, (int)pointer_y);
    if (length > 0 && length < (int)sizeof line) write(2, line, length);
}

static int ui_touch_post(const ui_input_command *command)
{
    static const uint64_t zero_timestamp = UINT64_C(0);
    void *system;
    unsigned step;
    int32_t x, y;

    if (!ui_touch_resolve()) return 0;
    system = touch_api.get_system();
    if (system == NULL) {
        record("input.touch.system.error", 1);
        return 0;
    }
    touch_api.move(system, 0, (int16_t)command->x1, (int16_t)command->y1,
                   &zero_timestamp);
    touch_api.press(system, 0, 0, &zero_timestamp);
    if (command->kind == UI_COMMAND_DRAG) {
        for (step = 1; step <= UI_TOUCH_DRAG_STEPS; ++step) {
            x = ((int32_t)command->x1 * (int32_t)(UI_TOUCH_DRAG_STEPS - step) +
                 (int32_t)command->x2 * (int32_t)step) /
                (int32_t)UI_TOUCH_DRAG_STEPS;
            y = ((int32_t)command->y1 * (int32_t)(UI_TOUCH_DRAG_STEPS - step) +
                 (int32_t)command->y2 * (int32_t)step) /
                (int32_t)UI_TOUCH_DRAG_STEPS;
            touch_api.move(system, 0, (int16_t)x, (int16_t)y, &zero_timestamp);
        }
    }
    touch_api.release(system, 0, 0, &zero_timestamp);
    return 1;
}

/* Called only by observe_draw(), after the stock draw returns on its UI thread. */
static void ui_touch_drain(void)
{
    ui_input_command command;
    unsigned remaining = UI_TOUCH_QUEUE_CAPACITY;
    while (remaining-- != 0 && ui_touch_dequeue(&command)) {
        if (command.kind==UI_COMMAND_POINTER_ON || command.kind==UI_COMMAND_POINTER_OFF) {
            pc_pointer_mode_command(command.kind==UI_COMMAND_POINTER_ON);
            continue;
        }
        if (command.kind == UI_COMMAND_NATIVE_INSTALL) {
            pc_native_install();
            continue;
        }
        if (command.kind == UI_COMMAND_NATIVE_WARM) {
            pc_native_warm_stock();
            continue;
        }
        if (command.kind == UI_COMMAND_NATIVE_TRACE) {
            pc_native_trace();
            continue;
        }
        if (command.kind == UI_COMMAND_NATIVE_STATUS) {
            pc_native_status();
            continue;
        }
        if (command.kind == UI_COMMAND_STATUS) {
            pthread_mutex_lock(&touch_queue.lock);
            ++touch_queue.executed;
            pthread_mutex_unlock(&touch_queue.lock);
            ui_touch_write_status();
            continue;
        }
        if (command.kind == UI_COMMAND_TAP || command.kind == UI_COMMAND_DRAG) {
            int posted = ui_touch_post(&command);
            pthread_mutex_lock(&touch_queue.lock);
            ++touch_queue.executed;
            pthread_mutex_unlock(&touch_queue.lock);
            ui_touch_write_action(command.kind == UI_COMMAND_TAP ? "tap" : "drag",
                                  &command, posted);
            /* Publish another frame after the queued native events are consumed. */
            if (posted) headless_request_capture();
        }
    }
}

#endif

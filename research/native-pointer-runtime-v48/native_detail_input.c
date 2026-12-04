#include "native_detail_input.h"
#include <stddef.h>

extern int a7native_route_committed_v7(void);
extern int32_t a7_detail_poll_owner_tid(void);

static void copy_bytes(void *to,const void *from,unsigned n) {
    uint8_t *d=(uint8_t *)to;
    const uint8_t *s=(const uint8_t *)from;
    for (unsigned i=0;i<n;i++) d[i]=s[i];
}

/* Fixed 4.04 libObj.so offsets, additionally checked by the resident's
 * exact full-file hash and live slot preimages. */
#define MOVE_RVA UINT32_C(0x5e6fa1)
#define PRESS_RVA UINT32_C(0x5e6ee5)
#define RELEASE_RVA UINT32_C(0x5e6dd9)
#define GET_POS_RVA UINT32_C(0x5e60a9)
#define GET_SYSTEM_RVA UINT32_C(0x5dfe09)
#define PRESS_BYTES 28u
enum { ROUTE_NONE=0, ROUTE_DETAIL=1, ROUTE_BELT_PENDING=2, ROUTE_BELT_DRAG=3 };

typedef void (*original_fn)(void *, const void *);
typedef void (*get_pos_fn)(void *, uint8_t, int16_t *, int16_t *);
static struct {
    original_fn original[3];
    get_pos_fn get_pos;
    void *(*get_system)(void);
    a7_detail_pointer_fn detail;
    a7_detail_pointer_fn drag;
    a7_drag_replay_safe_fn replay_safe;
    a7_menu_return_prepress_fn menu_return_prepress;
    a7_detail_input_status status;
    uint32_t ready, enabled, active, move_seen, busy, pending_cancel;
    void *owned_system,*sample_system;
    int32_t sample_tid;
    uint8_t mouse, route, cancel_route;
    uint8_t press_record[PRESS_BYTES];
    int32_t x, y, start_x, start_y;
} bridge;

/* Native status can be read from the service thread while UI callbacks run. */
#define STAT_ADD(field) ((void)__atomic_fetch_add(&bridge.status.field,1u,__ATOMIC_RELAXED))
#define STAT_GET(field) __atomic_load_n(&bridge.status.field,__ATOMIC_ACQUIRE)
#define STAT_SET(field,value) __atomic_store_n(&bridge.status.field,(value),__ATOMIC_RELEASE)

static int32_t current_tid(void) {
#if defined(__arm__)
    extern int32_t a7_detail_gettid(void);
    return a7_detail_gettid();
#elif defined(_WIN32)
    /* Host fixtures can link with an explicit override. */
    extern int32_t a7_detail_input_test_tid(void);
    return a7_detail_input_test_tid();
#else
#error Unsupported target
#endif
}

static uint32_t u32(const uint8_t *base, unsigned offset) {
    uint32_t value;
    copy_bytes(&value, base + offset, sizeof value);
    return value;
}
static int32_t signed_coord(const uint8_t *base, unsigned offset) {
    int16_t value;
    copy_bytes(&value, base + offset, sizeof value);
    return value;
}
static int message_ok(const void *message, unsigned type, uint8_t *mouse) {
    const uint8_t *record = (const uint8_t *)message;
    if (!record || u32(record, 0x10) != type || record[0x14] != 0 ||
        (type != 0u && record[0x15] != 0)) return 0;
    *mouse = record[0x14];
    return 1;
}
static int foreign_contact(const void *message,unsigned type) {
    const uint8_t *record=(const uint8_t *)message;
    return record && u32(record,0x10)==type &&
        (record[0x14]!=bridge.mouse || (type!=0u && record[0x15]!=0u));
}
static int coords_ok(int32_t x, int32_t y) {
    return x >= 0 && x < 640 && y >= 0 && y < 480;
}
static int system_ok(void *system) {
    return bridge.ready && system && bridge.get_system &&
        bridge.get_system() == system;
}
static int read_pos(void *system, uint8_t mouse, int32_t *x, int32_t *y) {
    int16_t sx=INT16_MAX, sy=INT16_MAX;
    bridge.get_pos(system, mouse, &sx, &sy);
    *x=sx; *y=sy;
    return coords_ok(*x,*y);
}
static volatile uint32_t *button_word(void *system, uint8_t mouse) {
    return (volatile uint32_t *)((uint8_t *)system + (uint32_t)mouse*0x14u + 0x4b0u);
}
static void set_stored_pos(void *system,uint8_t mouse,int32_t x,int32_t y) {
    int16_t sx=(int16_t)x,sy=(int16_t)y;
    uint8_t *base=(uint8_t *)system+(uint32_t)mouse*0x14u;
    copy_bytes(base+0x4a8u,&sx,2);
    copy_bytes(base+0x4aau,&sy,2);
}
static void cancel_pointer(unsigned route,int32_t x,int32_t y) {
    if(route==ROUTE_DETAIL) (void)bridge.detail(4u,x,y);
    else if(route==ROUTE_BELT_PENDING||route==ROUTE_BELT_DRAG)
        (void)bridge.drag(4u,x,y);
}
static void cancel_owned(void *system) {
    if (!bridge.active || system!=bridge.owned_system) return;
    volatile uint32_t *word=button_word(system,bridge.mouse);
    uint32_t old=__atomic_fetch_and(word,~UINT32_C(1),__ATOMIC_ACQ_REL);
    if (!(old&1u)) STAT_ADD(refused_foreign);
    if (current_tid()==STAT_GET(owner_tid)) {
        bridge.busy=1;
        cancel_pointer(bridge.route,bridge.x,bridge.y);
        bridge.busy=0;
    } else {
        bridge.pending_cancel=1;
        bridge.cancel_route=bridge.route;
    }
    bridge.active=0;
    bridge.route=ROUTE_NONE;
    bridge.owned_system=NULL;
    STAT_SET(active,0);
    bridge.move_seen=0;
    bridge.sample_system=NULL;
    STAT_ADD(owned_cancel);
}
static void drain_cancel(void) {
    if (bridge.pending_cancel && current_tid()==STAT_GET(owner_tid)) {
        bridge.busy=1;
        cancel_pointer(bridge.cancel_route,bridge.x,bridge.y);
        bridge.busy=0;
        bridge.pending_cancel=0;
        bridge.cancel_route=ROUTE_NONE;
    }
}

int a7_detail_input_init(uintptr_t obj_bias, a7_detail_pointer_fn pointer) {
    if (__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE) || !obj_bias || !pointer ||
        obj_bias > UINT32_MAX - UINT32_C(0x124abf0)) return 0;
#ifdef A7_INPUT_V7_TEST
    extern void a7_input_v7_stock_move(void *,const void *);
    extern void a7_input_v7_stock_press(void *,const void *);
    extern void a7_input_v7_stock_release(void *,const void *);
    extern void a7_input_v7_get_pos(void *,uint8_t,int16_t *,int16_t *);
    extern void *a7_input_v7_get_system(void);
    bridge.original[0]=a7_input_v7_stock_move;
    bridge.original[1]=a7_input_v7_stock_press;
    bridge.original[2]=a7_input_v7_stock_release;
    bridge.get_pos=a7_input_v7_get_pos;
    bridge.get_system=a7_input_v7_get_system;
#else
    bridge.original[0]=(original_fn)(obj_bias+MOVE_RVA);
    bridge.original[1]=(original_fn)(obj_bias+PRESS_RVA);
    bridge.original[2]=(original_fn)(obj_bias+RELEASE_RVA);
    bridge.get_pos=(get_pos_fn)(obj_bias+GET_POS_RVA);
    bridge.get_system=(void *(*)(void))(obj_bias+GET_SYSTEM_RVA);
#endif
    bridge.detail=pointer;
    __atomic_store_n(&bridge.ready,1u,__ATOMIC_RELEASE);
    return 1;
}
int a7_detail_input_set_drag(a7_detail_pointer_fn drag,
                             a7_drag_replay_safe_fn replay_safe) {
    if(!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE) ||
       __atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) ||
       !drag || !replay_safe) return 0;
    bridge.drag=drag;
    bridge.replay_safe=replay_safe;
    return 1;
}
int a7_detail_input_set_menu_return(a7_menu_return_prepress_fn prepress) {
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE) ||
        __atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) ||
        !prepress || bridge.menu_return_prepress) return 0;
    bridge.menu_return_prepress=prepress;
    return 1;
}
void a7_detail_input_enable(int enabled) {
    __atomic_store_n(&bridge.enabled,enabled?1u:0u,__ATOMIC_RELEASE);
}

void a7_detail_input_move(void *system, const void *message) {
    uint8_t mouse=0;
    const uint8_t *record=(const uint8_t *)message;
    int32_t x,y;
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE)) return;
    int32_t owner=a7_detail_poll_owner_tid();
    if (!a7native_route_committed_v7() || owner<=0 || current_tid()!=owner) {
        bridge.original[0](system,message);
        STAT_ADD(stock_move);
        return;
    }
    if (bridge.busy && bridge.active) return;
    drain_cancel();
    if (bridge.active && foreign_contact(message,0u)) {
        bridge.original[0](system,message);
        STAT_ADD(stock_move);
        return;
    }
    if (!__atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) || bridge.busy ||
        !bridge.active || !system_ok(system) ||
        !message_ok(message,0,&mouse) || mouse!=bridge.mouse) {
        if (bridge.active && !bridge.busy) cancel_owned(bridge.owned_system);
        bridge.original[0](system,message);
        STAT_ADD(stock_move);
        if (system_ok(system) && message_ok(message,0,&mouse)) {
            int32_t sx,sy;
            if (read_pos(system,mouse,&sx,&sy)) {
                bridge.move_seen=1; bridge.x=sx; bridge.y=sy;
                bridge.sample_system=system;bridge.sample_tid=current_tid();
            } else {bridge.move_seen=0;bridge.sample_system=NULL;}
        }
        return;
    }
    x=signed_coord(record,0x16); y=signed_coord(record,0x18);
    if (!coords_ok(x,y) || current_tid()!=STAT_GET(owner_tid)) {
        cancel_owned(system);
        return;
    }
    /* Stock move's coordinate store without its MouseEvent delivery. */
    set_stored_pos(system,mouse,x,y);
    bridge.x=x; bridge.y=y;
    bridge.move_seen=1;bridge.sample_system=system;
    bridge.sample_tid=STAT_GET(owner_tid);
    int32_t dx=x-bridge.start_x,dy=y-bridge.start_y;
    int32_t ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
    if(bridge.route==ROUTE_BELT_PENDING && ax>=32 && ax>=2*ay)
        bridge.route=ROUTE_BELT_DRAG;
    if(bridge.route==ROUTE_DETAIL || bridge.route==ROUTE_BELT_DRAG) {
        bridge.busy=1;
        if(bridge.route==ROUTE_DETAIL) (void)bridge.detail(3u,x,y);
        else (void)bridge.drag(3u,x,y);
        bridge.busy=0;
    }
    STAT_ADD(owned_move);
}

void a7_detail_input_press(void *system, const void *message) {
    uint8_t mouse=0;
    int32_t x,y;
    volatile uint32_t *word;
    uint32_t zero=0;
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE)) return;
    int32_t owner=a7_detail_poll_owner_tid();
    if (!a7native_route_committed_v7() || owner<=0 || current_tid()!=owner) {
        bridge.original[1](system,message);
        STAT_ADD(stock_press);
        return;
    }
    if (bridge.busy && bridge.active) return;
    drain_cancel();
    if (bridge.active && foreign_contact(message,1u)) {
        bridge.original[1](system,message);
        STAT_ADD(stock_press);
        return;
    }
    if (bridge.active) cancel_owned(bridge.owned_system);
    /* The MENU close wrapper can arm one exact return token. The stock
     * layout continuation later hides the row group; only a valid native
     * press on the same UI thread may consume that token before hit testing.
     * The callback itself owns all MENU scene/model/row checks. */
    if (__atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) && !bridge.busy &&
        bridge.menu_return_prepress && system_ok(system) &&
        bridge.move_seen && bridge.sample_system==system &&
        bridge.sample_tid==current_tid() && message_ok(message,1,&mouse) &&
        read_pos(system,mouse,&x,&y) && x==bridge.x && y==bridge.y &&
        !(__atomic_load_n(button_word(system,mouse),__ATOMIC_ACQUIRE)&1u)) {
        bridge.busy=1;
        (void)bridge.menu_return_prepress(x,y);
        bridge.busy=0;
    }
    if (!__atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) || bridge.busy ||
        !system_ok(system) || !bridge.move_seen ||
        bridge.sample_system!=system || bridge.sample_tid!=current_tid() ||
        !message_ok(message,1,&mouse) || !read_pos(system,mouse,&x,&y) ||
        x!=bridge.x || y!=bridge.y ||
        (__atomic_load_n(button_word(system,mouse),__ATOMIC_ACQUIRE)&1u)) {
        bridge.original[1](system,message);
        STAT_ADD(stock_press);
        STAT_ADD(refused_stale);
        bridge.move_seen=0;
        bridge.sample_system=NULL;
        return;
    }
    bridge.busy=1;
    int claimed=bridge.detail(1u,x,y);
    unsigned route=claimed?ROUTE_DETAIL:ROUTE_NONE;
    if(!claimed && bridge.drag && bridge.replay_safe && bridge.drag(1u,x,y)) {
        claimed=1;route=ROUTE_BELT_PENDING;
    }
    bridge.busy=0;
    if (!claimed) {
        bridge.original[1](system,message);
        STAT_ADD(stock_press);
        return;
    }
    word=button_word(system,mouse);
    if (!__atomic_compare_exchange_n(word,&zero,1u,0,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)) {
        bridge.busy=1;
        cancel_pointer(route,x,y);
        bridge.busy=0;
        bridge.original[1](system,message);
        STAT_ADD(stock_press);
        STAT_ADD(refused_foreign);
        return;
    }
    bridge.active=1; bridge.owned_system=system;
    bridge.mouse=mouse; bridge.route=(uint8_t)route;
    bridge.x=x; bridge.y=y; bridge.start_x=x; bridge.start_y=y;
    if(message) copy_bytes(bridge.press_record,message,PRESS_BYTES);
    STAT_SET(active,1); STAT_SET(owner_tid,current_tid());
    STAT_ADD(owned_press);
}

void a7_detail_input_release(void *system, const void *message) {
    uint8_t mouse=0;
    int32_t x,y;
    if (!__atomic_load_n(&bridge.ready,__ATOMIC_ACQUIRE)) return;
    int32_t owner=a7_detail_poll_owner_tid();
    if (!a7native_route_committed_v7() || owner<=0 || current_tid()!=owner) {
        bridge.original[2](system,message);
        STAT_ADD(stock_release);
        return;
    }
    if (bridge.busy && bridge.active) return;
    drain_cancel();
    if (bridge.active && foreign_contact(message,2u)) {
        bridge.original[2](system,message);
        STAT_ADD(stock_release);
        return;
    }
    if (!__atomic_load_n(&bridge.enabled,__ATOMIC_ACQUIRE) ||
        !bridge.active || bridge.busy || !system_ok(system)) {
        if (bridge.active && !bridge.busy) cancel_owned(bridge.owned_system);
        bridge.original[2](system,message);
        STAT_ADD(stock_release);
        return;
    }
    if (!message_ok(message,2,&mouse) || mouse!=bridge.mouse ||
        current_tid()!=STAT_GET(owner_tid) ||
        !read_pos(system,mouse,&x,&y)) {
        cancel_owned(system);
        return;
    }
    /* Release is paired with our exclusively owned press. Sending stock
     * release alone would synthesize a Widget MouseEvent without stock down. */
    volatile uint32_t *word=button_word(system,mouse);
    uint32_t old=__atomic_fetch_and(word,~UINT32_C(1),__ATOMIC_ACQ_REL);
    unsigned route=bridge.route;
    bridge.active=0; bridge.owned_system=NULL;
    bridge.route=ROUTE_NONE;
    STAT_SET(active,0);
    if (!(old&1u)) {
        bridge.move_seen=0;bridge.sample_system=NULL;
        bridge.busy=1;
        cancel_pointer(route,x,y);
        bridge.busy=0;
        STAT_ADD(refused_foreign);
        STAT_ADD(owned_cancel);
        return;
    }
    bridge.busy=1;
    if(route==ROUTE_DETAIL) (void)bridge.detail(2u,x,y);
    else if(route==ROUTE_BELT_DRAG) (void)bridge.drag(2u,x,y);
    else if(route==ROUTE_BELT_PENDING) {
        int32_t dx=x-bridge.start_x,dy=y-bridge.start_y;
        int32_t ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
        if(ax>=32 && ax>=2*ay) {
            (void)bridge.drag(2u,x,y);
        } else if(ax<24 && ay<24 && bridge.replay_safe(x,y)) {
            (void)bridge.drag(4u,x,y);
            set_stored_pos(system,mouse,bridge.start_x,bridge.start_y);
            bridge.original[1](system,bridge.press_record);
            STAT_ADD(stock_press);
            set_stored_pos(system,mouse,x,y);
            bridge.original[2](system,message);
            STAT_ADD(stock_release);
        } else {
            (void)bridge.drag(4u,x,y);
            STAT_ADD(owned_cancel);
        }
    }
    bridge.busy=0;
    STAT_ADD(owned_release);
}

void a7_detail_input_status_copy(a7_detail_input_status *out) {
    if (!out) return;
    *out=(a7_detail_input_status){
        STAT_GET(stock_move),STAT_GET(stock_press),STAT_GET(stock_release),
        STAT_GET(owned_press),STAT_GET(owned_move),STAT_GET(owned_release),
        STAT_GET(owned_cancel),STAT_GET(refused_stale),STAT_GET(refused_foreign),
        STAT_GET(active),STAT_GET(owner_tid)
    };
}

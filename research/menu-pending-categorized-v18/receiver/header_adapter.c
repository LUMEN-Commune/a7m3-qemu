#include "header_adapter.h"

static uint32_t distance(float a, float b) { return (uint32_t)(a >= b ? a-b : b-a); }
static int valid(const a7_header_snapshot *s) {
    return s && s->view && s->list && s->root && s->parent && !s->modal &&
        s->category_count > 0 && s->category_count <= A7M3_HEADER_TABS &&
        s->category < s->category_count;
}
static void clear(a7_header_state *s) { if (s) *s=(a7_header_state){0}; }
static void release(a7_header_state *s,const a7_header_ops *o) {
    if (s && s->captured && o && o->capture_owned &&
        o->capture_owned(o->ui,s->receiver,s->touch) && o->capture)
        (void)o->capture(o->ui,s->receiver,s->touch,0);
    clear(s);
}
void a7_header_reset(a7_header_state *s) { clear(s); }
enum a7_header_result a7_header_cancel(a7_header_state *s,const a7_header_ops *o) {
    if (!s || !s->active) return A7_HEADER_PASS; release(s,o); return A7_HEADER_CANCELLED;
}
static int resolve(const a7_header_ops *o,const a7_header_snapshot *s,float x,float y,uint32_t *slot) {
    uint32_t i; uintptr_t a,b;
    if (!o||!valid(s)||!slot) return 0;
    for(i=0;i<s->category_count;i++) {
        a=s->list+A7M3_HEADER_ICON_A+i*A7M3_HEADER_STRIDE;
        b=s->list+A7M3_HEADER_ICON_B+i*A7M3_HEADER_STRIDE;
        if ((o->widget_active(o->ui,a)&&o->widget_is_hit(o->ui,a,x,y)) ||
            (o->widget_active(o->ui,b)&&o->widget_is_hit(o->ui,b,x,y))) { *slot=i; return 1; }
    }
    return 0;
}
enum a7_header_result a7_header_event_404(a7_header_state *s,const a7_header_ops *o,
    uintptr_t receiver,uint32_t kind,uint32_t touch) {
    a7_header_snapshot now,after; float x,y; uint32_t target,steps=0,i;
    struct { uint32_t category, page; } visited[A7M3_HEADER_MAX_NAV_STEPS];
    if(!s||!o||!receiver||!o->snapshot||!o->position) return A7_HEADER_PASS;
    if(kind==A7_HEADER_LEAVE) return a7_header_cancel(s,o);
    if(kind!=A7_HEADER_DOWN&&kind!=A7_HEADER_MOVE&&kind!=A7_HEADER_UP) return A7_HEADER_PASS;
    if(!o->position(o->ui,touch,&x,&y)||!o->snapshot(o->ui,&now)||!valid(&now))
        return a7_header_cancel(s,o);
    if(kind==A7_HEADER_DOWN) {
        if(s->active||!resolve(o,&now,x,y,&target)||target==now.category||!o->capture||!o->capture_owned) return A7_HEADER_PASS;
        s->before=now;s->receiver=receiver;s->touch=touch;s->target=target;s->x=x;s->y=y;s->active=1;
        if(!o->capture(o->ui,receiver,touch,1)||!o->capture_owned(o->ui,receiver,touch)){clear(s);return A7_HEADER_PASS;}
        s->captured=1;return A7_HEADER_TRACKING;
    }
    if(!s->active||s->touch!=touch||s->receiver!=receiver) return A7_HEADER_PASS;
    if(!o->capture_owned||!o->capture_owned(o->ui,receiver,touch)) { clear(s);return A7_HEADER_CANCELLED; }
    if(now.view!=s->before.view||now.list!=s->before.list||
       now.root!=s->before.root||now.parent!=s->before.parent||
       now.revision!=s->before.revision) {
        release(s,o);return A7_HEADER_CANCELLED;
    }
    if(distance(x,s->x)>A7M3_HEADER_DRAG_SLOP||distance(y,s->y)>A7M3_HEADER_DRAG_SLOP) { release(s,o);return A7_HEADER_CANCELLED; }
    if(kind==A7_HEADER_MOVE) return A7_HEADER_TRACKING;
    /* Release capture before original navigation: it may synchronously replace the view. */
    target=s->target; release(s,o);
    if(!o->navigate_once) return A7_HEADER_CANCELLED;
    while(steps<A7M3_HEADER_MAX_NAV_STEPS) {
        for(i=0;i<steps;i++)
            if(visited[i].category==now.category&&visited[i].page==now.page)
                return A7_HEADER_CANCELLED;
        visited[steps].category=now.category;visited[steps].page=now.page;steps++;
        if(!o->navigate_once(o->ui,&now,target,&after)||!valid(&after)||after.view!=now.view||after.list!=now.list||after.root!=now.root) return A7_HEADER_CANCELLED;
        if(after.category==target) return A7_HEADER_HANDLED;
        /* A wrapper may advance an intra-category page first.  Require an
         * observable category or page transition before the bounded retry. */
        if(after.category==now.category&&after.page==now.page) return A7_HEADER_CANCELLED;
        now=after;
    }
    return A7_HEADER_CANCELLED;
}

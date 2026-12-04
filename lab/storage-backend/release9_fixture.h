#ifndef A7_RELEASE9_FIXTURE_H
#define A7_RELEASE9_FIXTURE_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* Bounded ordinary-PC controller state for the observed type-5 4044/4045
 * input 9 pair. The pinned CP handlers do not synchronously reply. 4044
 * creates/activates controller state and reaches a separate downstream
 * sensor/controller boundary; 4045 observes that active selector and latches
 * the paired transition. No exposure, image, capture ID, or readiness state is
 * represented here. */
struct release9_pc_state {
    uint32_t last_token;
    unsigned active;
    unsigned paired_latch;
    unsigned downstream_pending;
};

static int release9_step(const void *request,size_t capacity,
                         struct release9_pc_state *state)
{
    const unsigned char *p=request;uint16_t eid;uint32_t token;
    if(!p || !state || capacity!=20 || p[0]!=5 || p[1] || p[3]!=0x40 || p[8]!=9)return 0;
    memcpy(&eid,p+2,2);memcpy(&token,p+4,4);
    if(eid==0x4044){
        state->last_token=token;state->active=1;state->paired_latch=0;
        state->downstream_pending=1;return 1;
    }
    if(eid==0x4045){
        state->last_token=token;
        if(state->active)state->paired_latch=1;
        else state->downstream_pending=1;
        return 1;
    }
    return 0;
}
#endif

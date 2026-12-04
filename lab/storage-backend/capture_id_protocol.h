#ifndef CAPTURE_ID_PROTOCOL_H
#define CAPTURE_ID_PROTOCOL_H
#include <stdint.h>
#include <string.h>
#define CP_TEST_PENDING 16
struct cp_test_state {
    unsigned held, head, count, initialized;
    uint32_t init_source;
    uint32_t pending[CP_TEST_PENDING];
    uint32_t saved_cursor[2];
};
struct cp_test_reply { uint32_t destination, words[6]; };

static void cp_test_reply(struct cp_test_reply *r,uint32_t destination,uint32_t command,uint32_t value) {
    memset(r,0,sizeof *r);r->destination=destination;
    r->words[0]=1;r->words[1]=command;r->words[3]=value;
}
/* Returns the immediate frontend reply count or -1 for a request outside this
 * fixture. Zero means either a deferred StartAccess or a one-way Init End.
 * Only empty-table access exclusion is simulated; no CP producer is present.
 *
 * Original frontend evidence shows 0x1003 forwarding internal D013 and then
 * freeing the AP request without building an AP reply. The initialized/source
 * fields below are PC-fixture observability only; they are not an AP status.
 */
static int cp_test_step(struct cp_test_state *s,uint32_t command,uint32_t destination,
                       uint32_t shared_cursor,struct cp_test_reply replies[2]) {
    if (!destination || destination==0x4015E) return -1;
    if (command==0x1003) {
        s->initialized=1;
        s->init_source=destination;
        return 0;
    }
    if (command==0x1000) { cp_test_reply(&replies[0],destination,command,0x50000000);return 1; }
    if (command==0x1001) {
        if (s->held) {
            if(s->count==CP_TEST_PENDING)return -1;
            s->pending[(s->head+s->count)%CP_TEST_PENDING]=destination;++s->count;return 0;
        }
        s->held=1;cp_test_reply(&replies[0],destination,command,0);return 1;
    }
    if(command==0x1002 && s->held) {
        /* CP318EC0 snapshots shared table+4 into two PRIVATE cursor fields.
         * It does not zero or overwrite the AP shared-table cursors. */
        s->saved_cursor[0]=s->saved_cursor[1]=shared_cursor;
        s->held=0;cp_test_reply(&replies[0],destination,command,0);
        if(s->count) {
            uint32_t next=s->pending[s->head];s->head=(s->head+1)%CP_TEST_PENDING;--s->count;
            s->held=1;cp_test_reply(&replies[1],next,0x1001,0);return 2;
        }
        return 1;
    }
    return -1;
}
#endif

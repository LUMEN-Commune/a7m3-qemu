#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "capture_id_protocol.h"

static void fill_replies(struct cp_test_reply r[2]) {
    memset(r,0xA5,sizeof(struct cp_test_reply)*2);
}

int main(void) {
    struct cp_test_state s={0};
    struct cp_test_state before;
    struct cp_test_reply r[2];
    struct cp_test_reply untouched[2];

    /* Invalid request sources never establish initialized state. */
    assert(cp_test_step(&s,0x1003,0,0,r)==-1);
    assert(cp_test_step(&s,0x1003,0x4015E,0,r)==-1);
    assert(!s.initialized && !s.init_source);

    /* Init End is one-way: capture its valid source without fabricating any
     * AP reply body or status word. */
    fill_replies(r);
    memcpy(untouched,r,sizeof r);
    assert(cp_test_step(&s,0x1003,0x3060CC,0,r)==0);
    assert(s.initialized==1 && s.init_source==0x3060CC);
    assert(memcmp(r,untouched,sizeof r)==0);

    /* Normal requests remain valid after Init End. */
    assert(cp_test_step(&s,0x1000,0x3060C0,0,r)==1);
    assert(r[0].destination==0x3060C0 && r[0].words[1]==0x1000);
    assert(r[0].words[3]==0x50000000 && !s.held);
    assert(cp_test_step(&s,0x1001,0x3060C2,0,r)==1 && s.held);
    assert(cp_test_step(&s,0x1001,0x3060C4,0,r)==0);
    assert(cp_test_step(&s,0x1001,0x3060C6,0,r)==0);

    /* Init End during ownership is independent of the lock and FIFO. */
    before=s;
    fill_replies(r);
    memcpy(untouched,r,sizeof r);
    assert(cp_test_step(&s,0x1003,0x3060CE,1023,r)==0);
    assert(s.initialized==1 && s.init_source==0x3060CE);
    assert(s.held==before.held && s.head==before.head && s.count==before.count);
    assert(memcmp(s.pending,before.pending,sizeof s.pending)==0);
    assert(memcmp(s.saved_cursor,before.saved_cursor,sizeof s.saved_cursor)==0);
    assert(memcmp(r,untouched,sizeof r)==0);

    /* Release order and private cursor snapshots retain the established FIFO
     * contract after the new command has been observed. */
    assert(cp_test_step(&s,0x1002,0x3060C8,1023,r)==2);
    assert(r[0].destination==0x3060C8 && r[0].words[1]==0x1002);
    assert(r[1].destination==0x3060C4 && r[1].words[1]==0x1001);
    assert(s.held && s.count==1 && s.saved_cursor[0]==1023 && s.saved_cursor[1]==1023);
    assert(cp_test_step(&s,0x1002,0x3060CA,7,r)==2 && r[1].destination==0x3060C6);
    assert(cp_test_step(&s,0x1002,0x3060CC,9,r)==1 && !s.held && s.count==0);

    /* A fresh complete map/access/release cycle also remains valid. */
    assert(cp_test_step(&s,0x1000,0x3060D0,0,r)==1);
    assert(cp_test_step(&s,0x1001,0x3060D2,0,r)==1 && s.held);
    assert(cp_test_step(&s,0x1002,0x3060D4,11,r)==1 && !s.held);
    assert(s.saved_cursor[0]==11 && s.saved_cursor[1]==11);

    /* Unsupported requests do not corrupt established state. */
    before=s;
    assert(cp_test_step(&s,0x1002,0x3060D6,13,r)==-1);
    assert(memcmp(&s,&before,sizeof s)==0);
    assert(cp_test_step(&s,0xFFFF,0x3060D6,13,r)==-1);
    assert(memcmp(&s,&before,sizeof s)==0);

    /* Existing bounded FIFO rejection still holds. */
    assert(cp_test_step(&s,0x1001,0x3060E0,0,r)==1);
    for(unsigned i=0;i<CP_TEST_PENDING;++i)
        assert(cp_test_step(&s,0x1001,0x306100+i,0,r)==0);
    before=s;
    assert(cp_test_step(&s,0x1001,0x306200,0,r)==-1);
    assert(memcmp(&s,&before,sizeof s)==0);

    puts("PASS: one-way Init End, source/initialized state, post-init requests, lock/FIFO integrity, unsupported rejection");
    return 0;
}

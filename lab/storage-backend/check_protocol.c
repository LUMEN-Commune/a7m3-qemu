#include <assert.h>
#include <stdio.h>
#include "capture_id_protocol.h"
int main(void) {
    struct cp_test_state s={0};struct cp_test_reply r[2];
    assert(cp_test_step(&s,0x1002,0x3060C0,0,r)==-1);
    assert(cp_test_step(&s,0x1000,0x3060C0,0,r)==1);
    assert(r[0].words[3]==0x50000000 && !s.held);
    assert(cp_test_step(&s,0x1001,0x3060C2,0,r)==1 && s.held);
    assert(cp_test_step(&s,0x1001,0x3060C4,0,r)==0);
    assert(cp_test_step(&s,0x1001,0x3060C6,0,r)==0);
    assert(cp_test_step(&s,0x1002,0x3060C8,1023,r)==2);
    assert(r[0].destination==0x3060C8 && r[0].words[1]==0x1002);
    assert(r[1].destination==0x3060C4 && r[1].words[1]==0x1001);
    assert(s.held && s.count==1 && s.saved_cursor[0]==1023 && s.saved_cursor[1]==1023);
    assert(cp_test_step(&s,0x1002,0x3060CA,7,r)==2 && r[1].destination==0x3060C6);
    assert(cp_test_step(&s,0x1002,0x3060CC,9,r)==1 && !s.held && s.count==0);
    assert(cp_test_step(&s,0x1002,0x3060CC,9,r)==-1);
    assert(cp_test_step(&s,0x1003,0x3060CC,9,r)==-1);
    assert(cp_test_step(&s,0xFFFF,0x3060CC,9,r)==-1);
    assert(cp_test_step(&s,0x1001,0,0,r)==-1);
    assert(cp_test_step(&s,0x1001,0x3060C0,0,r)==1);
    for(unsigned i=0;i<CP_TEST_PENDING;++i)assert(cp_test_step(&s,0x1001,0x306100+i,0,r)==0);
    assert(cp_test_step(&s,0x1001,0x306200,0,r)==-1);
    puts("PASS: exclusive grant, deferred FIFO, release order, private cursor snapshot, invalid/overflow rejection");
    return 0;
}

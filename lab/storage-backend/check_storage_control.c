#include <assert.h>
#include "storage_control_fixture.h"
int main(void){
    struct pc_storage_control state={0};
    uint32_t trace[4]={0,0x123400,0x400,0xa55aa55a};
    assert(pc_storage_control_step(&state,4,trace)==1);
    assert(state.trace_address==0x123400 && state.trace_size==0x400 && trace[3]==0xa55aa55a);
    trace[2]=63;assert(pc_storage_control_step(&state,4,trace)==0);
    assert(state.trace_size==0x400);
    unsigned char pci[8]={0,0,0,0,0,0xaa,0xbb,0xcc},before[8];memcpy(before,pci,8);
    assert(pc_storage_control_step(&state,0xfa,pci)==1 && state.controller_started==1);
    assert(!memcmp(pci,before,8));pci[4]=1;
    assert(pc_storage_control_step(&state,0xfa,pci)==1 && state.controller_started==0);
    pci[4]=2;assert(pc_storage_control_step(&state,0xfa,pci)==0);
    uint32_t reject[2]={0,0xdeadbeef};state.mounted=1;
    assert(pc_storage_control_step(&state,0xf5,reject)==1 && state.mounted==0 && reject[1]==0xdeadbeef);
    assert(pc_storage_control_step(&state,1,reject)==0); /* No mount success. */
    state.card_connected=1;
    assert(pc_storage_control_step(&state,1,reject)==0); /* Controller stopped. */
    pci[4]=0;assert(pc_storage_control_step(&state,0xfa,pci)==1);
    assert(pc_storage_control_step(&state,1,reject)==1 && state.mounted==1 && reject[1]==0xdeadbeef);
    unsigned char type[2]={0x77,0x88};assert(pc_storage_control_step(&state,5,type)==1 && type[0]==3 && type[1]==0x88);
    assert(pc_storage_control_step(&state,0xf5,reject)==1);
    assert(pc_storage_control_step(&state,5,type)==1 && type[0]==4 && type[1]==0x88);
    assert(pc_storage_control_step(&state,0xfb,reject)==0); /* Wrong-version ABI. */
    assert(pc_storage_control_step(&state,4,0)==0);
    return 0;
}

#include "fnq_kind_adapter.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    a7m3_fnq_status status;
    int view = 0, other = 0;
    memset(&status,0,sizeof status);
    status.version=A7M3_FNQ_STATUS_VERSION;status.bytes=sizeof status;
    status.initialized=1;status.ui_tid=188;status.generation=6;
    status.base_view=(uintptr_t)&view;
    /* Actual producer values observed in the native emulator, not private
     * mode-manager values copied into a permissive status mock. */
    assert(TAP_FN==5 && TAP_QUICK==6 && TAP_DIALOG==7);
    assert(FNQ_MODE_FN==1 && FNQ_MODE_QUICK==2 && FNQ_MODE_DIALOG==3);
    for (int k=FNQ_MODE_FN;k<=FNQ_MODE_DIALOG;++k) {
        enum fnq_mode_kind mode=(enum fnq_mode_kind)k;
        uint32_t core=fnq_core_kind(mode);
        assert(core==(uint32_t)k+4);
        assert(fnq_mode_from_core(core)==mode);
        status.active_kind=core;status.base_kind=core;
        status.dialog_view=mode==FNQ_MODE_DIALOG?(uintptr_t)&view:0;
        assert(fnq_generation_from_core(&status,mode,&view,188)==6);
        assert(!fnq_generation_from_core(&status,mode,&other,188));
        assert(!fnq_generation_from_core(&status,mode,&view,189));
        assert(!fnq_generation_from_core(&status,mode,&view,0));
        status.active_kind=(uint32_t)k;
        assert(!fnq_generation_from_core(&status,mode,&view,188));
        status.active_kind=core;status.generation=0;
        assert(!fnq_generation_from_core(&status,mode,&view,188));
        status.generation=6;status.initialized=0;
        assert(!fnq_generation_from_core(&status,mode,&view,188));
        status.initialized=1;status.bytes=0;
        assert(!fnq_generation_from_core(&status,mode,&view,188));
        status.bytes=sizeof status;
    }
    assert(!fnq_core_kind(FNQ_MODE_NONE));
    assert(!fnq_core_kind((enum fnq_mode_kind)99));
    for (uint32_t raw=0;raw<5;++raw)assert(fnq_mode_from_core(raw)==FNQ_MODE_NONE);
    assert(fnq_mode_from_core(8)==FNQ_MODE_NONE);
    assert(!fnq_generation_from_core(NULL,FNQ_MODE_FN,&view,188));
    status.base_kind=5;status.active_kind=6;status.dialog_view=0;
    assert(!fnq_generation_from_core(&status,FNQ_MODE_FN,&view,188));
    status.active_kind=5;status.base_kind=6;
    assert(!fnq_generation_from_core(&status,FNQ_MODE_FN,&view,188));
    status.base_kind=5;status.version=99;
    assert(!fnq_generation_from_core(&status,FNQ_MODE_FN,&view,188));
    puts("Fn core 5/6/7 to private mode 1/2/3 adapter checks passed");
    return 0;
}

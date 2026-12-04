#include <stdint.h>
#include "a7native_abi.h"
extern void *dlopen(const char *,int);
extern void *dlsym(void *,const char *);
extern int dlclose(void *);
extern const char *dlerror(void);
extern int strcmp(const char *,const char *);
extern int write(int,const void *,unsigned);
extern const char *gnu_get_libc_version(void);

void empty_init(void) {}
static int require(int condition,int code) {return condition?0:code;}
static void say(const char *message) {
    unsigned length=0;while(message[length])++length;
    (void)write(2,message,length);(void)write(2,"\n",1);
}
static uint32_t old_calls,new_calls;
static uint64_t old_target(uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e) {
    ++old_calls;
    return ((uint64_t)(a+b+c+d+e)<<32)|UINT32_C(0x12345678);
}
static uint64_t new_target(uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t e) {
    ++new_calls;
    return ((uint64_t)(a^b^c^d^e)<<32)|UINT32_C(0x87654321);
}

int main(int argc,char **argv) {
    if(argc!=3||strcmp(gnu_get_libc_version(),"2.11.2"))return 1;
    void *module=dlopen(argv[1],2);
    if(!module){say(dlerror());return 2;}
    int result=0;
    if(!strcmp(argv[2],"load_only")) {
        if(!dlsym(module,"a7m3_fnq_fn_entry") ||
           !dlsym(module,"a7m3_fnq_component_get_status"))return 40;
    } else if(!strcmp(argv[2],"runtime")||!strcmp(argv[2],"default_denial")) {
        int (*preflight)(const a7native_paths_v3 *)=(int(*)(const a7native_paths_v3 *))
            dlsym(module,"a7native_preflight_v3");
        int (*dispose)(void)=(int(*)(void))dlsym(module,"a7native_dispose_unpublished_v3");
        int (*install)(void)=(int(*)(void))dlsym(module,"a7native_install_v3");
        int (*status)(void *,uint32_t)=(int(*)(void *,uint32_t))dlsym(module,"a7native_status_v3");
        int (*wake)(unsigned)=(int(*)(unsigned))dlsym(module,"a7native_pending_wake_v8");
        int (*fntrace)(void *,uint32_t)=(int(*)(void *,uint32_t))dlsym(module,"a7native_fntrace_v10");
        a7native_status_record_v3 snapshot;
        if((result=require(preflight&&dispose&&install&&status&&wake,10)))return result;
        if(!strcmp(argv[2],"runtime")) {
            uint32_t trace[29]={0};
            if((result=require(fntrace&&fntrace(trace,sizeof trace)==0&&
                               trace[0]==10u&&trace[1]==sizeof trace,41)))return result;
            if((result=require(preflight(0)==-10,11)))return result;
            if((result=require(dispose()==0,12)))return result;
            if((result=require(status(&snapshot,sizeof snapshot)==172&&
                               snapshot.magic==A7NATIVE_MAGIC_V3&&
                               snapshot.version==A7NATIVE_VERSION_V3&&
                               snapshot.phase==A7NATIVE_DISPOSED&&snapshot.error==-10&&
                               !snapshot.pinned_self&&!snapshot.ever_published&&
                               !snapshot.enabled&&!snapshot.unknown&&
                               snapshot.text_checked_count==0&&snapshot.text_written_count==0,13)))return result;
            if((result=require(install()==-1&&wake(1)==-1,14)))return result;
        } else {
            void (*seed)(void)=(void(*)(void))dlsym(module,"a7_test_seed_ready_v7");
            if((result=require(seed!=0,15)))return result;
            seed();
            if((result=require(install()==-30&&wake(1)==-1,16)))return result;
            if((result=require(status(&snapshot,sizeof snapshot)==172&&
                               snapshot.magic==A7NATIVE_MAGIC_V3&&
                               snapshot.version==A7NATIVE_VERSION_V3&&
                               snapshot.phase==A7NATIVE_FAILED&&snapshot.error==-30&&
                               !snapshot.pinned_self&&!snapshot.ever_published&&
                               snapshot.install_attempted==1&&!snapshot.enabled&&
                               !snapshot.unknown&&snapshot.slot_written_count==0&&
                               snapshot.input_written_count==0&&
                               snapshot.text_written_count==0,17)))return result;
            if((result=require(dispose()==-1,18)))return result;
        }
    } else if(!strcmp(argv[2],"isa_callbacks")) {
        uintptr_t (*get)(unsigned)=(uintptr_t(*)(unsigned))dlsym(module,"a7_test_code_pointer_v7");
        if((result=require(get!=0,30)))return result;
        for(unsigned i=0;i<6;i++) {
            uintptr_t pointer=get(i);
            if((result=require(pointer&&!(pointer&3u),31)))return result;
            if(i<3) ((void(*)(void *,const void *))pointer)(0,0);
            else if(i<5) ((void(*)(void *))pointer)(0);
            else if((result=require(((int(*)(void *,unsigned long,int))pointer)(0,0,0)==-1,32)))
                return result;
        }
    } else if(!strcmp(argv[2],"router")) {
        void (*seed)(uintptr_t,uintptr_t)=(void(*)(uintptr_t,uintptr_t))
            dlsym(module,"a7_router_fixture_seed");
        void (*commit)(unsigned)=(void(*)(unsigned))dlsym(module,"a7_router_fixture_commit");
        uintptr_t (*entry)(void)=(uintptr_t(*)(void))dlsym(module,"a7_router_fixture_entry");
        if((result=require(seed&&commit&&entry,20)))return result;
        seed((uintptr_t)&old_target,(uintptr_t)&new_target);
        uint64_t (*call)(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t)=
            (uint64_t(*)(uint32_t,uint32_t,uint32_t,uint32_t,uint32_t))entry();
        if((result=require(call(1,2,3,4,5)==
                           (UINT64_C(15)<<32|UINT32_C(0x12345678))&&
                           old_calls==1&&new_calls==0,21)))return result;
        commit(1);
        if((result=require(call(1,2,3,4,5)==
                           (UINT64_C(1)<<32|UINT32_C(0x87654321))&&
                           old_calls==1&&new_calls==1,22)))return result;
        commit(0);
        if((result=require(call(2,3,5,7,11)==
                           (UINT64_C(28)<<32|UINT32_C(0x12345678))&&
                           old_calls==2&&new_calls==1,23)))return result;
    } else return 3;
    if(dlclose(module)!=0)return 4;
    say("PASS old-glibc pointer v8 fixture");
    return 0;
}

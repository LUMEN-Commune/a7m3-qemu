#include <stdint.h>
#include "a7native_abi.h"
extern void *mmap(void *,unsigned,int,int,int,long);
extern int mprotect(void *,unsigned,int);
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_PRIVATE 2
#define MAP_ANONYMOUS 0x20
#define MAP_FAILED ((void *)-1)
extern void *dlopen(const char *,int);
extern void *dlsym(void *,const char *);
extern int dlclose(void *);
extern const char *dlerror(void);
extern int strcmp(const char *,const char *);
extern int write(int,const void *,unsigned);
extern const char *gnu_get_libc_version(void);
#define COUNT 23u
#define PAGE 4096u

static void say(const char *s) {unsigned n=0;while(s[n])++n;(void)write(2,s,n);(void)write(2,"\n",1);}
void empty_init(void) {}
static int require(int yes,int code) {return yes?0:code;}
int main(int argc,char **argv) {
    if(argc!=3||strcmp(gnu_get_libc_version(),"2.11.2"))return 1;
    void *module=dlopen(argv[1],2);
    if(!module){say(dlerror());return 2;}
    int (*seed)(void *const *,const uint32_t *,const uint32_t *,unsigned,unsigned,unsigned)=
        (int(*)(void *const *,const uint32_t *,const uint32_t *,unsigned,unsigned,unsigned))
            dlsym(module,"a7_test_seed_publish_v7");
    int (*preflight)(const a7native_paths_v3 *)=
        (int(*)(const a7native_paths_v3 *))dlsym(module,"a7native_preflight_v3");
    int (*install)(void)=(int(*)(void))dlsym(module,"a7native_install_v3");
    int (*status)(void *,uint32_t)=(int(*)(void *,uint32_t))dlsym(module,"a7native_status_v3");
    int (*wake)(unsigned)=(int(*)(unsigned))dlsym(module,"a7native_pending_wake_v8");
    int (*deactivate)(void)=(int(*)(void))dlsym(module,"a7native_deactivate_v8");
    int (*dispose)(void)=(int(*)(void))dlsym(module,"a7native_dispose_unpublished_v3");
    unsigned (*observed)(void)=(unsigned(*)(void))dlsym(module,"a7_test_observed_v7");
    int (*pinned)(void)=(int(*)(void))dlsym(module,"a7_test_pinned_v7");
    int (*committed)(void)=(int(*)(void))dlsym(module,"a7_test_committed_v7");
    int (*routes_match)(unsigned)=(int(*)(unsigned))dlsym(module,"a7_test_routes_match_v7");
    int (*protection)(const void *)=(int(*)(const void *))dlsym(module,"a7_test_map_prot_v7");
    if(!seed||!preflight||!install||!status||!wake||!deactivate||!dispose||
       !observed||!pinned||!committed||!routes_match||!protection)return 3;
    if(preflight(0)!=-40)return 24;
    void *pages[COUNT];uint32_t before[COUNT],after[COUNT];
    for(unsigned i=0;i<COUNT;i++) {
        pages[i]=mmap(0,PAGE,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS,-1,0);
        if(pages[i]==MAP_FAILED)return 4;
        before[i]=0x1000u+8u*i;after[i]=0x2000u+8u*i;
        *(uint32_t *)pages[i]=before[i];
        if(mprotect(pages[i],PAGE,PROT_READ)!=0)return 5;
    }
    unsigned kind=0,index=7;
    if(!strcmp(argv[2],"write-fault"))kind=1;
    else if(!strcmp(argv[2],"restore-fault"))kind=2;
    else if(!strcmp(argv[2],"foreign-cas"))kind=3;
    else if(!strcmp(argv[2],"rollback-fault"))kind=4;
    else if(!strcmp(argv[2],"deactivate-fault"))kind=5;
    else if(!strcmp(argv[2],"deactivate-foreign"))kind=6;
    else if(strcmp(argv[2],"commit")&&strcmp(argv[2],"drift")&&
            strcmp(argv[2],"deactivate"))return 6;
    if(seed(pages,before,after,COUNT,kind,index)!=0)return 7;
    int rc=install();a7native_status_record_v3 snapshot={0};
    if(status(&snapshot,sizeof snapshot)!=sizeof snapshot)return 8;
    if(!pinned()||snapshot.magic!=A7NATIVE_MAGIC_V3||
       snapshot.version!=A7NATIVE_VERSION_V3||!snapshot.pinned_self||
       !snapshot.ever_published||dispose()!=-1)return 9;
    if(kind==0||kind>=5) {
        if(require(rc==0&&committed()&&routes_match(1)&&observed()==COUNT&&
                   snapshot.phase==A7NATIVE_ACTIVE&&snapshot.enabled&&
                   snapshot.slot_written_count==20&&snapshot.input_written_count==3,10))return 10;
        for(unsigned i=0;i<COUNT;i++)
            if(*(uint32_t *)pages[i]!=after[i]||protection(pages[i])!=PROT_READ)return 11;
        if(!strcmp(argv[2],"drift")) {
            if(mprotect(pages[0],PAGE,PROT_READ|PROT_WRITE)!=0)return 12;
            *(uint32_t *)pages[0]=before[0];
            if(mprotect(pages[0],PAGE,PROT_READ)!=0)return 13;
            if(status(&snapshot,sizeof snapshot)!=sizeof snapshot||
               snapshot.phase!=A7NATIVE_UNKNOWN||snapshot.error!=-25||
               !snapshot.unknown||snapshot.enabled)return 14;
            if(committed()||!routes_match(0)||!pinned()||wake(1)!=-1)return 22;
            a7native_status_record_v3 repeated={0};
            if(status(&repeated,sizeof repeated)!=sizeof repeated||
               repeated.phase!=A7NATIVE_UNKNOWN||repeated.error!=-25||
               !repeated.unknown||repeated.enabled)return 23;
        }
        if(!strcmp(argv[2],"deactivate")||kind>=5) {
            int d=deactivate();
            if(status(&snapshot,sizeof snapshot)!=sizeof snapshot||
               committed()||!routes_match(0)||!pinned()||
               !snapshot.pinned_self||!snapshot.ever_published||
               snapshot.enabled||dispose()!=-1||deactivate()!=-1||
               install()!=-1||wake(1)!=-1)return 28;
            if(kind==0) {
                if(d||snapshot.phase!=A7NATIVE_DEACTIVATED||
                   snapshot.error||snapshot.unknown||!snapshot.rollback_complete)return 29;
                for(unsigned i=0;i<COUNT;i++)
                    if(*(uint32_t *)pages[i]!=before[i]||
                       protection(pages[i])!=PROT_READ)return 30;
            } else {
                if(d!=-26||snapshot.phase!=A7NATIVE_UNKNOWN||
                   !snapshot.unknown||snapshot.error!=-26||
                   snapshot.failed_index!=index)return 31;
                if(kind==5 && *(uint32_t *)pages[index]!=after[index])return 32;
                if(kind==6 && *(uint32_t *)pages[index]!=UINT32_C(0xdeadbeef))return 33;
                for(unsigned i=index+1;i<COUNT;i++)
                    if(*(uint32_t *)pages[i]!=before[i]||
                       protection(pages[i])!=PROT_READ)return 34;
            }
        }
    } else if(kind==1) {
        if(rc!=-22||committed()||!routes_match(0)||observed()!=index||
           snapshot.phase!=A7NATIVE_FAILED||!snapshot.rollback_complete||
           snapshot.unknown||snapshot.failed_index!=index)return 15;
        for(unsigned i=0;i<COUNT;i++)
            if(*(uint32_t *)pages[i]!=before[i]||protection(pages[i])!=PROT_READ)return 16;
    } else {
        if(rc!=-23||committed()||!routes_match(0)||snapshot.phase!=A7NATIVE_UNKNOWN||
           !snapshot.unknown||snapshot.failed_index!=index)return 17;
        for(unsigned i=0;i<index;i++) {
            uint32_t expected=kind==4&&i+1==index?after[i]:before[i];
            if(*(uint32_t *)pages[i]!=expected||protection(pages[i])!=PROT_READ)return 18;
        }
        if(kind==2 && protection(pages[index])!=(PROT_READ|PROT_WRITE))return 19;
        if(kind==3 && (*(uint32_t *)pages[index]!=UINT32_C(0xdeadbeef)||
                       protection(pages[index])!=PROT_READ))return 20;
        if(kind==4 && (*(uint32_t *)pages[index]!=before[index]||
                       protection(pages[index])!=PROT_READ))return 27;
    }
    if(dlclose(module)!=0)return 21;
    void *still_loaded=dlopen(argv[1],2|4);
    if(!still_loaded)return 25;
    if(dlclose(still_loaded)!=0)return 26;
    say("PASS publisher fixture");
    return 0;
}

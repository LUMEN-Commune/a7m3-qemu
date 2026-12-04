/* Isolated A7 III 4.04 pointer-only temporary runtime. No stock text writes,
 * veneers, thread freezes, firmware writes, or persistent installation. */
#include <stdint.h>
#include <stddef.h>
#include "a7native_abi.h"
#include "alias_offsets.h"
#include "runtime_plan_v2.h"
#include "sha256.h"
#include "maps_guard.h"
#include "detail_poll_bridge.h"
#include "menu_refresh_bridge.h"
#include "owner_binding.h"

#define API __attribute__((visibility("default")))
#define NOW 2
#define GLOBAL 0x100
#define NOLOAD 4
#define READ 1
#define WRITE 2
#define LARGEFILE 0x20000
#define NOFOLLOW 0x8000
#define PAGE 4096u
#define DATA_COUNT 17u
#define INPUT_COUNT 3u
#define REFRESH_COUNT 2u
#define TOTAL_COUNT 23u
#define STOCK_NEED_COUNT (8u+TOTAL_COUNT+DATA_COUNT+INPUT_COUNT+REFRESH_COUNT+1u)

extern void *dlopen(const char *,int);
extern void *dlsym(void *,const char *);
extern int dlclose(void *);
typedef struct {const char *dli_fname;void *dli_fbase;const char *dli_sname;void *dli_saddr;} DlInfo;
extern int dladdr(const void *,DlInfo *);
extern int mprotect(void *,size_t,int);
extern int open(const char *,int,...);
extern long read(int,void *,size_t);
extern int close(int);
extern int getpid(void);
extern int *__errno_location(void);
extern int32_t a7_detail_gettid(void);
extern long a7_raw_mprotect(void *,size_t,int);
extern void __aeabi_unwind_cpp_pr0(void);
extern void __aeabi_unwind_cpp_pr1(void);

__attribute__((visibility("hidden"),optnone))
void *memcpy(void *destination,const void *source,size_t count) {
    volatile uint8_t *to=destination;const uint8_t *from=source;
    void *result=destination;
    while(count--)*to++=*from++;
    return result;
}

static const char *const stock_paths[4]={
    "/usr/lib/libObj.so","/usr/lib/viewUnified2.so",
    "/usr/lib/viewUnified4.so","/usr/lib/viewUnified6.so"
};
static const uint32_t stock_sizes[4]={19825596u,10854816u,2741200u,544964u};
static const char *const stock_sha[4]={
    "1117453a969c9dedeb9bf6b006514fd9c2644a79085590a797189df109d64d23",
    "f561a1e5fa0d10d55727dd4a10ced97c9613b698a40b489ff9317634485e5129",
    "5dba5a3e036e40b7d852af47cef917ee2a5b11bc100b901ff51207e527b32667",
    "3f2e9ce62815b1673269691d9239f11f28f9230e60ae7451ad2131b15be22dbc"
};
static const char *const stock_anchor[4]={
    "_ZN8UXEngine6wgtsysEv",
    "_Z24Check_PAS_BtnImageStringPN2ux6wgtsys6WidgetE",
    "ViewExtFlashLevelToInstance","ViewCertificationLogoToInstance"
};
static const uint32_t stock_anchor_rva[4]={0x5dfe09u,0x580995u,0x17d49fu,0x3a30fu};
#if !defined(A7_POINTER_V8_TEST) || !defined(A7_POINTER_V8_ALLOW_PUBLISH)
static const char *const libc_path="/lib/libc-2.11.2.so";
#endif
static const char *const libgcc_path="/lib/libgcc_s.so.1";
static const char *const libgcc_sha="8ab22d639f46c7ed5b3639311011af2883e74d42233a9fdba09d24ac26d77a58";
static const uint32_t libgcc_size=252937u;
static const char *const new_sha[3]={
    "e939e1d72d89784a17083ed3ea5ca6a2b3423b4abb50257802f6d1a04c5ad1b7",
    "40c4195677c1eaef2e46b9aa7997f540babbdfa7b4e128fc6482525b02f38e90",
    "3cf9c02394ef2a63d5d32c5b0f563ace933c22d413b5ceff00da23703347f3d8"
};
static const uint32_t new_sizes[3]={5884u,37140u,88568u};
static const uint32_t input_rva[3]={0x124abd8u,0x124abe0u,0x124abe8u};
static const uint32_t input_original_rva[3]={0x5e6fa1u,0x5e6ee5u,0x5e6dd9u};
static const uint32_t refresh_rva[2]={0x8d5644u,0x8d7eccu};
static const uint32_t refresh_original_rva[2]={0x58308du,0x59470du};
static const uint32_t poll_rva=0x126b9a8u;

typedef struct {
    volatile uint32_t *word;
    uint32_t before,after;
    uint8_t module,prot;
} Site;

static a7native_status_record_v3 status={
    .magic=A7NATIVE_MAGIC_V3,.version=A7NATIVE_VERSION_V3,
    .bytes=sizeof(a7native_status_record_v3),.failed_index=UINT32_MAX
};
static void *stock_handle[4],*libc_handle,*provider_handle,*menu_handle,*fnq_handle,*self_pin;
static uintptr_t stock_base[4],libc_base,libgcc_base,provider_base,menu_base,fnq_base;
static a7_poll_stock_fn stock_poll;
static Site site[TOTAL_COUNT];
#if !defined(A7_POINTER_V8_TEST) || !defined(A7_POINTER_V8_ALLOW_PUBLISH)
static A7MapNeed stock_needs[STOCK_NEED_COUNT];
#endif
static A7MapFound stock_found[STOCK_NEED_COUNT];
static uint8_t file_buffer[4096];
static unsigned unpublished_disposal_state;
static uint32_t route_active;
static uint32_t deactivation_attempted;
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
extern int a7_test_map_prot_v7(const void *address);
static unsigned test_fault_kind,test_fault_index,test_write_calls,test_observed;
static uint32_t test_foreign_word;
static void *test_pages[TOTAL_COUNT];
static int test_protection(unsigned index,int requested) {
    if(test_fault_kind==5 && test_write_calls==TOTAL_COUNT &&
       index==test_fault_index && (requested&WRITE))return -1;
    if(test_fault_kind==4 && (requested&WRITE) &&
       test_write_calls==test_fault_index &&
       (index==test_fault_index || index+1u==test_fault_index))return -1;
    if(index==test_fault_index &&
       ((test_fault_kind==1 && (requested&WRITE)) ||
        (test_fault_kind==2 && !(requested&WRITE))))
        return -1;
    return (int)a7_raw_mprotect(test_pages[index],PAGE,requested);
}
#endif

/* Only the assembler stubs call this selector. Its acquire load is the sole
 * feature commit point shared by all 23 published callback paths. */
static uintptr_t old_target[DATA_COUNT],new_target[DATA_COUNT];
__attribute__((visibility("hidden"))) uintptr_t a7_route_select_v7(unsigned index) {
    if(index>=DATA_COUNT)return 0;
    return __atomic_load_n(&route_active,__ATOMIC_ACQUIRE)?new_target[index]:old_target[index];
}
__attribute__((visibility("hidden"))) int a7native_route_committed_v7(void) {
    return __atomic_load_n(&route_active,__ATOMIC_ACQUIRE)!=0;
}

#define SLOT_DECL(n) extern void a7_slot_##n(void)
SLOT_DECL(0);SLOT_DECL(1);SLOT_DECL(2);SLOT_DECL(3);SLOT_DECL(4);
SLOT_DECL(5);SLOT_DECL(6);SLOT_DECL(7);SLOT_DECL(8);SLOT_DECL(9);
SLOT_DECL(10);SLOT_DECL(11);SLOT_DECL(12);SLOT_DECL(13);SLOT_DECL(14);
SLOT_DECL(15);SLOT_DECL(16);
static const uintptr_t route_entry[DATA_COUNT]={
    (uintptr_t)&a7_slot_0,(uintptr_t)&a7_slot_1,(uintptr_t)&a7_slot_2,
    (uintptr_t)&a7_slot_3,(uintptr_t)&a7_slot_4,(uintptr_t)&a7_slot_5,
    (uintptr_t)&a7_slot_6,(uintptr_t)&a7_slot_7,(uintptr_t)&a7_slot_8,
    (uintptr_t)&a7_slot_9,(uintptr_t)&a7_slot_10,(uintptr_t)&a7_slot_11,
    (uintptr_t)&a7_slot_12,(uintptr_t)&a7_slot_13,(uintptr_t)&a7_slot_14,
    (uintptr_t)&a7_slot_15,(uintptr_t)&a7_slot_16
};

static int hex_nibble(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
static int digest_matches(const uint8_t digest[32],const char *hex) {
    for(unsigned i=0;i<32;i++) {
        int high=hex_nibble(hex[2*i]),low=hex_nibble(hex[2*i+1]);
        if(high<0||low<0||digest[i]!=(uint8_t)((high<<4)|low))return 0;
    }
    return hex[64]==0;
}
static int same_path(const char *observed,const char *expected) {
    if(!observed||!expected)return 0;
    if(observed[0]=='/'&&observed[1]=='/')++observed;
    while(*observed&&*expected)if(*observed++!=*expected++)return 0;
    return !*observed&&!*expected;
}
static int hash_file(const char *path,uint32_t size,const char *expected) {
    Sha256 sha;uint8_t digest[32];uint32_t total=0;int good=0;
    if(!path)return 0;
    int fd=open(path,LARGEFILE|NOFOLLOW);
    if(fd<0)return 0;
    sha_init(&sha);
    for(;;) {
        long n=read(fd,file_buffer,sizeof file_buffer);
        if(n<0||n>(long)sizeof file_buffer||(uint32_t)n>size-total)goto done;
        if(!n)break;
        sha_update(&sha,file_buffer,(unsigned)n);total+=(uint32_t)n;
    }
    sha_finish(&sha,digest);
    good=total==size&&digest_matches(digest,expected);
done:
    if(close(fd)!=0)good=0;
    return good;
}
static int staged_path_ok(const char *path) {
    static const char prefix[]="/tmp/jiritsu/a7native-";
    if(!path)return 0;
    for(unsigned i=0;i<sizeof prefix-1;i++)if(path[i]!=prefix[i])return 0;
    const char *p=path+sizeof prefix-1;
    for(unsigned i=0;i<32;i++)if(hex_nibble(p[i])<0)return 0;
    p+=32;if(*p++!='-')return 0;
    for(unsigned i=0;i<8;i++)if(hex_nibble(p[i])<0)return 0;
    p+=8;if(*p++!='-')return 0;
    if(*p<'1'||*p>'3')return 0;
    ++p;return p[0]=='.'&&p[1]=='s'&&p[2]=='o'&&p[3]==0;
}
static uintptr_t symbol_bias(void *handle,const char *name,uint32_t rva) {
    uintptr_t address=(uintptr_t)dlsym(handle,name);
    if(address<=rva)return 0;
    uintptr_t base=address-rva;
    return (base&(PAGE-1u))?0:base;
}
static int disposal_unknown(void) {
    status.unknown=1;status.phase=A7NATIVE_UNKNOWN;status.error=-31;return -31;
}
static int dispose_unpublished_owned(void) {
    if(unpublished_disposal_state==1)return 0;
    if(unpublished_disposal_state==2)return disposal_unknown();
    unpublished_disposal_state=2;
    if(fnq_handle) {if(dlclose(fnq_handle)!=0)return disposal_unknown();fnq_handle=0;}
    if(menu_handle) {if(dlclose(menu_handle)!=0)return disposal_unknown();menu_handle=0;}
    if(provider_handle) {if(dlclose(provider_handle)!=0)return disposal_unknown();provider_handle=0;}
    if(libc_handle) {if(dlclose(libc_handle)!=0)return disposal_unknown();libc_handle=0;}
    for(unsigned i=4;i>0;) {
        --i;if(stock_handle[i]) {
            if(dlclose(stock_handle[i])!=0)return disposal_unknown();
            stock_handle[i]=0;
        }
    }
    unpublished_disposal_state=1;
    return 0;
}
static int fail(int error) {
    status.error=error;status.phase=status.unknown?A7NATIVE_UNKNOWN:A7NATIVE_FAILED;
    return error;
}

static int stock_modules(void) {
    if(!hash_file(libgcc_path,libgcc_size,libgcc_sha))return 0;
    for(unsigned i=0;i<4;i++) {
        if(!hash_file(stock_paths[i],stock_sizes[i],stock_sha[i]))return 0;
        status.stock_verified_mask|=1u<<i;
        stock_handle[i]=dlopen(stock_paths[i],NOW|NOLOAD);
        if(!stock_handle[i])return 0;
        stock_base[i]=symbol_bias(stock_handle[i],stock_anchor[i],stock_anchor_rva[i]);
        if(!stock_base[i]||stock_base[i]>UINT32_MAX-stock_sizes[i])return 0;
        status.stock_base[i]=(uint32_t)stock_base[i];
    }
    libc_handle=dlopen("libc.so.6",NOW|NOLOAD);
    if(!libc_handle)return 0;
    stock_poll=(a7_poll_stock_fn)dlsym(libc_handle,"poll");
    void *start_main=dlsym(libc_handle,"__libc_start_main");
    DlInfo poll_info={0},start_info={0};
    if(!stock_poll||!start_main||!dladdr((const void *)stock_poll,&poll_info)||
       !dladdr(start_main,&start_info)||!poll_info.dli_fbase||
       poll_info.dli_fbase!=start_info.dli_fbase)return 0;
    libc_base=(uintptr_t)poll_info.dli_fbase;
    DlInfo gcc0={0},gcc1={0};
    if(!dladdr((const void *)&__aeabi_unwind_cpp_pr0,&gcc0)||
       !dladdr((const void *)&__aeabi_unwind_cpp_pr1,&gcc1)||
       !gcc0.dli_fbase||gcc0.dli_fbase!=gcc1.dli_fbase||
       !same_path(gcc0.dli_fname,libgcc_path)||
       !same_path(gcc1.dli_fname,libgcc_path))return 0;
    libgcc_base=(uintptr_t)gcc0.dli_fbase;
    return libc_base&&libc_base<=UINT32_MAX&&libgcc_base&&libgcc_base<=UINT32_MAX;
}

static int stock_maps_ok(void) {
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
    for(unsigned i=0;i<TOTAL_COUNT;i++)
        if(!site[i].word||a7_test_map_prot_v7((const void *)site[i].word)!=site[i].prot)
            return 0;
    return 1;
#else
    unsigned n=0;
    for(unsigned i=0;i<4;i++)
        stock_needs[n++]=(A7MapNeed){stock_paths[i],stock_base[i],1,A7_MAP_ANCHOR};
    stock_needs[n++]=(A7MapNeed){libc_path,libc_base,1,A7_MAP_ANCHOR};
    for(unsigned i=0;i<DATA_COUNT;i++) {
        const a7_rebind_slot *s=&a7_rebind_slots[i];
        stock_needs[n++]=(A7MapNeed){stock_paths[s->module],stock_base[s->module]+s->rva,4,A7_MAP_DATA};
    }
    for(unsigned i=0;i<INPUT_COUNT;i++)
        stock_needs[n++]=(A7MapNeed){stock_paths[0],stock_base[0]+input_rva[i],8,A7_MAP_DATA};
    for(unsigned i=0;i<REFRESH_COUNT;i++)
        stock_needs[n++]=(A7MapNeed){stock_paths[1],stock_base[1]+refresh_rva[i],4,A7_MAP_DATA};
    stock_needs[n++]=(A7MapNeed){stock_paths[0],stock_base[0]+poll_rva,4,A7_MAP_DATA};
    for(unsigned i=0;i<DATA_COUNT;i++) {
        const a7_rebind_slot *s=&a7_rebind_slots[i];
        stock_needs[n++]=(A7MapNeed){stock_paths[s->old_module],
            (stock_base[s->old_module]+s->old_rva+s->old_addend)&~(uintptr_t)1u,2,A7_MAP_TEXT};
    }
    for(unsigned i=0;i<INPUT_COUNT;i++)
        stock_needs[n++]=(A7MapNeed){stock_paths[0],
            (stock_base[0]+input_original_rva[i])&~(uintptr_t)1u,2,A7_MAP_TEXT};
    for(unsigned i=0;i<REFRESH_COUNT;i++)
        stock_needs[n++]=(A7MapNeed){stock_paths[1],
            (stock_base[1]+refresh_original_rva[i])&~(uintptr_t)1u,2,A7_MAP_TEXT};
    stock_needs[n++]=(A7MapNeed){libc_path,(uintptr_t)stock_poll&~(uintptr_t)1u,2,A7_MAP_TEXT};
    stock_needs[n++]=(A7MapNeed){libgcc_path,libgcc_base,1,A7_MAP_ANCHOR};
    stock_needs[n++]=(A7MapNeed){libgcc_path,(uintptr_t)&__aeabi_unwind_cpp_pr0&~(uintptr_t)1u,2,A7_MAP_TEXT};
    stock_needs[n++]=(A7MapNeed){libgcc_path,(uintptr_t)&__aeabi_unwind_cpp_pr1&~(uintptr_t)1u,2,A7_MAP_TEXT};
    return n==STOCK_NEED_COUNT && a7_maps_validate_live(stock_needs,stock_found,n);
#endif
}

/* The alias DSO is a new private file. Its first page contains ELF symbol
 * values that must be rebased to the exact already-loaded stock modules. */
static int alias_rebase(const char *path) {
    provider_handle=dlopen(path,NOW|GLOBAL);
    if(!provider_handle)return 0;
    uintptr_t first=(uintptr_t)dlsym(provider_handle,a7_alias_defs[0].name);
    if(first<=a7_alias_defs[0].original_rva)return 0;
    provider_base=first-a7_alias_defs[0].original_rva;
    if((provider_base&(PAGE-1u))||provider_base>UINT32_MAX-PAGE)return 0;
    status.provider_base=(uint32_t)provider_base;
    A7MapNeed needs[A7_ALIAS_COUNT+1];A7MapFound found[A7_ALIAS_COUNT+1];
    needs[0]=(A7MapNeed){path,provider_base,1,A7_MAP_ANCHOR};
    for(unsigned i=0;i<A7_ALIAS_COUNT;i++)
        needs[i+1]=(A7MapNeed){path,provider_base+a7_alias_defs[i].st_value_rva,4,A7_MAP_DATA};
    if(!a7_maps_validate_live(needs,found,A7_ALIAS_COUNT+1)||found[0].prot&A7_PROT_X)return 0;
    int original_prot=found[0].prot;
    if(mprotect((void *)provider_base,PAGE,READ|WRITE)!=0)return 0;
    for(unsigned i=0;i<A7_ALIAS_COUNT;i++) {
        const a7_alias_def *a=&a7_alias_defs[i];
        volatile uint32_t *word=(volatile uint32_t *)(provider_base+a->st_value_rva);
        uintptr_t desired=stock_base[a->module]+a->original_rva;
        if(a->st_value_rva+4u>PAGE||*word!=a->original_rva||desired>UINT32_MAX) {
            if(mprotect((void *)provider_base,PAGE,original_prot)!=0)status.unknown=1;
            return 0;
        }
        *word=(uint32_t)(desired-provider_base);
    }
    if(mprotect((void *)provider_base,PAGE,original_prot)!=0) {
        status.unknown=1;return 0;
    }
    for(unsigned i=0;i<A7_ALIAS_COUNT;i++) {
        const a7_alias_def *a=&a7_alias_defs[i];
        uintptr_t desired=stock_base[a->module]+a->original_rva;
        if((uintptr_t)dlsym(provider_handle,a->name)!=desired)return 0;
        ++status.alias_verified_count;
    }
    return status.alias_verified_count==A7_ALIAS_COUNT;
}

static uintptr_t exact_symbol(void *handle,const char *name,uintptr_t base,uint32_t rva) {
    uintptr_t symbol=(uintptr_t)dlsym(handle,name);
    return symbol==base+rva?symbol:0;
}

static int new_modules(const a7native_paths_v3 *paths) {
    menu_handle=dlopen(paths->menu_path,NOW|GLOBAL);
    if(!menu_handle)return 0;
    menu_base=symbol_bias(menu_handle,"a7m3_menu_receiver_setting_entry",0x11c51u);
    if(!menu_base)return 0;
    fnq_handle=dlopen(paths->fnq_path,NOW|GLOBAL);
    if(!fnq_handle)return 0;
    fnq_base=symbol_bias(fnq_handle,"a7m3_fnq_fn_entry",0x39c1u);
    if(!fnq_base)return 0;
    A7MapNeed needs[]={
        {paths->menu_path,menu_base,1,A7_MAP_ANCHOR},
        {paths->fnq_path,fnq_base,1,A7_MAP_ANCHOR},
        {paths->menu_path,menu_base+0x11c50u,4,A7_MAP_TEXT},
        {paths->menu_path,menu_base+0x16ad4u,4,A7_MAP_TEXT},
        {paths->menu_path,menu_base+0x16c70u,4,A7_MAP_TEXT},
        {paths->fnq_path,fnq_base+0x39c0u,4,A7_MAP_TEXT},
        {paths->fnq_path,fnq_base+0x57d8u,4,A7_MAP_TEXT},
        {paths->fnq_path,fnq_base+0x26e8u,4,A7_MAP_TEXT},
        {paths->fnq_path,fnq_base+0x39a4u,4,A7_MAP_TEXT},
        {paths->fnq_path,fnq_base+0x3864u,4,A7_MAP_TEXT}
    };
    A7MapFound found[sizeof needs/sizeof needs[0]];
    if(!a7_maps_validate_live(needs,found,sizeof needs/sizeof needs[0]))return 0;
    status.menu_base=(uint32_t)menu_base;status.fnq_base=(uint32_t)fnq_base;
    a7_detail_pointer_fn detail=(a7_detail_pointer_fn)exact_symbol(fnq_handle,"a7m3_fnq_detail_pointer",fnq_base,0x57d9u);
    a7_detail_pointer_fn drag=(a7_detail_pointer_fn)exact_symbol(fnq_handle,"a7m3_fnq_drag_pointer",fnq_base,0x3d5du);
    a7_drag_replay_safe_fn replay=(a7_drag_replay_safe_fn)exact_symbol(fnq_handle,"a7m3_fnq_drag_replay_safe",fnq_base,0x3e5du);
    a7_poll_detail_tick_fn tick=(a7_poll_detail_tick_fn)exact_symbol(fnq_handle,"a7m3_fnq_detail_tick",fnq_base,0x3865u);
    a7_poll_detail_pending_fn pending=(a7_poll_detail_pending_fn)exact_symbol(fnq_handle,"a7m3_fnq_detail_has_pending",fnq_base,0x39a5u);
    int (*fn_bind_detail)(int32_t)=(int(*)(int32_t))exact_symbol(fnq_handle,"a7m3_fnq_detail_bind_ui",fnq_base,0x26e9u);
    int (*fn_get_status)(a7m3_fnq_status *,size_t)=(int(*)(a7m3_fnq_status *,size_t))exact_symbol(fnq_handle,"a7m3_fnq_get_status",fnq_base,0x3cf1u);
    int (*fn_component_status)(a7m3_fnq_component_status *,size_t)=
        (int(*)(a7m3_fnq_component_status *,size_t))exact_symbol(fnq_handle,
            "a7m3_fnq_component_get_status",fnq_base,0x3cf5u);
    int (*menu_get_status)(a7m3_menu_receiver_status *,size_t)=(int(*)(a7m3_menu_receiver_status *,size_t))exact_symbol(menu_handle,"a7m3_menu_receiver_get_status",menu_base,0x12fb1u);
    a7_menu_mode_refresh mode=(a7_menu_mode_refresh)exact_symbol(menu_handle,"a7m3_menu_mode_after_refresh",menu_base,0x16ad5u);
    a7_menu_return_prepress_fn menu_return=(a7_menu_return_prepress_fn)
        exact_symbol(menu_handle,"a7m3_menu_mode_prepress_return",menu_base,0x16c71u);
    void (*new_setting_entry)(void *)=(void(*)(void *))exact_symbol(menu_handle,"a7m3_menu_receiver_setting_entry",menu_base,0x11c51u);
    void (*new_setting_exit)(void *)=(void(*)(void *))exact_symbol(menu_handle,"a7m3_menu_mode_setting_exit",menu_base,0x16f45u);
    void (*new_fn_entry)(void *)=(void(*)(void *))exact_symbol(fnq_handle,"a7m3_fnq_fn_entry",fnq_base,0x39c1u);
    void (*new_quick_entry)(void *)=(void(*)(void *))exact_symbol(fnq_handle,"a7m3_fnq_quick_entry",fnq_base,0x3c11u);
    if(!detail||!drag||!replay||!tick||!pending||!fn_bind_detail||!fn_component_status||
       !fn_get_status||!menu_get_status||!mode||!menu_return||!new_setting_entry||
       !new_setting_exit||!new_fn_entry||!new_quick_entry)return 0;
    A7OwnerApi owner={new_setting_entry,new_setting_exit,new_fn_entry,new_quick_entry,
                      menu_get_status,fn_get_status,fn_component_status,a7_detail_gettid,
                      a7_detail_poll_bind_owner};
    if(!a7_owner_init(&owner)||
       !a7_detail_input_init(stock_base[0],detail)||
       !a7_detail_input_set_drag(drag,replay)||
       !a7_detail_input_set_menu_return(menu_return)||
       !a7_menu_refresh_init((a7_menu_stock_refresh)(stock_base[1]+refresh_original_rva[0]),
                             (a7_menu_stock_refresh)(stock_base[1]+refresh_original_rva[1]),
                             mode,a7_owner_observe_refresh)||
       !a7_detail_poll_init(stock_base[0]+0x865375u,stock_poll,
                            a7_detail_gettid,__errno_location,fn_bind_detail,pending,tick))return 0;
    a7_detail_input_enable(1);
    a7_menu_refresh_enable(1);
    a7_detail_poll_enable(1);
    a7_detail_poll_cap_timeout(0);
    return 1;
}

static int stock_preimage(unsigned index,uint32_t word) {
    const a7_rebind_slot *s=&a7_rebind_slots[index];
    uintptr_t direct=stock_base[s->old_module]+s->old_rva+s->old_addend;
    if(word==direct)return 1;
    return s->old_kind==3u && word==stock_base[s->module]+s->disk_word;
}
static int plan_sites(void) {
    for(unsigned i=0;i<DATA_COUNT;i++) {
        const a7_rebind_slot *s=&a7_rebind_slots[i];
        uintptr_t base=s->new_module?fnq_base:menu_base;
        void *handle=s->new_module?fnq_handle:menu_handle;
        uintptr_t direct=base+s->new_rva;
        uintptr_t old=stock_base[s->old_module]+s->old_rva+s->old_addend;
        uintptr_t address=stock_base[s->module]+s->rva;
        volatile uint32_t *word=(volatile uint32_t *)address;
        uint32_t current=__atomic_load_n(word,__ATOMIC_ACQUIRE);
        if(direct>UINT32_MAX||old>UINT32_MAX||route_entry[i]>UINT32_MAX||
           !(route_entry[i]&1u)||
           (uintptr_t)dlsym(handle,s->new_symbol)!=direct||
           !stock_preimage(i,current)) {
            status.failed_index=i;return 0;
        }
        old_target[i]=old;
        new_target[i]=direct;
        site[i]=(Site){word,current,
                       (uint32_t)route_entry[i],s->module,stock_found[5+i].prot};
        ++status.slot_checked_count;
    }
    /* The route selector is the feature commit gate. These three functions
     * retain their void(void*) ABI, forward new source exactly once, then
     * validate lifecycle TID/view before binding the poll bridge. */
    new_target[2]=(uintptr_t)&a7_owner_setting_entry;
    new_target[3]=(uintptr_t)&a7_owner_setting_exit;
    new_target[11]=(uintptr_t)&a7_owner_fn_entry;
    new_target[13]=(uintptr_t)&a7_owner_quick_entry;
    for(unsigned i=0;i<INPUT_COUNT;i++) {
        unsigned index=DATA_COUNT+i;
        uintptr_t address=stock_base[0]+input_rva[i];
        volatile uint32_t *word=(volatile uint32_t *)address;
        uintptr_t replacement=i==0?(uintptr_t)a7_detail_input_move:
            i==1?(uintptr_t)a7_detail_input_press:(uintptr_t)a7_detail_input_release;
        uint32_t expected=(uint32_t)(stock_base[0]+input_original_rva[i]);
        if(__atomic_load_n(word,__ATOMIC_ACQUIRE)!=expected||
           __atomic_load_n(word+1,__ATOMIC_ACQUIRE)!=0||
           replacement>UINT32_MAX) {
            status.failed_index=index;return 0;
        }
        site[index]=(Site){word,expected,(uint32_t)replacement,0,stock_found[5+index].prot};
        ++status.input_checked_count;
    }
    for(unsigned i=0;i<REFRESH_COUNT;i++) {
        unsigned index=DATA_COUNT+INPUT_COUNT+i;
        volatile uint32_t *word=(volatile uint32_t *)(stock_base[1]+refresh_rva[i]);
        uint32_t original=(uint32_t)(stock_base[1]+refresh_original_rva[i]);
        uintptr_t replacement=i==0?(uintptr_t)a7_menu_refresh_tab:
                                      (uintptr_t)a7_menu_refresh_categorized;
        if(__atomic_load_n(word,__ATOMIC_ACQUIRE)!=original||
           replacement>UINT32_MAX) {
            status.failed_index=index;return 0;
        }
        site[index]=(Site){word,original,(uint32_t)replacement,1,stock_found[5+index].prot};
        ++status.slot_checked_count;
    }
    unsigned index=TOTAL_COUNT-1;
    volatile uint32_t *poll_word=(volatile uint32_t *)(stock_base[0]+poll_rva);
    uintptr_t replacement=(uintptr_t)a7_detail_poll;
    if(__atomic_load_n(poll_word,__ATOMIC_ACQUIRE)!=(uint32_t)(uintptr_t)stock_poll||
       replacement>UINT32_MAX) {
        status.failed_index=index;return 0;
    }
    site[index]=(Site){poll_word,(uint32_t)(uintptr_t)stock_poll,
                      (uint32_t)replacement,0,stock_found[5+index].prot};
    ++status.slot_checked_count;
    return status.slot_checked_count==20u&&status.input_checked_count==3u;
}

/* An odd symbol value enters Thumb; a four-byte-aligned even value enters
 * ARM. Do not synthesize a Thumb bit for code actually emitted in ARM state. */
static int owned_code_ok(void) {
    DlInfo self={0};
    if(!dladdr((const void *)&a7native_preflight_v3,&self)||
       !self.dli_fname||!self.dli_fbase)return 0;
    uintptr_t functions[TOTAL_COUNT+4];
    for(unsigned i=0;i<TOTAL_COUNT;i++)functions[i]=site[i].after;
    functions[TOTAL_COUNT+0]=(uintptr_t)&a7_owner_setting_entry;
    functions[TOTAL_COUNT+1]=(uintptr_t)&a7_owner_setting_exit;
    functions[TOTAL_COUNT+2]=(uintptr_t)&a7_owner_fn_entry;
    functions[TOTAL_COUNT+3]=(uintptr_t)&a7_owner_quick_entry;
    A7MapNeed needs[TOTAL_COUNT+5];A7MapFound found[TOTAL_COUNT+5];
    needs[0]=(A7MapNeed){self.dli_fname,(uintptr_t)self.dli_fbase,1,A7_MAP_ANCHOR};
    for(unsigned i=0;i<TOTAL_COUNT+4;i++) {
        uintptr_t pointer=functions[i];
        if(!pointer||pointer>UINT32_MAX||(!(pointer&1u)&&(pointer&3u)))return 0;
        needs[i+1]=(A7MapNeed){self.dli_fname,pointer&~(uintptr_t)1u,
                               (pointer&1u)?2u:4u,A7_MAP_TEXT};
    }
    return a7_maps_validate_live(needs,found,TOTAL_COUNT+5);
}

API int a7native_preflight_v3(const a7native_paths_v3 *paths) {
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
    (void)paths;
    return fail(-40); /* The publisher fixture cannot preflight real stock modules. */
#endif
    if(status.preflight_attempted||status.install_attempted)return -1;
    status.preflight_attempted=1;status.phase=A7NATIVE_PREFLIGHT;
    status.process_id=(uint32_t)getpid();
    if(!paths||paths->bytes!=sizeof *paths||
       !staged_path_ok(paths->alias_path)||
       !staged_path_ok(paths->menu_path)||
       !staged_path_ok(paths->fnq_path))return fail(-10);
    int hashes=stock_modules();
    const char *new_paths[3]={paths->alias_path,paths->menu_path,paths->fnq_path};
    for(unsigned i=0;hashes&&i<3;i++) {
        hashes=hash_file(new_paths[i],new_sizes[i],new_sha[i]);
        if(hashes)status.new_verified_mask|=1u<<i;
    }
    if(!hashes||status.stock_verified_mask!=15u||status.new_verified_mask!=7u)
        return fail(-12);
    if(!stock_maps_ok())return fail(-17);
    if(!alias_rebase(paths->alias_path))return fail(-13);
    if(!new_modules(paths))return fail(-14);
    if(!plan_sites()||!owned_code_ok())return fail(-15);
    status.phase=A7NATIVE_READY;
    return 0;
}

API int a7native_dispose_unpublished_v3(void) {
    if(!status.preflight_attempted||status.install_attempted||status.ever_published||status.enabled||
       status.unknown||self_pin||status.slot_written_count||status.input_written_count||
       (status.phase!=A7NATIVE_READY&&status.phase!=A7NATIVE_FAILED&&
        status.phase!=A7NATIVE_DISPOSED))return -1;
    if(unpublished_disposal_state==1)return status.phase==A7NATIVE_DISPOSED?0:-1;
    if(unpublished_disposal_state==2)return -1;
    if(dispose_unpublished_owned()!=0)return -31;
    status.phase=A7NATIVE_DISPOSED;
    return 0;
}

#ifdef A7_POINTER_V8_ALLOW_PUBLISH
static int confirm_preimages(void) {
    for(unsigned i=0;i<TOTAL_COUNT;i++)
        if(__atomic_load_n(site[i].word,__ATOMIC_ACQUIRE)!=site[i].before) {
            status.failed_index=i;return 0;
        }
    return 1;
}
#endif
static int confirm_protections(void) {
    for(unsigned i=0;i<TOTAL_COUNT;i++)
        if(stock_found[5+i].prot!=site[i].prot)return 0;
    return 1;
}
#ifdef A7_POINTER_V8_ALLOW_PUBLISH
static int site_map_ok(unsigned index) {
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
    return a7_test_map_prot_v7((const void *)site[index].word)==site[index].prot;
#else
    Site *s=&site[index];
    const char *path=stock_paths[s->module];
    A7MapNeed needs[]={
        {path,stock_base[s->module],1,A7_MAP_ANCHOR},
        {path,(uintptr_t)s->word,4,A7_MAP_DATA}
    };
    A7MapFound found[2];
    return a7_maps_validate_live(needs,found,2)&&found[1].prot==s->prot;
#endif
}
/* 1 exact store + permission proof; 0 no write due initial mprotect failure;
 * -2 ambiguous restore/map proof; -3 foreign or ambiguous word. */
static int write_site(unsigned index,uint32_t expected,uint32_t replacement) {
    Site *s=&site[index];
#if !defined(A7_POINTER_V8_TEST)
    uintptr_t page=(uintptr_t)s->word&~(uintptr_t)(PAGE-1u);
#endif
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
    if(test_protection(index,s->prot|WRITE)!=0)return 0;
    if(replacement==s->after)++test_write_calls;
    if(index==test_fault_index&&test_fault_kind==3&&replacement==s->after)
        __atomic_store_n(s->word,test_foreign_word,__ATOMIC_SEQ_CST);
    if(index==test_fault_index&&test_fault_kind==6&&replacement==s->before)
        __atomic_store_n(s->word,test_foreign_word,__ATOMIC_SEQ_CST);
#else
    if(a7_raw_mprotect((void *)page,PAGE,s->prot|WRITE)!=0)return 0;
#endif
    uint32_t compare=expected;
    int swapped=__atomic_compare_exchange_n(s->word,&compare,replacement,0,
                                            __ATOMIC_SEQ_CST,__ATOMIC_SEQ_CST);
    uint32_t after=__atomic_load_n(s->word,__ATOMIC_SEQ_CST);
#if defined(A7_POINTER_V8_TEST) && defined(A7_POINTER_V8_ALLOW_PUBLISH)
    if(replacement==s->after && swapped && after==replacement) {
        for(unsigned j=0;j<DATA_COUNT;j++)
            if(a7_route_select_v7(j)!=old_target[j])return -2;
        if(__atomic_load_n(&route_active,__ATOMIC_ACQUIRE))return -2;
        ++test_observed;
    }
    if(test_protection(index,s->prot)!=0||!site_map_ok(index))return -2;
#else
    if(a7_raw_mprotect((void *)page,PAGE,s->prot)!=0||!site_map_ok(index))return -2;
#endif
    if(!swapped||after!=replacement)return -3;
    return 1;
}
#endif
static int all_sites(uint32_t replacement) {
    if(!stock_maps_ok()||!confirm_protections())return 0;
    for(unsigned i=0;i<TOTAL_COUNT;i++)
        if(__atomic_load_n(site[i].word,__ATOMIC_ACQUIRE)!=
           (replacement?site[i].after:site[i].before))return 0;
    return 1;
}
#ifdef A7_POINTER_V8_ALLOW_PUBLISH
static int pinned_self(void) {
    DlInfo self={0};
    if(!dladdr((const void *)&a7native_install_v3,&self)||!self.dli_fname||
       !self.dli_fbase||(uintptr_t)&a7native_install_v3<(uintptr_t)self.dli_fbase)return 0;
    self_pin=dlopen(self.dli_fname,NOW|NOLOAD);
    if(self_pin)status.pinned_self=1;
    return self_pin!=0;
}
#endif

API int a7native_install_v3(void) {
    if(status.phase!=A7NATIVE_READY||status.install_attempted)return -1;
#ifndef A7_POINTER_V8_ALLOW_PUBLISH
    /* The default artifact cannot publish callbacks. An explicitly separate
     * build is required after the live UI owner/loop probe passes. */
    int disposed=dispose_unpublished_owned();
    status.install_attempted=1;
    if(disposed)return fail(-31);
    return fail(-30);
#else
    status.install_attempted=1;
    if(!hash_file(libgcc_path,libgcc_size,libgcc_sha)||
       !stock_maps_ok()||!confirm_protections())return fail(-17);
    if(!confirm_preimages())return fail(-20);
    if(!pinned_self())return fail(-21);
    /* All ordinary target arrays and bridges are initialized before any
     * callback word is published. A release fence pairs with router acquires. */
    __atomic_thread_fence(__ATOMIC_RELEASE);
    unsigned written=0;
    for(unsigned i=0;i<TOTAL_COUNT;i++) {
        int result=write_site(i,site[i].before,site[i].after);
        if(result!=0)status.ever_published=1;
        if(result==1) {
            ++written;
            if(i>=DATA_COUNT&&i<DATA_COUNT+INPUT_COUNT)++status.input_written_count;
            else ++status.slot_written_count;
            continue;
        }
        status.failed_index=i;
        int ambiguous=result<0;
        while(written) {
            --written;
            if(write_site(written,site[written].after,site[written].before)!=1)
                ambiguous=1;
        }
        status.rollback_complete=!ambiguous&&all_sites(0);
        if(ambiguous||!status.rollback_complete) {
            status.unknown=1;status.phase=A7NATIVE_UNKNOWN;
            status.error=-23;return -23;
        }
        return fail(-22);
    }
    if(!all_sites(1)) {
        status.unknown=1;status.phase=A7NATIVE_UNKNOWN;
        status.error=-24;return -24;
    }
    /* One release store changes all 17 routed hooks and the three custom
     * bridges from stock pass-through to active behavior. */
    __atomic_store_n(&route_active,1u,__ATOMIC_RELEASE);
    status.enabled=1;status.phase=A7NATIVE_ACTIVE;status.error=0;
    return 0;
#endif
}

API int a7native_deactivate_v8(void) {
    if(status.phase!=A7NATIVE_ACTIVE||!status.enabled||
       !a7native_route_committed_v7())return -1;
    uint32_t zero=0;
    if(!__atomic_compare_exchange_n(&deactivation_attempted,&zero,1u,0,
                                    __ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return -1;
    /* The commit gate closes first. Already-running callbacks may still be
     * executing, so every DSO reference and this resident's self-pin remain. */
    __atomic_store_n(&route_active,0u,__ATOMIC_RELEASE);
    a7_detail_input_enable(0);
    a7_menu_refresh_enable(0);
    a7_detail_poll_enable(0);
    a7_detail_poll_cap_timeout(0);
    status.enabled=0;
#ifndef A7_POINTER_V8_ALLOW_PUBLISH
    status.unknown=1;status.phase=A7NATIVE_UNKNOWN;status.error=-26;
    return -26;
#else
    for(unsigned i=TOTAL_COUNT;i>0;) {
        --i;
        if(write_site(i,site[i].after,site[i].before)!=1) {
            status.failed_index=i;status.unknown=1;
            status.phase=A7NATIVE_UNKNOWN;status.error=-26;
            return -26;
        }
    }
    if(!all_sites(0)) {
        status.unknown=1;status.phase=A7NATIVE_UNKNOWN;
        status.error=-27;return -27;
    }
    status.rollback_complete=1;
    status.phase=A7NATIVE_DEACTIVATED;status.error=0;
    return 0;
#endif
}

API int a7native_pending_wake_v8(unsigned enable) {
    if(status.phase!=A7NATIVE_ACTIVE||!a7native_route_committed_v7()||
       !a7_owner_fn_tid())return -1;
    a7_detail_poll_cap_timeout(enable!=0);
    return 0;
}

API int a7native_status_v3(void *destination,uint32_t capacity) {
    if(!destination||capacity<sizeof status)return -1;
    if(status.phase==A7NATIVE_ACTIVE&&!all_sites(1)) {
        __atomic_store_n(&route_active,0u,__ATOMIC_RELEASE);
        a7_detail_input_enable(0);
        a7_menu_refresh_enable(0);
        a7_detail_poll_enable(0);
        a7_detail_poll_cap_timeout(0);
        status.enabled=0;status.unknown=1;
        status.phase=A7NATIVE_UNKNOWN;status.error=-25;
    }
    if(status.phase==A7NATIVE_DEACTIVATED&&!all_sites(0)) {
        status.unknown=1;status.phase=A7NATIVE_UNKNOWN;
        status.error=-28;
    }
    a7native_status_record_v3 snapshot=status;
    a7_detail_input_status_copy(&snapshot.input);
    memcpy(destination,&snapshot,sizeof snapshot);
    return (int)sizeof status;
}

#ifdef A7_POINTER_V8_TEST
API void a7_test_seed_ready_v7(void) {
    status=(a7native_status_record_v3){
        .magic=A7NATIVE_MAGIC_V3,.version=A7NATIVE_VERSION_V3,
        .bytes=sizeof status,.phase=A7NATIVE_READY,.preflight_attempted=1,
        .failed_index=UINT32_MAX
    };
    unpublished_disposal_state=0;
}
API uintptr_t a7_test_code_pointer_v7(unsigned index) {
    static const uintptr_t functions[]={
        (uintptr_t)a7_detail_input_move,(uintptr_t)a7_detail_input_press,
        (uintptr_t)a7_detail_input_release,(uintptr_t)a7_menu_refresh_tab,
        (uintptr_t)a7_menu_refresh_categorized,(uintptr_t)a7_detail_poll
    };
    return index<sizeof functions/sizeof functions[0]?functions[index]:0;
}
#ifdef A7_POINTER_V8_ALLOW_PUBLISH
API int a7_test_seed_publish_v7(void *const *pages,const uint32_t *before,
                                const uint32_t *after,unsigned count,
                                unsigned fault_kind,unsigned fault_index) {
    if(count!=TOTAL_COUNT||status.preflight_attempted||status.install_attempted)return -1;
    status=(a7native_status_record_v3){.magic=A7NATIVE_MAGIC_V3,
        .version=A7NATIVE_VERSION_V3,.bytes=sizeof status,
        .phase=A7NATIVE_READY,.preflight_attempted=1,
        .slot_checked_count=20,.input_checked_count=3,.failed_index=UINT32_MAX};
    route_active=0;test_fault_kind=fault_kind;test_fault_index=fault_index;
    test_write_calls=0;test_observed=0;test_foreign_word=UINT32_C(0xdeadbeef);
    for(unsigned i=0;i<TOTAL_COUNT;i++) {
        if(!pages[i]||((uintptr_t)pages[i]&(PAGE-1u))||
           a7_test_map_prot_v7(pages[i])!=READ)return -2;
        test_pages[i]=pages[i];
        site[i]=(Site){(volatile uint32_t *)pages[i],before[i],after[i],0,READ};
        stock_found[5+i].prot=READ;
        if(i<DATA_COUNT){old_target[i]=before[i];new_target[i]=after[i];}
    }
    return 0;
}
API unsigned a7_test_observed_v7(void) {return test_observed;}
API int a7_test_pinned_v7(void) {return self_pin!=0;}
API int a7_test_committed_v7(void) {return a7native_route_committed_v7();}
API int a7_test_routes_match_v7(unsigned active) {
    for(unsigned i=0;i<DATA_COUNT;i++)
        if(a7_route_select_v7(i)!=(active?new_target[i]:old_target[i]))return 0;
    return 1;
}
#endif
#endif

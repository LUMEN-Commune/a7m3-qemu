#include "loader.h"

typedef struct { const char *filename; void *base; const char *symbol; void *address; } DlInfo;
extern void *dlopen(const char *, int);
extern void *dlsym(void *, const char *);
extern int dladdr(const void *, DlInfo *);
extern char *dlerror(void);
extern int dlclose(void *);
typedef int (*Preflight)(const a7native_paths_v3 *);
typedef int (*Operation)(void);
typedef int (*Status)(void *, uint32_t);
enum { NOW=2, NOLOAD=4 };

static const char report_path[]="/tmp/jiritsu/a7runtime-v1.bin";
static const char component_prefix[]="/tmp/jiritsu/a7native-";
static const char intent_prefix[]="/tmp/jiritsu/a7runtime-";
__attribute__((used,section(".a7runtimeconfig"),aligned(8)))
static volatile Config config={.marker={'A','7','R','U','N','T','I','M','E','L','O','A','D','0','0','1'}};

static Record report;
static int report_fd=-1,dir_fd=-1,report_broken;
static int staged_fds[COMPONENT_COUNT]={-1,-1,-1,-1};
static FileId staged_files[COMPONENT_COUNT];
static char artifact_paths[COMPONENT_COUNT][96],intent_path[96],guard_path[96];

static unsigned length(const char *text) {
    unsigned n=0;
    while(text[n])++n;
    return n;
}

static int nonzero(const unsigned char *bytes,unsigned size) {
    unsigned have=0;
    for(unsigned i=0;i<size;i++)have|=bytes[i];
    return have!=0;
}

static char hex(unsigned x) {return (char)(x<10?'0'+x:'a'+x-10);}

static unsigned copy_nonce(char *path,const char *prefix) {
    unsigned at=length(prefix);
    memcpy(path,prefix,at);
    for(unsigned i=0;i<16;i++) {
        path[at++]=hex(report.install_nonce[i]>>4);
        path[at++]=hex(report.install_nonce[i]&15);
    }
    return at;
}

static void paths(void) {
    unsigned at;
    for(unsigned i=0;i<COMPONENT_COUNT;i++) {
        char *path=artifact_paths[i];
        at=copy_nonce(path,component_prefix);
        path[at++]='-';
        for(int shift=28;shift>=0;shift-=4)path[at++]=hex((report.pid>>shift)&15);
        path[at++]='-';
        path[at++]=(char)('0'+i);
        memcpy(path+at,".so",4);
    }
    at=copy_nonce(intent_path,intent_prefix);
    memcpy(intent_path+at,".intent",8);
    at=copy_nonce(guard_path,intent_prefix);
    memcpy(guard_path+at,".deactivate",12);
}

static int emit(unsigned phase,unsigned edge,unsigned item,const char *path,Outcome result,const char *message) {
    if(report_broken)return 0;
    ++report.sequence;
    report.phase=phase;report.edge=edge;report.item=item;
    report.result=result.result;report.syscall_number=result.syscall_number;report.syscall_result=result.syscall_result;
    memset(report.path,0,sizeof report.path);
    memset(report.loader_error,0,sizeof report.loader_error);
    if(path)memcpy(report.path,path,length(path));
    if(message)for(unsigned i=0;i<sizeof report.loader_error-1&&message[i];i++)report.loader_error[i]=message[i];
    report.crc32=crc32(&report,offsetof(Record,crc32));
    if(!write_all(report_fd,&report,sizeof report)&&!sync_fd(report_fd))return 1;
    report_broken=1;
    return 0;
}

static int begin(unsigned phase,unsigned item,const char *path) {
    return emit(phase,BEGIN,item,path,operation(0),0);
}

static int end(unsigned phase,unsigned item,const char *path,Outcome result,const char *message) {
    return emit(phase,END,item,path,result,message)?result.result:E_REPORT;
}

static int unknown(void) {
    report.flags|=F_UNKNOWN|F_RETAIN;
    return E_UNKNOWN;
}

static int followup(void) {return report.mode==STATUS_MODE||report.mode==DEACTIVATE_MODE;}

static Outcome validate_config(void) {
    static const unsigned char marker[16]={'A','7','R','U','N','T','I','M','E','L','O','A','D','0','0','1'};
    char boot[40];
    for(unsigned i=0;i<sizeof boot;i++)boot[i]=config.expected_boot_id[i];
    if(!match_bytes((const void *)config.marker,marker,sizeof marker)||
       !nonzero(report.install_nonce,16)||report.mode<PREFLIGHT_MODE||report.mode>DEACTIVATE_MODE)
        return operation(E_CONFIG);
    if(report.mode==INSTALL_MODE&&!A7_LOADER_ALLOWS_PUBLICATION)return operation(E_POLICY);
    int same_nonce=match_bytes(report.request_nonce,report.install_nonce,16);
    if(followup()) {
        if(same_nonce||config.expected_pid!=report.pid||config.expected_start_ticks!=report.start_ticks||
           !match_bytes(boot,report.boot_id,sizeof boot))return operation(E_IDENTITY);
    } else if(!same_nonce||config.expected_pid||config.expected_start_ticks||nonzero((const unsigned char *)boot,40)) {
        return operation(E_CONFIG);
    }
    return operation(0);
}

static Outcome intent(int guard) {
    Intent expected={.magic=guard?DEACTIVATION_MAGIC:INTENT_MAGIC,.version=1,.bytes=sizeof expected,
                     .pid=report.pid,.start_ticks=report.start_ticks};
    memcpy(expected.install_nonce,report.install_nonce,16);
    memcpy(expected.request_nonce,guard?report.request_nonce:report.install_nonce,16);
    memcpy(expected.boot_id,report.boot_id,40);
    memcpy(expected.component_set_sha,component_set_sha,32);
    expected.crc32=crc32(&expected,offsetof(Intent,crc32));
    if(guard||!followup())return create_artifact(dir_fd,guard?guard_path:intent_path,&expected,sizeof expected);
    return exact_artifact(dir_fd,intent_path,&expected,sizeof expected);
}

static int map_check(unsigned phase,unsigned i,int present) {
    const char *path=artifact_paths[i];
    if(!begin(phase,i,path))return E_REPORT;
    Outcome result=mapping_matches(path,&staged_files[i],present,i!=ALIAS);
    return end(phase,i,path,result,0);
}

static void *lookup(void *handle,unsigned symbol,const char *name,int *rc) {
    const char *path=artifact_paths[RESIDENT];
    if(!begin(SYMBOL,symbol,path)){*rc=E_REPORT;return 0;}
    (void)dlerror();
    void *entry=dlsym(handle,name);
    const char *message=dlerror();
    DlInfo found={0};
    int valid=entry&&!message&&dladdr(entry,&found)&&found.filename&&same_string(found.filename,path);
    *rc=end(SYMBOL,symbol,path,operation(valid?0:E_LOADER),message);
    return *rc?0:entry;
}

static int snapshot_valid(const a7native_status_record_v3 *value,int got,unsigned wanted,int cause) {
    if(got!=(int)sizeof *value||value->magic!=A7NATIVE_MAGIC_V3||value->version!=A7NATIVE_VERSION_V3||
       value->bytes!=sizeof *value||value->process_id!=report.pid||value->preflight_attempted!=1||
       value->unknown||value->held_threads||value->text_checked_count||value->text_written_count||
       value->error!=cause)return 0;
    unsigned phase=value->phase;
    if(wanted==READY_SNAPSHOT||wanted==DISPOSED_SNAPSHOT) {
        unsigned expected=wanted==DISPOSED_SNAPSHOT?A7NATIVE_DISPOSED:cause?A7NATIVE_FAILED:A7NATIVE_READY;
        if(phase!=expected||value->install_attempted||value->enabled||value->pinned_self||
           value->ever_published||value->slot_written_count||value->input_written_count)return 0;
        if(cause)return 1;
    } else {
        if(wanted==DEACTIVATED_SNAPSHOT&&phase!=A7NATIVE_DEACTIVATED)return 0;
        if(wanted==LIVE_SNAPSHOT&&phase!=A7NATIVE_ACTIVE&&phase!=A7NATIVE_DEACTIVATED)return 0;
        int active=phase==A7NATIVE_ACTIVE;
        if(value->install_attempted!=1||value->enabled!=(unsigned)active||value->pinned_self!=1||
           value->ever_published!=1||value->slot_written_count!=20||value->input_written_count!=3||
           value->rollback_complete!=(unsigned)!active)return 0;
    }
    return value->stock_verified_mask==15&&value->new_verified_mask==7&&
           value->alias_verified_count==50&&value->slot_checked_count==20&&value->input_checked_count==3;
}

static int snapshot(Status call,unsigned wanted,int cause) {
    const char *path=artifact_paths[RESIDENT];
    if(!begin(SNAPSHOT,wanted,path))return E_REPORT;
    a7native_status_record_v3 value={0};
    int got=call(&value,sizeof value);
    int geometry=got==(int)sizeof value&&value.magic==A7NATIVE_MAGIC_V3&&
                 value.version==A7NATIVE_VERSION_V3&&value.bytes==sizeof value;
    if(geometry)report.native=value;
    int valid=snapshot_valid(&value,got,wanted,cause);
    if(valid) {
        report.flags|=F_SNAPSHOT;
        if(value.pinned_self)report.flags|=F_PIN;
        if(value.ever_published)report.flags|=F_RETAIN;
        if(value.phase==A7NATIVE_DISPOSED)report.flags|=F_DISPOSED;
    } else {
        report.flags|=F_UNKNOWN|F_RETAIN;
    }
    return end(SNAPSHOT,wanted,path,operation(valid?got:E_STATUS),0);
}

static int close_reference(void *handle,int remains) {
    const char *path=artifact_paths[RESIDENT];
    if(!begin(CLOSE_REFERENCE,RESIDENT,path))return E_REPORT;
    int rc=dlclose(handle);
    if(!rc)report.flags|=F_CLOSED;
    rc=end(CLOSE_REFERENCE,RESIDENT,path,operation(rc?E_LOADER:0),0);
    if(rc)return rc;
    for(unsigned i=0;i<COMPONENT_COUNT;i++) {
        rc=map_check(POST_MAP,i,remains);
        if(rc)return rc;
    }
    report.flags|=F_SAFE;
    return 0;
}

static int run_preflight(void *handle,Status status) {
    int rc;
    const char *path=artifact_paths[RESIDENT];
    Preflight preflight=(Preflight)lookup(handle,PREFLIGHT_SYMBOL,"a7native_preflight_v3",&rc);
    if(!preflight)return unknown();
    Operation dispose=0,install=0;
    if(report.mode==PREFLIGHT_MODE) {
        dispose=(Operation)lookup(handle,DISPOSE_SYMBOL,"a7native_dispose_unpublished_v3",&rc);
        if(!dispose)return unknown();
    } else {
        install=(Operation)lookup(handle,INSTALL_SYMBOL,"a7native_install_v3",&rc);
        if(!install)return unknown();
    }
    if(!begin(PREFLIGHT,NO_ITEM,path))return E_REPORT;
    a7native_paths_v3 arguments={sizeof arguments,artifact_paths[ALIAS],artifact_paths[MENU],artifact_paths[FNQ]};
    int result=preflight(&arguments);
    if(end(PREFLIGHT,NO_ITEM,path,operation(result),0)==E_REPORT)return E_REPORT;
    if(snapshot(status,READY_SNAPSHOT,result)!=(int)sizeof report.native)return unknown();
    if(install) {
        if(result)return unknown();
        for(unsigned i=0;i<COMPONENT_COUNT;i++)if(map_check(PRE_MAP,i,1))return unknown();
        if(!begin(INSTALL,NO_ITEM,path))return E_REPORT;
        report.flags|=F_RETAIN;
        rc=install();
        if(end(INSTALL,NO_ITEM,path,operation(rc),0))return unknown();
        if(snapshot(status,LIVE_SNAPSHOT,0)!=(int)sizeof report.native||report.native.phase!=A7NATIVE_ACTIVE)return unknown();
        rc=close_reference(handle,1);
        return rc?unknown():0;
    }
    if(!begin(DISPOSE,NO_ITEM,path))return E_REPORT;
    rc=dispose();
    if(end(DISPOSE,NO_ITEM,path,operation(rc),0))return unknown();
    if(snapshot(status,DISPOSED_SNAPSHOT,result)!=(int)sizeof report.native)return unknown();
    for(unsigned i=0;i<COMPONENT_COUNT;i++)if(map_check(PRE_MAP,i,i==RESIDENT))return unknown();
    rc=close_reference(handle,0);
    return rc?unknown():result;
}

static int run_followup(void *handle,Status status) {
    int rc;
    const char *path=artifact_paths[RESIDENT];
    if(snapshot(status,LIVE_SNAPSHOT,0)!=(int)sizeof report.native)return unknown();
    if(report.mode==DEACTIVATE_MODE) {
        if(report.native.phase!=A7NATIVE_ACTIVE)return unknown();
        Operation deactivate=(Operation)lookup(handle,DEACTIVATE_SYMBOL,"a7native_deactivate_v8",&rc);
        if(!deactivate)return unknown();
        if(!begin(DEACTIVATE_GUARD,NO_ITEM,guard_path))return E_REPORT;
        Outcome claim=intent(1);
        if(!claim.result)report.flags|=F_GUARD;
        if(end(DEACTIVATE_GUARD,NO_ITEM,guard_path,claim,0))return unknown();
        if(!begin(DEACTIVATE,NO_ITEM,path))return E_REPORT;
        rc=deactivate();
        if(end(DEACTIVATE,NO_ITEM,path,operation(rc),0))return unknown();
        if(snapshot(status,DEACTIVATED_SNAPSHOT,0)!=(int)sizeof report.native)return unknown();
    }
    rc=close_reference(handle,1);
    return rc?unknown():0;
}

static int run_resident(void) {
    const char *path=artifact_paths[RESIDENT];
    int control=followup();
    if(!begin(OPEN_RESIDENT,RESIDENT,path))return E_REPORT;
    (void)dlerror();
    void *handle=dlopen(path,NOW|(control?NOLOAD:0));
    const char *message=dlerror();
    if(handle)report.flags|=F_HANDLE;
    if(handle&&control)report.flags|=F_NOLOAD;
    int rc=end(OPEN_RESIDENT,RESIDENT,path,operation(handle&&!message?0:E_LOADER),message);
    if(rc)return handle||control?unknown():rc;
    if(!control&&map_check(PRE_MAP,RESIDENT,1))return unknown();
    Status status=(Status)lookup(handle,STATUS_SYMBOL,"a7native_status_v3",&rc);
    if(!status)return unknown();
    return control?run_followup(handle,status):run_preflight(handle,status);
}

static int run(void) {
    if(!begin(DIRECTORY,NO_ITEM,report_path))return E_REPORT;
    int synced=sync_fd(dir_fd);
    if(!synced)report.flags|=F_DIRECTORY;
    int rc=end(DIRECTORY,NO_ITEM,report_path,synced?sys_error(NR_FSYNC,synced):operation(0),0);
    if(rc)return rc;
    if(!begin(IDENTITY,NO_ITEM,0))return E_REPORT;
    rc=end(IDENTITY,NO_ITEM,0,process_identity(&report),0);
    if(rc)return rc;
    if(!begin(CONFIG,NO_ITEM,0))return E_REPORT;
    rc=end(CONFIG,NO_ITEM,0,validate_config(),0);
    if(rc)return rc;
    paths();
    if(!begin(INTENT,NO_ITEM,intent_path))return E_REPORT;
    Outcome claim=intent(0);
    if(!claim.result)report.flags|=F_INTENT;
    rc=end(INTENT,NO_ITEM,intent_path,claim,0);
    if(rc)return rc;
    for(unsigned i=0;i<COMPONENT_COUNT;i++) {
        const char *path=artifact_paths[i];
        const Embedded *current=&components[i];
        if(!followup()) {
            if(!begin(STAGE,i,path))return E_REPORT;
            rc=end(STAGE,i,path,create_artifact(dir_fd,path,current->data,current->size),0);
            if(rc)return rc;
        }
        if(!begin(VERIFY,i,path))return E_REPORT;
        Outcome readback=verify_artifact(dir_fd,path,current->size,current->sha,&staged_files[i],&staged_fds[i]);
        rc=end(VERIFY,i,path,readback,0);
        if(rc)return followup()?unknown():rc;
    }
    if(followup())for(unsigned i=0;i<COMPONENT_COUNT;i++)if(map_check(PRE_MAP,i,1))return unknown();
    return run_resident();
}

__attribute__((constructor)) static void load_runtime(void) {
    report=(Record){.magic=REPORT_MAGIC,.version=1,.bytes=sizeof report,
                    .mode=config.mode,.pid=(uint32_t)raw(NR_PID,0,0,0)};
    for(unsigned i=0;i<16;i++) {
        report.request_nonce[i]=config.request_nonce[i];
        report.install_nonce[i]=config.install_nonce[i];
    }
    if(!nonzero(report.request_nonce,16)||report.pid<=1)return;
    dir_fd=(int)raw(NR_OPEN,(long)directory,DIRECTORY_FLAGS,0);
    if(dir_fd<0)return;
    report_fd=(int)open_private(dir_fd,report_path,CREATE_FLAGS);
    if(report_fd>=0) {
        int rc=run();
        if(rc&&!(report.flags&F_SAFE))report.flags|=F_UNKNOWN|F_RETAIN;
        for(unsigned i=0;i<COMPONENT_COUNT;i++)if(staged_fds[i]>=0)(void)raw(NR_CLOSE,staged_fds[i],0,0);
        (void)emit(FINAL,TERMINAL,NO_ITEM,0,operation(rc),0);
        (void)raw(NR_CLOSE,report_fd,0,0);
    }
    (void)raw(NR_CLOSE,dir_fd,0,0);
}

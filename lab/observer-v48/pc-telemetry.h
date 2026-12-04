/* PC only: copy the candidate's diagnostic counters; do not run native status. */
#include "telemetry_v9.h"
#ifdef A7_PC_FNTRACE_V10
#include "fntrace_v10.h"
#endif
static void pc_native_trace(void)
{
    char path[96];
    int n=snprintf(path,sizeof path,"/tmp/jiritsu/a7native-%s-%08x-0.so",
                   A7_PC_INSTALL_NONCE,(unsigned)getpid());
    if(n<0 || (size_t)n>=sizeof path)return;
    void *resident=dlopen(path,RTLD_NOW|RTLD_NOLOAD);
    if(!resident){record("pc.native.trace.absent",1);return;}
    int (*query)(void *,uint32_t)=dlsym(resident,"a7native_telemetry_v9");
    A7NativeTelemetryV9 snapshot;
    memset(&snapshot,0,sizeof snapshot);
    int result=query?query(&snapshot,sizeof snapshot):-3;
    if(result==0 && snapshot.version==9 && snapshot.bytes==sizeof snapshot) {
        char line[1200];
        unsigned words[sizeof snapshot/sizeof(unsigned)];
        _Static_assert(sizeof snapshot%sizeof(unsigned)==0,"telemetry word geometry");
        memcpy(words,&snapshot,sizeof snapshot);
        size_t used=(size_t)snprintf(line,sizeof line,"UI_A7_TELEMETRY_V9 {\"bytes\":%u,\"u32\":[",(unsigned)sizeof snapshot);
        for(unsigned i=0;i<sizeof words/sizeof words[0] && used<sizeof line;++i) {
            int added=snprintf(line+used,sizeof line-used,"%s%u",i?",":"",words[i]);
            if(added<0 || (size_t)added>=sizeof line-used){used=sizeof line;break;}
            used+=(size_t)added;
        }
        if(used+4<sizeof line){memcpy(line+used,"]}\n",3);used+=3;(void)pc_write_serial_line(line,used);}
    } else record("pc.native.trace.invalid",(uintptr_t)result);
#ifdef A7_PC_FNTRACE_V10
    int (*fnquery)(void *,uint32_t)=dlsym(resident,"a7native_fntrace_v10");
    A7FnTraceV10 fntrace;
    memset(&fntrace,0,sizeof fntrace);
    if(fnquery && fnquery(&fntrace,sizeof fntrace)==0 &&
       fntrace.version==10 && fntrace.bytes==sizeof fntrace) {
        char line[1200];unsigned words[sizeof fntrace/sizeof(unsigned)];
        memcpy(words,&fntrace,sizeof fntrace);
        size_t used=(size_t)snprintf(line,sizeof line,"UI_A7_FNTRACE_V10 {\"bytes\":%u,\"u32\":[",(unsigned)sizeof fntrace);
        for(unsigned i=0;i<sizeof words/sizeof words[0] && used<sizeof line;++i) {
            int added=snprintf(line+used,sizeof line-used,"%s%u",i?",":"",words[i]);
            if(added<0 || (size_t)added>=sizeof line-used){used=sizeof line;break;}
            used+=(size_t)added;
        }
        if(used+4<sizeof line){memcpy(line+used,"]}\n",3);used+=3;(void)pc_write_serial_line(line,used);}
    }
#endif
    (void)dlclose(resident);
}

/* Test preparation only: loading exact unmodified stock libraries avoids the
 * PC MENU opening workaround when a fresh Fn lifecycle is being tested. */
static void *pc_warmed_stock[4];
static void pc_native_warm_stock(void)
{
    static const char *const paths[]={"/usr/lib/libObj.so","/usr/lib/viewUnified2.so",
        "/usr/lib/viewUnified4.so","/usr/lib/viewUnified6.so"};
    record("pc.native.warm.before",pc_native_stock_loaded());
    for(unsigned i=0;i<4;++i) {
        if(!pc_warmed_stock[i])pc_warmed_stock[i]=dlopen(paths[i],RTLD_NOW|RTLD_LOCAL);
        if(!pc_warmed_stock[i]) {
            const char *reason=dlerror();
            char line[640];
            int n=snprintf(line,sizeof line,"UI_A7_NATIVE_WARM_DLERROR index=%u error=",
                           i+1);
            if(n>0 && (size_t)n<sizeof line) {
                size_t used=(size_t)n;
                if(!reason)reason="(dlerror unavailable)";
                while(*reason && used+2<sizeof line) {
                    char c=*reason++;
                    line[used++]=(c=='\r'||c=='\n'||c=='\t')?' ':c;
                }
                line[used++]='\n';
                (void)pc_write_serial_line(line,used);
            }
            record("pc.native.warm.failed",i+1);
            return;
        }
    }
    record("pc.native.warm.after",pc_native_stock_loaded());
}

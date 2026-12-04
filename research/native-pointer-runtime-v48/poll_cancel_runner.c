#include <stdint.h>
#include "detail_poll_bridge.h"
typedef unsigned long pthread_t;
struct timespec {long tv_sec,tv_nsec;};
struct pollfd {int fd;short events,revents;};
extern int poll(struct pollfd *,unsigned long,int);
extern int pipe(int [2]);
extern int close(int);
extern int nanosleep(const struct timespec *,struct timespec *);
extern int pthread_create(pthread_t *,const void *,void *(*)(void *),void *);
extern int pthread_cancel(pthread_t);
extern int pthread_join(pthread_t,void **);
extern void *dlopen(const char *,int);
extern void *dlsym(void *,const char *);
extern const char *dlerror(void);
extern int strcmp(const char *,const char *);
extern int write(int,const void *,unsigned);
extern int *__errno_location(void);
extern const char *gnu_get_libc_version(void);

void empty_init(void) {}
static int fds[2];
static volatile uint32_t entered,cleaned;
static int (*bridge_call)(struct pollfd *,unsigned long,int);
static int (*other_site)(struct pollfd *,unsigned long,int);
static int (*last_timeout)(void);
static unsigned (*proxy_count)(void),(*pending_count)(void),(*tick_count)(void);
static void cleanup(void *unused) {(void)unused;__atomic_fetch_add(&cleaned,1,__ATOMIC_SEQ_CST);}
static void say(const char *message) {unsigned n=0;while(message[n])++n;(void)write(2,message,n);(void)write(2,"\n",1);}
static void *worker(void *unused) {
    (void)unused;
    void *scope __attribute__((cleanup(cleanup)))=0;
    (void)scope;
    struct pollfd fd={fds[0],1,0};
    __atomic_store_n(&entered,1,__ATOMIC_RELEASE);
    (void)bridge_call(&fd,1,-1);
    return (void *)0x1234;
}
int main(int argc,char **argv) {
    if(argc!=4||strcmp(gnu_get_libc_version(),"2.11.2"))return 1;
    int bound=!strcmp(argv[2],"bound"),cap=!strcmp(argv[2],"cap");
    if(!bound&&!cap&&strcmp(argv[2],"forward"))return 2;
    int cancel=!strcmp(argv[3],"cancel"),normal=!strcmp(argv[3],"normal");
    if(!cancel&&!normal)return 3;
    void *libc=dlopen("libc.so.6",2|4);
    void *exact=libc?dlsym(libc,"poll"):0;
    if(!exact||exact!=(void *)&poll)return 4;
    void *module=dlopen(argv[1],2);
    if(!module){say(dlerror());return 5;}
    int (*seed)(a7_poll_stock_fn,int *(*)(void),int,int,int)=
        (void *)dlsym(module,"a7poll_fixture_seed");
    bridge_call=(void *)dlsym(module,"a7poll_fixture_call");
    other_site=(void *)dlsym(module,"a7poll_fixture_other_site");
    last_timeout=(void *)dlsym(module,"a7poll_fixture_last_timeout");
    proxy_count=(void *)dlsym(module,"a7poll_fixture_proxy_count");
    pending_count=(void *)dlsym(module,"a7poll_fixture_pending_count");
    tick_count=(void *)dlsym(module,"a7poll_fixture_tick_count");
    if(!seed||!bridge_call||!other_site||!last_timeout||!proxy_count||
       !pending_count||!tick_count||pipe(fds))return 6;
    if(!seed((a7_poll_stock_fn)exact,__errno_location,bound||cap,cap,cancel&&cap))return 7;
    if(normal) {
        char byte='x';if(write(fds[1],&byte,1)!=1)return 8;
        struct pollfd a={fds[0],1,0},b=a;
        *__errno_location()=77;int direct=poll(&a,1,0),direct_errno=*__errno_location();
        *__errno_location()=77;int wrapped=bridge_call(&b,1,0),wrapped_errno=*__errno_location();
        if(direct!=1||wrapped!=direct||a.revents!=1||b.revents!=a.revents||
           direct_errno!=wrapped_errno)return 9;
        if(last_timeout()!=0||proxy_count()!=1)return 10;
        /* Non-owner and foreign return sites preserve the supplied timeout. */
        struct pollfd c={fds[0],1,0};
        if(other_site(&c,1,27)!=1||last_timeout()!=27)return 11;
        *__errno_location()=77;direct=poll(0,0xfffffffful,0);direct_errno=*__errno_location();
        *__errno_location()=77;wrapped=bridge_call(0,0xfffffffful,0);wrapped_errno=*__errno_location();
        if(direct!=-1||wrapped!=direct||direct_errno!=22||wrapped_errno!=22)return 12;
        if(cap) {
            struct pollfd d={fds[0],1,0};
            if(bridge_call(&d,1,100)!=1||last_timeout()!=16)return 13;
            if(!pending_count()||!tick_count())return 14;
        } else if(last_timeout()!=0)return 15;
        say("PASS normal poll return/revents/errno/timeout");return 0;
    }
    pthread_t thread=0;
    if(pthread_create(&thread,0,worker,0))return 16;
    struct timespec pause={0,100000000};
    for(unsigned i=0;i<30&&!__atomic_load_n(&entered,__ATOMIC_ACQUIRE);i++)
        (void)nanosleep(&pause,0);
    if(!entered)return 17;
    (void)nanosleep(&pause,0);
    if(pthread_cancel(thread))return 18;
    void *result=0;
    if(pthread_join(thread,&result))return 19;
    if(result!=(void *)(uintptr_t)-1||cleaned!=1)return 20;
    if(cap&&last_timeout()!=16)return 21;
    if(!cap&&last_timeout()!=-1)return 22;
    if(tick_count()!=0)return 23;
    say("PASS canceled poll compiler cleanup");
    (void)close(fds[0]);(void)close(fds[1]);return 0;
}

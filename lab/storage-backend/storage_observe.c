/* PC diagnostic interposition only: preserve original open/close/ioctl results. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include "storage_control_fixture.h"
#include "virtual_sd_backing.h"
#include "sd_block_fixture.h"
#include "sd_positional_io.h"
static int (*real_open)(const char *,int,...);
static int (*real_open64)(const char *,int,...);
static int (*real_close)(int);
static int (*real_ioctl)(int,unsigned long,...);
static unsigned char storage_fd[4096];
static unsigned emitted;
static int inside;
static int virtual_control;
static int resolved,card_info_enabled;
static struct pc_sd_registers card_registers[2];
static uint64_t card_sectors[2];
static struct pc_storage_control controller[3];
static pthread_mutex_t controller_lock[3]={PTHREAD_MUTEX_INITIALIZER,PTHREAD_MUTEX_INITIALIZER,PTHREAD_MUTEX_INITIALIZER};
static void log_event(const char *fmt,...){
    if(__sync_fetch_and_add(&emitted,1)>=1024 || __sync_lock_test_and_set(&inside,1))return;
    char text[384];va_list args;va_start(args,fmt);
    int n=vsnprintf(text,sizeof text,fmt,args);va_end(args);
    if(n>0)write(2,text,(unsigned)n<sizeof text?(unsigned)n:sizeof text-1);
    __sync_lock_release(&inside);
}
__attribute__((constructor)) static void resolve(void){
    if(resolved)return;
    real_open=dlsym(RTLD_NEXT,"open");real_open64=dlsym(RTLD_NEXT,"open64");
    real_close=dlsym(RTLD_NEXT,"close");real_ioctl=dlsym(RTLD_NEXT,"ioctl");
    if(!real_open || !real_open64 || !real_close || !real_ioctl)_exit(67);
    resolved=1;
    const char *mode=getenv("A7_PC_STORAGE_FIXTURE");
    int dual_sd=mode && !strcmp(mode,"dual-sd-card-info");
    card_info_enabled=dual_sd || (mode && (!strcmp(mode,"sd-a-card-info") || !strcmp(mode,"sd-b-card-info")));
    int mount_a=mode && (!strcmp(mode,"sd-a-mount-basic") || !strcmp(mode,"sd-a-card-info"));
    int mount_b=mode && (!strcmp(mode,"sd-b-mount-basic") || !strcmp(mode,"sd-b-card-info"));
    int mount_basic=mount_a || mount_b || dual_sd;
    virtual_control=mode && (!strcmp(mode,"trace-reject-pci-only") || mount_basic);
    if(dual_sd){
        if(!pc_verify_virtual_sd_bytes("/dev/mmca",UINT64_C(536870912)) ||
           !pc_verify_virtual_sd_bytes("/dev/mmcb",UINT64_C(1073741824)) ||
           !pc_sd_read_registers_for_path("/dev/mmca",&card_registers[0]) ||
           !pc_sd_read_registers_for_path("/dev/mmcb",&card_registers[1])){
            log_event("PC_STORAGE_FATAL invalid_dual_virtual_sd\n");_exit(66);
        }
        controller[0].card_connected=controller[1].card_connected=1;
        card_sectors[0]=card_registers[0].sectors;card_sectors[1]=card_registers[1].sectors;
    }else if(mount_basic){
        if(!pc_verify_virtual_sd(mount_a?"/dev/mmca":"/dev/mmcb")){log_event("PC_STORAGE_FATAL invalid_virtual_sd\n");_exit(66);}
        controller[mount_a?0:1].card_connected=1;
        if(card_info_enabled && !pc_sd_read_registers_for_path(mount_a?"/dev/mmca":"/dev/mmcb",&card_registers[mount_a?0:1])){log_event("PC_STORAGE_FATAL card_register_profile_differs\n");_exit(68);}
        card_sectors[mount_a?0:1]=UINT64_C(1048576);
    }
    log_event("PC_STORAGE_OBSERVER_INIT pid=%ld virtual_control=%d\n",(long)getpid(),virtual_control);
}
static int watched(const char *path){
    return !strncmp(path,"/dev/mmc",8) || !strncmp(path,"/dev/sd",7) ||
           !strncmp(path,"/dev/sata",9) || !strncmp(path,"/dev/ms",7) ||
           !strcmp(path,"/dev/mcmn");
}
static unsigned char device_tag(const char *path){
    if(!strcmp(path,"/dev/mmca-char"))return 1;
    if(!strcmp(path,"/dev/mmcb-char"))return 2;
    if(!strcmp(path,"/dev/mmcc-char"))return 3;
    if(!strcmp(path,"/dev/mmca"))return 0x11;
    if(!strcmp(path,"/dev/mmcb"))return 0x12;
    return 0x10;
}
static int open_common(const char *path,int flags,mode_t mode,int large){
    if(!real_open)resolve();
    int result=large?real_open64(path,flags,mode):real_open(path,flags,mode);
    int error=errno;
    if(watched(path)){
        if(result>=0 && result<(int)sizeof storage_fd)__atomic_store_n(&storage_fd[result],device_tag(path),__ATOMIC_RELAXED);
        log_event("PC_STORAGE_OPEN pid=%ld path=%s flags=%x fd=%d errno=%d\n",(long)getpid(),path,flags,result,result<0?error:0);
    }
    errno=error;return result;
}
int open(const char *path,int flags,...){
    mode_t mode=0;if(flags&O_CREAT){va_list args;va_start(args,flags);mode=va_arg(args,int);va_end(args);}
    return open_common(path,flags,mode,0);
}
int open64(const char *path,int flags,...){
    mode_t mode=0;if(flags&O_CREAT){va_list args;va_start(args,flags);mode=va_arg(args,int);va_end(args);}
    return open_common(path,flags,mode,1);
}
int close(int fd){
    if(!real_close)resolve();
    if(fd>=0 && fd<(int)sizeof storage_fd)__atomic_store_n(&storage_fd[fd],0,__ATOMIC_RELAXED);
    return real_close(fd);
}
int ioctl(int fd,unsigned long command,...){
    if(!real_ioctl)resolve();
    va_list args;va_start(args,command);void *arg=va_arg(args,void *);va_end(args);
    unsigned char tag=fd>=0 && fd<(int)sizeof storage_fd?__atomic_load_n(&storage_fd[fd],__ATOMIC_RELAXED):0;
    int handled=0;
    if(virtual_control && tag>=1 && tag<=3){
        pthread_mutex_lock(&controller_lock[tag-1]);
        handled=pc_storage_control_step(&controller[tag-1],command,arg);
        if(handled){
        int saved=errno;
        log_event("PC_STORAGE_VIRTUAL pid=%ld hw_id=%u fd=%d command=%08lx controller_started=%u mounted=%u result=0\n",(long)getpid(),(unsigned)tag-1,fd,command,controller[tag-1].controller_started,controller[tag-1].mounted);
        errno=saved;
        }
        pthread_mutex_unlock(&controller_lock[tag-1]);
    }
    if(card_info_enabled && tag>=0x11 && tag<=0x12){
        unsigned slot=tag-0x11;pthread_mutex_lock(&controller_lock[slot]);
        if(controller[slot].card_connected && controller[slot].mounted){
            if(command==0x104)handled=pc_sd_info104(&card_registers[slot],arg);
            else if(command==0x10e)handled=pc_sd_info10e(&card_registers[slot],arg);
            else if(arg && (command==0x10f || command==0x110)){
                uint32_t request[4];memcpy(request,arg,sizeof request);
                handled=pc_sd_block_transfer(arg,card_sectors[slot],command==0x110,pc_sd_positional_transfer,&fd);
                int32_t status;memcpy(&status,arg,4);
                log_event("PC_STORAGE_BLOCK hw_id=%u command=%08lx lba=%u sectors=%u status=%d file_backed=1\n",slot,command,request[2],request[3],status);
            }
        }else if(arg && (command==0x10f || command==0x110)){
            int32_t missing=-4;memcpy(arg,&missing,sizeof missing);handled=1;
            log_event("PC_STORAGE_BLOCK hw_id=%u command=%08lx status=-4 card_unavailable=1\n",slot,command);
        }
        pthread_mutex_unlock(&controller_lock[slot]);
        if(handled && (command==0x104 || command==0x10e))log_event("PC_STORAGE_CARD_INFO hw_id=%u command=%08lx bytes=%u result=0\n",slot,command,command==0x104?88:116);
    }
    if(handled)return 0;
    int result=real_ioctl(fd,command,arg),error=errno;
    if(fd>=0 && fd<(int)sizeof storage_fd && __atomic_load_n(&storage_fd[fd],__ATOMIC_RELAXED))
        log_event("PC_STORAGE_IOCTL pid=%ld fd=%d command=%08lx arg=%p result=%d errno=%d\n",(long)getpid(),fd,command,arg,result,result<0?error:0);
    errno=error;return result;
}

#ifndef A7_SD_POSITIONAL_IO_H
#define A7_SD_POSITIONAL_IO_H
#include <errno.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
static int pc_sd_positional_transfer(void *opaque,uint32_t buffer,uint64_t offset,size_t bytes,int writing){
    int fd=*(int *)opaque;size_t done=0;
    while(done<bytes){
        void *p=(void *)(uintptr_t)(buffer+done);
        ssize_t n=writing?pwrite64(fd,p,bytes-done,(off64_t)(offset+done)):
                          pread64(fd,p,bytes-done,(off64_t)(offset+done));
        if(n<0 && errno==EINTR)continue;
        if(n<=0)return -1;
        done+=(size_t)n;
    }
    return 0;
}
#endif

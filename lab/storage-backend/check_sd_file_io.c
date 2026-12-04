#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include "sd_block_fixture.h"
#include "sd_positional_io.h"
int main(void){
    const size_t length=257u*512u;
    unsigned char *buf=mmap(NULL,length,PROT_READ|PROT_WRITE,
                            MAP_PRIVATE|MAP_ANONYMOUS|MAP_32BIT,-1,0);
    assert(buf!=MAP_FAILED && (uintptr_t)buf+length<=UINT64_C(0x100000000));
    char path[]="/tmp/a7-sd-positional-test-XXXXXX";int fd=mkstemp(path);
    assert(fd>=0);assert(!unlink(path));
    memset(buf,0xa5,length);assert(write(fd,buf,length)==(ssize_t)length);
    assert(lseek(fd,123,SEEK_SET)==123);
    memset(buf,0x6c,255u*512u);
    uint32_t request[4]={99,(uint32_t)(uintptr_t)buf,1,255};
    assert(pc_sd_block_transfer(request,257,1,pc_sd_positional_transfer,&fd));
    assert(request[0]==0 && lseek(fd,0,SEEK_CUR)==123);
    memset(buf,0,length);assert(pread(fd,buf,length,0)==(ssize_t)length);
    for(size_t i=0;i<length;++i)assert(buf[i]==(i<512 || i>=256u*512u?0xa5:0x6c));
    memset(buf,0,length);request[0]=99;
    assert(pc_sd_block_transfer(request,257,0,pc_sd_positional_transfer,&fd));
    assert(!request[0] && lseek(fd,0,SEEK_CUR)==123);
    for(size_t i=0;i<255u*512u;++i)assert(buf[i]==0x6c);
    for(size_t i=255u*512u;i<length;++i)assert(buf[i]==0);
    /* A backing file shorter than its declared capacity must not succeed. */
    assert(!ftruncate(fd,600));request[3]=1;
    assert(pc_sd_block_transfer(request,257,0,pc_sd_positional_transfer,&fd));
    assert((int32_t)request[0]==-1 && lseek(fd,0,SEEK_CUR)==123);
    close(fd);munmap(buf,length);
    puts("SD actual file read/write/chunks/sector-canaries/fd-offset/short-read PASS");return 0;
}

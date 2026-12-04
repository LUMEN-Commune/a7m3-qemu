#include <assert.h>
#include <stdio.h>
#include "sd_block_fixture.h"
struct probe {unsigned calls;uint32_t base;uint64_t start,bytes;int writing,fail;};
static int transfer(void *opaque,uint32_t buffer,uint64_t offset,size_t bytes,int writing){
    struct probe *p=opaque;
    assert(buffer==p->base+p->bytes);assert(offset==p->start+p->bytes);
    assert(bytes && bytes<=127*512 && bytes%512==0);assert(writing==p->writing);
    ++p->calls;if(p->fail)return -1;p->bytes+=bytes;return 0;
}
int main(void){
    struct {uint32_t before,words[4],after;} a={0xa5a5a5a5,{99,0x10000,2048,255},0x5a5a5a5a};
    struct probe p={0,0x10000,2048*512,0,0,0};
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));
    assert(a.words[0]==0 && p.calls==3 && p.bytes==255*512);
    assert(a.words[1]==0x10000 && a.words[2]==2048 && a.words[3]==255);
    assert(a.before==0xa5a5a5a5 && a.after==0x5a5a5a5a);
    a.words[2]=1048575;a.words[3]=2;p.calls=0;
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));
    assert((int32_t)a.words[0]==-3 && !p.calls);
    a.words[2]=1048576;a.words[3]=0;
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));assert((int32_t)a.words[0]==-3);
    a.words[2]=0;
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));assert(!a.words[0] && !p.calls);
    a.words[1]=0xffffff00;a.words[3]=1;
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));assert((int32_t)a.words[0]==-1 && !p.calls);
    a.words[1]=0;
    assert(pc_sd_block_transfer(a.words,1048576,0,transfer,&p));assert((int32_t)a.words[0]==-1 && !p.calls);
    a.words[1]=0x10000;p=(struct probe){0,0x10000,0,0,1,1};
    assert(pc_sd_block_transfer(a.words,1048576,1,transfer,&p));assert((int32_t)a.words[0]==-1 && p.calls==1);
    p=(struct probe){0,0x10000,0,0,1,0};
    assert(pc_sd_block_transfer(a.words,1048576,1,transfer,&p));assert(a.words[0]==0 && p.bytes==512);
    assert(!pc_sd_block_transfer(NULL,1048576,0,transfer,&p));
    puts("SD block ABI/range/chunks/read-write/failure/canaries PASS");return 0;
}

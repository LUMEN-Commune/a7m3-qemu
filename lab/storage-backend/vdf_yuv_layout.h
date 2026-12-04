#ifndef A7_PC_VDF_YUV_LAYOUT_H
#define A7_PC_VDF_YUV_LAYOUT_H
/* PC-only implementation of the pinned CP 030B buffer-consumption lifecycle.
 * Native DMM still owns its queue and allocator. No replacement DMM replies.
 * CP file16E3EC validates variant0 as up to eighteen 32-byte records; its
 * file16E508 copies the accepted layout then releases the supplied allocation.
 */
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
typedef void (*dmm_ctor_fn)(void *,uint16_t);
typedef int (*dmm_open_fn)(void *,void *,uint16_t,uint16_t,uint32_t);
typedef int (*dmm_free_fn)(void *,void *,uint16_t,uint16_t);
static unsigned char pc_yuv_layout[0x240];
static unsigned pc_yuv_layout_generation;

static int yuv_layout_validate(const unsigned char *data,size_t size,unsigned *bad_record,unsigned *reason) {
    if(size!=sizeof pc_yuv_layout) { *reason=0xe1;return 1; }
    for(unsigned i=0;i<18;++i) {
        const unsigned char *r=data+32*i;
        if(!r[0])continue;
        *bad_record=i;
        if(r[1]==0) {
            if((uint32_t)u16(r+4)+u16(r+8)>640 || (uint32_t)u16(r+6)+u16(r+10)>480 ||
               (uint32_t)u16(r+12)+u16(r+16)>640 || (uint32_t)u16(r+14)+u16(r+18)>480) {
                *reason=0xe2;return 1;
            }
        } else if(r[1]>1) { *reason=0xe3;return 1; }
        if(r[24]>3) { *reason=0xe4;return 1; }
        if(r[3]>5) { *reason=0xe5;return 1; }
    }
    return 0;
}

static int consume_yuv_layout(uint16_t handle,uint32_t unit) {
    if(unit!=0x1e1 || handle==0 || handle==0xffff)return 1;
    void *biz=dlopen("libBizFw.so",RTLD_LAZY|RTLD_LOCAL);
    if(!biz) { fprintf(stderr,"VDF_YUV_FATAL dlopen=%s\n",dlerror());return 1; }
    dmm_ctor_fn ctor=(dmm_ctor_fn)required(biz,"_ZN17OBJAVBBCBASECLASS5DmmChC1Et");
    constructor_fn dtor=(constructor_fn)required(biz,"_ZN17OBJAVBBCBASECLASS5DmmChD1Ev");
    dmm_open_fn open_handle=(dmm_open_fn)required(biz,"_ZN17OBJAVBBCBASECLASS5DmmCh4openEP18dmm_comp_open_unitttj");
    dmm_free_fn free_handle=(dmm_free_fn)required(biz,"_ZN17OBJAVBBCBASECLASS5DmmCh4freeEP18dmm_comp_free_unittt");
    uint64_t channel[32]={0};unsigned char completion[24]={0},free_completion[24]={0};
    ctor(channel,0x59);
    /* Original CP163CD4: command5, mode0, requested-unit field0. */
    int transport=open_handle(channel,completion,handle,0,0);
    int native_status=(int16_t)u16(completion+2);
    fprintf(stderr,"VDF_YUV_OPEN handle=%04x transport=%d command=%04x status=%d address=%08x span=%u\n",
            handle,transport,u16(completion),native_status,u32(completion+16),u32(completion+20));
    if(transport || native_status || u16(completion)!=0x8005 || u16(completion+4)!=handle) {
        dtor(channel);dlclose(biz);return 1;
    }
    int result=1;unsigned bad_record=0,reason=0;
    uint32_t address=u32(completion+16),span=u32(completion+20);
    unsigned char candidate[0x240];
    /* The PC DmmConfig root1D is [10000000,14000000). This specific unit's
       producer allocates exactly240 bytes; reject any unrelated extent. */
    if(span==sizeof candidate && address>=0x10000000u && address<=0x14000000u-span) {
        long page=sysconf(_SC_PAGESIZE);
        int fd=open("/dev/mem",O_RDONLY|O_SYNC);
        if(fd>=0 && page>0 && ((unsigned long)page&((unsigned long)page-1))==0) {
            uint32_t aligned=address&~((uint32_t)page-1),offset=address-aligned;
            size_t map_size=(offset+span+(size_t)page-1)&~((size_t)page-1);
            void *mapped=mmap(NULL,map_size,PROT_READ,MAP_SHARED,fd,aligned);
            if(mapped!=MAP_FAILED) {
                memcpy(candidate,(const unsigned char *)mapped+offset,span);
                munmap(mapped,map_size);
                result=yuv_layout_validate(candidate,span,&bad_record,&reason);
                if(!result) {
                    FILE *saved=fopen("/tmp/a7-vdf-yuv-layout.bin","wb");
                    if(!saved)result=1;
                    else { if(fwrite(candidate,1,span,saved)!=span)result=1;if(fclose(saved))result=1; }
                    if(!result) { memcpy(pc_yuv_layout,candidate,span);++pc_yuv_layout_generation; }
                }
            }
        }
        if(fd>=0)close(fd);
    }
    fprintf(stderr,"VDF_YUV_CONSUME handle=%04x result=%d generation=%u bad_record=%u reason=%x\n",
            handle,result,pc_yuv_layout_generation,bad_record,reason);
    /* CP163F40(-1,-1) selects native command4 mode2: close then free. */
    transport=free_handle(channel,free_completion,handle,2);
    native_status=(int16_t)u16(free_completion+2);
    fprintf(stderr,"VDF_YUV_FREE handle=%04x transport=%d command=%04x status=%d\n",
            handle,transport,u16(free_completion),native_status);
    if(transport || native_status || u16(free_completion)!=0x8004)result=1;
    dtor(channel);dlclose(biz);
    return result;
}
#endif

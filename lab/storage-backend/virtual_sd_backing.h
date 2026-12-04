#ifndef A7_VIRTUAL_SD_BACKING_H
#define A7_VIRTUAL_SD_BACKING_H
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <linux/fs.h>
#include <stdio.h>
#include <stdlib.h>
#include "sd_info_fixture.h"
static inline int pc_sd_hex_read(const char *path,unsigned char *out,unsigned count){
    char line[80];FILE *f=fopen(path,"r");if(!f)return 0;
    int ok=fgets(line,sizeof line,f)!=NULL;fclose(f);if(!ok)return 0;
    if(line[count*2]!='\n' && line[count*2]!=0)return 0;
    for(unsigned i=0;i<count;++i){unsigned value;if(sscanf(line+2*i,"%2x",&value)!=1)return 0;out[i]=(unsigned char)value;}
    return 1;
}
static inline int pc_sd_read_registers_for_path(const char *path,struct pc_sd_registers *regs){
    char resolved[256],sys[320];if(!path || !regs || !realpath(path,resolved))return 0;
    const char *base=strrchr(resolved,'/');base=base?base+1:resolved;
    if(strncmp(base,"mmcblk",6) || strchr(base,'p'))return 0;
    int n=snprintf(sys,sizeof sys,"/sys/class/block/%s/device/cid",base);
    if(n<=0 || (unsigned)n>=sizeof sys || !pc_sd_hex_read(sys,regs->cid,16))return 0;
    snprintf(sys,sizeof sys,"/sys/class/block/%s/device/csd",base);
    if(!pc_sd_hex_read(sys,regs->csd,16))return 0;
    snprintf(sys,sizeof sys,"/sys/class/block/%s/device/scr",base);
    if(!pc_sd_hex_read(sys,regs->scr,8))return 0;
    int fd=open(path,O_RDONLY|O_CLOEXEC);uint64_t bytes=0;
    if(fd<0 || ioctl(fd,BLKGETSIZE64,&bytes) || !bytes || bytes%512){if(fd>=0)close(fd);return 0;}
    close(fd);regs->sectors=(uint32_t)(bytes/512);return regs->sectors==(bytes/512);
}
static inline uint16_t pc_sd_le16(const unsigned char *p){uint16_t v;memcpy(&v,p,sizeof v);return v;}
static inline uint32_t pc_sd_le32(const unsigned char *p){uint32_t v;memcpy(&v,p,sizeof v);return v;}
/* Verify the project QEMU card by block geometry, MBR and format-specific BPB.
 * 512 MiB remains FAT32; the separate 1 GiB SD-standard comparison card is
 * FAT16 with exactly 64 sectors / 32 KiB clusters.  This is a storage fixture
 * precondition, not original AP mount verification. */
static int pc_verify_virtual_sd_bytes(const char *path,uint64_t expected_bytes){
    if(!path || (strcmp(path,"/dev/mmca") && strcmp(path,"/dev/mmcb")))return 0;
    int fd=open(path,O_RDONLY|O_CLOEXEC);if(fd<0)return 0;
    struct stat st;uint64_t bytes=0;unsigned char mbr[512],boot[512];uint32_t start=0,count=0;
    int ok=!fstat(fd,&st) && S_ISBLK(st.st_mode) && !ioctl(fd,BLKGETSIZE64,&bytes) && bytes==expected_bytes && bytes<=UINT64_C(0xffffffff)*512 && pread(fd,mbr,512,0)==512;
    if(ok){start=pc_sd_le32(mbr+454);count=pc_sd_le32(mbr+458);ok=mbr[510]==0x55 && mbr[511]==0xaa && start==2048 && count==(uint32_t)(bytes/512)-start;}
    if(ok)ok=pread(fd,boot,512,(off_t)start*512)==512 && boot[510]==0x55 && boot[511]==0xaa;
    if(ok && expected_bytes==UINT64_C(536870912))
        ok=(mbr[450]==0x0b || mbr[450]==0x0c) && !memcmp(boot+82,"FAT32   ",8);
    if(ok && expected_bytes==UINT64_C(1073741824) && (mbr[450]==0x0b || mbr[450]==0x0c))
        /* Keep the existing dual-SD FAT32 card fully compatible. */
        ok=!memcmp(boot+82,"FAT32   ",8);
    else if(ok && expected_bytes==UINT64_C(1073741824) && (mbr[450]==0x06 || mbr[450]==0x0e)){
        uint16_t bps=pc_sd_le16(boot+11),reserved=pc_sd_le16(boot+14),roots=pc_sd_le16(boot+17),fatsz=pc_sd_le16(boot+22);
        uint32_t total=pc_sd_le16(boot+19)?pc_sd_le16(boot+19):pc_sd_le32(boot+32);
        uint32_t root_sectors=(uint32_t)((roots*32u+511u)/512u);
        uint64_t data,clusters;unsigned spc=boot[13],fats=boot[16];
        data=total>(uint32_t)reserved+(uint32_t)fats*fatsz+root_sectors?total-((uint32_t)reserved+(uint32_t)fats*fatsz+root_sectors):0;
        clusters=spc?data/spc:0;
        ok=!memcmp(boot+54,"FAT16   ",8) &&
           bps==512 && spc==64 && reserved>0 && fats==2 && roots>0 && fatsz>0 &&
           total && total<=count && count-total<spc && clusters>=4085 && clusters<=65524 &&
           !memcmp(boot+43,"A7M3_SLOT1 ",11);
    }
    else if(ok && expected_bytes==UINT64_C(1073741824))ok=0;
    if(ok && expected_bytes!=UINT64_C(536870912) && expected_bytes!=UINT64_C(1073741824))ok=0;
    close(fd);return ok;
}
static int pc_verify_virtual_sd(const char *path){return pc_verify_virtual_sd_bytes(path,UINT64_C(536870912));}
#endif

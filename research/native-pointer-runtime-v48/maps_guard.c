#include "maps_guard.h"

#define MAX_NEEDS 64u
#define MAX_MAP_BYTES (1024u*1024u)
#define MAX_LINE 768u

static int hex(char c) {
    if(c>='0'&&c<='9') return c-'0';
    if(c>='a'&&c<='f') return c-'a'+10;
    if(c>='A'&&c<='F') return c-'A'+10;
    return -1;
}
static int digit(char c) {return c>='0'&&c<='9'?c-'0':-1;}
static int parse_number(const char **p,const char *end,unsigned base,uint64_t *out) {
    uint64_t n=0;unsigned seen=0;int v;
    while(*p<end && (v=base==16?hex(**p):digit(**p))>=0 && (unsigned)v<base) {
        if(base==16) {
            if(n>(UINT64_MAX-(unsigned)v)>>4) return 0;
            n=(n<<4)|(unsigned)v;
        } else {
            if(n>UINT64_C(1844674407370955161) ||
               (n==UINT64_C(1844674407370955161) && (unsigned)v>5u)) return 0;
            n=n*10u+(unsigned)v;
        }
        ++*p;++seen;
    }
    if(!seen) return 0;
    *out=n;return 1;
}
static int expect(const char **p,const char *end,char c) {
    if(*p>=end||**p!=c)return 0;++*p;return 1;
}
static int path_equal(const char *a,const char *b,const char *end) {
    while(b<end && *a && *a==*b){++a;++b;}
    return b==end && *a==0;
}
static int line(const char *p,const char *end,
                const A7MapNeed *needs,A7MapFound *found,unsigned count) {
    uint64_t start,endaddr,off,major,minor,inode;
    if(!parse_number(&p,end,16,&start)||!expect(&p,end,'-')||
       !parse_number(&p,end,16,&endaddr)||!expect(&p,end,' ')||
       end-p<4 || start>=endaddr || endaddr>UINTPTR_MAX) return 0;
    uint8_t prot=0;
    if(p[0]=='r')prot|=A7_PROT_R;else if(p[0]!='-')return 0;
    if(p[1]=='w')prot|=A7_PROT_W;else if(p[1]!='-')return 0;
    if(p[2]=='x')prot|=A7_PROT_X;else if(p[2]!='-')return 0;
    if(p[3]!='p' && p[3]!='s')return 0;
    int private_map=p[3]=='p';p+=4;
    if(!expect(&p,end,' '))return 0;
    while(p<end&&*p==' ')++p;
    if(!parse_number(&p,end,16,&off)||!expect(&p,end,' '))return 0;
    while(p<end&&*p==' ')++p;
    if(!parse_number(&p,end,16,&major)||!expect(&p,end,':')||
       !parse_number(&p,end,16,&minor)||!expect(&p,end,' '))return 0;
    while(p<end&&*p==' ')++p;
    if(!parse_number(&p,end,10,&inode))return 0;
    while(p<end&&*p==' ')++p;
    if(major>UINT32_MAX||minor>UINT32_MAX)return 0;
    for(unsigned i=0;i<count;i++) {
        const A7MapNeed *n=&needs[i];
        if(!n->bytes || n->address>UINTPTR_MAX-n->bytes) return 0;
        uint64_t last=(uint64_t)n->address+n->bytes;
        if((uint64_t)n->address<start || last>endaddr)continue;
        if(found[i].seen || !path_equal(n->path,p,end) || !private_map || !inode ||
           !(prot&A7_PROT_R))return 0;
        if(n->kind==A7_MAP_ANCHOR && ((uint64_t)n->address!=start || off!=0))return 0;
        if(n->kind==A7_MAP_TEXT && (!(prot&A7_PROT_X)||(prot&A7_PROT_W)))return 0;
        if(n->kind==A7_MAP_DATA && (prot&A7_PROT_X))return 0;
        if(n->kind!=A7_MAP_ANCHOR&&n->kind!=A7_MAP_TEXT&&n->kind!=A7_MAP_DATA)return 0;
        found[i]=(A7MapFound){(uintptr_t)start,(uintptr_t)endaddr,off,inode,
                              (uint32_t)major,(uint32_t)minor,prot,1};
    }
    return 1;
}
static int final_check(const A7MapNeed *needs,const A7MapFound *found,unsigned count) {
    for(unsigned i=0;i<count;i++) {
        if(!found[i].seen)return 0;
        if(needs[i].kind==A7_MAP_ANCHOR)continue;
        int anchored=0;
        for(unsigned j=0;j<count;j++) if(needs[j].kind==A7_MAP_ANCHOR &&
            needs[j].path==needs[i].path &&
            found[j].inode==found[i].inode &&
            found[j].dev_major==found[i].dev_major &&
            found[j].dev_minor==found[i].dev_minor) anchored=1;
        if(!anchored)return 0;
    }
    return 1;
}
static int feed(const char *s,size_t bytes,char *pending,unsigned *used,
                const A7MapNeed *needs,A7MapFound *found,unsigned count) {
    for(size_t i=0;i<bytes;i++) {
        if(s[i]=='\n') {
            if(!*used || !line(pending,pending+*used,needs,found,count))return 0;
            *used=0;
        } else {
            if(*used>=MAX_LINE || s[i]==0)return 0;
            pending[(*used)++]=s[i];
        }
    }
    return 1;
}
int a7_maps_validate_text(const char *text,size_t bytes,
                          const A7MapNeed *needs,A7MapFound *found,unsigned count) {
    char pending[MAX_LINE];unsigned used=0;
    if(!text||!needs||!found||!count||count>MAX_NEEDS||bytes>MAX_MAP_BYTES)return 0;
    for(unsigned i=0;i<count;i++)found[i].seen=0;
    return feed(text,bytes,pending,&used,needs,found,count) && !used &&
           final_check(needs,found,count);
}
#ifndef A7_MAPS_TEST
extern long a7_raw_open(const char *,int);
extern long a7_raw_read(int,void *,unsigned);
extern long a7_raw_close(int);
extern long a7_raw_stat64(const char *,void *);
/* Linux 3.0 arch/arm/include/asm/stat.h, ARM EABI stat64 layout. The
 * compile-time offsets prevent a compiler ABI drift from silently accepting
 * the wrong inode or device. */
typedef struct {
    uint64_t dev;uint32_t pad0,old_ino,mode,nlink,uid,gid;
    uint64_t rdev;uint8_t pad3[4];int64_t size;
    uint32_t blksize;uint64_t blocks;
    uint32_t atime,atime_nsec,mtime,mtime_nsec,ctime,ctime_nsec;
    uint64_t ino;
} ArmStat64;
#if defined(__arm__)
_Static_assert(offsetof(ArmStat64,ino)==96,"ARM stat64 inode offset");
_Static_assert(sizeof(ArmStat64)==104,"ARM stat64 size");
#endif
static uint32_t major_dev(uint64_t d) {
    return (uint32_t)(((d>>8)&0xfffu)|((d>>32)&~UINT64_C(0xfff)));
}
static uint32_t minor_dev(uint64_t d) {
    return (uint32_t)((d&0xffu)|((d>>12)&0xffffff00u));
}
static int file_identity(const A7MapNeed *needs,const A7MapFound *found,unsigned count) {
    for(unsigned i=0;i<count;i++) if(needs[i].kind==A7_MAP_ANCHOR) {
        ArmStat64 file={0};
        if(a7_raw_stat64(needs[i].path,&file)!=0 ||
           file.ino!=found[i].inode || major_dev(file.dev)!=found[i].dev_major ||
           minor_dev(file.dev)!=found[i].dev_minor)return 0;
    }
    return 1;
}
int a7_maps_validate_live(const A7MapNeed *needs,A7MapFound *found,unsigned count) {
    char chunk[1024],pending[MAX_LINE];unsigned used=0,total=0;
    if(!needs||!found||!count||count>MAX_NEEDS)return 0;
    for(unsigned i=0;i<count;i++)found[i].seen=0;
    long fd=a7_raw_open("/proc/self/maps",0x80000);
    if(fd<0)return 0;
    int okay=0;
    for(;;) {
        long n=a7_raw_read((int)fd,chunk,sizeof chunk);
        if(n==-4)continue;
        if(n<0||n>(long)sizeof chunk)break;
        if(!n) {okay=!used&&final_check(needs,found,count)&&
                       file_identity(needs,found,count);break;}
        if((unsigned)n>MAX_MAP_BYTES-total)break;
        total+=(unsigned)n;
        if(!feed(chunk,(size_t)n,pending,&used,needs,found,count))break;
    }
    if(a7_raw_close((int)fd)!=0)okay=0;
    return okay;
}
#endif

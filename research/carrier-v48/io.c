#include "loader.h"
#include "sha256.h"

const char directory[]="/tmp/jiritsu";
static unsigned char buffer[4096];

__attribute__((visibility("hidden"),optnone))
void *memcpy(void *to,const void *from,size_t count) {
    volatile unsigned char *destination=to;
    const unsigned char *source=from;
    while(count--) *destination++=*source++;
    return to;
}

__attribute__((visibility("hidden"),optnone))
void *memset(void *to,int value,size_t count) {
    volatile unsigned char *destination=to;
    while(count--) *destination++=(unsigned char)value;
    return to;
}

static long raw4(long number,long a,long b,long c,long d) {
    register long r7 __asm__("r7")=number;
    register long r0 __asm__("r0")=a,r1 __asm__("r1")=b,r2 __asm__("r2")=c,r3 __asm__("r3")=d;
    __asm__ volatile("svc #0":"+r"(r0):"r"(r7),"r"(r1),"r"(r2),"r"(r3):"memory","cc");
    return r0;
}

long raw(long number,long a,long b,long c) {return raw4(number,a,b,c,0);}

long open_private(int dirfd,const char *path,int flags) {
    return raw4(NR_OPENAT,dirfd,(long)(path+sizeof directory),flags,0600);
}

int match_bytes(const void *lhs,const void *rhs,unsigned size) {
    const unsigned char *a=lhs,*b=rhs;
    unsigned difference=0;
    for(unsigned i=0;i<size;i++)difference|=a[i]^b[i];
    return !difference;
}

int same_string(const char *a,const char *b) {
    while(*a && *a==*b) { ++a; ++b; }
    return *a==*b;
}

int write_all(int fd,const void *source,unsigned count) {
    unsigned interrupts=0;
    const unsigned char *cursor=source;
    while(count) {
        long written=raw(NR_WRITE,fd,(long)cursor,count);
        if(written==-4 && ++interrupts<128) continue;
        if(written<0) return (int)written;
        if(!written || (unsigned long)written>count) return -5;
        cursor+=written;
        count-=(unsigned)written;
    }
    return 0;
}

static long read_retry(int fd,void *out,unsigned size) {
    long count;
    unsigned interrupts=0;
    do { count=raw(NR_READ,fd,(long)out,size); } while(count==-4 && ++interrupts<128);
    return count;
}

int sync_fd(int fd) {
    int result;
    unsigned interrupts=0;
    do { result=(int)raw(NR_FSYNC,fd,0,0); } while(result==-4 && ++interrupts<128);
    return result;
}

uint32_t crc32(const void *data,unsigned count) {
    const unsigned char *cursor=data;
    uint32_t crc=0xffffffffu;
    while(count--) {
        crc^=*cursor++;
        for(unsigned bit=0;bit<8;bit++) crc=(crc>>1)^(0xedb88320u&(0u-(crc&1u)));
    }
    return crc^0xffffffffu;
}

static Outcome closed(int fd,Outcome result) {
    int rc=(int)raw(NR_CLOSE,fd,0,0);
    return rc && !result.result ? sys_error(NR_CLOSE,rc) : result;
}

static int read_small(const char *path,char *out,unsigned capacity) {
    int fd=(int)raw(NR_OPEN,(long)path,RD_FLAGS,0);
    if(fd<0) return fd;
    unsigned used=0;
    while(used<capacity-1) {
        long count=read_retry(fd,out+used,capacity-1-used);
        if(count<0) return closed(fd,sys_error(NR_READ,(int)count)).result;
        if(!count) break;
        if((unsigned long)count>capacity-1-used) return closed(fd,operation(-5)).result;
        used+=(unsigned)count;
    }
    out[used]=0;
    Outcome result=closed(fd,operation(0));
    if(result.result) return result.result;
    return used<capacity-1?(int)used:-75;
}

static int boot_identity(char out[40]) {
    char boot[80];
    int count=read_small("/proc/sys/kernel/random/boot_id",boot,sizeof boot);
    if(count!=36 && (count!=37 || boot[36]!='\n')) return 0;
    for(unsigned i=0;i<36;i++) {
        char c=boot[i];
        int dash=i==8 || i==13 || i==18 || i==23;
        if(dash?c!='-':!((c>='0'&&c<='9')||(c>='a'&&c<='f'))) return 0;
    }
    memcpy(out,boot,36);
    return 1;
}

static uint64_t ticks_identity(void) {
    char *value=(char *)buffer;
    int count=read_small("/proc/self/stat",value,2048);
    if(count<=0) return 0;
    int closing=-1;
    for(int i=0;i<count-1;i++) if(value[i]==')' && value[i+1]==' ') closing=i;
    if(closing<0) return 0;
    unsigned at=(unsigned)closing+2;
    for(unsigned field=3;field<=22;field++) {
        while(at<(unsigned)count && value[at]==' ') ++at;
        unsigned start=at;
        while(at<(unsigned)count && value[at]!=' ' && value[at]!='\n') ++at;
        if(at==start) return 0;
        if(field==22) {
            uint64_t result=0;
            for(unsigned i=start;i<at;i++) {
                unsigned digit=(unsigned)(value[i]-'0');
                if(digit>9 || result>UINT64_C(1844674407370955161) ||
                   (result==UINT64_C(1844674407370955161)&&digit>5)) return 0;
                result=result*10+digit;
            }
            return result;
        }
    }
    return 0;
}

Outcome process_identity(Record *report) {
    uint64_t ticks=ticks_identity();
    if(!ticks || !boot_identity(report->boot_id)) return operation(E_IDENTITY);
    report->start_ticks=ticks;
    report->flags|=F_IDENTITY;
    return operation(0);
}

Outcome create_artifact(int dirfd,const char *path,const void *data,unsigned size) {
    int fd=(int)open_private(dirfd,path,CREATE_FLAGS);
    if(fd<0) {
        Outcome result=sys_error(NR_OPENAT,fd);
        if(fd==-17)result.result=E_REPLAY;
        return result;
    }
    int rc=write_all(fd,data,size);
    Outcome result=rc?sys_error(NR_WRITE,rc):operation(0);
    if(!rc && (rc=sync_fd(fd))) result=sys_error(NR_FSYNC,rc);
    if((result=closed(fd,result)).result) return result;
    rc=sync_fd(dirfd);
    return rc?sys_error(NR_FSYNC,rc):operation(0);
}

typedef struct {
    uint64_t device;
    uint32_t padding0,legacy_inode,mode,nlink,uid,gid;
    uint64_t rdev;
    uint32_t padding1;
    uint64_t size;
    uint32_t block_size;
    uint64_t blocks;
    uint32_t atime,atime_ns,mtime,mtime_ns,ctime,ctime_ns;
    uint64_t inode;
} Stat64;
_Static_assert(sizeof(Stat64)==104 && offsetof(Stat64,inode)==96 &&
               offsetof(Stat64,size)==48,"ARM kernel fstat64 ABI");

static Outcome stat_private(int fd,Stat64 *out,unsigned size) {
    int rc=(int)raw(NR_FSTAT64,fd,(long)out,0);
    if(rc)return sys_error(NR_FSTAT64,rc);
    if((out->mode&0xf000)!=0x8000||out->nlink!=1||!out->inode)return operation(E_FILE_TYPE);
    return operation(out->size==size?0:E_VERIFY);
}

Outcome verify_artifact(int dirfd,const char *path,unsigned size,const unsigned char digest[32],
                        FileId *identity,int *held_fd) {
    int fd=(int)open_private(dirfd,path,RD_FLAGS);
    if(fd<0)return sys_error(NR_OPENAT,fd);
    Stat64 before,after;
    Outcome result=stat_private(fd,&before,size);
    if(result.result)return closed(fd,result);
    Sha256 hash;
    sha_init(&hash);
    unsigned used=0;
    while(used<size) {
        unsigned wanted=size-used;
        if(wanted>sizeof buffer) wanted=sizeof buffer;
        long n=read_retry(fd,buffer,wanted);
        if(n<0) return closed(fd,sys_error(NR_READ,(int)n));
        if(!n || (unsigned long)n>wanted) return closed(fd,operation(E_VERIFY));
        sha_update(&hash,buffer,(unsigned)n);
        used+=(unsigned)n;
    }
    long n=read_retry(fd,buffer,1);
    if(n<0) return closed(fd,sys_error(NR_READ,(int)n));
    unsigned char actual[32];
    sha_finish(&hash,actual);
    if(n||!match_bytes(actual,digest,32))return closed(fd,operation(E_VERIFY));
    result=stat_private(fd,&after,size);
    if(result.result)return closed(fd,result);
    if(before.device!=after.device||before.inode!=after.inode||before.mtime!=after.mtime||
       before.mtime_ns!=after.mtime_ns||before.ctime!=after.ctime||before.ctime_ns!=after.ctime_ns)
        return closed(fd,operation(E_VERIFY));
    *identity=(FileId){after.inode,after.device};*held_fd=fd;
    return operation(0);
}

Outcome exact_artifact(int dirfd,const char *path,const void *expected,unsigned size) {
    if(size>=sizeof buffer)return operation(E_VERIFY);
    int fd=(int)open_private(dirfd,path,RD_FLAGS);
    if(fd<0)return sys_error(NR_OPENAT,fd);
    Stat64 st;
    Outcome result=stat_private(fd,&st,size);
    if(result.result)return closed(fd,result);
    unsigned used=0;
    for(;;) {
        long n=read_retry(fd,buffer+used,size+1-used);
        if(n<0)return closed(fd,sys_error(NR_READ,(int)n));
        if(!n)break;
        if((unsigned long)n>size-used)return closed(fd,operation(E_VERIFY));
        used+=(unsigned)n;
    }
    return closed(fd,operation(used==size&&match_bytes(buffer,expected,size)?0:E_VERIFY));
}

/* An unlinked mapped image appears as "<path> (deleted)". It is still live;
 * never treat its missing exact suffix as proof that disposal unmapped it. */
static int path_kind(const char *candidate,const char *path) {
    while(*candidate && *path && *candidate==*path){candidate++;path++;}
    if(*path)return 0;
    if(!*candidate)return 1;
    return same_string(candidate," (deleted)")?2:0;
}
static int identity_token(const char *line,unsigned end,unsigned base,uint64_t *value,unsigned *start) {
    unsigned at=end;while(at && line[at-1]!=' ')at--;
    if(at==end)return 0;
    uint64_t n=0;
    for(unsigned i=at;i<end;i++) {
        char c=line[i];unsigned digit;
        if(c>='0'&&c<='9')digit=(unsigned)(c-'0');
        else if(base==16&&c>='a'&&c<='f')digit=(unsigned)(c-'a'+10);
        else if(base==16&&c>='A'&&c<='F')digit=(unsigned)(c-'A'+10);
        else return 0;
        if(digit>=base||n>(UINT64_MAX-digit)/base)return 0;
        n=n*base+digit;
    }
    *value=n;*start=at;return 1;
}
static int mapped_identity(const char *line,unsigned path_at,
                           uint64_t *inode,uint64_t *dev_major,uint64_t *dev_minor) {
    if(!path_at||line[path_at-1]!=' ')return 0;
    unsigned start=0,end=path_at-1;
    while(end&&line[end-1]==' ')end--;
    if(!identity_token(line,end,10,inode,&start)||!*inode||!start)return 0;
    end=start-1;unsigned dev_start=end;
    while(dev_start&&line[dev_start-1]!=' ')dev_start--;
    unsigned colon=dev_start;while(colon<end&&line[colon]!=':')colon++;
    if(colon==dev_start||colon==end)return 0;
    unsigned ignored;
    if(!identity_token(line,colon,16,dev_major,&ignored)||ignored!=dev_start)return 0;
    /* minor starts after ':'; parse independently to avoid whitespace rules. */
    if(colon+1==end)return 0;
    uint64_t minor=0;
    for(unsigned i=colon+1;i<end;i++) {
        char c=line[i];unsigned digit;
        if(c>='0'&&c<='9')digit=(unsigned)(c-'0');
        else if(c>='a'&&c<='f')digit=(unsigned)(c-'a'+10);
        else if(c>='A'&&c<='F')digit=(unsigned)(c-'A'+10);
        else return 0;
        if(minor>(UINT64_MAX-digit)/16)return 0;
        minor=minor*16+digit;
    }
    *dev_minor=minor;
    return *dev_major||*dev_minor;
}
/* Match exact mapped file identity, including deleted-image ambiguity. */
Outcome mapping_matches(const char *path,const FileId *file,int should_exist,int executable_required) {
    int fd=(int)raw(NR_OPEN,(long)"/proc/self/maps",RD_FLAGS,0);
    if(fd<0) return sys_error(NR_OPEN,fd);
    char line[768];
    unsigned used=0,total=0;
    int found=0,executable=0,ambiguous=0;
    uint64_t expected_major=((file->device>>8)&0xfffu)|((file->device>>32)&~UINT64_C(0xfff));
    uint64_t expected_minor=(file->device&0xffu)|((file->device>>12)&~UINT64_C(0xff));
    for(;;) {
        long n=read_retry(fd,buffer,sizeof buffer);
        if(n<0) return closed(fd,sys_error(NR_READ,(int)n));
        if(!n) break;
        if((unsigned long)n>sizeof buffer || (unsigned)n>1048576u-total)
            return closed(fd,operation(E_MAPS));
        total+=(unsigned)n;
        for(unsigned i=0;i<(unsigned)n;i++) {
            char c=(char)buffer[i];
            if(!c || used>=sizeof line-1) return closed(fd,operation(E_MAPS));
            if(c!='\n') { line[used++]=c; continue; }
            line[used]=0;
            unsigned path_at=0;
            for(unsigned j=1;j<used;j++)if(line[j]=='/'&&line[j-1]==' ') {path_at=j;break;}
            if(path_at) {
                int kind=path_kind(line+path_at,path);
                uint64_t ino=0,major=0,minor=0;
                int valid=mapped_identity(line,path_at,&ino,&major,&minor);
                int same_inode=valid&&ino==file->inode&&major==expected_major&&minor==expected_minor;
                if((kind&&!same_inode)||(same_inode&&kind!=1))ambiguous=1;
                if(same_inode&&kind==1) {
                    found=1;
                    for(unsigned j=0;j+4<used;j++)if(line[j]==' ') {
                        executable|=line[j+1]=='r'&&line[j+2]=='-'&&line[j+3]=='x';
                        break;
                    }
                }
            }
            used=0;
        }
    }
    return closed(fd,operation(used||!total||ambiguous||
                             (should_exist?(!found||(executable_required&&!executable)):found)?E_MAPS:0));
}

/* Test-only /proc/self/maps permission readback for anonymous fixture pages. */
#include <stdint.h>
#include <stddef.h>
extern long a7_raw_open(const char *,int);
extern long a7_raw_read(int,void *,unsigned);
extern long a7_raw_close(int);

static int digit(char c) {
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
static int hex(const char **p,uintptr_t *value) {
    uintptr_t n=0;unsigned count=0;int d;
    while((d=digit(**p))>=0) {
        if(n>(UINTPTR_MAX-(unsigned)d)/16u)return 0;
        n=n*16u+(unsigned)d;++*p;++count;
    }
    *value=n;return count!=0;
}
static int probe(const char *line,uintptr_t address) {
    uintptr_t start=0,end=0;
    if(!hex(&line,&start)||*line++!='-'||!hex(&line,&end)||*line++!=' ')
        return -1;
    if(address<start||address>=end)return -1;
    int prot=0;
    if(line[0]=='r')prot|=1;else if(line[0]!='-')return -1;
    if(line[1]=='w')prot|=2;else if(line[1]!='-')return -1;
    if(line[2]=='x')prot|=4;else if(line[2]!='-')return -1;
    return prot;
}
__attribute__((visibility("default"))) int a7_test_map_prot_v7(const void *address) {
    long fd=a7_raw_open("/proc/self/maps",0x80000);
    if(fd<0)return -1;
    char chunk[1024],line[768];unsigned used=0,total=0;int result=-1;
    for(;;) {
        long count=a7_raw_read((int)fd,chunk,sizeof chunk);
        if(count==-4)continue;
        if(count<=0||count>(long)sizeof chunk||(unsigned)count>1048576u-total)break;
        total+=(unsigned)count;
        for(long i=0;i<count;i++) {
            if(chunk[i]=='\n') {
                line[used]=0;
                result=probe(line,(uintptr_t)address);
                if(result>=0)goto done;
                used=0;
            } else if(used<sizeof line-1)line[used++]=chunk[i];
            else goto done;
        }
    }
done:
    if(a7_raw_close((int)fd)!=0)return -1;
    return result;
}

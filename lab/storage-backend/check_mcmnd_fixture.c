#include <assert.h>
#include "mcmnd_fixture.h"
int main(void){
    struct mcmnd_fixture s={0,1u<<(0x102-0x101),0};unsigned char out[40];memset(out,0xa5,sizeof out);
    uint32_t registration[8]={3,0x40001,0xaf60b7,0,0,0,0xaf60b8,0xdeadbeef};
    assert(mcmnd_reply(&s,registration,52,out)==28 && s.notify_queue==0xaf60b8);
    assert(!memcmp(out,registration,28) && out[28]==0xa5);
    uint32_t query[8]={2,0x80001,0xaf60b7,0,0,0,0x102,0};
    assert(mcmnd_reply(&s,query,32,out)==32);uint32_t value;memcpy(&value,out+28,4);assert(value==3 && out[32]==0xa5);
    query[6]=0x101;assert(mcmnd_reply(&s,query,52,out)==32);memcpy(&value,out+28,4);assert(value==0);
    query[6]=0x103;assert(mcmnd_reply(&s,query,32,out)==32);memcpy(&value,out+28,4);assert(value==0);
    s.present_mask=1u<<(0x101-0x101);query[6]=0x101;assert(mcmnd_reply(&s,query,32,out)==32);memcpy(&value,out+28,4);assert(value==3);
    s.present_mask=(1u<<(0x101-0x101))|(1u<<(0x102-0x101));
    query[6]=0x101;assert(mcmnd_reply(&s,query,32,out)==32);memcpy(&value,out+28,4);assert(value==3);
    query[6]=0x102;assert(mcmnd_reply(&s,query,32,out)==32);memcpy(&value,out+28,4);assert(value==3);
    query[6]=0x103;assert(mcmnd_reply(&s,query,32,out)==32);memcpy(&value,out+28,4);assert(value==0);
    assert(!mcmnd_reply(&s,query,31,out));query[6]=0x104;assert(!mcmnd_reply(&s,query,32,out));
    query[6]=0x102;query[1]=0x80002;assert(!mcmnd_reply(&s,query,32,out));query[1]=0x80001;
    query[3]=1;assert(!mcmnd_reply(&s,query,32,out));query[3]=0;query[7]=1;assert(!mcmnd_reply(&s,query,32,out));
    assert(!mcmnd_reply(&s,0,32,out));assert(!mcmnd_reply(&s,query,32,0));

    unsigned char event[8];memset(event,0xa5,sizeof event);
    assert(!mcmnd_build_insert_snapshot(0,event));assert(!mcmnd_build_insert_snapshot(8,event));
    assert(mcmnd_build_insert_snapshot(3,event)==7);
    {const unsigned char expected[7]={2,0,0,3,2,2,0};assert(!memcmp(event,expected,7));}
    assert(event[7]==0xa5 && mcmnd_validate_insert_snapshot(event,3));
    event[1]=1;assert(!mcmnd_validate_insert_snapshot(event,3));event[1]=0;
    event[4]=3;assert(!mcmnd_validate_insert_snapshot(event,3));event[4]=2;
    assert(!mcmnd_validate_insert_snapshot(event,1));

    struct mcmnd_fixture cold={0,3,0};
    assert(mcmnd_cache_file_insert(&cold) && cold.cached_insert_pending);
    assert(!mcmnd_take_cached_insert(&cold,event));
    uint32_t cold_registration[7]={3,0x40001,0xaf60b7,0,0,0,0xaf60b8};
    assert(mcmnd_reply(&cold,cold_registration,sizeof cold_registration,out)==28);
    assert(mcmnd_take_cached_insert(&cold,event)==7 && !cold.cached_insert_pending);
    {const unsigned char expected[7]={2,0,0,3,2,2,0};assert(!memcmp(event,expected,7));}
    assert(!mcmnd_take_cached_insert(&cold,event));

    /* Port 0/1 are the queried 0x101/0x102 devices; port 2/0x103 stays absent. */
    query[7]=0;query[6]=0x101;assert(mcmnd_reply(&cold,query,32,out)==32);memcpy(&value,out+28,4);assert(value==3);
    query[6]=0x102;assert(mcmnd_reply(&cold,query,32,out)==32);memcpy(&value,out+28,4);assert(value==3);
    query[6]=0x103;assert(mcmnd_reply(&cold,query,32,out)==32);memcpy(&value,out+28,4);assert(value==0);
    return 0;
}

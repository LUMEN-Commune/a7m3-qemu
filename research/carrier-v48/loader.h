#ifndef A7_FULL_RUNTIME_LOADER_H
#define A7_FULL_RUNTIME_LOADER_H

#include <stddef.h>
#include <stdint.h>
#include "a7native_abi.h"

#ifndef A7_LOADER_ALLOWS_PUBLICATION
#define A7_LOADER_ALLOWS_PUBLICATION 0
#endif

enum {PREFLIGHT_MODE=1, INSTALL_MODE, STATUS_MODE, DEACTIVATE_MODE};
enum {CONFIG=1, IDENTITY, DIRECTORY, INTENT, STAGE, VERIFY, PRE_MAP,
      OPEN_RESIDENT, SYMBOL, SNAPSHOT, PREFLIGHT, DISPOSE, INSTALL,
      DEACTIVATE_GUARD, DEACTIVATE, CLOSE_REFERENCE, POST_MAP, FINAL};
enum {BEGIN=1, END, TERMINAL};
enum {RESIDENT=0, ALIAS, MENU, FNQ, COMPONENT_COUNT, NO_ITEM=UINT32_MAX};
enum {STATUS_SYMBOL=1, PREFLIGHT_SYMBOL, DISPOSE_SYMBOL, INSTALL_SYMBOL, DEACTIVATE_SYMBOL};
enum {READY_SNAPSHOT=1, DISPOSED_SNAPSHOT, LIVE_SNAPSHOT, DEACTIVATED_SNAPSHOT};
enum {E_CONFIG=-600, E_IDENTITY=-601, E_FILE_TYPE=-602, E_VERIFY=-603,
      E_LOADER=-604, E_STATUS=-605, E_REPORT=-606, E_REPLAY=-607,
      E_UNKNOWN=-608, E_MAPS=-609, E_POLICY=-610};
enum {F_IDENTITY=1u, F_DIRECTORY=2u, F_INTENT=4u, F_HANDLE=8u,
      F_SNAPSHOT=16u, F_PIN=32u, F_CLOSED=64u, F_RETAIN=128u, F_UNKNOWN=256u,
      F_NOLOAD=512u, F_DISPOSED=1024u, F_SAFE=2048u, F_GUARD=4096u};

#define REPORT_MAGIC UINT32_C(0x31524641) /* AFR1 */
#define INTENT_MAGIC UINT32_C(0x31494641) /* AFI1 */
#define DEACTIVATION_MAGIC UINT32_C(0x31444641) /* AFD1 */

typedef struct {
    unsigned char marker[16], request_nonce[16], install_nonce[16];
    uint32_t mode, expected_pid;
    uint64_t expected_start_ticks;
    char expected_boot_id[40];
} Config;
_Static_assert(sizeof(Config)==104, "loader config ABI");

typedef struct {
    uint32_t magic, version, bytes, sequence;
    unsigned char request_nonce[16], install_nonce[16];
    uint32_t pid, mode, phase, edge, flags, item;
    int32_t result, syscall_number, syscall_result;
    uint32_t reserved0;
    uint64_t start_ticks;
    char boot_id[40], path[96], loader_error[96];
    a7native_status_record_v3 native;
    uint32_t reserved[2], crc32;
} Record;
_Static_assert(sizeof(a7native_status_record_v3)==172, "v8 status ABI");
_Static_assert(sizeof(Record)==512 && offsetof(Record,crc32)==508, "loader report ABI");

typedef struct {
    uint32_t magic, version, bytes, pid;
    unsigned char install_nonce[16], request_nonce[16];
    uint64_t start_ticks;
    char boot_id[40];
    unsigned char component_set_sha[32];
    uint32_t reserved, crc32;
} Intent;
_Static_assert(sizeof(Intent)==136 && offsetof(Intent,crc32)==132, "intent ABI");

typedef struct { int result, syscall_number, syscall_result; } Outcome;
static inline Outcome operation(int result) { return (Outcome){result,0,0}; }
static inline Outcome sys_error(int number,int result) { return (Outcome){result,number,result}; }

enum {NR_READ=3, NR_WRITE=4, NR_OPEN=5, NR_CLOSE=6, NR_PID=20,
      NR_FSYNC=118, NR_FSTAT64=197, NR_OPENAT=322};
enum {RD_FLAGS=0x28800, CREATE_FLAGS=0xa80c1, DIRECTORY_FLAGS=0x2c000};

typedef struct {uint64_t inode, device;} FileId;
typedef struct {const unsigned char *data; unsigned size; unsigned char sha[32];} Embedded;
extern const Embedded components[COMPONENT_COUNT];
extern const unsigned char component_set_sha[32];
extern const char directory[];
long raw(long number,long a,long b,long c);
long open_private(int dirfd,const char *path,int flags);
void *memcpy(void *to,const void *from,size_t count);
void *memset(void *to,int value,size_t count);
uint32_t crc32(const void *data,unsigned count);
int write_all(int fd,const void *data,unsigned count);
int sync_fd(int fd);
int match_bytes(const void *a,const void *b,unsigned size);
Outcome process_identity(Record *report);
Outcome create_artifact(int dirfd,const char *path,const void *data,unsigned size);
Outcome verify_artifact(int dirfd,const char *path,unsigned size,const unsigned char digest[32],
                        FileId *identity,int *held_fd);
Outcome exact_artifact(int dirfd,const char *path,const void *expected,unsigned size);
Outcome mapping_matches(const char *path,const FileId *file,int should_exist,int executable);
int same_string(const char *a,const char *b);
#endif

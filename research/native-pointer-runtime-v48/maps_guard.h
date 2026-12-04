#ifndef A7_MAPS_GUARD_H
#define A7_MAPS_GUARD_H
#include <stdint.h>
#include <stddef.h>

enum { A7_MAP_ANCHOR=1, A7_MAP_DATA=2, A7_MAP_TEXT=3 };
enum { A7_PROT_R=1, A7_PROT_W=2, A7_PROT_X=4 };
typedef struct {
    const char *path;
    uintptr_t address;
    uint32_t bytes;
    uint8_t kind;
} A7MapNeed;
typedef struct {
    uintptr_t start,end;
    uint64_t offset,inode;
    uint32_t dev_major,dev_minor;
    uint8_t prot,seen;
} A7MapFound;

/* Fail closed for a truncated, malformed, ambiguous or mismatched mapping.
 * Every module must have a kind=ANCHOR entry at its load bias. */
int a7_maps_validate_text(const char *text,size_t bytes,
                          const A7MapNeed *needs,A7MapFound *found,unsigned count);
#ifndef A7_MAPS_TEST
int a7_maps_validate_live(const A7MapNeed *needs,A7MapFound *found,unsigned count);
#endif
#endif

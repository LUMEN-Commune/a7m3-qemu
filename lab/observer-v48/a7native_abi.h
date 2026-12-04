#ifndef A7NATIVE_ABI_H
#define A7NATIVE_ABI_H
#include <stdint.h>
#include "native_detail_input.h"

#define A7NATIVE_MAGIC_V3 UINT32_C(0x33524e41) /* ANR3 */
#define A7NATIVE_VERSION_V3 UINT32_C(3)
enum {
    A7NATIVE_NEW=0, A7NATIVE_PREFLIGHT=1, A7NATIVE_READY=2,
    A7NATIVE_ACTIVE=3, A7NATIVE_FAILED=4, A7NATIVE_UNKNOWN=5,
    A7NATIVE_DISPOSED=6, A7NATIVE_DEACTIVATED=7
};

/* All three paths name bootstrap-created, O_EXCL, NOFOLLOW, unique files.
 * The bootstrap keeps those inodes until preflight and install return. */
typedef struct {
    uint32_t bytes;
    const char *alias_path;
    const char *menu_path;
    const char *fnq_path;
} a7native_paths_v3;

typedef struct {
    uint32_t magic, version, bytes, phase;
    int32_t error;
    uint32_t process_id, preflight_attempted, install_attempted, enabled;
    uint32_t stock_verified_mask, new_verified_mask, alias_verified_count;
    uint32_t slot_checked_count, slot_written_count;
    uint32_t text_checked_count, text_written_count;
    uint32_t input_checked_count, input_written_count;
    uint32_t failed_index, pinned_self, held_threads, rollback_complete, unknown;
    uint32_t stock_base[4];
    uint32_t provider_base, menu_base, fnq_base, ever_published, nonce;
    a7_detail_input_status input;
} a7native_status_record_v3;

int a7native_preflight_v3(const a7native_paths_v3 *paths);
int a7native_install_v3(void);
int a7native_status_v3(void *destination, uint32_t capacity);
/* After publication, restore all 23 exact words and disable routing. The
 * resident self-pin and every stock/new DSO reference stay held until reboot. */
int a7native_deactivate_v8(void);
int a7native_pending_wake_v8(unsigned enable);
/* Releases only unpublished preflight ownership. Return 0 means every owned
 * reference/unmapped veneer was released; caller still must dlclose this
 * resident and prove its own four staged paths absent in a fresh maps read. */
int a7native_dispose_unpublished_v3(void);

#endif

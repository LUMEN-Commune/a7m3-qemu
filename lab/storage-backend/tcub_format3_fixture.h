#ifndef A7_TCUB_FORMAT3_FIXTURE_H
#define A7_TCUB_FORMAT3_FIXTURE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define TCUB_FORMAT3_SLOT_COUNT 10u
#define TCUB_FORMAT3_WIRE_SIZE 24u
#define TCUB_FORMAT3_REPLY_SIZE 12u
#define TCUB_FORMAT3_UIPC_CAPACITY 52u

/* ProcessorImpl forwards this inner 16-byte record to its platform Register
 * object.  device_type is kept in the outer slot record and lookup key. */
struct tcub_format3_forwarded_record {
    uint32_t media_id;
    uint32_t rec_format;
    uint8_t tc_frame;
    uint8_t tc_second;
    uint8_t tc_minute;
    uint8_t tc_hour;
    uint8_t tc_is_valid;
    uint8_t reserved[3];
};

struct tcub_format3_record {
    uint32_t device_type;
    struct tcub_format3_forwarded_record forwarded;
};

struct tcub_format3_slot {
    uint8_t active;
    uint8_t reserved[3];
    uint32_t register_count;
    struct tcub_format3_record record;
};

typedef int (*tcub_format3_register_fn)(
    void *opaque,
    const struct tcub_format3_forwarded_record *record);

struct tcub_format3_fixture {
    struct tcub_format3_slot slots[TCUB_FORMAT3_SLOT_COUNT];
    uint32_t total_register_count;
    tcub_format3_register_fn platform_register;
    void *platform_opaque;
};

_Static_assert(sizeof(struct tcub_format3_forwarded_record) == 16u,
               "forwarded Regene record must remain 16 bytes");
_Static_assert(sizeof(struct tcub_format3_record) == 20u,
               "stored Regene record must remain 20 bytes");

static inline void tcub_format3_fixture_init(
    struct tcub_format3_fixture *fixture,
    tcub_format3_register_fn platform_register,
    void *platform_opaque)
{
    if (fixture == NULL)
        return;
    memset(fixture, 0, sizeof *fixture);
    fixture->platform_register = platform_register;
    fixture->platform_opaque = platform_opaque;
}

/* Return zero only for one of the four audited format-3 requests.  On every
 * rejection, reply and fixture state are untouched.  A 52-byte allocation
 * is accepted, but only the header-declared first 24 bytes are packet data;
 * its stale tail is deliberately ignored.
 *
 * Every accepted call refreshes its keyed record and invokes Register,
 * including active-key repeats.  The platform callback's return value is
 * intentionally ignored: pinned original wrapper 0x6DC8D8 always returns
 * one after invoking the underlying virtual endpoint. */
static inline int tcub_format3_fixture_handle(
    struct tcub_format3_fixture *fixture,
    const void *request,
    size_t capacity,
    unsigned char reply[TCUB_FORMAT3_REPLY_SIZE])
{
    static const unsigned char request20[TCUB_FORMAT3_WIRE_SIZE] = {
        0x10, 0x20, 0x06, 0x01, 0x18, 0x00, 0x01, 0x00,
        0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x20, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00
    };
    static const unsigned char success[TCUB_FORMAT3_REPLY_SIZE] = {
        0x10, 0x20, 0x06, 0x11, 0x0c, 0x00,
        0x01, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    const unsigned char *wire;
    struct tcub_format3_record record;
    struct tcub_format3_slot *selected = NULL;
    size_t index;

    if (fixture == NULL || request == NULL || reply == NULL)
        return -1;
    if (capacity != TCUB_FORMAT3_WIRE_SIZE &&
        capacity != TCUB_FORMAT3_UIPC_CAPACITY)
        return -1;

    wire = (const unsigned char *)request;
    if (memcmp(wire, request20, 8u) != 0 ||
        (wire[8] != 0x00u && wire[8] != 0x10u) ||
        memcmp(wire + 9u, request20 + 9u, 8u) != 0 ||
        (wire[17] != 0x20u && wire[17] != 0x30u) ||
        memcmp(wire + 18u, request20 + 18u, 6u) != 0)
        return -1;

    memset(&record, 0, sizeof record);
    record.device_type = (uint32_t)wire[17];
    record.forwarded.media_id = wire[8] == 0x00u ?
        UINT32_C(0x1000) : UINT32_C(0x1010);
    record.forwarded.rec_format = UINT32_C(3);

    for (index = 0; index < TCUB_FORMAT3_SLOT_COUNT; ++index) {
        struct tcub_format3_slot *slot = &fixture->slots[index];
        if (slot->active != 0u &&
            slot->record.device_type == record.device_type &&
            slot->record.forwarded.media_id == record.forwarded.media_id) {
            selected = slot;
            break;
        }
    }
    if (selected == NULL) {
        for (index = 0; index < TCUB_FORMAT3_SLOT_COUNT; ++index) {
            if (fixture->slots[index].active == 0u) {
                selected = &fixture->slots[index];
                break;
            }
        }
    }
    if (selected == NULL)
        return -1;

    selected->record = record;
    if (fixture->platform_register != NULL)
        (void)fixture->platform_register(fixture->platform_opaque,
                                         &selected->record.forwarded);
    selected->register_count += UINT32_C(1);
    fixture->total_register_count += UINT32_C(1);
    selected->active = 1u;
    memcpy(reply, success, sizeof success);
    return 0;
}

#endif

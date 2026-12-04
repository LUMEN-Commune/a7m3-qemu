#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "tcub_format3_fixture.h"

static const unsigned char request20[TCUB_FORMAT3_WIRE_SIZE] = {
    0x10, 0x20, 0x06, 0x01, 0x18, 0x00, 0x01, 0x00,
    0x10, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x20, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00
};

static const unsigned char expected_reply[TCUB_FORMAT3_REPLY_SIZE] = {
    0x10, 0x20, 0x06, 0x11, 0x0c, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00
};

struct guarded_reply {
    unsigned char before[4];
    unsigned char bytes[TCUB_FORMAT3_REPLY_SIZE];
    unsigned char after[4];
};

struct register_probe {
    unsigned calls;
    int return_value;
    struct tcub_format3_forwarded_record last;
};

static int probe_register(
    void *opaque,
    const struct tcub_format3_forwarded_record *record)
{
    struct register_probe *probe = (struct register_probe *)opaque;
    ++probe->calls;
    probe->last = *record;
    return probe->return_value;
}

static void fill_guard(struct guarded_reply *guard)
{
    memset(guard, 0xa5, sizeof *guard);
}

static void assert_guard_canaries(const struct guarded_reply *guard)
{
    unsigned index;
    for (index = 0; index < sizeof guard->before; ++index)
        assert(guard->before[index] == 0xa5u);
    for (index = 0; index < sizeof guard->after; ++index)
        assert(guard->after[index] == 0xa5u);
}

static void expect_rejected(
    struct tcub_format3_fixture *fixture,
    const void *request,
    size_t capacity)
{
    struct tcub_format3_fixture before = *fixture;
    struct guarded_reply guard;
    struct guarded_reply reply_before;

    fill_guard(&guard);
    reply_before = guard;
    assert(tcub_format3_fixture_handle(fixture, request, capacity,
                                       guard.bytes) == -1);
    assert(memcmp(fixture, &before, sizeof before) == 0);
    assert(memcmp(&guard, &reply_before, sizeof guard) == 0);
}

static void assert_forwarded_format3(
    const struct tcub_format3_forwarded_record *record)
{
    static const unsigned char expected[16] = {
        0x10, 0x10, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    assert(record->media_id == UINT32_C(0x1010));
    assert(record->rec_format == UINT32_C(3));
    assert(memcmp(record, expected, sizeof expected) == 0);
}

static unsigned active_slots(const struct tcub_format3_fixture *fixture)
{
    unsigned count = 0;
    unsigned index;
    for (index = 0; index < TCUB_FORMAT3_SLOT_COUNT; ++index)
        count += fixture->slots[index].active != 0u;
    return count;
}

int main(void)
{
    struct tcub_format3_fixture fixture;
    struct register_probe probe;
    struct guarded_reply guard;
    unsigned char allocation[TCUB_FORMAT3_UIPC_CAPACITY];
    unsigned char request30[TCUB_FORMAT3_WIRE_SIZE];
    unsigned char request1000_20[TCUB_FORMAT3_WIRE_SIZE];
    unsigned char request1000_30[TCUB_FORMAT3_WIRE_SIZE];
    unsigned char altered[TCUB_FORMAT3_WIRE_SIZE];
    unsigned index;

    memset(&probe, 0, sizeof probe);
    probe.return_value = -77; /* Original wrapper ignores the callee result. */
    tcub_format3_fixture_init(NULL, probe_register, &probe);
    tcub_format3_fixture_init(&fixture, probe_register, &probe);
    memcpy(request30, request20, sizeof request30);
    request30[17] = 0x30u;
    memcpy(request1000_20, request20, sizeof request1000_20);
    request1000_20[8] = 0x00u;
    memcpy(request1000_30, request1000_20, sizeof request1000_30);
    request1000_30[17] = 0x30u;

    /* Invalid arguments and unsupported capacities preserve all state/output. */
    fill_guard(&guard);
    assert(tcub_format3_fixture_handle(NULL, request20, 24u,
                                       guard.bytes) == -1);
    assert(tcub_format3_fixture_handle(&fixture, NULL, 24u,
                                       guard.bytes) == -1);
    assert(tcub_format3_fixture_handle(&fixture, request20, 24u,
                                       NULL) == -1);
    expect_rejected(&fixture, request20, 23u);
    expect_rejected(&fixture, request20, 25u);
    expect_rejected(&fixture, request20, 51u);
    expect_rejected(&fixture, request20, 53u);
    assert(probe.calls == 0u);

    /* The observed capacity-52 stale tail is ignored, not parsed. */
    memset(allocation, 0xf7, sizeof allocation);
    memcpy(allocation, request20, sizeof request20);
    allocation[24] = 0x00u;
    allocation[31] = 0xa5u;
    allocation[51] = 0x5au;
    fill_guard(&guard);
    assert(tcub_format3_fixture_handle(&fixture, allocation,
                                       sizeof allocation, guard.bytes) == 0);
    assert_guard_canaries(&guard);
    assert(memcmp(guard.bytes, expected_reply, sizeof expected_reply) == 0);
    assert(active_slots(&fixture) == 1u);
    assert(fixture.slots[0].active == 1u);
    assert(fixture.slots[0].record.device_type == UINT32_C(0x20));
    assert_forwarded_format3(&fixture.slots[0].record.forwarded);
    assert(fixture.slots[0].register_count == UINT32_C(1));
    assert(fixture.total_register_count == UINT32_C(1));
    assert(probe.calls == 1u);
    assert_forwarded_format3(&probe.last);

    /* A matching key refreshes slot 0 and invokes Register again. */
    fill_guard(&guard);
    assert(tcub_format3_fixture_handle(&fixture, request20,
                                       sizeof request20, guard.bytes) == 0);
    assert_guard_canaries(&guard);
    assert(active_slots(&fixture) == 1u);
    assert(fixture.slots[0].register_count == UINT32_C(2));
    assert(fixture.total_register_count == UINT32_C(2));
    assert(probe.calls == 2u);

    /* The distinct 0x30 key takes the lowest inactive slot, then both keys
     * remain stable across later repeats. */
    assert(tcub_format3_fixture_handle(&fixture, request30,
                                       sizeof request30, guard.bytes) == 0);
    assert(active_slots(&fixture) == 2u);
    assert(fixture.slots[1].active == 1u);
    assert(fixture.slots[1].record.device_type == UINT32_C(0x30));
    assert_forwarded_format3(&fixture.slots[1].record.forwarded);
    assert(fixture.slots[1].register_count == UINT32_C(1));
    assert(tcub_format3_fixture_handle(&fixture, request20,
                                       sizeof request20, guard.bytes) == 0);
    assert(tcub_format3_fixture_handle(&fixture, request30,
                                       sizeof request30, guard.bytes) == 0);
    assert(active_slots(&fixture) == 2u);
    assert(fixture.slots[0].register_count == UINT32_C(3));
    assert(fixture.slots[1].register_count == UINT32_C(2));
    assert(fixture.total_register_count == UINT32_C(5));
    assert(probe.calls == 5u);

    /* Every single-byte mutation is rejected except the intentional
     * deviceType transition 0x20 -> 0x30. */
    for (index = 0; index < sizeof request20; ++index) {
        struct tcub_format3_fixture mutation_fixture;
        tcub_format3_fixture_init(&mutation_fixture, NULL, NULL);
        memcpy(altered, request20, sizeof altered);
        altered[index] ^= index == 17u ? 0x10u : 0x01u;
        fill_guard(&guard);
        if (index == 17u) {
            assert(memcmp(altered, request30, sizeof altered) == 0);
            assert(tcub_format3_fixture_handle(&mutation_fixture, altered,
                                               sizeof altered,
                                               guard.bytes) == 0);
            assert(mutation_fixture.slots[0].record.device_type ==
                   UINT32_C(0x30));
        } else {
            struct guarded_reply reply_before = guard;
            assert(tcub_format3_fixture_handle(&mutation_fixture, altered,
                                               sizeof altered,
                                               guard.bytes) == -1);
            assert(active_slots(&mutation_fixture) == 0u);
            assert(mutation_fixture.total_register_count == 0u);
            assert(memcmp(&guard, &reply_before, sizeof guard) == 0);
        }
    }

    /* Explicit unsupported-format/device/opcode controls also leave the
     * already-active state untouched. */
    memcpy(altered, request20, sizeof altered);
    memset(altered + 20, 0, 4); /* old invalid format 0 */
    expect_rejected(&fixture, altered, sizeof altered);
    altered[20] = 1u; /* valid in full native service, outside narrow fixture */
    expect_rejected(&fixture, altered, sizeof altered);
    memcpy(altered, request20, sizeof altered);
    altered[17] = 0x10u;
    expect_rejected(&fixture, altered, sizeof altered);
    memcpy(altered, request20, sizeof altered);
    altered[2] = 0x07u;
    expect_rejected(&fixture, altered, sizeof altered);
    memcpy(altered, request20, sizeof altered);
    altered[4] = 23u;
    expect_rejected(&fixture, altered, sizeof altered);
    assert(probe.calls == 5u);

    /* A full table rejects an unmatched key without changing state, but an
     * active matching key remains reusable even when all ten slots are live. */
    tcub_format3_fixture_init(&fixture, probe_register, &probe);
    for (index = 0; index < TCUB_FORMAT3_SLOT_COUNT; ++index) {
        fixture.slots[index].active = 1u;
        fixture.slots[index].record.device_type = UINT32_C(0x40) + index;
        fixture.slots[index].record.forwarded.media_id =
            UINT32_C(0x2000) + index;
        fixture.slots[index].register_count = UINT32_C(10) + index;
    }
    fixture.total_register_count = UINT32_C(145);
    expect_rejected(&fixture, request20, sizeof request20);
    assert(probe.calls == 5u);

    fixture.slots[7].record.device_type = UINT32_C(0x30);
    fixture.slots[7].record.forwarded.media_id = UINT32_C(0x1010);
    assert(tcub_format3_fixture_handle(&fixture, request30,
                                       sizeof request30, guard.bytes) == 0);
    assert(active_slots(&fixture) == TCUB_FORMAT3_SLOT_COUNT);
    assert(fixture.slots[7].register_count == UINT32_C(18));
    assert_forwarded_format3(&fixture.slots[7].record.forwarded);
    assert(fixture.total_register_count == UINT32_C(146));
    assert(probe.calls == 6u);

    /* A NULL platform hook is the explicit no-op synthetic registration. */
    tcub_format3_fixture_init(&fixture, NULL, NULL);
    fill_guard(&guard);
    assert(tcub_format3_fixture_handle(&fixture, request20,
                                       sizeof request20, guard.bytes) == 0);
    assert(fixture.slots[0].active == 1u);
    assert(fixture.total_register_count == UINT32_C(1));
    assert(memcmp(guard.bytes, expected_reply, sizeof expected_reply) == 0);

    /* The separately verified media-0x1000 format-3 keys register normally
     * for both device types and remain distinct slots. */
    tcub_format3_fixture_init(&fixture, NULL, NULL);
    assert(tcub_format3_fixture_handle(&fixture, request1000_20,
                                       sizeof request1000_20,
                                       guard.bytes) == 0);
    assert(tcub_format3_fixture_handle(&fixture, request1000_30,
                                       sizeof request1000_30,
                                       guard.bytes) == 0);
    assert(active_slots(&fixture) == 2u);
    assert(fixture.slots[0].record.device_type == UINT32_C(0x20));
    assert(fixture.slots[0].record.forwarded.media_id == UINT32_C(0x1000));
    assert(fixture.slots[1].record.device_type == UINT32_C(0x30));
    assert(fixture.slots[1].record.forwarded.media_id == UINT32_C(0x1000));
    assert(fixture.total_register_count == UINT32_C(2));
    return 0;
}

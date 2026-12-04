#include <assert.h>
#include <stdio.h>
#include "ee4029_fixture.h"

int main(void)
{
    unsigned char captured[52] = {
        5,0,0x29,0x40,0x1f,2,0,0x80,11,0x40,1,0xf0,0,1,0,0,
        0,0,1,0,5,0,1,0,0,0,0,0,0
    };
    unsigned char expected[EE201A_STATUS_BYTES] = {
        6,0,0x1a,0x20,0,0,0,0,11,0x40,1,0xf0,0,1,0,0,
        0,0,1,0,5,0,1,0,0,0,0,0,0
    };
    unsigned char status[EE201A_STATUS_BYTES];
    const unsigned char supported[] = {11, 1, 0, 3, 12, 1};
    memset(captured + EE4029_BYTES, 0xab, sizeof captured - EE4029_BYTES);
    for (size_t i = 0; i < sizeof supported; ++i) {
        expected[8] = captured[8] = supported[i];
        for (unsigned char size = 0; size <= 2; ++size) {
            captured[0x16] = expected[0x16] = size;
            for (unsigned char lock = 0; lock <= 1; ++lock) {
                captured[0x17] = expected[0x17] = lock;
                assert(ee4029_make_status(captured, sizeof captured, status) == 0);
                assert(memcmp(expected, status, sizeof status) == 0);
            }
        }
    }
    captured[8] = expected[8] = 12;
    captured[0x16] = expected[0x16] = 0;
    assert(ee4029_make_status(captured, sizeof captured, status) == 0);
    assert(memcmp(expected, status, sizeof status) == 0);
    assert(ee4029_make_status(NULL, sizeof captured, status) != 0);
    assert(ee4029_make_status(captured, sizeof captured, NULL) != 0);
    assert(ee4029_make_status(captured, EE4029_BYTES-1, status) != 0);
    for (size_t i = 0; i < EE4029_BYTES; ++i) {
        if (i >= 4 && i < 8) continue;
        captured[i] ^= 0xff;
        assert(ee4029_make_status(captured, EE4029_BYTES, status) != 0);
        assert(memcmp(expected, status, sizeof status) == 0);
        captured[i] ^= 0xff;
    }
    puts("EE4029 observed 5 modes, current-state event, size transition, lengths, header, fields and allocator tail passed");
    return 0;
}

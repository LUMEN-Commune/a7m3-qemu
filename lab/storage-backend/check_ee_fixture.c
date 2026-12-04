#include <assert.h>
#include <string.h>

#include "ee_fixture.h"

int main(void)
{
    static const unsigned char request[24] = {
        0x00, 0x00, 0x03, 0x30, 0x78, 0x56, 0x34, 0x12,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    static const unsigned char expected[24] = {
        0x01, 0x00, 0x03, 0x30, 0x78, 0x56, 0x34, 0x12,
        0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    unsigned char output[24];
    unsigned char altered[24];
    unsigned index;

    memset(output, 0xa5, sizeof output);
    assert(ee3003_make_completion(request, sizeof request, output) == 0);
    assert(memcmp(output, expected, sizeof output) == 0);
    assert(ee3003_make_completion(request, 40, output) == 0);
    assert(memcmp(output, expected, sizeof output) == 0);
    memset(output, 0xa5, sizeof output);
    assert(ee3003_make_completion(request, 23, output) == -1);
    for (index = 0; index < sizeof output; ++index)
        assert(output[index] == 0xa5);
    assert(ee3003_make_completion(NULL, 24, output) == -1);
    assert(ee3003_make_completion(request, 24, NULL) == -1);
    for (index = 0; index < sizeof request; ++index) {
        if (index >= 4 && index < 8)
            continue; /* Any opaque four-byte token is valid and echoed. */
        memcpy(altered, request, sizeof altered);
        altered[index] ^= 1u;
        memset(output, 0xa5, sizeof output);
        assert(ee3003_make_completion(altered, sizeof altered, output) == -1);
        for (unsigned j = 0; j < sizeof output; ++j)
            assert(output[j] == 0xa5);
    }
    memcpy(altered, request, sizeof altered);
    altered[4] = 0xef;
    altered[5] = 0xbe;
    altered[6] = 0xad;
    altered[7] = 0xde;
    assert(ee3003_make_completion(altered, sizeof altered, output) == 0);
    assert(!memcmp(output + 4, altered + 4, 4));
    return 0;
}

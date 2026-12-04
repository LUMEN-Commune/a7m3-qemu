#ifndef A7_EE_FIXTURE_H
#define A7_EE_FIXTURE_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define EE3003_REQUEST_QUEUE 0x00030001u
#define EE3003_REPLY_QUEUE 0x00020002u
#define EE3003_VISIBLE_BYTES 24u

/* PC-only codec for the statically proved AP-visible EE 0x3003 exchange.
 * No hidden allocator metadata is read or written here. */
static int ee3003_make_completion(const void *request, size_t capacity,
                                  unsigned char completion[EE3003_VISIBLE_BYTES])
{
    const unsigned char *wire = (const unsigned char *)request;
    unsigned char reply[EE3003_VISIBLE_BYTES] = {
        0x01, 0x00, 0x03, 0x30, 0x00, 0x00, 0x00, 0x00,
        0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };

    if (!wire || !completion || capacity < EE3003_VISIBLE_BYTES)
        return -1;
    if (wire[0] != 0x00 || wire[1] != 0x00 || wire[2] != 0x03 ||
        wire[3] != 0x30 || memcmp(wire + 8, "\0\0\0\0\0\0\0\0"
                                               "\0\0\0\0\0\0\0\0", 16))
        return -1;
    memcpy(reply + 4, wire + 4, 4);
    memcpy(completion, reply, sizeof reply);
    return 0;
}

#endif

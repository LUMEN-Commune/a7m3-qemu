#ifndef A7_EE4029_FIXTURE_H
#define A7_EE4029_FIXTURE_H

#include <stddef.h>
#include <string.h>

enum { EE4029_BYTES = 29, EE201A_STATUS_BYTES = 29 };

/* A7M3 AF-area selection at the simulated camera's normal orientation, seen
 * in 117/119/120/121/122. Native
 * SequenceSetAFArea sends 29 visible bytes and handles its own completion.
 * CamMgr's type-6 201A input publishes the current physical setting. */
static int ee4029_make_status(const unsigned char *request, size_t capacity,
                              unsigned char status[EE201A_STATUS_BYTES])
{
    static const unsigned char header[] = {5, 0, 0x29, 0x40};
    static const unsigned char profile[] = {
        0x40, 0x01, 0xf0, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x01,
        0x00, 0x05, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    enum { size_offset = 0x16, tracking_offset = 0x17, unchanged_tail = 0x18 };
    if (!request || !status || capacity < EE4029_BYTES ||
        memcmp(request, header, sizeof header) ||
        memcmp(request + 9, profile, size_offset - 9) ||
        memcmp(request + unchanged_tail, profile + unchanged_tail - 9,
               EE4029_BYTES - unchanged_tail))
        return -1;
    /* 122 adds Flexible Spot (3) and Expand Flexible Spot (12). A following
     * Zone/Center request retains the most recently selected S/M/L size. */
    if (request[8] != 0 && request[8] != 1 && request[8] != 3 &&
        request[8] != 11 && request[8] != 12)
        return -1;
    /* AF-C Lock-on changes only byte 0x17. Stock 201A maps it to the
     * distinct tracking-mode states 0x683 (disabled) and 0x684 (enabled). */
    if (request[size_offset] > 2 || request[tracking_offset] > 1)
        return -1;
    /* An independent camera-state event carries a zero transaction token. */
    static const unsigned char status_prefix[] = {6, 0, 0x1a, 0x20, 0, 0, 0, 0};
    memcpy(status, status_prefix, sizeof status_prefix);
    memcpy(status + sizeof status_prefix, request + 8, EE4029_BYTES - 8);
    return 0;
}

#endif

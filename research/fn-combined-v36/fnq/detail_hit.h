#ifndef DETAIL_HIT_H
#define DETAIL_HIT_H
#include <stdint.h>

typedef struct {
    void *view, *belt, *grid, *row, *icon;
    uint32_t page, image;
    int32_t raw, logical, selected;
} detail_hit;

/* Read-only. Call from the identified UI thread with stable scene ownership. */
int detail_hit_at(void *view, uint32_t page, int32_t x, int32_t y, detail_hit *hit);
int detail_current_row(const detail_hit *previous, detail_hit *hit);
int detail_same_row(const detail_hit *first, const detail_hit *second);
#endif

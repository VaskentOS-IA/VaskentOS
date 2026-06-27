/* VaskentOS v2.2.0 - Dirty Regions Manager */
#ifndef DIRTY_H
#define DIRTY_H

#include <stdint.h>

#define MAX_DIRTY_REGIONS 64

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
} dirty_region_t;

void dirty_init(void);
void dirty_add_region(uint32_t x, uint32_t y, uint32_t width, uint32_t height);
void dirty_add_rect(uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2);
void dirty_clear(void);
uint32_t dirty_get_count(void);
dirty_region_t* dirty_get_region(uint32_t index);
uint8_t dirty_is_empty(void);
void dirty_merge_regions(void);

#endif
/* VaskentOS v2.2.0 - Dirty Regions Manager */
#include <gui/dirty.h>
#include <drivers/serial/serial.h>
#include <libc/string.h>

static dirty_region_t regions[MAX_DIRTY_REGIONS];
static uint32_t region_count = 0;

void dirty_init(void) {
    region_count = 0;
    for (uint32_t i = 0; i < MAX_DIRTY_REGIONS; i++) {
        regions[i].x = 0;
        regions[i].y = 0;
        regions[i].width = 0;
        regions[i].height = 0;
    }
}

void dirty_add_region(uint32_t x, uint32_t y, uint32_t width, uint32_t height) {
    if (width == 0 || height == 0) return;
    if (region_count >= MAX_DIRTY_REGIONS) {
        dirty_merge_regions();
        if (region_count >= MAX_DIRTY_REGIONS) return;
    }
    
    regions[region_count].x = x;
    regions[region_count].y = y;
    regions[region_count].width = width;
    regions[region_count].height = height;
    region_count++;
}

void dirty_add_rect(uint32_t x1, uint32_t y1, uint32_t x2, uint32_t y2) {
    if (x1 > x2) { uint32_t tmp = x1; x1 = x2; x2 = tmp; }
    if (y1 > y2) { uint32_t tmp = y1; y1 = y2; y2 = tmp; }
    dirty_add_region(x1, y1, x2 - x1 + 1, y2 - y1 + 1);
}

void dirty_clear(void) {
    region_count = 0;
}

uint32_t dirty_get_count(void) {
    return region_count;
}

dirty_region_t* dirty_get_region(uint32_t index) {
    if (index >= region_count) return NULL;
    return &regions[index];
}

uint8_t dirty_is_empty(void) {
    return region_count == 0;
}

void dirty_merge_regions(void) {
    if (region_count <= 1) return;
    
    uint32_t min_x = regions[0].x;
    uint32_t min_y = regions[0].y;
    uint32_t max_x = regions[0].x + regions[0].width - 1;
    uint32_t max_y = regions[0].y + regions[0].height - 1;
    
    for (uint32_t i = 1; i < region_count; i++) {
        if (regions[i].x < min_x) min_x = regions[i].x;
        if (regions[i].y < min_y) min_y = regions[i].y;
        uint32_t end_x = regions[i].x + regions[i].width - 1;
        uint32_t end_y = regions[i].y + regions[i].height - 1;
        if (end_x > max_x) max_x = end_x;
        if (end_y > max_y) max_y = end_y;
    }
    
    regions[0].x = min_x;
    regions[0].y = min_y;
    regions[0].width = max_x - min_x + 1;
    regions[0].height = max_y - min_y + 1;
    region_count = 1;
}
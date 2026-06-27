/* VaskentOS v1.7.0 */
#ifndef LIMINE_H
#define LIMINE_H

#include <stdint.h>

#define LIMINE_FRAMEBUFFER_REQUEST { 0x9d5827dcd881dd75, 0xa3148604f6fab11b, 0, 0 }

struct limine_framebuffer {
    void *address;
    uint16_t width;
    uint16_t height;
    uint16_t pitch;
    uint16_t bpp;
};

struct limine_framebuffer_response {
    uint64_t framebuffer_count;
    struct limine_framebuffer **framebuffers;
};

struct limine_framebuffer_request {
    uint64_t id[4];
    uint64_t revision;
    struct limine_framebuffer_response *response;
};

#endif

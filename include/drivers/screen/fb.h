/* VaskentOS v2.2.0 - fb.h */
#ifndef FB_H
#define FB_H

#include <stdint.h>

void fb_init(uint32_t addr, uint32_t width, uint32_t height, uint32_t pitch);
void fb_shutdown(void);
void fb_clear(uint32_t color);
void fb_flip(void);

uint32_t fb_get_width(void);
uint32_t fb_get_height(void);
uint32_t fb_get_pitch(void);
uint32_t fb_get_bpp(void);

void fb_set_clip_rect(uint32_t x, uint32_t y, uint32_t max_x, uint32_t max_y);
void fb_reset_clip_rect(void);
void fb_get_clip_rect(uint32_t* x, uint32_t* y, uint32_t* max_x, uint32_t* max_y);

uint32_t fb_get_pixel(uint32_t x, uint32_t y);
void fb_set_pixel(uint32_t x, uint32_t y, uint32_t color);

void put_pixel(uint32_t x, uint32_t y, uint32_t color);
uint32_t get_pixel(uint32_t x, uint32_t y);

void draw_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
void draw_rect_xor(uint32_t x, uint32_t y, uint32_t w, uint32_t h);
void fb_draw_char(char c, uint32_t x, uint32_t y, uint32_t color);
void fb_write_string(const char* str, uint32_t x, uint32_t y, uint32_t color);

#endif
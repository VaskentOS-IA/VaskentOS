/* VaskentOS v2.1.0 - Renderer */
#ifndef VASKENTOS_RENDERER_H
#define VASKENTOS_RENDERER_H

#include <stdint.h>
#include <gui/window/window.h>

void renderer_init(void);
void renderer_clear(uint32_t color);
void renderer_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color);
void renderer_draw_char(char c, uint32_t x, uint32_t y, uint32_t color);
void renderer_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t color);
void renderer_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t radius, uint32_t color);
void renderer_draw_shadow(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t offset, uint32_t color);
void renderer_draw_window_frame(window_t* win);
void renderer_draw_window_content(window_t* win);

#endif
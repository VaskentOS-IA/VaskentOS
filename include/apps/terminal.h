/* VaskentOS v2.2.0 - terminal.h */
#ifndef TERMINAL_H
#define TERMINAL_H

#include <apps/app.h>
#include <gui/window/window.h>

extern app_t terminal_app;

void term_sync_region(void);
void term_redraw(void);
void term_write_char(char c);
void term_write_string(const char* str);
void term_clear(void);
void term_reset_buffer(void);
void term_force_erase(void);
void term_draw_icon(uint32_t x, uint32_t y, uint8_t active);
void term_app_init(void);
void term_app_update(void);
void term_app_draw(void);
window_t* term_get_window(void);

#endif
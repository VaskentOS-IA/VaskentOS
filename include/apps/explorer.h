/* VaskentOS v2.2.0 - explorer.h */
#ifndef EXPLORER_H
#define EXPLORER_H

#include <apps/app.h>
#include <gui/window/window.h>

extern app_t explorer_app;

void explorer_sync_region(void);
void explorer_redraw(void);
void explorer_draw_icon(uint32_t x, uint32_t y, uint8_t active);
void explorer_app_init(void);
void explorer_app_update(void);
void explorer_app_draw(void);
window_t* explorer_get_window(void);

#endif
/* VaskentOS v2.2.0 - window_manager.h */
#ifndef WINDOW_MANAGER_H
#define WINDOW_MANAGER_H

#include <gui/window/window.h>
#include <stdint.h>

#define MAX_WINDOWS 16

// Variable global para notificar redibujado
extern int window_manager_redraw_needed;

void window_manager_init(void);
void window_manager_add(window_t* win);
void window_manager_remove(window_t* win);
void window_manager_close(window_t* win);
void window_manager_focus(window_t* win);
void window_manager_bring_to_front(window_t* win);
window_t* window_manager_get_focused(void);
uint32_t window_manager_count(void);
window_t* window_manager_get(uint32_t index);
void window_manager_move(window_t* win, uint32_t x, uint32_t y);
void window_manager_move_by(window_t* win, int32_t dx, int32_t dy);
void window_manager_draw(void);
void window_manager_redraw_all(void);
window_t* window_manager_get_window_at(uint32_t x, uint32_t y);
void window_manager_handle_click(uint32_t x, uint32_t y, uint8_t button);
int window_manager_handle_drag(uint32_t x, uint32_t y, uint8_t button);
void window_manager_handle_release(void);
int window_manager_is_dragging(void);
window_t* window_manager_get_dragging(void);
void window_manager_send_click(window_t* win, uint32_t x, uint32_t y);
int window_manager_get_pending_click(window_t** win, uint32_t* x, uint32_t* y);
int window_manager_is_registered(window_t* win);

#endif
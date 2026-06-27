#ifndef WINDOW_H
#define WINDOW_H

#include <stdint.h>

/* Estados de ventana */
typedef enum {
    WINDOW_STATE_NORMAL,
    WINDOW_STATE_MINIMIZED,
    WINDOW_STATE_MAXIMIZED,
    WINDOW_STATE_HIDDEN,
} window_state_t;

typedef struct window_t {
    int32_t x, y;
    uint32_t width, height;
    const char* title;
    void (*icon_draw)(uint32_t x, uint32_t y, uint8_t active);
    void* app;
    uint32_t bg_color;
    uint32_t title_color;
    uint32_t border_color;
    uint8_t active;
    uint8_t visible;
    uint8_t focused;

    /* Estados v2.3.0 */
    window_state_t state;
    int32_t saved_x, saved_y;
    uint32_t saved_width, saved_height;
    uint8_t minimized;
    uint8_t maximized;
} window_t;

/* Funciones básicas */
void window_create(window_t* win, int32_t x, int32_t y, uint32_t w, uint32_t h, const char* title);
void window_move(window_t* win, int32_t x, int32_t y);
void window_move_by(window_t* win, int32_t dx, int32_t dy);
void window_set_focus(window_t* win, uint8_t focused);
void window_set_visible(window_t* win, uint8_t visible);
void window_draw(window_t* win);

/* Nuevas funciones v2.3.0 */
void window_minimize(window_t* win);
void window_maximize(window_t* win);
void window_restore(window_t* win);
uint8_t window_is_minimized(window_t* win);
uint8_t window_is_maximized(window_t* win);
void window_toggle_maximize(window_t* win);

#endif
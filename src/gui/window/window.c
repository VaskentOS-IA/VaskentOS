/* VaskentOS v2.3.0 - Window implementation (con eventos y estados) */
#include <gui/window/window.h>
#include <gui/renderer.h>
#include <drivers/screen/fb.h>
#include <events/events.h>

#define WINDOW_TITLE_HEIGHT 22
#define WINDOW_BORDER_SIZE  2
#define WINDOW_MIN_WIDTH    48
#define WINDOW_MIN_HEIGHT   32

/* ============================================================
 * FUNCIONES AUXILIARES
 * ============================================================ */

static uint32_t window_safe_width(uint32_t width) {
    return width < WINDOW_MIN_WIDTH ? WINDOW_MIN_WIDTH : width;
}

static uint32_t window_safe_height(uint32_t height) {
    return height < WINDOW_MIN_HEIGHT ? WINDOW_MIN_HEIGHT : height;
}

static int32_t window_clamp_x(int32_t x, uint32_t width) {
    int32_t screen_width = (int32_t)fb_get_width();
    if (screen_width <= 0 || width >= (uint32_t)screen_width) return 0;
    if (x < 0) return 0;
    if (x > screen_width - (int32_t)width) return screen_width - (int32_t)width;
    return x;
}

static int32_t window_clamp_y(int32_t y, uint32_t height) {
    int32_t screen_height = (int32_t)fb_get_height();
    if (screen_height <= 0 || height >= (uint32_t)screen_height) return 0;
    if (y < 0) return 0;
    if (y > screen_height - (int32_t)height) return screen_height - (int32_t)height;
    return y;
}

/* ============================================================
 * FUNCIONES BÁSICAS
 * ============================================================ */

void window_create(window_t* win, int32_t x, int32_t y, uint32_t w, uint32_t h, const char* title) {
    if (!win) return;
    win->width = window_safe_width(w);
    win->height = window_safe_height(h);
    win->x = window_clamp_x(x, win->width);
    win->y = window_clamp_y(y, win->height);
    win->title = title;
    win->icon_draw = 0;
    win->app = 0;
    win->bg_color = 0xFF111111;
    win->title_color = 0xFF334466;
    win->border_color = 0xFF777777;
    win->active = 1;
    win->visible = 1;
    win->focused = 0;

    /* Estados (v2.3.0) */
    win->state = WINDOW_STATE_NORMAL;
    win->saved_x = win->x;
    win->saved_y = win->y;
    win->saved_width = win->width;
    win->saved_height = win->height;
    win->minimized = 0;
    win->maximized = 0;
}

void window_move(window_t* win, int32_t x, int32_t y) {
    if (!win) return;
    if (win->state == WINDOW_STATE_MAXIMIZED) return; /* No mover si está maximizada */
    win->x = window_clamp_x(x, win->width);
    win->y = window_clamp_y(y, win->height);
    /* Emitir evento de movimiento */
    sys_events_push_window_event(EVENT_SYS_WINDOW_MOVE, win);
}

void window_move_by(window_t* win, int32_t dx, int32_t dy) {
    if (!win) return;
    window_move(win, win->x + dx, win->y + dy);
}

void window_set_focus(window_t* win, uint8_t focused) {
    if (win) {
        win->focused = focused ? 1 : 0;
        sys_events_push_window_event(EVENT_SYS_WINDOW_FOCUS, win);
    }
}

void window_set_visible(window_t* win, uint8_t visible) {
    if (win) {
        win->visible = visible ? 1 : 0;
        if (!visible) {
            win->state = WINDOW_STATE_HIDDEN;
        }
    }
}

void window_draw(window_t* win) {
    if (!win || !win->visible) return;
    renderer_draw_window_frame(win);
}

/* ============================================================
 * NUEVAS FUNCIONES v2.3.0 - MINIMIZAR / MAXIMIZAR / RESTAURAR
 * ============================================================ */

void window_minimize(window_t* win) {
    if (!win || win->state == WINDOW_STATE_MINIMIZED) return;

    /* Guardar estado actual antes de minimizar */
    win->saved_x = win->x;
    win->saved_y = win->y;
    win->saved_width = win->width;
    win->saved_height = win->height;

    win->visible = 0;
    win->state = WINDOW_STATE_MINIMIZED;
    win->minimized = 1;

    /* Emitir evento */
    sys_events_push_window_event(EVENT_SYS_WINDOW_MINIMIZE, win);
}

void window_maximize(window_t* win) {
    if (!win || win->state == WINDOW_STATE_MAXIMIZED) return;

    /* Guardar estado actual antes de maximizar */
    win->saved_x = win->x;
    win->saved_y = win->y;
    win->saved_width = win->width;
    win->saved_height = win->height;

    /* Ocupar toda la pantalla (menos taskbar) */
    win->x = 0;
    win->y = 0;
    win->width = fb_get_width();
    win->height = fb_get_height() - 40; /* 40 = TASKBAR_HEIGHT (definido en desktop.h) */

    win->state = WINDOW_STATE_MAXIMIZED;
    win->maximized = 1;
    win->visible = 1;

    /* Emitir evento */
    sys_events_push_window_event(EVENT_SYS_WINDOW_MAXIMIZE, win);
}

void window_restore(window_t* win) {
    if (!win || win->state == WINDOW_STATE_NORMAL) return;

    if (win->state == WINDOW_STATE_MINIMIZED) {
        win->visible = 1;
        win->state = WINDOW_STATE_NORMAL;
        win->minimized = 0;
        sys_events_push_window_event(EVENT_SYS_WINDOW_RESTORE, win);
        return;
    }

    if (win->state == WINDOW_STATE_MAXIMIZED) {
        win->x = win->saved_x;
        win->y = win->saved_y;
        win->width = win->saved_width;
        win->height = win->saved_height;
        win->state = WINDOW_STATE_NORMAL;
        win->maximized = 0;
        sys_events_push_window_event(EVENT_SYS_WINDOW_RESTORE, win);
        return;
    }
}

uint8_t window_is_minimized(window_t* win) {
    return win ? win->minimized : 0;
}

uint8_t window_is_maximized(window_t* win) {
    return win ? win->maximized : 0;
}

void window_toggle_maximize(window_t* win) {
    if (!win) return;
    if (win->state == WINDOW_STATE_MAXIMIZED) {
        window_restore(win);
    } else {
        window_maximize(win);
    }
}
/* VaskentOS v2.2.0 - Window Manager (corregido) */
#include <gui/window/window_manager.h>
#include <gui/window/window.h>
#include <drivers/screen/fb.h>
#include <drivers/serial/serial.h>
#include <gui/desktop.h>
#include <gui/dirty.h>
#include <apps/terminal.h>
#include <stddef.h>
#include <gui/renderer.h>
#include <events/events.h>

static window_t* windows[MAX_WINDOWS];
static uint32_t window_count =      0;
static window_t* z_order[MAX_WINDOWS];
static uint32_t z_count =          0;
static window_t* dragging_window = NULL;
static int16_t drag_offset_x =     0;
static int16_t drag_offset_y =     0;

static window_t* pending_click_win = NULL;
static uint32_t pending_click_x =  0;
static uint32_t pending_click_y =  0;
int window_manager_redraw_needed = 0;

static void rebuild_z_order(void) {
    z_count = 0;
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i]) z_order[z_count++] = windows[i];
    }
}

static void bring_to_front_internal(window_t* win) {
    int32_t idx = -1;
    for (uint32_t i = 0; i < z_count; i++) {
        if (z_order[i] == win) { idx = i; break; }
    }
    if (idx == -1) return;
    for (uint32_t i = idx; i < z_count - 1; i++)
        z_order[i] = z_order[i + 1];
    z_order[z_count - 1] = win;
    window_set_focus(win, 1);
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i] && windows[i] != win) window_set_focus(windows[i], 0);
    }
}

void window_manager_init(void) {
    for (uint32_t i = 0; i < MAX_WINDOWS; i++) windows[i] = 0;
    window_count = 0;
    z_count = 0;
    dragging_window = NULL;
    pending_click_win = NULL;
}

int window_manager_is_registered(window_t* win) {
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i] == win) return 1;
    }
    return 0;
}

void window_manager_add(window_t* win) {
    if (!win) return;
    if (window_manager_is_registered(win)) return;
    if (window_count >= MAX_WINDOWS) return;
    windows[window_count++] = win;
    rebuild_z_order();
    bring_to_front_internal(win);
    dirty_add_region(win->x, win->y, win->width, win->height);
    sys_events_push_window_event(EVENT_SYS_WINDOW_OPEN, win);
}

void window_manager_remove(window_t* win) {
    if (!win) return;

    // Marcar región para redibujar
    dirty_add_region(win->x, win->y, win->width, win->height);

    sys_events_push_window_event(EVENT_SYS_WINDOW_CLOSE, win);

    // Si es la terminal, resetear buffer
    if (win == term_get_window()) {
        term_reset_buffer();
    }

    // Eliminar de la lista
    for (uint32_t i = 0; i < window_count; i++) {
        if (windows[i] == win) {
            for (uint32_t j = i; j < window_count - 1; j++)
                windows[j] = windows[j + 1];
            window_count--;
            break;
        }
    }
    rebuild_z_order();
    
    // Si la ventana que se está arrastrando es esta, liberar
    if (dragging_window == win) {
        dragging_window = NULL;
    }
}

void window_manager_focus(window_t* win) {
    if (!win) return;
    bring_to_front_internal(win);
    dirty_add_region(win->x, win->y, win->width, win->height);
}

void window_manager_bring_to_front(window_t* win) {
    window_manager_focus(win);
}

window_t* window_manager_get_focused(void) {
    if (z_count == 0) return 0;
    return z_order[z_count - 1];
}

uint32_t window_manager_count(void) {
    return z_count;
}

window_t* window_manager_get(uint32_t index) {
    if (index >= z_count) return 0;
    return z_order[index];
}

void window_manager_move(window_t* win, uint32_t x, uint32_t y) {
    if (!win) return;
    dirty_add_region(win->x, win->y, win->width, win->height);
    window_move(win, x, y);
    dirty_add_region(win->x, win->y, win->width, win->height);
}

void window_manager_move_by(window_t* win, int32_t dx, int32_t dy) {
    if (win) window_move_by(win, dx, dy);
}

void window_manager_draw(void) {
    for (uint32_t i = 0; i < z_count; i++) {
        window_t* win = z_order[i];
        if (win && win->visible) {
            renderer_draw_window_frame(win);
        }
    }
}

void window_manager_redraw_all(void) {
    fb_reset_clip_rect();
    fb_clear(DESKTOP_BG_COLOR);
    // Dibujar solo marcos, el contenido lo harán las apps
    window_manager_draw();
}

window_t* window_manager_get_window_at(uint32_t x, uint32_t y) {
    for (uint32_t i = z_count; i-- > 0; ) {
        window_t* win = z_order[i];
        if (!win->visible || !win->active) continue;
        if (x >= (uint32_t)win->x && x < (uint32_t)win->x + win->width &&
            y >= (uint32_t)win->y && y < (uint32_t)win->y + win->height)
            return win;
    }
    return NULL;
}

void window_manager_handle_click(uint32_t x, uint32_t y, uint8_t button) {
    if (button != 1) return;
    window_t* win = window_manager_get_window_at(x, y);
    if (!win) return;

    uint32_t btn_x = win->x + win->width - 20;
    uint32_t btn_y = win->y + 4;
    if (x >= btn_x && x < btn_x + 14 && y >= btn_y && y < btn_y + 14) {
        dirty_add_region(win->x, win->y, win->width, win->height);
        window_manager_close(win);
        return;
    }

    if (y >= (uint32_t)win->y && y < (uint32_t)win->y + 22) {
        dragging_window = win;
        drag_offset_x = x - (uint32_t)win->x;
        drag_offset_y = y - (uint32_t)win->y;
    }
    window_manager_focus(win);
}

int window_manager_handle_drag(uint32_t x, uint32_t y, uint8_t button) {
    if (!dragging_window) return 0;
    if (button & 1) {
        int32_t nx = x - drag_offset_x;
        int32_t ny = y - drag_offset_y;
        window_manager_move(dragging_window, nx, ny);
        return 1;
    } else {
        dragging_window = NULL;
        return 0;
    }
}

void window_manager_handle_release(void) {
    dragging_window = NULL;
}

int window_manager_is_dragging(void) {
    return dragging_window != NULL;
}

window_t* window_manager_get_dragging(void) {
    return dragging_window;
}

void window_manager_close(window_t* win) {
    if (!win) return;
    
    // 1. Ocultar la ventana
    win->visible = 0;
    
    // 2. Marcar región para redibujar
    dirty_add_region(win->x, win->y, win->width, win->height);
    
    // 3. Eliminar de la lista de ventanas
    window_manager_remove(win);
    
    // 4. Si era la ventana enfocada, buscar otra
    window_t* focused = window_manager_get_focused();
    if (!focused) {
        // Si no hay más ventanas, el foco pasa a null
        serial_write_string("[WM] No hay más ventanas\n");
    }
}
void window_manager_send_click(window_t* win, uint32_t x, uint32_t y) {
    pending_click_win = win;
    pending_click_x = x;
    pending_click_y = y;
}

int window_manager_get_pending_click(window_t** win, uint32_t* x, uint32_t* y) {
    if (pending_click_win) {
        *win = pending_click_win;
        *x = pending_click_x;
        *y = pending_click_y;
        pending_click_win = NULL;
        return 1;
    }
    return 0;
}
/* VaskentOS v2.2.0 - Terminal Application (Diseño mejorado) */
#include <apps/terminal.h>
#include <drivers/screen/fb.h>
#include <gui/window/window.h>
#include <gui/window/window_manager.h>
#include <gui/renderer.h>
#include <gui/desktop.h>
#include <gui/dirty.h>
#include <libc/string.h>
#include <drivers/serial/serial.h>

#define TERM_WIDTH          640
#define TERM_HEIGHT         400
#define TERM_PADDING_LEFT   12
#define TERM_PADDING_TOP    32
#define TERM_PADDING_RIGHT  12
#define TERM_PADDING_BOTTOM 12

// Paleta de colores moderna
#define TERM_BG_COLOR       0xFF0C0C0C   // Negro profundo
#define TERM_TEXT_COLOR     0xFF33FF33   // Verde neón
#define TERM_PROMPT_COLOR   0xFF00CCFF   // Cyan para el prompt
#define TERM_TITLE_COLOR    0xFF1A1A2E   // Azul oscuro
#define TERM_BORDER_COLOR   0xFF444466   // Borde azul grisáceo
#define TERM_CURSOR_COLOR   0xFFFFFFFF   // Blanco

#define CHAR_WIDTH          8
#define CHAR_HEIGHT         16

#define MAX_LINES           256
#define MAX_LINE_LEN        256

static char history[MAX_LINES][MAX_LINE_LEN];
static uint32_t history_len[MAX_LINES];
static uint32_t history_start = 0;
static uint32_t history_count = 0;
static char current_line[MAX_LINE_LEN];
static uint32_t current_len = 0;
static window_t terminal_window;
static uint8_t initialized = 0;

static void commit_current_line(void) {
    uint32_t slot;
    if (history_count < MAX_LINES) {
        slot = (history_start + history_count) % MAX_LINES;
        history_count++;
    } else {
        slot = history_start;
        history_start = (history_start + 1) % MAX_LINES;
    }
    if (current_len >= MAX_LINE_LEN) current_len = MAX_LINE_LEN - 1;
    memcpy(history[slot], current_line, current_len);
    history[slot][current_len] = '\0';
    history_len[slot] = current_len;
}

static void reset_buffer(void) {
    history_start = 0;
    history_count = 0;
    current_len = 0;
    current_line[0] = '\0';
    for (uint32_t i = 0; i < MAX_LINES; i++) {
        history[i][0] = '\0';
        history_len[i] = 0;
    }
}

static void draw_char_at(char c, uint32_t* x, uint32_t* y, uint32_t color) {
    uint32_t left   = (uint32_t)(terminal_window.x + TERM_PADDING_LEFT);
    uint32_t right  = (uint32_t)(terminal_window.x + TERM_WIDTH - TERM_PADDING_RIGHT);
    uint32_t bottom = (uint32_t)(terminal_window.y + TERM_HEIGHT - TERM_PADDING_BOTTOM);

    if (c == '\n') {
        *x = left;
        *y += CHAR_HEIGHT;
        if (*y + CHAR_HEIGHT > bottom) *y = bottom - CHAR_HEIGHT;
    } else if (c == '\b') {
        if (*x > left) {
            *x -= CHAR_WIDTH;
            fb_draw_char(' ', *x, *y, TERM_BG_COLOR);
        }
    } else {
        fb_draw_char(c, *x, *y, color);
        *x += CHAR_WIDTH;
        if (*x + CHAR_WIDTH > right) {
            *x = left;
            *y += CHAR_HEIGHT;
            if (*y + CHAR_HEIGHT > bottom) *y = bottom - CHAR_HEIGHT;
        }
    }
}

static void render_all(void) {
    if (!terminal_window.visible || !initialized) return;

    uint32_t x = (uint32_t)(terminal_window.x + TERM_PADDING_LEFT);
    uint32_t y = (uint32_t)(terminal_window.y + TERM_PADDING_TOP);
    uint32_t bottom_limit = (uint32_t)(terminal_window.y + TERM_HEIGHT - TERM_PADDING_BOTTOM);

    // Fondo
    renderer_draw_rect(terminal_window.x + TERM_PADDING_LEFT,
                       terminal_window.y + TERM_PADDING_TOP,
                       TERM_WIDTH - TERM_PADDING_LEFT - TERM_PADDING_RIGHT,
                       TERM_HEIGHT - TERM_PADDING_TOP - TERM_PADDING_BOTTOM,
                       TERM_BG_COLOR);

    // Línea superior de la terminal (efecto de borde interno)
    renderer_draw_rect(terminal_window.x + TERM_PADDING_LEFT,
                       terminal_window.y + TERM_PADDING_TOP,
                       TERM_WIDTH - TERM_PADDING_LEFT - TERM_PADDING_RIGHT,
                       1,
                       0xFF222244);

    // Dibujar historial
    for (uint32_t i = 0; i < history_count && y < bottom_limit; i++) {
        uint32_t idx = (history_start + i) % MAX_LINES;
        x = (uint32_t)(terminal_window.x + TERM_PADDING_LEFT);
        for (uint32_t j = 0; j < history_len[idx]; j++) {
            draw_char_at(history[idx][j], &x, &y, TERM_TEXT_COLOR);
            if (y >= bottom_limit) break;
        }
        if (y < bottom_limit) draw_char_at('\n', &x, &y, TERM_TEXT_COLOR);
    }

    // Dibujar línea actual
    if (y < bottom_limit) {
        x = (uint32_t)(terminal_window.x + TERM_PADDING_LEFT);
        for (uint32_t j = 0; j < current_len; j++) {
            draw_char_at(current_line[j], &x, &y, TERM_TEXT_COLOR);
            if (y >= bottom_limit) break;
        }
    }
    
    dirty_add_region(terminal_window.x, terminal_window.y, 
                     terminal_window.width, terminal_window.height);
}

void term_sync_region(void) {}
void term_redraw(void) {
    if (!terminal_window.visible || !initialized) return;
    render_all();
}

void term_write_char(char c) {
    if (!terminal_window.visible || !initialized) return;
    
    if (c == '\n') {
        commit_current_line();
        current_len = 0;
        current_line[0] = '\0';
        render_all();
        return;
    }
    if (c == '\b') {
        if (current_len > 0) {
            current_len--;
            current_line[current_len] = '\0';
            render_all();
        }
        return;
    }
    if (current_len < MAX_LINE_LEN - 1) {
        current_line[current_len++] = c;
        current_line[current_len] = '\0';
        render_all();
    }
}

void term_write_string(const char* str) {
    if (!terminal_window.visible || !initialized) return;
    while (*str) term_write_char(*str++);
}

void term_clear(void) {
    if (!terminal_window.visible || !initialized) return;
    reset_buffer();
    render_all();
}

void term_reset_buffer(void) {
    reset_buffer();
    if (terminal_window.visible) {
        render_all();
    }
}

void term_force_erase(void) {
    if (!initialized) return;
    renderer_draw_rect(terminal_window.x + TERM_PADDING_LEFT,
                       terminal_window.y + TERM_PADDING_TOP,
                       TERM_WIDTH - TERM_PADDING_LEFT - TERM_PADDING_RIGHT,
                       TERM_HEIGHT - TERM_PADDING_TOP - TERM_PADDING_BOTTOM,
                       DESKTOP_BG_COLOR);
    dirty_add_region(terminal_window.x, terminal_window.y, 
                     terminal_window.width, terminal_window.height);
}

void term_draw_icon(uint32_t x, uint32_t y, uint8_t active) {
    (void)active;
    // Icono de terminal moderno (monitor con cursor)
    renderer_draw_rect(x + 2, y + 2, 12, 8, 0xFF33CCFF);
    renderer_draw_rect(x, y + 10, 16, 2, 0xFF33CCFF);
    renderer_draw_rect(x + 4, y + 12, 8, 2, 0xFF33CCFF);
    // Cursor parpadeante
    fb_draw_char('>', x + 4, y + 4, 0xFF33FF33);
}

void term_app_init(void) {
    uint32_t screen_w = fb_get_width();
    uint32_t screen_h = fb_get_height();
    uint32_t win_x = (screen_w - TERM_WIDTH) / 2;
    uint32_t win_y = (screen_h - TERM_HEIGHT) / 2;
    
    window_create(&terminal_window, win_x, win_y, TERM_WIDTH, TERM_HEIGHT, "VaskentOS Terminal");
    terminal_window.icon_draw = term_draw_icon;
    terminal_window.bg_color = TERM_BG_COLOR;
    terminal_window.title_color = TERM_TITLE_COLOR;
    terminal_window.border_color = TERM_BORDER_COLOR;
    
    initialized = 1;
    reset_buffer();
    window_manager_add(&terminal_window);
    
    // Mensaje de bienvenida
    term_write_string("╔══════════════════════════════════════════════╗\n");
    term_write_string("║     VaskentOS Terminal v2.2.0              ║\n");
    term_write_string("║     Type 'help' for available commands     ║\n");
    term_write_string("╚══════════════════════════════════════════════╝\n\n");
    term_write_string("VSh> ");
}

void term_app_update(void) {}

void term_app_draw(void) {
    if (!initialized || !terminal_window.visible) return;
    
    renderer_draw_window_frame(&terminal_window);
    render_all();
    dirty_add_region(terminal_window.x, terminal_window.y, 
                     terminal_window.width, terminal_window.height);
}

window_t* term_get_window(void) {
    return &terminal_window;
}

app_t terminal_app = {
    .name = "Terminal",
    .init = term_app_init,
    .update = term_app_update,
    .draw = term_app_draw,
    .draw_icon = term_draw_icon,
    .window = &terminal_window
};
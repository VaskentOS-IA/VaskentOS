/* VaskentOS v2.2.0 - Renderer con efectos visuales mejorados */
#include <gui/renderer.h>
#include <drivers/screen/fb.h>
#include <drivers/serial/serial.h>
#include <apps/app.h>
#include <libc/string.h>

void renderer_init(void) {
    serial_write_string("[RENDERER] Inicializado\n");
}

void renderer_clear(uint32_t color) {
    fb_clear(color);
}

void renderer_draw_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t color) {
    draw_rect(x, y, w, h, color);
}

void renderer_draw_char(char c, uint32_t x, uint32_t y, uint32_t color) {
    fb_draw_char(c, x, y, color);
}

void renderer_draw_string(const char* str, uint32_t x, uint32_t y, uint32_t color) {
    fb_write_string(str, x, y, color);
}

void renderer_draw_rounded_rect(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t radius, uint32_t color) {
    if (radius == 0 || w < 2*radius || h < 2*radius) {
        renderer_draw_rect(x, y, w, h, color);
        return;
    }
    renderer_draw_rect(x + radius, y, w - 2*radius, h, color);
    renderer_draw_rect(x, y + radius, w, h - 2*radius, color);
    for (uint32_t i = 0; i < radius; i++) {
        for (uint32_t j = 0; j < radius; j++) {
            if ((i+1)*(i+1) + (j+1)*(j+1) <= radius*radius) {
                renderer_draw_rect(x + i, y + j, 1, 1, color);
                renderer_draw_rect(x + w - i - 1, y + j, 1, 1, color);
                renderer_draw_rect(x + i, y + h - j - 1, 1, 1, color);
                renderer_draw_rect(x + w - i - 1, y + h - j - 1, 1, 1, color);
            }
        }
    }
}

void renderer_draw_shadow(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t offset, uint32_t color) {
    for (uint32_t i = 0; i < offset; i++) {
        uint32_t alpha = (offset - i) * ((color >> 24) & 0xFF) / offset;
        uint32_t shadow_color = (color & 0x00FFFFFF) | (alpha << 24);
        renderer_draw_rect(x + i, y + i, w, h, shadow_color);
    }
}

void renderer_draw_window_frame(window_t* win) {
    if (!win->visible || !win->active) return;
    
    // Sombra
    renderer_draw_shadow(win->x, win->y, win->width, win->height, 4, 0x44000000);
    
    // Borde exterior
    uint32_t border_color = win->focused ? 0x00AACCFF : 0x00888888;
    renderer_draw_rounded_rect(win->x - 2, win->y - 2, win->width + 4, win->height + 4, 6, border_color);
    
    // !!! NUNCA dibujar el fondo de la ventana aquí !!!
    
    // Barra de título
    renderer_draw_rounded_rect(win->x, win->y, win->width, 24, 4, win->title_color);
    renderer_draw_rect(win->x, win->y + 20, win->width, 4, win->title_color - 0x00222222);
    
    // Icono
    if (win->icon_draw) {
        win->icon_draw(win->x + 8, win->y + 4, win->focused);
    }
    
    // Título
    uint32_t title_x = win->x + (win->icon_draw ? 32 : 12);
    if (win->title) {
        renderer_draw_string(win->title, title_x, win->y + 8, 0x00FFFFFF);
    }
    
    // Botón cerrar (X)
    uint32_t btn_x = win->x + win->width - 24;
    uint32_t btn_y = win->y + 4;
    if (win->width >= 30) {
        renderer_draw_rounded_rect(btn_x, btn_y, 18, 18, 9, 0x00CC3333);
        renderer_draw_rect(btn_x + 4, btn_y + 4, 10, 10, 0x00FFFFFF);
        renderer_draw_string("X", btn_x + 6, btn_y + 5, 0x00000000);
    }
}

void renderer_draw_window_content(window_t* win) {
    // Obsoleta - el contenido lo dibuja app_manager
    (void)win;
}
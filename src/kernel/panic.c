/* VaskentOS v2.1.0 - Visual Panic (mejorado) */
#include <drivers/screen/fb.h>
#include <drivers/serial/serial.h>
#include <gui/renderer.h>
#include <kernel/panic.h>
#include <stdint.h>

/* Tamaño de la ventana de panic (centrada) */
#define PANIC_WIDTH  600
#define PANIC_HEIGHT 200

/* Colores opacos */
#define PANIC_BG       0xFFFF0000   // rojo
#define PANIC_BORDER   0xFFFFFFFF   // blanco
#define PANIC_TEXT     0xFFFFFFFF
#define PANIC_ERROR    0xFFFFFF00   // amarillo

void kpanic(const char* message) {
    /* Deshabilitar interrupciones */
    __asm__ volatile("cli");

    /* Log por serial */
    serial_write_string("[PANIC] ");
    serial_write_string(message);
    serial_write_string("\n");

    /* Limpiar toda la pantalla con fondo rojo (opaco) */
    renderer_clear(PANIC_BG);

    /* Coordenadas de la ventana de panic (centrada) */
    uint32_t screen_w = fb_get_width();
    uint32_t screen_h = fb_get_height();
    uint32_t win_x = (screen_w - PANIC_WIDTH) / 2;
    uint32_t win_y = (screen_h - PANIC_HEIGHT) / 2;

    /* Dibujar recuadro blanco con esquinas redondeadas (opcional, sin función extra) */
    renderer_draw_rect(win_x - 2, win_y - 2, PANIC_WIDTH + 4, PANIC_HEIGHT + 4, PANIC_BORDER);
    renderer_draw_rect(win_x, win_y, PANIC_WIDTH, PANIC_HEIGHT, PANIC_BG);

    /* Mensaje principal */
    renderer_draw_string("¡KERNEL PANIC!", win_x + 20, win_y + 30, PANIC_TEXT);
    renderer_draw_string("VaskentOS se ha detenido para proteger su PC.", win_x + 20, win_y + 60, PANIC_TEXT);

    /* Mensaje de error (resaltado) */
    renderer_draw_string("Error:", win_x + 20, win_y + 90, PANIC_ERROR);
    renderer_draw_string(message, win_x + 100, win_y + 90, PANIC_TEXT);

    /* Sugerencia */
    renderer_draw_string("Sugerencia: reinicie la máquina virtual o presione Ctrl+Alt+Supr.", win_x + 20, win_y + 130, PANIC_TEXT);

    /* Mostrar cambios inmediatamente */
    fb_flip();

    /* Bucle infinito con HLT (ahorra energía) */
    for (;;) {
        __asm__ volatile("hlt");
    }
}
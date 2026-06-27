/* VaskentOS v2.3.0 - kernel.c (completo y funcional) */
#include <stdint.h>
#include <apps/app_manager.h>
#include <apps/terminal.h>
#include <apps/explorer.h>
#include <cpu/idt.h>
#include <cpu/irq.h>
#include <cpu/pic.h>
#include <cpu/timer.h>
#include <drivers/disk/ata.h>
#include <drivers/keyboard/keyboard.h>
#include <drivers/mouse/mouse.h>
#include <drivers/screen/fb.h>
#include <drivers/serial/serial.h>
#include <events/events.h>
#include <gui/cursor/cursor.h>
#include <gui/window/window_manager.h>
#include <gui/desktop.h>
#include <gui/dirty.h>
#include <gui/start_menu.h>
#include <kernel/multiboot.h>
#include <libc/malloc.h>
#include <memory/pmm.h>
#include <shell/shell.h>
#include <fs/fat32.h>

#define MULTIBOOT1_MAGIC  0x2BADB002
#define HEAP_START        0x00300000
#define HEAP_SIZE         0x00400000
#define RESERVED_END      (HEAP_START + HEAP_SIZE)

static int redraw_needed = 1;
static int is_dragging = 0;

/* ============================================================
 * FUNCIÓN PRINCIPAL
 * ============================================================ */

void kernel_main(uint32_t magic, multiboot_info_t* mbi) {
    serial_initialize();
    serial_write_string("[KERNEL] Arrancando VaskentOS v2.3.0\n");

    if (magic != MULTIBOOT1_MAGIC || mbi == 0) {
        serial_write_string("[KERNEL] PANIC: Multiboot invalido\n");
        for (;;);
    }

    /* ---- Framebuffer ---- */
    fb_init((uint32_t)mbi->framebuffer_addr,
            mbi->framebuffer_width,
            mbi->framebuffer_height,
            mbi->framebuffer_pitch);
    fb_clear(0xFF1A1A2E);

    /* ---- Memoria ---- */
    uint32_t mem_size = (mbi->mem_lower + mbi->mem_upper) * 1024;
    pmm_init((size_t)mem_size, 0x200000);
    if (mem_size > RESERVED_END)
        pmm_mark_region_free(RESERVED_END, mem_size - RESERVED_END);
    kmalloc_init(HEAP_START, HEAP_SIZE);

    /* ---- CPU e interrupciones ---- */
    pic_remap();
    idt_initialize();
    irq_initialize();
    timer_initialize(100);
    keyboard_init();
    mouse_init();
    cursor_init();
    ata_init();
    fat32_init();

    /* ---- Sistema de eventos ---- */
    sys_events_init();

    /* ---- Window Manager ---- */
    window_manager_init();

    /* ---- Aplicaciones ---- */
    app_manager_init();
    app_register(&terminal_app);
    app_register(&explorer_app);

    /* ---- Escritorio ---- */
    desktop_init();
    start_menu_init();
    dirty_init();
    window_manager_redraw_all();
    fb_flip();

    /* ---- Shell ---- */
    shell_initialize();
    __asm__ volatile("sti");

    /* ---- Variables del bucle ---- */
    int32_t mouse_x = 0, mouse_y = 0;
    uint8_t left_pressed = 0, last_left = 0;
    int cursor_moved = 0;
    redraw_needed = 1;

    system_status_t status = {
        .cpu_usage = 0,
        .mem_used = 128,
        .mem_total = 512,
        .disk_free = 2048,
        .uptime_seconds = 0,
        .has_focus = 1,
    };
    uint32_t last_status_update = 0;

    /* ============================================================
     * BUCLE PRINCIPAL
     * ============================================================ */
    for (;;) {
        /* ----- 1. PROCESAR EVENTOS DEL SISTEMA (TECLADO + MOUSE) ----- */
        sys_event_t ev;
        while (sys_events_poll(&ev)) {
            switch (ev.type) {
                case EVENT_SYS_KEY_DOWN:
                    if (window_manager_get_focused() == term_get_window() &&
                        term_get_window()->visible) {
                        if (ev.data.key.ascii) {
                            shell_handle_character(ev.data.key.ascii);
                            redraw_needed = 1;
                        }
                    }
                    break;

                case EVENT_SYS_MOUSE_MOVE:
                    /* ACTUALIZAR POSICIÓN DEL MOUSE AQUÍ */
                    mouse_x = ev.data.mouse.x;
                    mouse_y = ev.data.mouse.y;
                    cursor_moved = 1;
                    break;

                case EVENT_SYS_WINDOW_OPEN:
                case EVENT_SYS_WINDOW_CLOSE:
                case EVENT_SYS_WINDOW_FOCUS:
                case EVENT_SYS_WINDOW_BLUR:
                case EVENT_SYS_WINDOW_MINIMIZE:
                case EVENT_SYS_WINDOW_MAXIMIZE:
                case EVENT_SYS_WINDOW_RESTORE:
                    redraw_needed = 1;
                    break;

                case EVENT_SYS_START_MENU_OPEN:
                case EVENT_SYS_START_MENU_CLOSE:
                    redraw_needed = 1;
                    break;

                default:
                    break;
            }
        }

        /* ----- 2. ACTUALIZAR APLICACIONES ----- */
        app_manager_update();

        /* ----- 3. MANEJAR MOUSE (CLIC Y ARRASTRE) ----- */
        left_pressed = mouse_left();

        if (left_pressed && !last_left) {
            /* Verificar clic en escritorio (taskbar, iconos, menú) */
            if (desktop_handle_click(mouse_x, mouse_y)) {
                redraw_needed = 1;
            } else {
                /* Verificar clic en una ventana */
                window_t* clicked_win = window_manager_get_window_at(mouse_x, mouse_y);
                if (clicked_win) {
                    window_manager_handle_click(mouse_x, mouse_y, 1);
                    window_manager_send_click(clicked_win, mouse_x, mouse_y);
                    redraw_needed = 1;
                }
            }
        }

        /* Arrastre de ventanas */
        int moved = window_manager_handle_drag(mouse_x, mouse_y, left_pressed);
        if (moved) {
            if (!is_dragging) {
                is_dragging = 1;
            }
            redraw_needed = 1;
        }

        /* Fin de arrastre */
        if (!left_pressed && last_left && is_dragging) {
            is_dragging = 0;
            redraw_needed = 1;
        } else if (!left_pressed && last_left && !is_dragging) {
            window_manager_handle_release();
        }

        last_left = left_pressed;

        /* ----- 4. ACTUALIZAR STATUS BAR (cada 1 segundo) ----- */
        uint32_t current_ticks = timer_get_ticks();
        if (current_ticks - last_status_update > 100) {
            status.uptime_seconds = current_ticks / 100;
            desktop_update_system_status(&status);
            last_status_update = current_ticks;
            redraw_needed = 1;
        }

        /* ----- 5. REDIBUJADO COMPLETO (con todos los elementos) ----- */
        if (redraw_needed && !is_dragging) {
            cursor_invalidate();
            desktop_draw();              /* Fondo + iconos + taskbar + menú */
            window_manager_draw();       /* Marcos de ventanas */
            app_manager_draw_all();      /* Contenido de apps (terminal, explorer) */
            cursor_set_position(mouse_x, mouse_y);
            cursor_draw();
            redraw_needed = 0;
            cursor_moved = 0;
            fb_flip();
        } else if (cursor_moved && !is_dragging) {
            cursor_set_position(mouse_x, mouse_y);
            cursor_draw();
            cursor_moved = 0;
            fb_flip();
        } else if (is_dragging) {
            cursor_invalidate();
            desktop_draw();
            window_manager_draw();
            app_manager_draw_all();
            cursor_set_position(mouse_x, mouse_y);
            cursor_draw();
            fb_flip();
        }

        /* ----- 6. DORMIR ----- */
        __asm__ volatile("hlt");
    }
}
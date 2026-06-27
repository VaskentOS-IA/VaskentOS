/*
 * VaskentOS v2.3.0 - Escritorio con eventos integrados
 */

#include <gui/desktop.h>
#include <gui/renderer.h>
#include <gui/window/window_manager.h>
#include <gui/dirty.h>
#include <gui/start_menu.h>
#include <events/events.h>
#include <apps/terminal.h>
#include <apps/explorer.h>
#include <drivers/screen/fb.h>
#include <cpu/timer.h>
#include <libc/string.h>

/* ===== ESTADO GLOBAL ===== */

static desktop_icon_t icons[] = {
    {
        .name = "Terminal",
        .label = "TERM",
        .app = &terminal_app,
        .x = 0, .y = 0,
        .active = 0,
        .draw_icon = NULL,
    },
    {
        .name = "Explorador",
        .label = "FILE",
        .app = &explorer_app,
        .x = 0, .y = 0,
        .active = 0,
        .draw_icon = NULL,
    },
};

static int icon_count = sizeof(icons) / sizeof(desktop_icon_t);

static system_status_t current_status = {
    .cpu_usage = 0,
    .mem_used = 128,
    .mem_total = 512,
    .disk_free = 2048,
    .uptime_seconds = 0,
    .has_focus = 1,
};

static uint32_t frame_counter = 0;
static const desktop_icon_t* last_clicked = NULL;

/* ============================================================
 * FUNCIONES AUXILIARES
 * ============================================================ */

static void format_uint32(char* buf, uint32_t value, uint32_t width) {
    char tmp[16];
    int i = 0;
    do {
        tmp[i++] = '0' + (value % 10);
        value /= 10;
    } while (value > 0);
    while (i < (int)width) tmp[i++] = ' ';
    for (int j = 0; j < i; j++) buf[j] = tmp[i - 1 - j];
    buf[i] = '\0';
}

static uint8_t pulse_intensity(uint32_t phase) {
    uint32_t cycle = 60;
    uint32_t pos = (frame_counter + phase) % cycle;
    if (pos < 30)
        return 100 + (pos * 155 / 30);
    else
        return 255 - ((pos - 30) * 155 / 30);
}

static void draw_pulsing_border(uint32_t x, uint32_t y, uint32_t w, uint32_t h,
                                uint8_t intensity, uint32_t color) {
    renderer_draw_rect(x, y, w, 2, (color & 0xFFFFFF00) | intensity);
    renderer_draw_rect(x, y, 2, h, (color & 0xFFFFFF00) | intensity);
}

/* ============================================================
 * LAYOUT
 * ============================================================ */

static void layout_icons(void) {
    uint32_t x = ICON_MARGIN_LEFT;
    uint32_t y = ICON_MARGIN_TOP;
    for (int i = 0; i < icon_count; i++) {
        icons[i].x = x;
        icons[i].y = y;
        x += ICON_SPACING;
        if ((i + 1) % ICONS_PER_ROW == 0) {
            x = ICON_MARGIN_LEFT;
            y += ICON_SIZE + 40;
        }
    }
}

/* ============================================================
 * DIBUJO: FONDO
 * ============================================================ */

static void draw_desktop_background(void) {
    uint32_t w = fb_get_width();
    uint32_t h = fb_get_height();
    renderer_clear(DESKTOP_BG_COLOR);
    for (uint32_t y = 0; y < h; y += 4) {
        renderer_draw_rect(0, y, w, 1, 0x0A0A1A);
    }
    uint32_t divider_x = ICON_MARGIN_LEFT - 12;
    renderer_draw_rect(divider_x, ICON_MARGIN_TOP - 20, 1,
                       h - TASKBAR_HEIGHT - ICON_MARGIN_TOP + 20,
                       DESKTOP_ACCENT_PRIMARY);
}

/* ============================================================
 * DIBUJO: ICONOS
 * ============================================================ */

static void draw_generic_icon(uint32_t x, uint32_t y, const char* symbol, uint8_t active) {
    renderer_draw_rect(x + 2, y + 2, ICON_SIZE, ICON_SIZE, 0x15000000);
    uint32_t bg_color = active ? 0x44222255 : 0x22111133;
    renderer_draw_rounded_rect(x, y, ICON_SIZE, ICON_SIZE, 6, bg_color);
    if (active) {
        uint8_t intensity = pulse_intensity(0);
        draw_pulsing_border(x, y, ICON_SIZE, ICON_SIZE, intensity, DESKTOP_ACCENT_PRIMARY);
    } else {
        renderer_draw_rect(x, y, ICON_SIZE, 1, DESKTOP_MUTED_TEXT);
        renderer_draw_rect(x, y, 1, ICON_SIZE, DESKTOP_MUTED_TEXT);
    }
    renderer_draw_string(symbol, x + 20, y + 14, DESKTOP_ACCENT_PRIMARY);
}

static void draw_desktop_icons(void) {
    for (int i = 0; i < icon_count; i++) {
        desktop_icon_t* icon = &icons[i];
        if (icon->draw_icon) {
            icon->draw_icon(icon->x, icon->y, icon->active);
        } else {
            const char* symbol = (i == 0) ? "[T]" : "[F]";
            draw_generic_icon(icon->x, icon->y, symbol, icon->active);
        }
        uint32_t text_x = icon->x + (ICON_SIZE / 2) - 12;
        uint32_t text_y = icon->y + ICON_SIZE + 6;
        uint32_t text_color = icon->active ? DESKTOP_ACCENT_PRIMARY : DESKTOP_MUTED_TEXT;
        renderer_draw_string(icon->label, text_x, text_y, text_color);
    }
}

/* ============================================================
 * DIBUJO: STATUS BAR
 * ============================================================ */

static void draw_status_bar(void) {
    uint32_t screen_w = fb_get_width();
    uint32_t panel_w = 300;
    uint32_t panel_h = STATUS_BAR_HEIGHT;
    uint32_t panel_x = screen_w - panel_w - 8;
    uint32_t panel_y = 8;

    renderer_draw_rounded_rect(panel_x - 4, panel_y - 4, panel_w + 8, panel_h + 8, 4, TASKBAR_COLOR);
    renderer_draw_rect(panel_x - 4, panel_y - 4, panel_w + 8, 1, TASKBAR_BORDER);

    uint32_t text_x = panel_x + 8;
    uint32_t text_y = panel_y + 6;

    /* Hora del sistema (usando timer) */
    uint32_t ticks = timer_get_ticks();
    uint32_t seconds = ticks / 100;
    uint32_t minutes = seconds / 60;
    uint32_t hours = minutes / 60;
    seconds %= 60;
    minutes %= 60;

    char time_str[16];
    time_str[0] = '0' + (hours / 10);
    time_str[1] = '0' + (hours % 10);
    time_str[2] = ':';
    time_str[3] = '0' + (minutes / 10);
    time_str[4] = '0' + (minutes % 10);
    time_str[5] = ':';
    time_str[6] = '0' + (seconds / 10);
    time_str[7] = '0' + (seconds % 10);
    time_str[8] = '\0';
    renderer_draw_string(time_str, text_x, text_y, DESKTOP_TEXT_COLOR);

    text_x += 90;

    /* CPU Usage */
    uint32_t cpu_color = (current_status.cpu_usage > 70) ? DESKTOP_ACCENT_SECONDARY : DESKTOP_ACCENT_PRIMARY;
    char cpu_str[12];
    cpu_str[0] = 'C'; cpu_str[1] = 'P'; cpu_str[2] = 'U'; cpu_str[3] = ':';
    format_uint32(cpu_str + 4, current_status.cpu_usage, 3);
    cpu_str[7] = '%'; cpu_str[8] = '\0';
    renderer_draw_string(cpu_str, text_x, text_y, cpu_color);

    text_x += 85;

    /* RAM Usage */
    uint32_t mem_percent = (current_status.mem_used * 100) / current_status.mem_total;
    uint32_t mem_color = (mem_percent > 80) ? DESKTOP_ACCENT_SECONDARY : DESKTOP_ACCENT_PRIMARY;
    char mem_str[16];
    mem_str[0] = 'R'; mem_str[1] = 'A'; mem_str[2] = 'M'; mem_str[3] = ':';
    format_uint32(mem_str + 4, mem_percent, 3);
    mem_str[7] = '%'; mem_str[8] = '\0';
    renderer_draw_string(mem_str, text_x, text_y, mem_color);
}

/* ============================================================
 * DIBUJO: TASKBAR
 * ============================================================ */

static void draw_taskbar(void) {
    uint32_t screen_w = fb_get_width();
    uint32_t screen_h = fb_get_height();
    uint32_t taskbar_y = screen_h - TASKBAR_HEIGHT;

    renderer_draw_rect(0, taskbar_y, screen_w, TASKBAR_HEIGHT, TASKBAR_COLOR);
    renderer_draw_rect(0, taskbar_y, screen_w, 1, TASKBAR_BORDER);

    /* Botón "V" (menú de inicio) */
    uint32_t start_btn_w = 44;
    uint32_t start_btn_h = TASKBAR_HEIGHT - 8;
    uint32_t start_btn_x = 6;
    uint32_t start_btn_y = taskbar_y + 4;

    uint32_t start_color = (pulse_intensity(30) > 180) ? 0xFF333377 : 0xFF222244;
    renderer_draw_rounded_rect(start_btn_x, start_btn_y, start_btn_w, start_btn_h, 4, start_color);
    renderer_draw_string("V", start_btn_x + 14, start_btn_y + 8, DESKTOP_ACCENT_PRIMARY);

    /* Ventanas abiertas */
    uint32_t win_count = window_manager_count();
    uint32_t max_buttons = (screen_w - 80) / 140;
    if (win_count > max_buttons) win_count = max_buttons;

    uint32_t btn_x = start_btn_x + start_btn_w + 20;
    for (uint32_t i = 0; i < win_count; i++) {
        window_t* win = (window_t*)window_manager_get(i);
        if (!win) continue;
        uint32_t btn_w = 130;
        if (btn_x + btn_w > screen_w - 20) break;
        int has_focus = (win == window_manager_get_focused());
        uint32_t btn_color = has_focus ? 0xFF444466 : 0xFF333344;
        renderer_draw_rounded_rect(btn_x, start_btn_y, btn_w, start_btn_h, 4, btn_color);
        if (has_focus) {
            renderer_draw_rect(btn_x, start_btn_y, btn_w, 1, DESKTOP_ACCENT_PRIMARY);
            renderer_draw_rect(btn_x, start_btn_y, 1, start_btn_h, DESKTOP_ACCENT_PRIMARY);
        }
        btn_x += btn_w + 8;
    }
}

/* ============================================================
 * FUNCIONES PÚBLICAS
 * ============================================================ */

void desktop_init(void) {
    layout_icons();
    /* Asignar funciones de dibujo de iconos desde las apps */
    if (terminal_app.draw_icon) {
        icons[0].draw_icon = terminal_app.draw_icon;
    }
    if (explorer_app.draw_icon) {
        icons[1].draw_icon = explorer_app.draw_icon;
    }
    /* Inicializar menú de inicio */
    start_menu_init();
    serial_write_string("[DESKTOP] Inicializado\n");
}

void desktop_draw(void) {
    fb_reset_clip_rect();
    draw_desktop_background();
    draw_desktop_icons();
    draw_status_bar();
    draw_taskbar();
    /* Dibujar menú de inicio encima de todo */
    start_menu_draw();
    frame_counter++;
}

int desktop_handle_click(uint32_t x, uint32_t y) {
    uint32_t screen_h = fb_get_height();
    uint32_t taskbar_y = screen_h - TASKBAR_HEIGHT;

    /* Primero: verificar si el clic fue en el menú de inicio */
    if (start_menu_handle_click(x, y)) {
        return 1;  /* Clic consumido por el menú */
    }

    /* Clic en taskbar (solo si el menú no lo consumió) */
    if (y >= taskbar_y) {
        /* Botón "V" (abrir/cerrar menú de inicio) */
        if (x >= 6 && x <= 50 && y >= taskbar_y + 4 && y <= screen_h - 4) {
            if (start_menu_is_open()) {
                start_menu_close();
            } else {
                start_menu_open();
            }
            return 1;
        }
        /* Otros clics en la taskbar (ventanas, etc.) */
        sys_events_push_type(EVENT_SYS_TASKBAR_CLICK);
        return 1;
    }

    /* Clic en iconos del escritorio */
    for (int i = 0; i < icon_count; i++) {
        desktop_icon_t* icon = &icons[i];
        if (x >= icon->x && x <= icon->x + ICON_SIZE &&
            y >= icon->y && y <= icon->y + ICON_SIZE + 30) {
            last_clicked = icon;
            /* Emitir evento de lanzamiento de app */
            sys_events_push_app_event(EVENT_SYS_APP_LAUNCH, icon->name, icon->app);
            return 1;
        }
    }

    /* Clic en el escritorio (fondo) */
    sys_events_push_type(EVENT_SYS_DESKTOP_CLICK);
    return 0;
}

void desktop_update_system_status(const system_status_t* status) {
    if (status) {
        current_status = *status;
    }
}

void desktop_set_icon_active(int icon_index, uint8_t active) {
    if (icon_index >= 0 && icon_index < icon_count) {
        icons[icon_index].active = active;
    }
}

const desktop_icon_t* desktop_get_clicked_icon(void) {
    return last_clicked;
}
/*
 * VaskentOS v2.3.0 - Escritorio con eventos integrados
 */

#ifndef VASKENTOS_DESKTOP_H
#define VASKENTOS_DESKTOP_H

#include <stdint.h>

/* ===== COLORES ===== */
#define DESKTOP_BG_COLOR        0xFF0A0A1A
#define DESKTOP_ACCENT_PRIMARY  0xFF7FE0B4
#define DESKTOP_ACCENT_SECONDARY 0xFFC4A747
#define DESKTOP_TEXT_COLOR      0xFFD4D4D8
#define DESKTOP_MUTED_TEXT      0xFF6B7280
#define TASKBAR_COLOR           0xFF1A1A2E
#define TASKBAR_BORDER          0xFF2A2A44

/* ===== DIMENSIONES ===== */
#define TASKBAR_HEIGHT          40
#define STATUS_BAR_HEIGHT       36
#define ICON_SIZE               56
#define ICON_SPACING            100
#define ICON_MARGIN_LEFT        48
#define ICON_MARGIN_TOP         52
#define ICONS_PER_ROW           5

/* ===== ESTRUCTURA DE DATOS: ICONO ===== */
typedef struct {
    const char* name;
    const char* label;
    void* app;              /* app_t* */
    uint32_t x;
    uint32_t y;
    uint8_t active;         /* 1 si la ventana está abierta */
    void (*draw_icon)(uint32_t x, uint32_t y, uint8_t active);
} desktop_icon_t;

/* ===== ESTRUCTURA: ESTADO DEL SISTEMA ===== */
typedef struct {
    uint8_t cpu_usage;
    uint32_t mem_used;
    uint32_t mem_total;
    uint32_t disk_free;
    uint32_t uptime_seconds;
    uint8_t has_focus;
} system_status_t;

/* ===== FUNCIONES PÚBLICAS ===== */
void desktop_init(void);
void desktop_draw(void);
int desktop_handle_click(uint32_t x, uint32_t y);
void desktop_update_system_status(const system_status_t* status);
void desktop_set_icon_active(int icon_index, uint8_t active);
const desktop_icon_t* desktop_get_clicked_icon(void);

#endif
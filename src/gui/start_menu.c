#include <gui/start_menu.h>
#include <gui/renderer.h>
#include <gui/desktop.h>
#include <gui/window/window_manager.h>
#include <gui/window/window.h>
#include <events/events.h>
#include <drivers/screen/fb.h>
#include <apps/terminal.h>
#include <apps/explorer.h>
#include <libc/string.h>

#define MENU_WIDTH          220
#define MENU_HEIGHT         280
#define MENU_PADDING        12
#define MENU_ITEM_HEIGHT    32
#define MENU_TITLE_HEIGHT   44
#define MENU_SEPARATOR      2
#define MENU_BG_COLOR       0xFF1A1A2E
#define MENU_BORDER_COLOR   0xFF2A2A44
#define MENU_ITEM_HOVER     0xFF2A2A55
#define MENU_TEXT_COLOR     0xFFD4D4D8
#define MENU_ACCENT_COLOR   0xFF7FE0B4

static uint8_t menu_open = 0;
static uint32_t menu_x = 0;
static uint32_t menu_y = 0;
static int selected_index = -1;

typedef struct {
    const char* label;
    const char* icon;
    void (*action)(void);
} menu_item_t;

/* Acciones del menú */
static void menu_action_terminal(void) {
    if (terminal_app.window) {
        if (window_manager_is_registered(terminal_app.window)) {
            terminal_app.window->visible = 1;
            window_manager_bring_to_front(terminal_app.window);
        } else {
            window_manager_add(terminal_app.window);
            window_manager_bring_to_front(terminal_app.window);
        }
    }
    start_menu_close();
}

static void menu_action_explorer(void) {
    if (explorer_app.window) {
        if (window_manager_is_registered(explorer_app.window)) {
            explorer_app.window->visible = 1;
            window_manager_bring_to_front(explorer_app.window);
        } else {
            window_manager_add(explorer_app.window);
            window_manager_bring_to_front(explorer_app.window);
        }
    }
    start_menu_close();
}

static void menu_action_about(void) {
    term_write_string("\nVaskentOS v2.3.0 - Desktop Experience Update\n");
    term_write_string("Sistema operativo de 32 bits para x86\n");
    term_write_string("Compilado con i686-elf-gcc\n\n");
    start_menu_close();
}

static void menu_action_shutdown(void) {
    sys_events_push_type(EVENT_SYS_SHUTDOWN);
    start_menu_close();
}

static void menu_action_reboot(void) {
    sys_events_push_type(EVENT_SYS_REBOOT);
    start_menu_close();
}

static menu_item_t menu_items[] = {
    {"Terminal",   "📟", menu_action_terminal},
    {"Explorador", "📁", menu_action_explorer},
    {NULL, NULL, NULL},  /* Separador */
    {"Acerca de",  "ℹ️", menu_action_about},
    {"Apagar",     "⚡", menu_action_shutdown},
    {"Reiniciar",  "🔄", menu_action_reboot},
};

static int menu_item_count = sizeof(menu_items) / sizeof(menu_item_t);

/* ============================================================
 * FUNCIONES INTERNAS
 * ============================================================ */

static void draw_menu(void) {
    if (!menu_open) return;

    uint32_t screen_h = fb_get_height();
    uint32_t taskbar_y = screen_h - TASKBAR_HEIGHT;

    menu_x = 6;
    menu_y = taskbar_y - MENU_HEIGHT - 4;
    if ((int)menu_y < 0) menu_y = 0;

    /* Fondo del menú */
    renderer_draw_rounded_rect(menu_x, menu_y, MENU_WIDTH, MENU_HEIGHT, 8, MENU_BG_COLOR);
    renderer_draw_rect(menu_x, menu_y, MENU_WIDTH, 1, MENU_BORDER_COLOR);
    renderer_draw_rect(menu_x, menu_y, 1, MENU_HEIGHT, MENU_BORDER_COLOR);
    renderer_draw_rect(menu_x + MENU_WIDTH - 1, menu_y, 1, MENU_HEIGHT, MENU_BORDER_COLOR);
    renderer_draw_rect(menu_x, menu_y + MENU_HEIGHT - 1, MENU_WIDTH, 1, MENU_BORDER_COLOR);

    /* Título "VaskentOS" */
    renderer_draw_string("VaskentOS", menu_x + MENU_PADDING, menu_y + 10, MENU_ACCENT_COLOR);
    renderer_draw_rect(menu_x + MENU_PADDING, menu_y + MENU_TITLE_HEIGHT - 4,
                       MENU_WIDTH - MENU_PADDING * 2, 1, MENU_BORDER_COLOR);

    /* Ítems del menú */
    uint32_t y = menu_y + MENU_TITLE_HEIGHT + 4;
    for (int i = 0; i < menu_item_count; i++) {
        if (menu_items[i].label == NULL) {
            renderer_draw_rect(menu_x + MENU_PADDING + 8, y + 4,
                               MENU_WIDTH - MENU_PADDING * 2 - 16, 1, MENU_BORDER_COLOR);
            y += 12;
            continue;
        }

        uint32_t item_color = (i == selected_index) ? MENU_ITEM_HOVER : MENU_BG_COLOR;
        renderer_draw_rect(menu_x + 4, y, MENU_WIDTH - 8, MENU_ITEM_HEIGHT, item_color);

        renderer_draw_string(menu_items[i].icon, menu_x + MENU_PADDING + 4, y + 8, MENU_TEXT_COLOR);
        renderer_draw_string(menu_items[i].label, menu_x + MENU_PADDING + 32, y + 8, MENU_TEXT_COLOR);

        y += MENU_ITEM_HEIGHT + 2;
    }
}

/* ============================================================
 * FUNCIONES PÚBLICAS
 * ============================================================ */

void start_menu_init(void) {
    menu_open = 0;
    selected_index = -1;
}

void start_menu_draw(void) {
    draw_menu();
}

int start_menu_handle_click(uint32_t x, uint32_t y) {
    if (!menu_open) return 0;

    if (x < menu_x || x > menu_x + MENU_WIDTH ||
        y < menu_y || y > menu_y + MENU_HEIGHT) {
        start_menu_close();
        return 1;
    }

    uint32_t item_y = menu_y + MENU_TITLE_HEIGHT + 4;
    for (int i = 0; i < menu_item_count; i++) {
        if (menu_items[i].label == NULL) {
            item_y += 12;
            continue;
        }
        if (x >= menu_x + 4 && x <= menu_x + MENU_WIDTH - 8 &&
            y >= item_y && y <= item_y + MENU_ITEM_HEIGHT) {
            if (menu_items[i].action) {
                menu_items[i].action();
            }
            return 1;
        }
        item_y += MENU_ITEM_HEIGHT + 2;
    }

    return 1;
}

void start_menu_open(void) {
    menu_open = 1;
    selected_index = -1;
    sys_events_push_type(EVENT_SYS_START_MENU_OPEN);
}

void start_menu_close(void) {
    menu_open = 0;
    selected_index = -1;
    sys_events_push_type(EVENT_SYS_START_MENU_CLOSE);
}

uint8_t start_menu_is_open(void) {
    return menu_open;
}
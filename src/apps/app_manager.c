/* VaskentOS v2.2.0 - app_manager.c */
#include <apps/app_manager.h>
#include <apps/terminal.h>
#include <drivers/serial/serial.h>
#include <libc/string.h>

static app_t* apps[MAX_APPS];
static uint32_t app_count = 0;

void app_manager_init(void) {
    app_count = 0;
    for (uint32_t i = 0; i < MAX_APPS; i++) {
        apps[i] = 0;
    }
    serial_write_string("[APP_MGR] Inicializado\n");
}

void app_register(app_t* app) {
    if (!app || app_count >= MAX_APPS) return;
    apps[app_count++] = app;
    serial_write_string("[APP_MGR] Registrada: ");
    serial_write_string(app->name);
    serial_write_string("\n");
    if (app->init) {
        app->init();
    }
}

void app_manager_update(void) {
    for (uint32_t i = 0; i < app_count; i++) {
        if (apps[i] && apps[i]->update) {
            apps[i]->update();
        }
    }
}

void app_manager_draw_all(void) {
    for (uint32_t i = 0; i < app_count; i++) {
        app_t* app = apps[i];
        if (app && app->draw && app->window && app->window->visible) {
            app->draw();
        }
    }
}

uint32_t app_manager_get_count(void) {
    return app_count;
}

app_t* app_manager_get(uint32_t index) {
    if (index >= app_count) return 0;
    return apps[index];
}
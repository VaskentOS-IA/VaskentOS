/* VaskentOS v2.2.0 - app_manager.h */
#ifndef APP_MANAGER_H
#define APP_MANAGER_H

#include <apps/app.h>
#include <stdint.h>

#define MAX_APPS 16

void app_manager_init(void);
void app_register(app_t* app);
void app_manager_update(void);
void app_manager_draw_all(void);
uint32_t app_manager_get_count(void);
app_t* app_manager_get(uint32_t index);

#endif
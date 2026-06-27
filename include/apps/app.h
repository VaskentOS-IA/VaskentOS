/* VaskentOS v2.2.0 - app.h */
#ifndef APP_H
#define APP_H

#include <gui/window/window.h>
#include <stdint.h>

typedef struct app_s {
    const char* name;
    void (*init)(void);
    void (*update)(void);
    void (*draw)(void);
    void (*draw_icon)(uint32_t x, uint32_t y, uint8_t active);
    window_t* window;
} app_t;

#endif
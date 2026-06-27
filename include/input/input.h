/* VaskentOS v2.1.0 - Input Manager (eventos mejorados) */
#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

typedef enum {
    EVENT_KEY_DOWN,
    EVENT_KEY_UP,
    EVENT_MOUSE_MOVE,
    EVENT_MOUSE_BUTTON_DOWN,
    EVENT_MOUSE_BUTTON_UP,
    EVENT_MOUSE_SCROLL
} event_type_t;

typedef struct {
    event_type_t type;
    uint32_t timestamp;   // ticks desde el arranque (cada tick = 10ms)
    union {
        struct {
            uint8_t scancode;
            char ascii;
        } key;
        struct {
            int32_t x, y;
            int8_t z;      // desplazamiento de la rueda
        } mouse;
        struct {
            uint8_t button; // 0=izquierdo, 1=derecho, 2=medio
        } mouse_button;
    };
} event_t;

void input_init(void);
void input_push_event(event_t ev);
int input_poll_event(event_t *ev);
void input_keyboard_handler(uint8_t scancode, char ascii, int is_pressed);
void input_mouse_handler(int32_t x, int32_t y, int8_t z, uint8_t buttons);

#endif
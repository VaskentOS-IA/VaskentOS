/* VaskentOS v2.1.0 - Input Manager Implementation */
#include <input/input.h>
#include <drivers/serial/serial.h>
#include <cpu/timer.h>
#include <hal/ports.h>
#include <libc/string.h>

#define EVENT_QUEUE_SIZE 128

static event_t event_queue[EVENT_QUEUE_SIZE];
static volatile uint32_t event_head = 0;
static volatile uint32_t event_tail = 0;

void input_init(void) {
    event_head = 0;
    event_tail = 0;
    serial_write_string("[INPUT] Inicializado\n");
}

static uint32_t input_get_timestamp(void) {
    return timer_get_ticks();
}

void input_push_event(event_t ev) {
    ev.timestamp = input_get_timestamp();
    uint32_t next = (event_head + 1) % EVENT_QUEUE_SIZE;
    if (next == event_tail) {
        serial_write_string("[INPUT] Event queue full, dropping event\n");
        return;
    }
    event_queue[event_head] = ev;
    event_head = next;
}

int input_poll_event(event_t *ev) {
    if (event_head == event_tail) return 0;
    *ev = event_queue[event_tail];
    event_tail = (event_tail + 1) % EVENT_QUEUE_SIZE;
    return 1;
}

void input_keyboard_handler(uint8_t scancode, char ascii, int is_pressed) {
    event_t ev;
    ev.type = is_pressed ? EVENT_KEY_DOWN : EVENT_KEY_UP;
    ev.key.scancode = scancode;
    ev.key.ascii = ascii;
    input_push_event(ev);
}

void input_mouse_handler(int32_t x, int32_t y, int8_t z, uint8_t buttons) {
    static uint8_t last_buttons = 0;
    // Movimiento
    event_t move_ev;
    move_ev.type = EVENT_MOUSE_MOVE;
    move_ev.mouse.x = x;
    move_ev.mouse.y = y;
    move_ev.mouse.z = z;
    input_push_event(move_ev);

    // Scroll
    if (z != 0) {
        event_t scroll_ev;
        scroll_ev.type = EVENT_MOUSE_SCROLL;
        scroll_ev.mouse.x = x;
        scroll_ev.mouse.y = y;
        scroll_ev.mouse.z = z;
        input_push_event(scroll_ev);
    }

    // Botones
    uint8_t changed = buttons ^ last_buttons;
    if (changed & 0x01) {
        event_t btn_ev;
        btn_ev.type = (buttons & 0x01) ? EVENT_MOUSE_BUTTON_DOWN : EVENT_MOUSE_BUTTON_UP;
        btn_ev.mouse_button.button = 0;
        input_push_event(btn_ev);
    }
    if (changed & 0x02) {
        event_t btn_ev;
        btn_ev.type = (buttons & 0x02) ? EVENT_MOUSE_BUTTON_DOWN : EVENT_MOUSE_BUTTON_UP;
        btn_ev.mouse_button.button = 1;
        input_push_event(btn_ev);
    }
    if (changed & 0x04) {
        event_t btn_ev;
        btn_ev.type = (buttons & 0x04) ? EVENT_MOUSE_BUTTON_DOWN : EVENT_MOUSE_BUTTON_UP;
        btn_ev.mouse_button.button = 2;
        input_push_event(btn_ev);
    }
    last_buttons = buttons;
}
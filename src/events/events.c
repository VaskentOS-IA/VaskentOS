#include <events/events.h>
#include <drivers/serial/serial.h>
#include <cpu/timer.h>

#define SYS_EVENT_QUEUE_SIZE 128

static sys_event_t event_queue[SYS_EVENT_QUEUE_SIZE];
static uint32_t event_head = 0;
static uint32_t event_tail = 0;
static uint32_t event_count = 0;
static uint8_t initialized = 0;

/* Suscriptores (callbacks) */
#define MAX_SUBSCRIBERS 32
typedef struct {
    sys_event_type_t type;
    sys_event_callback_t callback;
} subscriber_t;
static subscriber_t subscribers[MAX_SUBSCRIBERS];
static uint32_t subscriber_count = 0;

static uint32_t get_timestamp(void) {
    return timer_get_ticks();
}

/* ============================================================
 * FUNCIONES PRIVADAS
 * ============================================================ */
static void push_event(sys_event_t* ev) {
    if (!initialized) return;
    if (event_count >= SYS_EVENT_QUEUE_SIZE) {
        serial_write_string("[SYS_EVENTS] Cola llena!\n");
        return;
    }
    ev->timestamp = get_timestamp();
    event_queue[event_tail] = *ev;
    event_tail = (event_tail + 1) % SYS_EVENT_QUEUE_SIZE;
    event_count++;
}

/* ============================================================
 * FUNCIONES PÚBLICAS
 * ============================================================ */

void sys_events_init(void) {
    event_head = 0;
    event_tail = 0;
    event_count = 0;
    subscriber_count = 0;
    initialized = 1;
    serial_write_string("[SYS_EVENTS] Inicializado\n");
}

void sys_events_shutdown(void) {
    initialized = 0;
    serial_write_string("[SYS_EVENTS] Apagado\n");
}

void sys_events_push(sys_event_t* ev) {
    push_event(ev);
}

void sys_events_push_type(sys_event_type_t type) {
    sys_event_t ev;
    ev.type = type;
    push_event(&ev);
}

void sys_events_push_key(sys_event_type_t type, uint8_t scancode, char ascii) {
    sys_event_t ev;
    ev.type = type;
    ev.data.key.scancode = scancode;
    ev.data.key.ascii = ascii;
    ev.data.key.modifiers = 0;
    push_event(&ev);
}

void sys_events_push_mouse(sys_event_type_t type, int32_t x, int32_t y, uint8_t button) {
    sys_event_t ev;
    ev.type = type;
    ev.data.mouse.x = x;
    ev.data.mouse.y = y;
    ev.data.mouse.dx = 0;
    ev.data.mouse.dy = 0;
    ev.data.mouse.button = button;
    ev.data.mouse.pressed = 1;
    push_event(&ev);
}

void sys_events_push_window_event(sys_event_type_t type, window_t* win) {
    sys_event_t ev;
    ev.type = type;
    ev.data.window.window = win;
    if (win) {
        ev.data.window.x = win->x;
        ev.data.window.y = win->y;
        ev.data.window.width = win->width;
        ev.data.window.height = win->height;
    }
    push_event(&ev);
}

void sys_events_push_app_event(sys_event_type_t type, const char* name, void* data) {
    sys_event_t ev;
    ev.type = type;
    ev.data.app.app_name = name;
    ev.data.app.app_data = data;
    push_event(&ev);
}

int sys_events_poll(sys_event_t* ev) {
    if (!initialized) return 0;
    if (event_count == 0) return 0;
    *ev = event_queue[event_head];
    event_head = (event_head + 1) % SYS_EVENT_QUEUE_SIZE;
    event_count--;
    return 1;
}

int sys_events_wait(sys_event_t* ev) {
    while (event_count == 0) {
        __asm__ volatile("hlt");
    }
    return sys_events_poll(ev);
}

/* ============================================================
 * SUSCRIPTORES (callbacks)
 * ============================================================ */

void sys_events_subscribe(sys_event_type_t type, sys_event_callback_t callback) {
    if (subscriber_count >= MAX_SUBSCRIBERS) {
        serial_write_string("[SYS_EVENTS] Demasiados suscriptores\n");
        return;
    }
    subscribers[subscriber_count].type = type;
    subscribers[subscriber_count].callback = callback;
    subscriber_count++;
    serial_write_string("[SYS_EVENTS] Suscriptor añadido para tipo: ");
    serial_write_string("Tipo: ");
    serial_write_string(" (no se puede imprimir int directamente)\n");
   
}

void sys_events_unsubscribe(sys_event_type_t type, sys_event_callback_t callback) {
    for (uint32_t i = 0; i < subscriber_count; i++) {
        if (subscribers[i].type == type && subscribers[i].callback == callback) {
            for (uint32_t j = i; j < subscriber_count - 1; j++) {
                subscribers[j] = subscribers[j + 1];
            }
            subscriber_count--;
            return;
        }
    }
}

void sys_events_process_subscribers(void) {
    sys_event_t ev;
    while (sys_events_poll(&ev)) {
        for (uint32_t i = 0; i < subscriber_count; i++) {
            if (subscribers[i].type == ev.type || subscribers[i].type == (sys_event_type_t)0xFFF) {
                if (subscribers[i].callback) {
                    subscribers[i].callback(&ev);
                }
            }
        }
    }
}
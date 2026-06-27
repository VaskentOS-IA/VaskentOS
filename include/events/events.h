#ifndef EVENTS_H
#define EVENTS_H

#include <stdint.h>
#include <gui/window/window.h>

/* ============================================================
 * Tipos de eventos del sistema
 * ============================================================ */
typedef enum {
    /* ---- Eventos de entrada (input) ---- */
    EVENT_SYS_KEY_DOWN          = 0x100,
    EVENT_SYS_KEY_UP            = 0x101,
    EVENT_SYS_MOUSE_MOVE        = 0x102,
    EVENT_SYS_MOUSE_CLICK       = 0x103,
    EVENT_SYS_MOUSE_DOWN        = 0x104,
    EVENT_SYS_MOUSE_UP          = 0x105,

    /* ---- Eventos de ventanas ---- */
    EVENT_SYS_WINDOW_OPEN       = 0x200,
    EVENT_SYS_WINDOW_CLOSE      = 0x201,
    EVENT_SYS_WINDOW_FOCUS      = 0x202,
    EVENT_SYS_WINDOW_BLUR       = 0x203,
    EVENT_SYS_WINDOW_MINIMIZE   = 0x204,
    EVENT_SYS_WINDOW_MAXIMIZE   = 0x205,
    EVENT_SYS_WINDOW_RESTORE    = 0x206,
    EVENT_SYS_WINDOW_MOVE       = 0x207,
    EVENT_SYS_WINDOW_RESIZE     = 0x208,

    /* ---- Eventos de aplicaciones ---- */
    EVENT_SYS_APP_LAUNCH        = 0x300,
    EVENT_SYS_APP_CLOSE         = 0x301,
    EVENT_SYS_APP_UPDATE        = 0x302,

    /* ---- Eventos de la interfaz ---- */
    EVENT_SYS_TASKBAR_CLICK     = 0x400,
    EVENT_SYS_START_MENU_OPEN   = 0x401,
    EVENT_SYS_START_MENU_CLOSE  = 0x402,
    EVENT_SYS_DESKTOP_CLICK     = 0x403,

    /* ---- Eventos del sistema ---- */
    EVENT_SYS_SHUTDOWN          = 0x500,
    EVENT_SYS_REBOOT            = 0x501,
    EVENT_SYS_PANIC             = 0x502,
} sys_event_type_t;

/* ============================================================
 * Estructura de evento del sistema
 * ============================================================ */
typedef struct {
    sys_event_type_t type;
    uint32_t timestamp;
    union {
        /* Eventos de teclado */
        struct {
            uint8_t scancode;
            char ascii;
            uint8_t modifiers;
        } key;

        /* Eventos de mouse */
        struct {
            int32_t x;
            int32_t y;
            int32_t dx;
            int32_t dy;
            uint8_t button;
            uint8_t pressed;
        } mouse;

        /* Eventos de ventana */
        struct {
            window_t* window;
            uint32_t x;
            uint32_t y;
            uint32_t width;
            uint32_t height;
        } window;

        /* Eventos de aplicación */
        struct {
            const char* app_name;
            void* app_data;
        } app;

        /* Eventos de clic genérico */
        struct {
            uint32_t x;
            uint32_t y;
        } click;

        /* Eventos del sistema */
        struct {
            uint32_t code;
            const char* message;
        } system;
    } data;
} sys_event_t;

/* ============================================================
 * Funciones del sistema de eventos
 * ============================================================ */
void sys_events_init(void);
void sys_events_shutdown(void);

/* Enviar eventos */
void sys_events_push(sys_event_t* ev);
void sys_events_push_type(sys_event_type_t type);
void sys_events_push_key(sys_event_type_t type, uint8_t scancode, char ascii);
void sys_events_push_mouse(sys_event_type_t type, int32_t x, int32_t y, uint8_t button);
void sys_events_push_window_event(sys_event_type_t type, window_t* win);
void sys_events_push_app_event(sys_event_type_t type, const char* name, void* data);

/* Recibir eventos */
int sys_events_poll(sys_event_t* ev);
int sys_events_wait(sys_event_t* ev);

/* Suscriptores (callback) */
typedef void (*sys_event_callback_t)(sys_event_t* ev);
void sys_events_subscribe(sys_event_type_t type, sys_event_callback_t callback);
void sys_events_unsubscribe(sys_event_type_t type, sys_event_callback_t callback);
void sys_events_process_subscribers(void);

#endif
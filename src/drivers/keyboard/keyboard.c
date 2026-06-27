/* VaskentOS v2.3.0 - keyboard.c */
#include <drivers/keyboard/keyboard.h>
#include <cpu/irq.h>
#include <cpu/pic.h>
#include <hal/ports.h>
#include <drivers/serial/serial.h>
#include <events/events.h>

#define KEYBOARD_DATA_PORT 0x60
#define KEYBOARD_STATUS_PORT 0x64

static uint8_t shift_pressed = 0;

/* Mapa de teclado INLINE (no depende de keyboard_map.h) */
static const char keyboard_map[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0,
    '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

static uint8_t keyboard_read_scancode(void) {
    while (!(inb(KEYBOARD_STATUS_PORT) & 0x01)) {
        __asm__ volatile("hlt");
    }
    return inb(KEYBOARD_DATA_PORT);
}

static char scancode_to_ascii(uint8_t scancode) {
    if (scancode >= 0x80) return 0;
    char ascii = keyboard_map[scancode];

    if (shift_pressed) {
        switch (ascii) {
            case '1': return '!'; case '2': return '@';
            case '3': return '#'; case '4': return '$';
            case '5': return '%'; case '6': return '^';
            case '7': return '&'; case '8': return '*';
            case '9': return '('; case '0': return ')';
            case '-': return '_'; case '=': return '+';
            case '[': return '{'; case ']': return '}';
            case ';': return ':'; case '\'': return '"';
            case ',': return '<'; case '.': return '>';
            case '/': return '?';
            default:
                if (ascii >= 'a' && ascii <= 'z')
                    return ascii - 32;
                return ascii;
        }
    }
    return ascii;
}

static void handle_key_event(uint8_t scancode, uint8_t pressed) {
    char ascii = scancode_to_ascii(scancode);
    sys_event_type_t type = pressed ? EVENT_SYS_KEY_DOWN : EVENT_SYS_KEY_UP;
    sys_events_push_key(type, scancode, ascii);
}

void keyboard_handler(struct registers* regs) {
    (void)regs;
    uint8_t scancode = keyboard_read_scancode();
    uint8_t pressed = 1;

    if (scancode & 0x80) {
        pressed = 0;
        scancode &= 0x7F;
    }

    if (scancode == 0x2A || scancode == 0x36) {
        shift_pressed = pressed;
    }

    handle_key_event(scancode, pressed);
    pic_send_eoi(1);
}

void keyboard_init(void) {
    irq_install_handler(1, keyboard_handler);
    pic_clear_mask(1);
    serial_write_string("[KEYBOARD] Inicializado\n");
}
/* VaskentOS v2.3.0 - mouse.c */
#include <drivers/mouse/mouse.h>
#include <cpu/irq.h>
#include <cpu/pic.h>
#include <hal/ports.h>
#include <drivers/serial/serial.h>
#include <drivers/screen/fb.h>
#include <events/events.h>

#define MOUSE_DATA_PORT 0x60
#define MOUSE_STATUS_PORT 0x64
#define MOUSE_COMMAND_PORT 0x64

static int32_t mouse_x = 0;
static int32_t mouse_y = 0;
static uint8_t mouse_buttons = 0;

static void mouse_wait_write(void) {
    for (int i = 0; i < 1000; i++) {
        if ((inb(MOUSE_STATUS_PORT) & 0x02) == 0) return;
        __asm__ volatile("hlt");
    }
}

static void mouse_wait_read(void) {
    for (int i = 0; i < 1000; i++) {
        if (inb(MOUSE_STATUS_PORT) & 0x01) return;
        __asm__ volatile("hlt");
    }
}

static void mouse_write_command(uint8_t cmd) {
    mouse_wait_write();
    outb(MOUSE_COMMAND_PORT, 0xD4);
    mouse_wait_write();
    outb(MOUSE_DATA_PORT, cmd);
}

static uint8_t mouse_read_data(void) {
    mouse_wait_read();
    return inb(MOUSE_DATA_PORT);
}

static void mouse_process_packet(uint8_t status, uint8_t dx, uint8_t dy) {
    int8_t delta_x = (int8_t)dx;
    int8_t delta_y = (int8_t)dy;

    mouse_x += delta_x;
    mouse_y -= delta_y;

    if (mouse_x < 0) mouse_x = 0;
    if (mouse_y < 0) mouse_y = 0;
    if (mouse_x > (int32_t)fb_get_width()) mouse_x = fb_get_width();
    if (mouse_y > (int32_t)fb_get_height()) mouse_y = fb_get_height();

    mouse_buttons = status & 0x07;

    sys_event_t ev;
    ev.type = EVENT_SYS_MOUSE_MOVE;
    ev.data.mouse.x = mouse_x;
    ev.data.mouse.y = mouse_y;
    ev.data.mouse.dx = delta_x;
    ev.data.mouse.dy = -delta_y;
    ev.data.mouse.button = mouse_buttons;
    ev.data.mouse.pressed = 0;
    sys_events_push(&ev);
}

void mouse_handler(struct registers* regs) {
    (void)regs;
    static uint8_t packet[3];
    static int packet_index = 0;

    uint8_t status = inb(MOUSE_STATUS_PORT);
    if (!(status & 0x01)) {
        pic_send_eoi(12);
        return;
    }

    uint8_t data = inb(MOUSE_DATA_PORT);

    if (packet_index == 0) {
        if (!(data & 0x08)) {
            packet_index = 0;
            pic_send_eoi(12);
            return;
        }
        packet[0] = data;
        packet_index = 1;
    } else if (packet_index == 1) {
        packet[1] = data;
        packet_index = 2;
    } else if (packet_index == 2) {
        packet[2] = data;
        packet_index = 0;
        mouse_process_packet(packet[0], packet[1], packet[2]);
    }

    pic_send_eoi(12);
}

void mouse_init(void) {
    serial_write_string("[MOUSE] Inicializando...\n");

    /* Habilitar mouse */
    mouse_wait_write();
    outb(MOUSE_COMMAND_PORT, 0xA8);

    mouse_wait_write();
    outb(MOUSE_COMMAND_PORT, 0x20);
    mouse_wait_read();
    uint8_t status = inb(MOUSE_DATA_PORT);
    status |= 0x02;
    mouse_wait_write();
    outb(MOUSE_COMMAND_PORT, 0x60);
    mouse_wait_write();
    outb(MOUSE_DATA_PORT, status);

    mouse_write_command(0xF6);
    mouse_read_data();

    mouse_write_command(0xF4);
    mouse_read_data();

    irq_install_handler(12, mouse_handler);
    pic_clear_mask(12);

    serial_write_string("[MOUSE] OK\n");
}

uint8_t mouse_left(void) {
    return (mouse_buttons & 0x01) ? 1 : 0;
}

uint8_t mouse_right(void) {
    return (mouse_buttons & 0x02) ? 1 : 0;
}

uint8_t mouse_middle(void) {
    return (mouse_buttons & 0x04) ? 1 : 0;
}

int32_t mouse_get_x(void) {
    return mouse_x;
}

int32_t mouse_get_y(void) {
    return mouse_y;
}
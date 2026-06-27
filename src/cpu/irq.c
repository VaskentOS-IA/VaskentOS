/* VaskentOS v2.3.0 - irq.c */
#include <cpu/irq.h>
#include <cpu/pic.h>
#include <drivers/serial/serial.h>
#include <drivers/keyboard/keyboard.h>
#include <drivers/mouse/mouse.h>
#include <hal/ports.h>

#define IRQ_COUNT 16

static void (*irq_handlers[IRQ_COUNT])(struct registers*);

void irq_install_handler(uint8_t irq, void (*handler)(struct registers*)) {
    if (irq < IRQ_COUNT) {
        irq_handlers[irq] = handler;
        serial_write_string("[IRQ] Handler instalado para IRQ ");
        serial_write_char('0' + irq);
        serial_write_string("\n");
    }
}

void irq_uninstall_handler(uint8_t irq) {
    if (irq < IRQ_COUNT) {
        irq_handlers[irq] = 0;
        serial_write_string("[IRQ] Handler desinstalado para IRQ ");
        serial_write_char('0' + irq);
        serial_write_string("\n");
    }
}

void irq_initialize(void) {
    for (int i = 0; i < IRQ_COUNT; i++) {
        irq_handlers[i] = 0;
    }
    serial_write_string("[IRQ] Inicializado\n");
}

void irq_handler(struct registers* regs) {
    uint8_t irq = regs->int_no - 32;

    if (irq == 7) {
        outb(0x20, 0x0B);
        if (!(inb(0x20) & 0x80)) {
            return;
        }
    }
    if (irq == 15) {
        outb(0xA0, 0x0B);
        if (!(inb(0xA0) & 0x80)) {
            outb(0x20, 0x20);
            return;
        }
    }

    if (irq < IRQ_COUNT && irq_handlers[irq]) {
        irq_handlers[irq](regs);
    }

    pic_send_eoi(irq);
}
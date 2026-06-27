/* VaskentOS v2.3.0 - pic.c */
#include <cpu/pic.h>
#include <hal/ports.h>
#include <drivers/serial/serial.h>

/* Defines inline para evitar problemas de inclusión */
#define PIC1        0x20
#define PIC2        0xA0
#define PIC1_COMMAND PIC1
#define PIC1_DATA    (PIC1 + 1)
#define PIC2_COMMAND PIC2
#define PIC2_DATA    (PIC2 + 1)
#define PIC_EOI      0x20
#define ICW1_ICW4    0x01
#define ICW1_INIT    0x10

void pic_remap(void) {
    uint8_t a1 = inb(PIC1_DATA);
    uint8_t a2 = inb(PIC2_DATA);

    outb(PIC1_COMMAND, ICW1_INIT | ICW1_ICW4);
    outb(PIC2_COMMAND, ICW1_INIT | ICW1_ICW4);
    outb(PIC1_DATA, 0x20);
    outb(PIC2_DATA, 0x28);
    outb(PIC1_DATA, 0x04);
    outb(PIC2_DATA, 0x02);
    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);

    outb(PIC1_DATA, a1);
    outb(PIC2_DATA, a2);
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_COMMAND, PIC_EOI);
    }
    outb(PIC1_COMMAND, PIC_EOI);
}

void pic_clear_mask(uint8_t irq) {
    uint16_t port;
    uint8_t mask;

    if (irq < 8) {
        port = PIC1_DATA;
        mask = inb(port) & ~(1 << irq);
    } else {
        port = PIC2_DATA;
        mask = inb(port) & ~(1 << (irq - 8));
    }
    outb(port, mask);
}

void pic_unmask_irq(uint8_t irq) {
    pic_clear_mask(irq);
}

void pic_mask_irq(uint8_t irq) {
    uint16_t port;
    uint8_t mask;

    if (irq < 8) {
        port = PIC1_DATA;
        mask = inb(port) | (1 << irq);
    } else {
        port = PIC2_DATA;
        mask = inb(port) | (1 << (irq - 8));
    }
    outb(port, mask);
}
/* VaskentOS v1.7.0 */
#include <cpu/idt.h>
#include <cpu/registers.h>
#include <stdint.h>

extern void* isr_stub_table[];
extern void* irq_stub_table[];

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;

static void idt_set_gate(uint8_t num, uint32_t base, uint16_t selector, uint8_t flags) {
    idt[num].offset_low = base & 0xFFFF;
    idt[num].selector = selector;
    idt[num].zero = 0;
    idt[num].type_attr = flags;
    idt[num].offset_high = (base >> 16) & 0xFFFF;
}

static void idt_load(void) {
    __asm__ volatile("lidt %0" : : "m"(idtp));
}

void idt_initialize(void) {
    idtp.limit = sizeof(idt) - 1;
    idtp.base = (uint32_t)&idt;

    for (int i = 0; i < 256; i++) {
        idt_set_gate(i, 0, 0, 0);
    }

    for (int i = 0; i < 32; i++) {
        idt_set_gate(i, (uint32_t)isr_stub_table[i], 0x08, 0x8E);
    }

    for (int i = 0; i < 16; i++) {
        idt_set_gate(32 + i, (uint32_t)irq_stub_table[i], 0x08, 0x8E);
    }

    idt_load();
}

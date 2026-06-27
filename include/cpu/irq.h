#ifndef IRQ_H
#define IRQ_H

#include <stdint.h>
#include <cpu/registers.h>

void irq_register_handler(uint8_t irq, void (*handler)(struct registers* regs));
void irq_initialize(void);
void irq_handler(struct registers *regs);

void irq_install_handler(
    uint8_t irq,
    void (*handler)(struct registers *regs)
);

void irq_uninstall_handler(uint8_t irq);

#endif

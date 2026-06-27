/* VaskentOS v1.7.0 */
#include <cpu/isr.h>
#include <cpu/idt.h>
#include <drivers/serial/serial.h>
#include <drivers/screen/vga.h>
#include <kernel/panic.h>
#include <stdint.h>

const char* exception_messages[] = {
    "Division By Zero",
    "Debug",
    "Non Maskable Interrupt",
    "Breakpoint",
    "Into Detected Overflow",
    "Out of Bounds",
    "Invalid Opcode",
    "No Coprocessor",
    "Double Fault",
    "Coprocessor Segment Overrun",
    "Bad TSS",
    "Segment Not Present",
    "Stack Fault",
    "General Protection Fault",
    "Page Fault",
    "Unknown Interrupt",
    "Coprocessor Fault",
    "Alignment Check",
    "Machine Check",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved",
    "Reserved"
};

void isr_handler(struct registers* regs) {
    if (regs->int_no < 32) {
        // Ignorar Non Maskable Interrupt (NMI)
        if (regs->int_no == 2) {
            serial_write_string("[ISR] Non Maskable Interrupt (NMI) recibido, ignorado.\n");
            return;
        }
        kpanic(exception_messages[regs->int_no]);
    }
}

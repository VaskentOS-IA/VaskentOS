/* VaskentOS v1.7.0 */
#include <cpu/timer.h>
#include <cpu/isr.h>
#include <hal/ports.h>

static uint32_t timer_ticks = 0;

void timer_callback(struct registers* regs) {
    (void)regs;
    timer_ticks++;
}

void timer_initialize(uint32_t frequency) {
    // El PIT tiene una frecuencia base de 1.193182 MHz
    uint32_t divisor = 1193182 / frequency;

    // Enviar el comando de configuración (Modo 3: Generador de onda cuadrada)
    outb(0x43, 0x36);

    // Enviar el divisor en dos bytes
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

uint32_t timer_get_ticks() {
    return timer_ticks;
}

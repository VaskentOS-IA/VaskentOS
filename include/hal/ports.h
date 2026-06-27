/* VaskentOS v1.7.0 - Hardware Abstraction Layer */
#ifndef VASKENTOS_PORTS_H
#define VASKENTOS_PORTS_H

#include <stdint.h>

/* Lectura/Escritura de 8 bits (Byte) */
uint8_t inb(uint16_t port);
void outb(uint16_t port, uint8_t data);

/* Lectura/Escritura de 16 bits (Word) - Necesario para ATA DISK */
uint16_t inw(uint16_t port);
void outw(uint16_t port, uint16_t data);

#endif

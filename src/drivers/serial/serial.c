/* VaskentOS v1.7.0 */
#include <drivers/serial/serial.h>
#include <hal/ports.h>

#define COM1 0x3F8

void serial_initialize(void) {
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x80);
    outb(COM1 + 0, 0x03);
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);
    outb(COM1 + 2, 0xC7);
}

void serial_write_char(char c) {
    while ((inb(COM1 + 5) & 0x20) == 0);
    outb(COM1, c);
}

void serial_write_string(const char* s) {
    for (int i = 0; s[i] != '\0'; i++) serial_write_char(s[i]);
}

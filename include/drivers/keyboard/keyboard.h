/* VaskentOS v2.0.0 */
#ifndef _DRIVERS_KEYBOARD_KEYBOARD_H
#define _DRIVERS_KEYBOARD_KEYBOARD_H

#include <stdint.h>
#include <cpu/registers.h>   // necesario para el prototipo

void keyboard_init(void);
void keyboard_handler(struct registers *regs);

#endif
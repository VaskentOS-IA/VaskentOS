/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_MOUSE_H
#define VASKENTOS_MOUSE_H

#include <stdint.h>
#include <cpu/registers.h>

void mouse_init(void);
void mouse_handler(struct registers* regs);
int32_t mouse_get_x(void);
int32_t mouse_get_y(void);
uint8_t mouse_left(void);
uint8_t mouse_right(void);

#endif

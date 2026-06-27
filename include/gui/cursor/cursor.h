/* VaskentOS v2.2.0 - cursor.h */
#ifndef CURSOR_H
#define CURSOR_H

#include <stdint.h>

void cursor_init(void);
void cursor_draw(void);
void cursor_invalidate(void);
void cursor_set_position(int32_t x, int32_t y);
int32_t cursor_get_x(void);
int32_t cursor_get_y(void);

#endif
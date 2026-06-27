/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_TIMER_H
#define VASKENTOS_TIMER_H

#include <stdint.h>

void timer_initialize(uint32_t frequency);
uint32_t timer_get_ticks();

#endif

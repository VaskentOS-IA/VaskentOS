/* VaskentOS v1.7.0 */
#ifndef REGISTERS_H
#define REGISTERS_H

#include <stdint.h>

struct registers {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no;
    uint32_t err_code;
    uint32_t eip, cs, eflags, useresp, ss;
};

#endif

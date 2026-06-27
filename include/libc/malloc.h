/* VaskentOS v1.7.0 */
#ifndef VASKENTOS_MALLOC_H
#define VASKENTOS_MALLOC_H

#include <stddef.h>
#include <stdint.h>

void kmalloc_init(uint32_t start_addr, uint32_t size);
void* kmalloc(size_t size);
void kfree(void* ptr);

#endif

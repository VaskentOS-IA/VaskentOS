/* VaskentOS v1.2.1 */
#ifndef VASKENTOS_PMM_H
#define VASKENTOS_PMM_H

#include <stdint.h>
#include <stddef.h>

#define PMM_BLOCK_SIZE 4096
#define PMM_BLOCKS_PER_BYTE 8

void pmm_init(size_t mem_size, uint32_t bitmap_addr);
void pmm_mark_used(uint32_t addr);
void pmm_mark_free(uint32_t addr);
void pmm_mark_region_used(uint32_t base, uint32_t size);
void pmm_mark_region_free(uint32_t base, uint32_t size);
void* pmm_alloc_block(void);
void pmm_free_block(void* addr);

uint32_t pmm_get_total_memory(void);
uint32_t pmm_get_used_memory(void);
uint32_t pmm_get_free_memory(void);

#endif

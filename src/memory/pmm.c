/* VaskentOS v2.1.0*/
#include <memory/pmm.h>
#include <libc/string.h>

/* Definiciones que deben estar en pmm.h */
#ifndef PMM_BLOCK_SIZE
#define PMM_BLOCK_SIZE 4096
#endif
#ifndef PMM_BLOCKS_PER_BYTE
#define PMM_BLOCKS_PER_BYTE 8
#endif

static uint8_t* pmm_bitmap = 0;
static uint32_t pmm_max_blocks = 0;
static uint32_t pmm_used_blocks = 0;
static uint32_t pmm_next_free = 0;  /* para búsqueda incremental */

static inline void bitmap_set(uint32_t bit) {
    pmm_bitmap[bit / 8] |= (uint8_t)(1 << (bit % 8));
}

static inline void bitmap_unset(uint32_t bit) {
    pmm_bitmap[bit / 8] &= (uint8_t)~(1 << (bit % 8));
}

static inline int bitmap_test(uint32_t bit) {
    return (pmm_bitmap[bit / 8] & (1 << (bit % 8))) != 0;
}

static uint32_t align_down(uint32_t value) {
    return value & ~(PMM_BLOCK_SIZE - 1);
}

static uint32_t align_up(uint32_t value) {
    return (value + PMM_BLOCK_SIZE - 1) & ~(PMM_BLOCK_SIZE - 1);
}

void pmm_init(size_t mem_size, uint32_t bitmap_addr) {
    pmm_max_blocks = (uint32_t)(mem_size / PMM_BLOCK_SIZE);
    pmm_bitmap = (uint8_t*)bitmap_addr;
    pmm_used_blocks = pmm_max_blocks;
    pmm_next_free = 0;

    uint32_t bitmap_bytes = (pmm_max_blocks + PMM_BLOCKS_PER_BYTE - 1) / PMM_BLOCKS_PER_BYTE;
    memset(pmm_bitmap, 0xFF, bitmap_bytes);

    /* Limpiar los bits sobrantes (más allá de pmm_max_blocks) */
    uint32_t last_byte_bits = pmm_max_blocks % 8;
    if (last_byte_bits != 0) {
        uint8_t mask = (1 << last_byte_bits) - 1;
        pmm_bitmap[bitmap_bytes - 1] &= mask;
    }
}

void pmm_mark_used(uint32_t addr) {
    if (pmm_bitmap == 0) return;
    uint32_t block = addr / PMM_BLOCK_SIZE;
    if (block >= pmm_max_blocks) return;
    if (!bitmap_test(block)) {
        bitmap_set(block);
        pmm_used_blocks++;
    }
}

void pmm_mark_free(uint32_t addr) {
    if (pmm_bitmap == 0) return;
    uint32_t block = addr / PMM_BLOCK_SIZE;
    if (block >= pmm_max_blocks) return;
    if (bitmap_test(block)) {
        bitmap_unset(block);
        pmm_used_blocks--;
    }
}

void pmm_mark_region_used(uint32_t base, uint32_t size) {
    uint32_t start = align_down(base);
    uint32_t end = align_up(base + size);
    for (uint32_t addr = start; addr < end; addr += PMM_BLOCK_SIZE) {
        pmm_mark_used(addr);
    }
}

void pmm_mark_region_free(uint32_t base, uint32_t size) {
    uint32_t start = align_up(base);
    uint32_t end = align_down(base + size);
    for (uint32_t addr = start; addr < end; addr += PMM_BLOCK_SIZE) {
        pmm_mark_free(addr);
    }
}

void* pmm_alloc_block(void) {
    if (pmm_bitmap == 0) return 0;

    /* Búsqueda desde pmm_next_free hasta el final */
    for (uint32_t block = pmm_next_free; block < pmm_max_blocks; block++) {
        if (!bitmap_test(block)) {
            bitmap_set(block);
            pmm_used_blocks++;
            pmm_next_free = block + 1;  /* siguiente búsqueda comienza aquí */
            return (void*)(block * PMM_BLOCK_SIZE);
        }
    }
    /* Si no se encontró, buscar desde el inicio hasta pmm_next_free */
    for (uint32_t block = 0; block < pmm_next_free; block++) {
        if (!bitmap_test(block)) {
            bitmap_set(block);
            pmm_used_blocks++;
            pmm_next_free = block + 1;
            return (void*)(block * PMM_BLOCK_SIZE);
        }
    }
    return 0;
}

void pmm_free_block(void* addr) {
    if (addr == 0) return;
    uint32_t block = (uint32_t)addr / PMM_BLOCK_SIZE;
    if (block < pmm_next_free) {
        pmm_next_free = block;  /* permitir reutilizar bloques liberados al inicio */
    }
    pmm_mark_free((uint32_t)addr);
}

uint32_t pmm_get_total_memory(void) {
    return pmm_max_blocks * PMM_BLOCK_SIZE;
}

uint32_t pmm_get_used_memory(void) {
    return pmm_used_blocks * PMM_BLOCK_SIZE;
}

uint32_t pmm_get_free_memory(void) {
    return (pmm_max_blocks - pmm_used_blocks) * PMM_BLOCK_SIZE;
}
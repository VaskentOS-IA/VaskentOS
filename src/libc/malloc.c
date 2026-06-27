/* VaskentOS v1.7.0 */
#include <libc/malloc.h>
#include <stdint.h>

#define KMALLOC_ALIGNMENT 8
#define KMALLOC_MIN_SPLIT 8
#define KMALLOC_HEADER_SIZE align_size(sizeof(struct malloc_header))

struct malloc_header {
    size_t size;
    int free;
    struct malloc_header* next;
};

static struct malloc_header* heap_start = 0;

static size_t align_size(size_t size) {
    return (size + (KMALLOC_ALIGNMENT - 1)) & ~(KMALLOC_ALIGNMENT - 1);
}

static void merge_next_free(struct malloc_header* block) {
    while (block != 0 && block->next != 0 && block->next->free) {
        block->size += KMALLOC_HEADER_SIZE + block->next->size;
        block->next = block->next->next;
    }
}

void kmalloc_init(uint32_t start_addr, uint32_t size) {
    size_t header_size = KMALLOC_HEADER_SIZE;

    if (size <= header_size) {
        heap_start = 0;
        return;
    }

    size_t usable_size = size - header_size;
    usable_size -= usable_size % KMALLOC_ALIGNMENT;

    heap_start = (struct malloc_header*)start_addr;
    heap_start->size = usable_size;
    heap_start->free = 1;
    heap_start->next = 0;
}

void* kmalloc(size_t size) {
    if (heap_start == 0 || size == 0) {
        return 0;
    }

    size = align_size(size);

    struct malloc_header* curr = heap_start;

    while (curr != 0) {
        if (curr->free) {
            merge_next_free(curr);

            if (curr->size >= size) {
                size_t remaining = curr->size - size;

                size_t header_size = KMALLOC_HEADER_SIZE;

                if (remaining > header_size + KMALLOC_MIN_SPLIT) {
                    struct malloc_header* next_block =
                        (struct malloc_header*)((uint32_t)curr + header_size + size);

                    next_block->size = remaining - header_size;
                    next_block->free = 1;
                    next_block->next = curr->next;

                    curr->size = size;
                    curr->next = next_block;
                }

                curr->free = 0;
                return (void*)((uint32_t)curr + header_size);
            }
        }

        curr = curr->next;
    }

    return 0;
}

void kfree(void* ptr) {
    if (ptr == 0 || heap_start == 0) {
        return;
    }

    struct malloc_header* header =
        (struct malloc_header*)((uint32_t)ptr - KMALLOC_HEADER_SIZE);

    header->free = 1;
    merge_next_free(header);
}

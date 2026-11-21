#ifndef JMCOS_HEAP_H
#define JMCOS_HEAP_H

#include <stddef.h>

#include "paging.h"

struct kernel_heap {
    struct page_allocator *allocator;
    uint64_t pml4_physical;
    uint64_t base;
    uint64_t next;
    uint64_t mapped_end;
    uint64_t limit;
};

bool heap_init(struct kernel_heap *heap, struct page_allocator *allocator, uint64_t pml4_physical);

void *kmalloc(struct kernel_heap *heap, size_t size);

#endif

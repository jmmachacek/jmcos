#include "heap.h"
#include "paging.h"

#define HEAP_BASE 0xffffff0000000000ULL
#define HEAP_SIZE (16ULL * 1024 * 1024) // 16 MiB

bool heap_init(struct kernel_heap *heap, struct page_allocator *allocator, uint64_t pml4_physical) {
    uint64_t *table = (uint64_t *)(pml4_physical + allocator->hhdm_offset);
    uint64_t pml4_index = (HEAP_BASE >> 39) & 0x1ffULL;
    if (table[pml4_index] & PAGE_PRESENT) {
        return false;
    }

    heap->allocator = allocator;
    heap->pml4_physical = pml4_physical;

    heap->base = HEAP_BASE;
    heap->next = heap->base;
    heap->mapped_end = heap->base;
    heap->limit = heap->base + HEAP_SIZE;

    return true;
}

static bool heap_grow_page(struct kernel_heap *heap) {
    if (heap->limit - heap->mapped_end < PAGE_SIZE) {
        return false;
    }

    uint64_t frame;
    if (!page_alloc(heap->allocator, &frame)) {
        return false;
    }

    if (!map_page(heap->allocator, heap->pml4_physical, heap->mapped_end, frame, PAGE_WRITABLE)) {
        page_free(heap->allocator, frame);
        return false;
    }

    heap->mapped_end += PAGE_SIZE;
    return true;
}

void *kmalloc(struct kernel_heap *heap, size_t size) {
    if (size == 0) {
        return NULL;
    }

    // round up to the nearest multiple of 16
    uint64_t start = (heap->next + 15ULL) & ~15ULL;
    if (size > heap->limit - start) {
        return NULL;
    }

    uint64_t end = start + size;
    while (heap->mapped_end < end) {
        if (!heap_grow_page(heap)) {
            return NULL;
        }
    }

    heap->next = end;
    return (void *)start;
}

#include "heap.h"
#include "paging.h"

bool heap_init(struct kernel_heap *heap, struct page_allocator *allocator, uint64_t pml4_physical) {
    uint64_t *table = (uint64_t *)(pml4_physical + allocator->hhdm_offset);
    // PML4 is already mapped
    if (table[510] & 1ULL) {
        return false;
    }

    heap->allocator = allocator;
    heap->pml4_physical = pml4_physical;

    // 16 MiB heap at 0xffffff0000000000
    heap->base = 0xffffff0000000000ULL;
    heap->next = heap->base;
    heap->mapped_end = heap->base;
    heap->limit = heap->base + (1 << 24);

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

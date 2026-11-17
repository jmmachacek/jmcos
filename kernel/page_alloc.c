#include "page_alloc.h"

bool page_alloc(struct page_allocator *allocator, uint64_t *physical_out) {
    if (allocator->remaining_pages == 0) {
        return false;
    }

    *physical_out = allocator->next;

    allocator->next += PAGE_SIZE;
    --allocator->remaining_pages;

    return true;
}

void page_zero(void *page) {
    unsigned char *bytes = page;
    for (uint64_t i = 0; i < PAGE_SIZE; ++i) {
        bytes[i] = 0;
    }
}

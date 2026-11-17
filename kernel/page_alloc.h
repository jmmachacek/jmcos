#ifndef JMCOS_PAGE_ALLOC_H
#define JMCOS_PAGE_ALLOC_H

#include <stdbool.h>
#include <stdint.h>

#include "limine.h"

#define PAGE_SIZE 4096u

struct page_allocator {
    const struct limine_memmap_response *memmap;
    uint64_t next_entry;
    uint64_t next;
    uint64_t remaining_pages;
};

bool page_alloc(struct page_allocator *allocator, uint64_t *physical_out);

void page_zero(void *page);

#endif

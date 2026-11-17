#include "page_alloc.h"

bool page_alloc(struct page_allocator *allocator, uint64_t *physical_out) {
    struct page_allocator candidate = *allocator;

    while (candidate.remaining_pages == 0) {
        if (candidate.next_entry == candidate.memmap->entry_count) {
            return false;
        }

        struct limine_memmap_entry *entry =
            candidate.memmap->entries[candidate.next_entry];
        ++candidate.next_entry;
        if (entry->type != LIMINE_MEMMAP_USABLE || entry->length == 0) {
            continue;
        }

        candidate.next = entry->base;
        candidate.remaining_pages = entry->length / PAGE_SIZE;
    }

    *physical_out = candidate.next;
    candidate.next += PAGE_SIZE;
    --candidate.remaining_pages;

    *allocator = candidate;

    return true;
}

void page_zero(void *page) {
    unsigned char *bytes = page;
    for (uint64_t i = 0; i < PAGE_SIZE; ++i) {
        bytes[i] = 0;
    }
}

#include <stddef.h>

#include "paging.h"

struct free_page {
    struct free_page *next;
};

bool page_alloc(struct page_allocator *allocator, uint64_t *physical_out) {
    if (allocator->free_head != NULL) {
        struct free_page *node = allocator->free_head;
        allocator->free_head = node->next;
        *physical_out = (uint64_t)node - allocator->hhdm_offset;
        return true;
    }

    struct page_allocator candidate = *allocator;

    while (candidate.remaining_pages == 0) {
        if (candidate.next_entry == candidate.memmap->entry_count) {
            return false;
        }

        struct limine_memmap_entry *entry = candidate.memmap->entries[candidate.next_entry];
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

void page_free(struct page_allocator *allocator, uint64_t physical) {
    struct free_page *node = (struct free_page *)(physical + allocator->hhdm_offset);
    node->next = allocator->free_head;
    allocator->free_head = node;
}

bool map_page(struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
              uint64_t frame_physical) {
    uint64_t *table = (uint64_t *)(pml4_physical + allocator->hhdm_offset);
    uint64_t physical = pml4_physical;

    // walk PML4 -> PDPT -> PD -> PT
    for (uint64_t s = 39ULL; s >= 21ULL; s -= 9ULL) {
        uint64_t index = (virtual_address >> s) & 0x1ffULL;
        uint64_t entry = table[index];

        // entry is not present -> allocate new page
        if (!(entry & 1ULL)) {
            uint64_t child_physical;
            if (!page_alloc(allocator, &child_physical)) {
                return false;
            }

            page_zero((void *)(child_physical + allocator->hhdm_offset));
            entry = child_physical | 3ULL;
            table[index] = entry;
        }

        // entry is not a huge page and is writable
        if ((entry & 0x80ULL) || !(entry & 2ULL)) {
            return false;
        }

        physical = entry & 0x000ffffffffff000ULL;
        table = (uint64_t *)(physical + allocator->hhdm_offset);
    }

    uint64_t index = (virtual_address >> 12) & 0x1ffULL;
    // page is already mapped
    if (table[index] & 1ULL) {
        return false;
    }

    // set present and writable flags
    table[index] = frame_physical | 3ULL;
    return true;
}

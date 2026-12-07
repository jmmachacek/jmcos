#ifndef JMCOS_PAGING_H
#define JMCOS_PAGING_H

#include <stdbool.h>
#include <stdint.h>

#include "limine.h"

#define PAGE_SIZE 4096ULL

#define PAGE_ADDRESS_MASK 0x000ffffffffff000ULL
#define USER_ADDRESS_LIMIT 0x0000800000000000ULL

#define PAGE_PRESENT (1ULL << 0)
#define PAGE_WRITABLE (1ULL << 1)
#define PAGE_USER (1ULL << 2)
#define PAGE_HUGE (1ULL << 7)

struct free_page;

struct page_allocator {
    const struct limine_memmap_response *memmap;
    uint64_t next_entry;
    uint64_t next;
    uint64_t remaining_pages;
    uint64_t hhdm_offset;
    struct free_page *free_head;
};

bool page_alloc(struct page_allocator *allocator, uint64_t *physical_out);

void page_zero(void *page);

void page_free(struct page_allocator *allocator, uint64_t physical);

bool map_page(
    struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t frame_physical, uint64_t flags
);

bool address_space_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, uint64_t *pml4_physical_out
);

bool address_space_clone(
    struct page_allocator *allocator, uint64_t src_pml4_physical, uint64_t *pml4_physical_out
);

void address_space_destroy(struct page_allocator *allocator, uint64_t pml4_physical);

uint8_t *user_address_to_kernel(
    const struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    bool writable
);

#endif

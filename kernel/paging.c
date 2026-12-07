#include <stddef.h>
#include <string.h>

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
    memset(page, 0, PAGE_SIZE);
}

void page_free(struct page_allocator *allocator, uint64_t physical) {
    struct free_page *node = (struct free_page *)(physical + allocator->hhdm_offset);
    node->next = allocator->free_head;
    allocator->free_head = node;
}

bool map_page(
    struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t frame_physical, uint64_t flags
) {
    // user mappings must be in the lower canonical half of the address space
    if ((flags & PAGE_USER) && (virtual_address >= USER_ADDRESS_LIMIT)) {
        return false;
    }

    uint64_t *table = (uint64_t *)(pml4_physical + allocator->hhdm_offset);

    // walk PML4 -> PDPT -> PD -> PT
    for (uint64_t s = 39ULL; s >= 21ULL; s -= 9ULL) {
        uint64_t index = (virtual_address >> s) & 0x1ffULL;
        uint64_t entry = table[index];

        // entry is not present -> allocate new page
        if (!(entry & PAGE_PRESENT)) {
            uint64_t child_physical;
            if (!page_alloc(allocator, &child_physical)) {
                return false;
            }

            page_zero((void *)(child_physical + allocator->hhdm_offset));
            entry = child_physical | PAGE_PRESENT | PAGE_WRITABLE | (flags & PAGE_USER);
            table[index] = entry;
        }

        // ensure entry is not a huge page and is writable
        if ((entry & PAGE_HUGE) || !(entry & PAGE_WRITABLE)) {
            return false;
        }
        // ensure entry user bit matches the requested user bit
        if ((flags & PAGE_USER) != (entry & PAGE_USER)) {
            return false;
        }

        uint64_t physical = entry & PAGE_ADDRESS_MASK;
        table = (uint64_t *)(physical + allocator->hhdm_offset);
    }

    uint64_t index = (virtual_address >> 12) & 0x1ffULL;
    // page is already mapped
    if (table[index] & PAGE_PRESENT) {
        return false;
    }

    table[index] = frame_physical | PAGE_PRESENT | flags;
    return true;
}

bool address_space_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, uint64_t *pml4_physical_out
) {
    uint64_t pml4_physical;
    if (!page_alloc(allocator, &pml4_physical)) {
        return false;
    }

    const uint64_t *kernel_pml4 = (const uint64_t *)(kernel_pml4_physical + allocator->hhdm_offset);
    uint64_t *new_pml4 = (uint64_t *)(pml4_physical + allocator->hhdm_offset);
    page_zero(new_pml4);

    for (size_t i = 256; i < 512; ++i) {
        new_pml4[i] = kernel_pml4[i] & ~PAGE_USER;
    }

    *pml4_physical_out = pml4_physical;
    return true;
}

static bool clone_user_table(
    struct page_allocator *allocator, uint64_t src_physical, uint64_t dst_physical, unsigned level
) {
    const uint64_t *src_table = (const uint64_t *)(src_physical + allocator->hhdm_offset);
    uint64_t *dst_table = (uint64_t *)(dst_physical + allocator->hhdm_offset);
    size_t count = level == 4 ? 256 : 512;

    for (size_t i = 0; i < count; ++i) {
        uint64_t entry = src_table[i];
        if (!(entry & PAGE_PRESENT)) {
            continue;
        }
        if (!(entry & PAGE_USER) || (level > 1 && (entry & PAGE_HUGE))) {
            return false;
        }

        uint64_t src_child = entry & PAGE_ADDRESS_MASK;
        uint64_t dst_child;
        if (!page_alloc(allocator, &dst_child)) {
            return false;
        }

        void *dst = (void *)(dst_child + allocator->hhdm_offset);
        if (level == 1) {
            const void *src = (const void *)(src_child + allocator->hhdm_offset);
            memcpy(dst, src, PAGE_SIZE);
        } else {
            page_zero(dst);
        }

        dst_table[i] = dst_child | (entry & ~PAGE_ADDRESS_MASK);
        if (level > 1 && !clone_user_table(allocator, src_child, dst_child, level - 1)) {
            return false;
        }
    }

    return true;
}

bool address_space_clone(
    struct page_allocator *allocator, uint64_t src_pml4_physical, uint64_t *pml4_physical_out
) {
    uint64_t pml4_physical;
    if (!address_space_create(allocator, src_pml4_physical, &pml4_physical)) {
        return false;
    }

    if (!clone_user_table(allocator, src_pml4_physical, pml4_physical, 4)) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    *pml4_physical_out = pml4_physical;
    return true;
}

static void free_user_table(
    struct page_allocator *allocator, uint64_t table_physical, unsigned level
) {
    uint64_t *table = (uint64_t *)(table_physical + allocator->hhdm_offset);
    for (size_t i = 0; i < 512; ++i) {
        if (!(table[i] & PAGE_PRESENT)) {
            continue;
        }

        uint64_t physical = table[i] & PAGE_ADDRESS_MASK;
        if (level == 1) {
            page_free(allocator, physical);
        } else {
            free_user_table(allocator, physical, level - 1);
        }
    }

    page_free(allocator, table_physical);
}

void address_space_destroy(struct page_allocator *allocator, uint64_t pml4_physical) {
    uint64_t *pml4 = (uint64_t *)(pml4_physical + allocator->hhdm_offset);
    for (size_t i = 0; i < 256; ++i) {
        if (pml4[i] & PAGE_PRESENT) {
            free_user_table(allocator, pml4[i] & PAGE_ADDRESS_MASK, 3);
        }
    }

    page_free(allocator, pml4_physical);
}

uint8_t *user_address_to_kernel(
    const struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    bool writable
) {
    if (virtual_address >= USER_ADDRESS_LIMIT) {
        return NULL;
    }

    const uint64_t *table = (const uint64_t *)(pml4_physical + allocator->hhdm_offset);
    const uint64_t flags = PAGE_PRESENT | PAGE_USER | (writable ? PAGE_WRITABLE : 0);

    // walk PML4 -> PDPT -> PD -> PT
    for (uint64_t s = 39ULL; s >= 21ULL; s -= 9ULL) {
        uint64_t entry = table[(virtual_address >> s) & 0x1ffULL];

        if ((entry & flags) != flags || (entry & PAGE_HUGE)) {
            return NULL;
        }

        uint64_t physical = entry & PAGE_ADDRESS_MASK;
        table = (const uint64_t *)(physical + allocator->hhdm_offset);
    }

    uint64_t entry = table[(virtual_address >> 12) & 0x1ffULL];
    if ((entry & flags) != flags) {
        return NULL;
    }

    uint64_t physical = entry & PAGE_ADDRESS_MASK;
    uint64_t offset = virtual_address & (PAGE_SIZE - 1);

    return (uint8_t *)(physical + offset + allocator->hhdm_offset);
}

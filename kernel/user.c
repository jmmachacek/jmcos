#include <string.h>

#include "paging.h"
#include "user.h"

static bool map_user_page(
    struct page_allocator *allocator, uint64_t pml4_physical, uint64_t virtual_address,
    uint64_t flags, const void *data, size_t data_size
) {
    uint64_t physical;
    if (!page_alloc(allocator, &physical)) {
        return false;
    }

    uint64_t *page = (uint64_t *)(physical + allocator->hhdm_offset);
    page_zero(page);
    if (data_size > 0) {
        memcpy(page, data, data_size);
    }

    if (!map_page(allocator, pml4_physical, virtual_address, physical, flags)) {
        page_free(allocator, physical);
        return false;
    }

    return true;
}

bool user_program_create(
    struct page_allocator *allocator, uint64_t kernel_pml4_physical, const void *image,
    size_t image_size, struct user_program *out
) {
    if (image == NULL || image_size < 1 || image_size > PAGE_SIZE) {
        return false;
    }

    uint64_t pml4_physical;
    if (!address_space_create(allocator, kernel_pml4_physical, &pml4_physical)) {
        return false;
    }

    // code page
    if (!map_user_page(allocator, pml4_physical, 0x400000ULL, PAGE_USER, image, image_size)) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    // stack page
    if (!map_user_page(
            allocator, pml4_physical, 0x800000ULL - PAGE_SIZE, PAGE_USER | PAGE_WRITABLE, NULL, 0
        )) {
        address_space_destroy(allocator, pml4_physical);
        return false;
    }

    out->pml4_physical = pml4_physical;
    out->entry = 0x400000ULL;     // entry point
    out->stack_top = 0x800000ULL; // stack pointer
    return true;
}
